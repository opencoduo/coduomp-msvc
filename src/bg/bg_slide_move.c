#include "bg_pmove.h"

#include "bg_player_state.h"

#include "math/q_math.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>


void Com_Printf(const char *format, ...);


/*
 * The authoritative Windows cgame/game bodies are instruction-identical after
 * relocation normalization:
 *
 *   uo_cgame_mp_x86.dll  PM_SlideMove     0x3000e930..0x3000f213
 *   uo_game_mp_x86.dll   PM_SlideMove     0x2000e6e0..0x2000efc2
 *   uo_cgame_mp_x86.dll  PM_StepSlideMove 0x3000f220..0x3000fa05
 *   uo_game_mp_x86.dll   PM_StepSlideMove 0x2000efd0..0x2000f7b4
 *
 * Linux game keeps the same state machines, but its unoptimized source stores
 * additional binary32 intermediates and uses a distinct step-delta rounding
 * helper. Complete behavior-selected bodies retain those original arithmetic
 * graphs without fragmenting this coupled movement subsystem.
 */
// Source: uo_cgame_mp_x86.dll 0x3000e930..0x3000f213
//
// int PM_SlideMove(qboolean gravity)
//
// The Quake3/CoD pmove collision "slide" core. Given the current player-state
// origin and velocity (in the global pmove context pm, whose ->anim is
// the playerState the movers read/write), it advances the player through the world
// in up to MAX_BUMPS (4) collision "bumps": each bump traces from the current
// origin along the remaining velocity; if it hits a surface it clips the velocity
// into that surface's plane (accumulating a plane list) and keeps sliding with the
// leftover time. On a full clear (trace.fraction == 1) it stops early. It returns
// qtrue when the move was blocked by a plane this substep (so PM_StepSlideMove will
// try stepping), qfalse when it slid freely.
// That
// is the OUTER step wrapper; the real PM_StepSlideMove is 0x3000f220 and its
// already-reconstructed .c file (FUN_3000f220) calls THIS function as
// "PM_SlideMove(gravity)". PM_SlideMove is proven by:
//   * the debug .rdata strings this function pushes to Com_Printf (0x3002b420):
//       "%i:MAX_CLIP_PLANES\n"                               (0x30074bd8)
//       "%i:recollided with plane normal (%.2f, %.2f, %.2f)\n" (0x30074ba4)
//     ("%i" = c_pmove, 0x30134cd0), gated on pm->debugMove >= 2;
//   * the OVERCLIP 1.001f (0x3007bf74) reflect scale and the MAX_CLIP_PLANES loop;
//   * the callee graph: PM_trace (0x30008280), PM_ClipVelocity (0x30008390),
//     VectorNormalize2 (0x30049920) and VectorNormalize (0x30049700).
// This is the canonical Quake3 PM_SlideMove.
//
// ABI: single cdecl arg `gravity` at [entry_esp+4] (read at [ESP+0x10c] before the
// ESI/EDI pushes and at [ESP+0x114] after them — the same slot at two frame
// depths); result in AL via SETNZ. Ends in a plain RET (caller cleans the one
// dword). EBP starts as pm, but the machine reloads that global after
// every PM_trace and after either debug Com_Printf call.  Reads of ->ps are also
// repeated at the individual access sites instead of being retained across calls.
// Register args to the register-ABI callees are re-derived from this function's own
// bytes at each call site, not from the callees' provisional decls.

/* MAX_BUMPS: the pmove slide/bump iteration cap (0x3000f112 CMP EAX,4). */
enum { PM_SLIDEMOVE_MAX_BUMPS = 4 };

/* MAX_CLIP_PLANES: the clip-plane list cap. When numplanes reaches this the debug
 * "%i:MAX_CLIP_PLANES\n" is emitted and the move gives up (0x3000eb79 CMP ESI,8;
 * JGE fail path). */
enum { PM_SLIDEMOVE_MAX_CLIP_PLANES = 8 };

/* OVERCLIP (1.001f, 0x3007bf74 == 0x3f8020c5): the reflect scale PM_SlideMove and
 * PM_ClipVelocity push velocity out along the plane normal by, so the player
 * doesn't creep back into the surface. */
#define PM_OVERCLIP 1.001f

/* Plane-parallelism reject: two accumulated clip-plane normals whose dot exceeds
 * 0.999f (0x3007bf78) are treated as the same plane and skipped when re-clipping
 * (0x3000ebc1). */
#define PM_SLIDEMOVE_SAME_PLANE_DOT 0.999f

/* Into-plane speed epsilon (0.1, double @0x3007bd18): a clipped velocity whose
 * component into a plane exceeds this small negative bound counts as "still moving
 * into the plane", triggering the two-/three-plane recombination (0x3000ecb4,
 * 0x3000ee62, 0x3000f0a4). */
#define PM_SLIDEMOVE_INTO_PLANE_EPS 0.1

/* VectorNormalize2 (0x30049920): unit-normalizes `in` into a SEPARATE output vector
 * and returns the pre-normalization length in ST0 (discarded here via FSTP ST0).
 * At the call site in= EDI = &ps->velocity, out= ESI = &planes[numplanes][0]. The
 * shared decl already exists in client_recovered.h. */

/* PM_SlideMove uses pm->ps as the playerState. The shared header types
 * pmove_t.anim as playerState_t* (its animation-facing role), but the
 * pmove core reads/writes it as playerState_t (velocity +0x20, psOrigin +0x14,
 * gravity +0x40, pmTime +0x10, psClientNum +0xd4) — see the globals.h DIVERGENCE
 * note that `anim` is really pmove->ps. Access it through this typed view. */


#include "math/vector_macros.h"

#define DotProduct(a, b) (a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2]
#define VectorClear(v) ((v)[0] = (v)[1] = (v)[2] = 0.0f)
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, out) ((out)[0] = (v)[0] * (s), (out)[1] = (v)[1] * (s), (out)[2] = (v)[2] * (s))
#define VectorMA(v, s, direction, out) ((out)[0] = (v)[0] + (s) * (direction)[0], (out)[1] = (v)[1] + (s) * (direction)[1], (out)[2] = (v)[2] + (s) * (direction)[2])

int32_t PM_SlideMove(int32_t gravity)
{
    int bumpcount, numbumps;
    vec3_t dir;
    float d;
    int numplanes;
    vec3_t planes[PM_SLIDEMOVE_MAX_CLIP_PLANES];
    vec3_t primal_velocity;
    vec3_t clipVelocity;
    int i, j, k;
    const float *pi;
    trace_t trace;
    vec3_t end;
    float time_left;
    float into;
    vec3_t endVelocity;
    vec3_t endClipVelocity;

    numbumps = PM_SLIDEMOVE_MAX_BUMPS;
    VectorClear(dir);
    VectorClear(end);
    VectorClear(endVelocity);
    VectorClear(primal_velocity);
    VectorClear(endClipVelocity);
    VectorClear(clipVelocity);
    _VectorCopy(pm->ps->velocity, primal_velocity);

    if (gravity) {
        VectorCopy(pm->ps->velocity, endVelocity);
        endVelocity[2] -= pm->ps->gravity * pml.frametime;
        pm->ps->velocity[2] = (pm->ps->velocity[2] + endVelocity[2]) * 0.5f;
        primal_velocity[2] = endVelocity[2];
        if (pml.groundPlane) {
            PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.normal, pm->ps->velocity, PM_OVERCLIP);
        }
    }

    time_left = pml.frametime;
    if (pml.groundPlane) {
        VectorCopy(pml.groundTrace.normal, planes[0]);
        numplanes = 1;
    } else {
        numplanes = 0;
    }
    VectorNormalize2(pm->ps->velocity, planes[numplanes]);
    numplanes++;

    for (bumpcount = 0; bumpcount < numbumps; bumpcount++) {
        VectorMA(pm->ps->psOrigin, time_left, pm->ps->velocity, end);
        PM_trace(&trace, pm->ps->psOrigin, pm->mins, pm->maxs, end, pm->ps->psClientNum, pm->traceMask);
        if (trace.allsolid) {
            pm->ps->velocity[2] = 0.0f;
            return qtrue;
        }
        if (trace.fraction > 0.0f) {
            VectorCopy(trace.endpos, pm->ps->psOrigin);
        }
        if (trace.fraction == 1.0f) {
            break;
        }

        PM_AddTouchEnt(trace.entityNum);
        time_left -= time_left * trace.fraction;
        if (numplanes >= PM_SLIDEMOVE_MAX_CLIP_PLANES) {
            if (pm->debugMove >= 2) {
                Com_Printf("%i:MAX_CLIP_PLANES\n", c_pmove);
            }
            VectorClear(pm->ps->velocity);
            return qtrue;
        }

        for (i = 0; i < numplanes; i++) {
            if (DotProduct(trace.normal, planes[i]) > PM_SLIDEMOVE_SAME_PLANE_DOT) {
                if (pm->debugMove >= 2) {
                    Com_Printf("%i:recollided with plane normal (%.2f, %.2f, %.2f)\n",
                               c_pmove, trace.normal[0], trace.normal[1], trace.normal[2]);
                }
                VectorAdd(pm->ps->velocity, trace.normal, pm->ps->velocity);
                break;
            }
        }
        if (i < numplanes) {
            continue;
        }
        VectorCopy(trace.normal, planes[numplanes]);
        numplanes++;

        for (i = 0; i < numplanes; i++) {
            into = DotProduct(pm->ps->velocity, planes[i]);
            if (into >= PM_SLIDEMOVE_INTO_PLANE_EPS) {
                continue;
            }
            {
                float approach = into;
                if (-approach > pml.maxClipImpact) {
                    pml.maxClipImpact = -into;
                }
            }
            /* The crease uses this captured plane pointer, not a second
             * planes[i] address expression: MSVC orders commutative x87
             * operands by their pointer temporaries, and only this form
             * reproduces the Cross loads at 0xed60..0xed90. */
            pi = planes[i];
            PM_ClipVelocity(pm->ps->velocity, planes[i], clipVelocity, PM_OVERCLIP);
            PM_ClipVelocity(endVelocity, planes[i], endClipVelocity, PM_OVERCLIP);

            for (j = 0; j < numplanes; j++) {
                if (j == i) {
                    continue;
                }
                if (DotProduct(clipVelocity, planes[j]) >= PM_SLIDEMOVE_INTO_PLANE_EPS) {
                    continue;
                }
                PM_ClipVelocity(clipVelocity, planes[j], clipVelocity, PM_OVERCLIP);
                PM_ClipVelocity(endClipVelocity, planes[j], endClipVelocity, PM_OVERCLIP);
                if (DotProduct(clipVelocity, planes[i]) >= 0.0f) {
                    continue;
                }

                CrossProduct(pi, planes[j], dir);
                VectorNormalize(dir);
                d = _DotProduct(dir, pm->ps->velocity);
                VectorScale(dir, d, clipVelocity);
                d = _DotProduct(dir, endVelocity);
                VectorScale(dir, d, endClipVelocity);

                for (k = 0; k < numplanes; k++) {
                    if (k == i || k == j) {
                        continue;
                    }
                    if (!(DotProduct(clipVelocity, planes[k]) >= PM_SLIDEMOVE_INTO_PLANE_EPS)) {
                        VectorClear(pm->ps->velocity);
                        return qtrue;
                    }
                }
            }

            VectorCopy(clipVelocity, pm->ps->velocity);
            VectorCopy(endClipVelocity, endVelocity);
            break;
        }
    }

    if (gravity) {
        VectorCopy(endVelocity, pm->ps->velocity);
    }
    if (pm->ps->pmTime) {
        VectorCopy(primal_velocity, pm->ps->velocity);
    }
    return bumpcount != 0;
}
