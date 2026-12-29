#include "bg_pmove.h"
#include "bg_player_state.h"
#include "math/q_math.h"

#include <math.h>
#include <stdlib.h>

#pragma intrinsic(sqrt, fabs)

void Com_Printf(const char *format, ...);

// Source: uo_cgame_mp_x86.dll 0x3000f220..0x3000fa05
//
// PM_StepSlideMove(qboolean gravity)
//
// The Quake3/CoD pmove step-and-slide mover. It runs the collision slide core
// PM_SlideMove(gravity) once from the current player-state origin/velocity; when
// that slide was blocked (returned nonzero) or the player is on a step-eligible
// ground plane, it "steps up over the obstacle, slides, then steps back down" so
// the player walks up stairs/ledges instead of bumping into them. On a used step
// it emits an EV_STEP_VIEW predictable event with the clamped step height and re-runs
// the footstep classifier, and it smooths the interpolated view velocity so the
// step reads cleanly. Verbose movement diagnostics are gated on the pmove debug
// flag (pm->debugMove, +0x38).
//
// The mechanical header name `G_PlayerTurretPositionAndBlend` is a SERVER-style
// name assigned purely by size match (win 0x7e5 vs matched 0x7f8) and is REJECTED
// per the no-size-naming rule. The behavior is proven by the debug .rdata strings
// pushed to Com_Printf, all in the movement.c "step" cluster:
//   "%i:stepped %2i\n" (0x30074ab8), "%i:jump step %2i\n" (0x30074ac8),
//   "%i:didn't use step results\n" (0x30074b30),
//   "%i:didn't use jump step results because it went too high\n" (0x30074b4c),
//   "%i:did down step after not using step results\n" (0x30074b00),
//   "%i:adjusted jump vel: %.1f -> %.1f\n" (0x30074adc),
//   "%i:not enough step room\n" (0x30074b88);
// the "%i" is c_pmove (0x30134cd0). PM_StepSlideMove
// is the standard Quake3 symbol for this wrapper.
//
// ABI: one arg `gravity` at [ESP+0x9c] after the four register pushes; the
// function ends in a plain RET so the caller cleans the one dword (cdecl). All
// state is the global pmove context pm (0x30539850); pm->ps
// is the playerState the movers read/write (globals.h DIVERGENCE note: `anim` is
// really pmove->ps). Register args to the register-ABI callees are re-derived from
// this function's own bytes at each call site, not from the callees' decls.

/* PM_SlideMove core (0x3000e930): runs the pmove slide/clip iteration for this
 * substep and returns nonzero when the move was blocked (bumped an obstacle), zero
 * when it slid freely. Single arg `gravity` pushed by this caller (0x3000f2ac PUSH
 * EBP; 0x3000f2cb ADD ESP,0x4 cleans it). Kept as
 * PM_SlideMove by role; arity/return UNPROVEN beyond the (gravity)->int32 seen here.
 * The shared declaration is in bg_pmove.h. */

/* PM_ClipVelocity (0x30008390): out = in - overbounce * (in . normal) * normal, the
 * standard Quake3 velocity-vs-plane clip. Register ABI proven at both call sites in
 * this function: EDX = in (const vec3 *), ECX = normal (const vec3 *), ESI = out
 * (vec3 *); the overbounce scalar is one pushed stack dword (0x3f8020c5 == 1.001f,
 * the Quake3 OVERCLIP). The sign of the dot selects FMUL vs FDIV of the scale.
 * Its recovered declaration is centralized in client_recovered.h. */

/* PM_RoundStepHeight (0x3000e810): rounds a float (one pushed stack dword) to the
 * nearest int (FLD arg; FADD double 9.3e-10 @0x3007be50; FISTP under the default
 * round-to-nearest control word) and returns it in EAX. Quantizes the measured
 * step delta into integer units. Exact source symbol unresolved; named by role.
 * The recovered shared name is Script_RoundToNearestInt, declared centrally. */

/* EV_STEP_VIEW (145, 0x91): predictable player-state event pushed into the event ring
 * (events[eventIndex & 3] = 145) with the biased step height as its parm on a used
 * step. The ring here is 4 dword-wide entries (mask 0x3, stride 4) at events (+0x8c)
 * / eventParms (+0x9c) of playerState_t. The shared event-name tables confirm
 * the EV_STEP_VIEW identity. */

/* Signed step-delta clamp: the rounded integer step delta is clamped into
 * [PM_STEP_MIN, PM_STEP_MAX] before being biased by +0x80 and stored as the
 * unsigned EV_STEP_VIEW parm byte (128 == neutral midpoint). */
enum {
    PM_STEP_MIN = -16,   /* 0xfffffff0 */
    PM_STEP_MAX =  24    /* 0x18 */
};
#define PM_STEP_PARM_BIAS 128u

/* Step-down probe: when trace.entityNum (+0x28, uint16) is below this the step
 * landed on genuine low-numbered geometry, so the un-stepped slide result is
 * committed instead of the stepped one. The immediate is 64. Role-named; exact meaning
 * unresolved. */
enum { PM_STEP_DOWN_ENTITY_LIMIT = 64 };

/* Small movement-noise epsilon (0x3007bd94 == 0.001f): the planar step move must
 * cover at least this squared distance for the step to count. */
#define PM_STEP_MIN_MOVE_SQ 0.001f

void PM_StepSlideMove(int32_t gravity)
{
    int32_t slideBlocked;
    int32_t stepInt;
    int32_t prevBobCycle;


    int32_t airStepFlag;        /* [ESP+0x20]: this move was a jump/air step */
    int32_t groundStep;         /* [ESP+0x24]: this move is ground-step eligible */

    vec3_t  startOrigin;        /* [ESP+0x28..0x30] */
    vec3_t  startVelocity;      /* [ESP+0x5c..0x64] */
    vec3_t  afterOrigin;        /* [ESP+0x34..0x3c] */
    vec3_t  afterVelocity;      /* [ESP+0x4c..0x54] */
    float   stepUpReach;        /* [ESP+0x1c]: candidate step-up height */
    float   stepHeight;         /* [ESP+0x18]: achieved step-up height (0 == no step) */
    trace_t trace;              /* [ESP+0x70..] */
    vec3_t stepUpDest;
    vec3_t downTarget;          /* [ESP+0x40..0x48] */
    vec2_t moveDelta, stepDelta;

    stepHeight = 0.0f;
    airStepFlag = 0;

    // 0x3000f23d..0x3000f28c: pick the ground-step flag and clear a stale JUMPED
    // timer / take-off height where appropriate.
    if (pm->ps->playerStateFlags & PMF_LADDER) {
        groundStep = 0;
        pm->ps->playerStateFlags = pm->ps->playerStateFlags & ~(uint32_t)PMF_WALLJUMP;   // 0x3000f254/f256
        pm->ps->jumpOriginZ = 0.0f;                               // 0x3000f25f
    } else if (pml.groundPlane != 0) {
        groundStep = 1;                                       // 0x3000f26c
    } else {
        groundStep = 0;                                       // 0x3000f279
        if ((pm->ps->playerStateFlags & PMF_WALLJUMP) && pm->ps->pmTime != 0) {
            pm->ps->playerStateFlags &= ~(uint32_t)PMF_WALLJUMP;      // 0x3000f284
            pm->ps->jumpOriginZ = 0.0f;                           // 0x3000f289
        }
    }

    // 0x3000f28c..0x3000f2b5: snapshot the pre-move origin and velocity.

    startOrigin[0] = pm->ps->psOrigin[0];
    startOrigin[1] = pm->ps->psOrigin[1];
    startOrigin[2] = pm->ps->psOrigin[2];
    startVelocity[0] = pm->ps->velocity[0];
    startVelocity[1] = pm->ps->velocity[1];
    startVelocity[2] = pm->ps->velocity[2];

    // 0x3000f2b9: run the slide core; its result is the blocked/free flag.
    slideBlocked = PM_SlideMove(gravity);

    /* 0x3000f2be */

    // 0x3000f2c8

    // 0x3000f2d0..0x3000f2da: step-up reach depends on flags bit 0x1.
    stepUpReach = (pm->ps->playerStateFlags & PMF_PRONE) ? 10.0f : 18.0f;

    // 0x3000f2e2: on-ground path skips the airborne step-eligibility gate.
    if (pm->ps->groundEntityNum == ENTITYNUM_NONE) {
        // 0x3000f2ef: clear a stale JUMPED timer if it ran out.
        if ((pm->ps->playerStateFlags & PMF_WALLJUMP) && pm->ps->pmTime != 0) {
            pm->ps->playerStateFlags &= ~(uint32_t)PMF_WALLJUMP;
            pm->ps->jumpOriginZ = 0.0f;
        }

        // 0x3000f301 (JZ f36f), f307/f30a: require a blocked slide and WALLJUMP.
        // 0x3000f30f: ceiling on the take-off height for a jump-step.
        // 0x3000f320 FCOMP; TEST AH,5; JP f36f: startOrigin.z >= ceiling
        // takes the low-check path (no jump step here).
        if (slideBlocked && (pm->ps->playerStateFlags & PMF_WALLJUMP) &&
            startOrigin[2] < pm->ps->jumpOriginZ + 39.0f) {
            stepUpReach = 18.0f;                              // 0x3000f32f
            // 0x3000f33d FCOMP ceiling; TEST AH,0x41 (<=); JNZ f365.
            /* TEST AH,0x41 takes less, equal, and unordered. */
            if (startOrigin[2] + stepUpReach > pm->ps->jumpOriginZ + 39.0f) {
                // 0x3000f348: room left under the ceiling.
                stepUpReach = pm->ps->jumpOriginZ + 39.0f - startOrigin[2]; // FST [ESP+0x1c] keeps st0
                // 0x3000f354 FCOMP 1.0; TEST AH,5; JNP f9fa: room < 1.0
                // means there is not enough clean step room -> bail.
                // The FCOMP compares the UNROUNDED difference retained
                // on the x87 stack (FST, not FSTP). The original compiler
                // must preserve that value across the assignment.
                if (stepUpReach < 1.0f) {
                    return;                                  // -> 0x3000f9fa
                }
            }
            airStepFlag = 1;                                  // 0x3000f365
            // 0x3000f36d JMP f38f.
        } else {
            // startOrigin.z >= ceiling falls through to the low-check (f36f).
            // 0x3000f36f: only continue if BIT4 is set and moving upward.

            if ((pm->ps->playerStateFlags & PMF_LADDER) == 0) {
                return;                                       // 0x3000f375
            }
            if (!(pm->ps->velocity[2] > 0.0f)) {
                return;                                       // 0x3000f386
            }
        }
    }

    // 0x3000f38f..0x3000f3cf: capture the post-slide origin/velocity and planar delta.

    afterOrigin[0] = pm->ps->psOrigin[0];
    afterOrigin[1] = pm->ps->psOrigin[1];
    afterOrigin[2] = pm->ps->psOrigin[2];
    afterVelocity[0] = pm->ps->velocity[0];
    afterVelocity[1] = pm->ps->velocity[1];
    afterVelocity[2] = pm->ps->velocity[2];
    moveDelta[0] = afterOrigin[0] - startOrigin[0];
    moveDelta[1] = afterOrigin[1] - startOrigin[1];

    // stepHeight ([ESP+0x18]) is 0.0 from entry (0x3000f241) unless the step-up
    // path below sets it.
    if (slideBlocked != 0) {                                  // 0x3000f3d3 (JZ f4cf)
        // 0x3000f3d9..0x3000f423: STEP-UP probe from the pre-move origin up to
        // origin + (stepUpReach + 1) in Z (X/Y unchanged).
        stepUpDest[0] = startOrigin[0];
        stepUpDest[1] = startOrigin[1];
        stepUpDest[2] = startOrigin[2];
        stepUpDest[2] += stepUpReach + 1.0f;


        PM_trace(&trace, startOrigin, pm->mins, pm->maxs, stepUpDest,
                 (int32_t)pm->ps->psClientNum, pm->traceMask);

        // 0x3000f428..0x3000f44e: achieved step height. The FST at 0x3000f43f
        // keeps the UNROUNDED chain on st0 for the FCOMP 1.0 at 0x3000f443, so
        // the comparison must consume the retained value rather than reloading
        // the rounded local.
        stepHeight = (stepUpReach + 1.0f) * trace.fraction - 1.0f;
        /* JP also selects this path for an unordered x87 comparison. */
        if (stepHeight < 1.0f) {
            // 0x3000f450: not enough gain — optional diagnostic and abandon step.
            /* 0x3000f450 */
            if (pm->debugMove != 0) {
                Com_Printf("%i:not enough step room\n", c_pmove);
                /* 0x3000f46e */
            }
            stepHeight = 0.0f;                                // 0x3000f477 ([ESP+0x18]=0)
        } else {
            // 0x3000f481: use the step-up. Move to the raised position (X/Y from
            // stepUpDest == startOrigin X/Y, Z = startOrigin.z + stepHeight),
            // restore the pre-slide velocity, and re-run the slide from there.
            /* 0x3000f481 */

            pm->ps->psOrigin[0] = stepUpDest[0];

            pm->ps->psOrigin[1] = stepUpDest[1];

            pm->ps->psOrigin[2] = (float)(startOrigin[2]
                + stepHeight);

            pm->ps->velocity[0] = startVelocity[0];

            pm->ps->velocity[1] = startVelocity[1];

            pm->ps->velocity[2] = startVelocity[2];
            (void)PM_SlideMove(gravity);                      // 0x3000f4c1
            /* 0x3000f4c6 */
        }
    }

    // 0x3000f4cf: STEP-DOWN phase. groundStep selects whether to run the down trace
    // unconditionally or first check that the slide actually left the ground.

    if (groundStep == 0) {
        // 0x3000f4d7: if the achieved step height (var18) is ~0.0, skip the down
        // trace entirely and go to the final delta/step-event phase.
        if (stepHeight == 0.0f) {                             // FUCOMPP; TEST AH,0x44; JNP
            goto step_finish;                                 // 0x3000f610
        }
    }

    // 0x3000f4ee..0x3000f54e: trace straight down from the post-slide origin by the
    // step height, offset the X/Y down-target by 9.0 when this is a ground step.
    {
        downTarget[0] = pm->ps->psOrigin[0];

        downTarget[1] = pm->ps->psOrigin[1];

        downTarget[2] = pm->ps->psOrigin[2];
        downTarget[2] -= stepHeight;
        if (groundStep != 0) {
            downTarget[2] = (float)(downTarget[2]
                - pm_accelerate);
        }


        PM_trace(&trace, pm->ps->psOrigin, pm->mins, pm->maxs, downTarget,
                 (int32_t)pm->ps->psClientNum, pm->traceMask);

        // 0x3000f551: if the down trace hit a low-numbered entity, discard the
        // stepped result and commit the un-stepped post-slide origin/velocity.
        if ((uint16_t)trace.entityNum < PM_STEP_DOWN_ENTITY_LIMIT) {
            /* 0x3000f55c */

            pm->ps->psOrigin[0] = afterOrigin[0];

            pm->ps->psOrigin[1] = afterOrigin[1];

            pm->ps->psOrigin[2] = afterOrigin[2];

            pm->ps->velocity[0] = afterVelocity[0];

            pm->ps->velocity[1] = afterVelocity[1];
            // 0x3000f591/f597: the POP EDI at 0x3000f58b shifts ESP by 4 before
            // the second [ESP+0x50] read, so it addresses var54 — a clean
            // velocity[2] = afterVelocity[2] copy.

            pm->ps->velocity[2] = afterVelocity[2];
            return;                                           // 0x3000f5a1 RET
        }

        // 0x3000f5a2: FLD trace.fraction; FCOMP 1.0; TEST AH,5; JP f5f1.
        // fraction < 1.0 (trace was blocked before the full step-down): snap to the
        // traced endpoint and clip velocity against the OVERCLIP plane. fraction >=
        // 1.0 (trace reached the far end): when a real step was taken, back the
        // origin down by the step height.
        {
            float downFraction = trace.fraction;
            /* 0x3000f5a6 */
            if (downFraction < 1.0f) {

                pm->ps->psOrigin[0] = trace.endpos[0];

                pm->ps->psOrigin[1] = trace.endpos[1];

                pm->ps->psOrigin[2] = trace.endpos[2];

                PM_ClipVelocity(pm->ps->velocity, trace.normal, pm->ps->velocity, 1.001f);
            } else if (stepHeight != 0.0f) {                  // 0x3000f5f1..f602

                pm->ps->psOrigin[2] = (float)(pm->ps->psOrigin[2]
                    - stepHeight);
            }
        }
    }

step_finish:
    stepDelta[0] = pm->ps->psOrigin[0] - startOrigin[0];
    stepDelta[1] = pm->ps->psOrigin[1] - startOrigin[1];
    // 0x3000f610..0x3000f647: require the planar step move to exceed the noise
    // epsilon (deltaX*vel.x + deltaY*vel.y + 0.001 vs the trace-delta dot) before
    // treating the step as real.

    {
        float stepProjection = stepDelta[1] * pm->ps->velocity[1];
        stepProjection += stepDelta[0] * pm->ps->velocity[0];
        // lhs = dx*vel.x + dy*vel.y ; rhs = moveDeltaX*vel.x + moveDeltaY*vel.y + 0.001
        // 0x3000f612..f640: dx/dy and both dot sums stay ENTIRELY on the x87
        // stack (no float store anywhere), and the FCOMPP compares the two
        // UNROUNDED x87 sums — the original compiler must retain both float
        // deltas and both dot products in registers through the comparison.
        // FCOMPP compares ST0=rhs vs ST1=lhs; TEST AH,0x1 (C0); JZ f66c.
        // C0 is set iff rhs < lhs, so JZ (C0 clear => rhs >= lhs => lhs <= rhs) takes
        // the commit-plain-slide path at f66c. The step is "kept" (fall-through to
        // f649) only when it moved MORE along the velocity than the plain slide:
        // lhs > rhs.
        /* C0 is set for rhs < lhs and for unordered; both keep the step. */
        if (!(stepProjection <=
              moveDelta[0] * pm->ps->velocity[0] + moveDelta[1] * pm->ps->velocity[1] + PM_STEP_MIN_MOVE_SQ)) {
            // 0x3000f649: air-step case — validate against the take-off ceiling.
            if (airStepFlag != 0) {
                // 0x3000f655..f65e: the sum is compared UNROUNDED (FLD/FADD
                // straight into FCOMP psOrigin.z, no store); TEST AH,0x41; JP
                // f7a4: JP taken when (jumpOriginZ+39) > psOrigin.z.
                /* JP selects greater and unordered outcomes. */
                if (!(pm->ps->jumpOriginZ + 39.0f <= pm->ps->psOrigin[2])) {
                    goto after_commit;                        // 0x3000f7a4
                }
            } else {
                goto no_step_used;                            // 0x3000f64f JZ f841
            }
        }
    }

    // 0x3000f66c..0x3000f69d: commit the un-stepped (post-slide) origin/velocity —
    // the step was rejected as not producing a useful move.
    pm->ps->psOrigin[0] = afterOrigin[0];

    pm->ps->psOrigin[1] = afterOrigin[1];

    pm->ps->psOrigin[2] = afterOrigin[2];

    pm->ps->velocity[0] = afterVelocity[0];

    pm->ps->velocity[1] = afterVelocity[1];

    pm->ps->velocity[2] = afterVelocity[2];

    // 0x3000f6a0: debug-print the discarded step results.
    if (pm->debugMove > 1) {                                 // CMP [EDI+0x38],1; JLE
        if (airStepFlag != 0) {
            Com_Printf("%i:didn't use jump step results because it went too high\n",
                       c_pmove);
        } else {
            Com_Printf("%i:didn't use step results\n", c_pmove);
        }
        /* 0x3000f6cd */
    }

    // 0x3000f6d6: on a ground step, try a corrective down step even after rejecting.
    if (groundStep != 0) {
        /* [ESP+0x40..0x48]: reuse the down-target vector. */
        downTarget[0] = pm->ps->psOrigin[0];

        downTarget[1] = pm->ps->psOrigin[1];

        downTarget[2] = pm->ps->psOrigin[2];
        downTarget[2] -= 9.0f;


        PM_trace(&trace, pm->ps->psOrigin, pm->mins, pm->maxs, downTarget,
                 (int32_t)pm->ps->psClientNum, pm->traceMask);

        // 0x3000f72f: FLD trace.fraction; FCOMP 1.0; TEST AH,5; JP f7a4.
        // Only apply the corrective down step when the trace was blocked before the
        // full drop (fraction < 1.0).
        {
            float correctiveFraction = trace.fraction;
            /* 0x3000f73c */
            if (correctiveFraction < 1.0f) {

                pm->ps->psOrigin[0] = trace.endpos[0];

                pm->ps->psOrigin[1] = trace.endpos[1];

                pm->ps->psOrigin[2] = trace.endpos[2];

                PM_ClipVelocity(pm->ps->velocity, trace.normal, pm->ps->velocity, 1.001f);
                if (pm->debugMove > 1) {                      // 0x3000f785 CMP EAX,1; JLE
                    Com_Printf("%i:did down step after not using step results\n",
                               c_pmove);
                    /* 0x3000f79b */
                }
            }
        }
    }

after_commit:
    // 0x3000f7a4: air-step landing-velocity clamp for the used jump step.
    if (airStepFlag != 0) {
    float slack;


        // 0x3000f7b2: (psOrigin.z - afterOrigin.z) <= 0 => nothing to clamp.
        // FCOMP 0.0; TEST AH,0x41 (<=); JNZ f841.
        if (!(pm->ps->psOrigin[2] - afterOrigin[2] > 0.0f)) {
            goto no_step_used;
        }
        // 0x3000f7c6: slack = jumpOriginZ + 39 - psOrigin.z, compared vs 0.1.
        // The slack chain is NEVER stored: FLD/FADD/FSUB straight into FCOM
        // 0.1f, and the retained st0 feeds the sqrt chain — so both uses
        // use the same float local, which the original compiler retains in x87.
        slack = pm->ps->jumpOriginZ + 39.0f - pm->ps->psOrigin[2];
        if (slack < 0.1f) { // FCOM 0.1; TEST AH,0x5; JP f7ea (>=/unordered)
            // 0x3000f7df/f7e1: too little slack -> zero the vertical velocity.
            pm->ps->velocity[2] = 0.0f;
        } else {
            // 0x3000f7ea..f7f5: launchZ = sqrt(gravity * 2 * slack); the FSQRT
            // runs on the raw 80-bit product (bare FILD gravity, FADD ST0,ST0
            // on the unrounded slack), rounded only at the FSTP [ESP+0x10].
            float launchZ = sqrt((double)(pm->ps->gravity * (slack * 2.0f)));
            // 0x3000f7f9: only clamp when the current vertical velocity exceeds it.
            // FCOMP launchZ; TEST AH,0x41 (<=); JNZ f841.
            if (!(pm->ps->velocity[2] > launchZ)) {
                goto no_step_used;
            }
            if (pm->debugMove != 0) {
                // 0x3000f80e..f82a: "%.1f -> %.1f" = (current vel.z, launchZ).
                Com_Printf("%i:adjusted jump vel: %.1f -> %.1f\n",
                           c_pmove, (double)pm->ps->velocity[2], (double)launchZ);
                /* 0x3000f82f */
            }

            pm->ps->velocity[2] = launchZ;
        }
    }

no_step_used:
    // 0x3000f841: the EV_STEP_VIEW predictable-event + footstep phase, only for a used
    // ground step where the player state is not in a high pmType.
    if (groundStep == 0) {
        return;                                               // 0x3000f847 JZ f9fa
    }

    if (pm->ps->pmType >= PM_TYPE_DEAD) {
        return;
    }

    // 0x3000f859..0x3000f868: verify the stepped prone position is valid.
    if (PM_VerifyPronePosition(startOrigin, startVelocity) == 0) {
        return;                                               // 0x3000f86d
    }

    // 0x3000f873..0x3000f893: measured vertical step = psOrigin.z - afterOrigin.z.
    // Ignore if its magnitude is under 0.5 (a double compare). The FST at
    // 0x3000f882 keeps the UNROUNDED difference on st0 for the FABS/FCOMP, so
    // the magnitude test uses the retained difference instead of reading back
    // the rounded local. Linux also uses FABS, before recomputing the argument.
    /* 0x3000f873 */

    if (!(fabs((double)(pm->ps->psOrigin[2] - afterOrigin[2])) > 0.5)) {
        return;                                               // 0x3000f893
    }

    // 0x3000f899..0x3000f8aa: quantize the step to an integer; nothing to do if 0.
    stepInt = Script_RoundToNearestInt(pm->ps->psOrigin[2] - afterOrigin[2]);
    if (stepInt == 0) {
        return;
    }

    // 0x3000f8b0..0x3000f8e4: optional "stepped %2i" / "jump step %2i" diagnostics.
    if (pm->debugMove != 0) {
        if (airStepFlag != 0) {
            Com_Printf("%i:jump step %2i\n", c_pmove, stepInt);
        } else {
            Com_Printf("%i:stepped %2i\n", c_pmove, stepInt);
        }
        /* 0x3000f8de */
    }

    // 0x3000f8e7..0x3000f8f8: clamp the step delta into [-16, +24].
    if (stepInt < PM_STEP_MIN) {
        stepInt = PM_STEP_MIN;
    } else if (stepInt > PM_STEP_MAX) {
        stepInt = PM_STEP_MAX;
    }

    // 0x3000f8fd..0x3000f92c: push EV_STEP_VIEW with the biased delta into the event ring.

    stepInt += PM_STEP_PARM_BIAS;
    BG_AddPredictableEventToPlayerstate(EV_STEP_VIEW, stepInt, pm->ps); // dword store 0x91

    // 0x3000f932..0x3000f984: smooth the interpolated view height fraction. The
    // origin z-shift this frame drives a 0.8/0.2 blend that scales all three
    // velocity components (a step-smoothing kick).

    {
        // AND [ESP+0x10],0x7fffffff => |shift|
        float absShift = Q_fabs(pm->ps->psOrigin[2] - startOrigin[2]);

        // scale = (1.0 - |shift|/stepUpReach) * 0.8 + ~0.2. The addend at
        // 0x3000f967 (FADD [0x3007c230]) is 0x3e4ccccc — one ULP BELOW 0.2f
        // (0x3e4ccccd); it is exactly float(1.0f - 0.8f). 0.19999999f encodes
        // to that bit pattern.
        // The scale chain is NEVER stored (0x3000f953..f984). FLD ST0 duplicates
        // one retained x87 value for the first two lanes; the third multiply
        // consumes the original value.
        float scale = (1.0f - absShift / stepUpReach) * 0.8f + (1.0f - 0.8f);
        pm->ps->velocity[0] *= scale;

        pm->ps->velocity[1] *= scale;

        pm->ps->velocity[2] *= scale;
    }

    // 0x3000f987..0x3000f993: |stepInt| must exceed 3 to bother with a footstep.
    stepInt -= PM_STEP_PARM_BIAS;
    // CDQ/XOR/SUB idiom.
    if (abs(stepInt) <= 3) {
        return;
    }

    // 0x3000f995..0x3000f9a7: skip when airborne or when the animation time did not
    // advance to a fresh unlocked frame.

    if (pm->ps->groundEntityNum == ENTITYNUM_NONE) {
        return;                                               // 0x3000f99e
    }
    if (PM_ShouldMakeFootsteps() == 0) {
        return;                                               // 0x3000f9a7
    }

    // 0x3000f9a9..0x3000f9f5: derive a bob-cycle advance from |stepInt|/2 (capped
    // at 4), quantize it, and fire the footstep event.
    stepInt = abs(stepInt) / 2;                               // (stepAbs - sign)>>1 (rounds toward 0)
    if (stepInt > 4) {
        stepInt = 4;
    }
    prevBobCycle = pm->ps->bobCycle;                      // [EBX+0x8] -> ESI
    // _ftol2 truncates the live x87 sum, then the result is masked to a byte.
    pm->ps->bobCycle = (int32_t)(prevBobCycle + (stepInt * 1.25f + 7.0f)) & 255;


    // 0x3000f9eb..0x3000f9f5: the register ABI supplies previous bob cycle,
    // forced emission, and current bob cycle; the shared source declaration
    // uses the canonical old/current/shouldMake order.
    PM_FootstepEvent(prevBobCycle, pm->ps->bobCycle, 1);
}
