// Source: uo_cgame_mp_x86.dll 0x3000c8e0..0x3000d466
//         uo_game_mp_x86.dll  0x2000c6a0..0x2000d21d
//         game.mp.uo.i386.so  RVA 0x0002b15c..0x0002c158
//
// PM_UpdateViewAngles -- apply command angles to a player state, clamp controlled
// vehicle and ladder views, enforce prone yaw/pitch traversal, and update lean.
// The same-module PPC symbol and the field/call graph prove the name.
// The two Windows bodies have the same 809-instruction operation graph after
// relocation normalization.  Their sole semantic instruction difference is
// the module-owned debug-line command immediate (cgame 202, game 72); the local
// bg_pmove_services.h adapters retain that boundary without forking this body.
// Supporting Mac cgame/game traceback symbols independently name equal-size
// 0xaa8-byte PM_UpdateViewAngles bodies at code offsets 0x3a20 and 0x4300.

#include "bg_pmove.h"

#include "bg_pmove_services.h"
#include "bg_weapon.h"
#include "math/q_math.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(fabs)

#define PM_ANGLE2SHORT_SCALE 182.04445f
#define PM_SHORT2ANGLE_SCALE 0.0054931641f
#define PM_DEGREES_TO_RADIANS 0.017453292f
#define PM_PRONE_DEBUG_LINE_LENGTH 18.0f
#define PM_PRONE_DEBUG_ARC_RADIUS 16.0f
#define PM_ANGLE_HALF_CIRCLE 180.0f
#define PM_ANGLE_FULL_CIRCLE 360.0f

enum {
    PM_PITCH_CLAMP = 16000,
    PM_VEHICLE_PITCH_CLAMP = 12000,
    PM_DEATH_YAW_UNSET = 999
};

/* Repeated inline ANGLE2SHORT/SHORT2ANGLE and wrapping delta-angle sequences. */
#define PM_ANGLE_TO_SHORT(angle_)      ((int)((angle_) * PM_ANGLE2SHORT_SCALE) & 65535)
#define PM_SHORT_TO_ANGLE(angle_)      ((float)(uint16_t)(angle_) * PM_SHORT2ANGLE_SCALE)
#define PM_ADD_DELTA_ANGLE(ps_, axis_, angle_) ((ps_)->deltaAngles[(axis_)] += PM_ANGLE_TO_SHORT(angle_))

void PM_UpdateViewAngles(playerState_t *ps, const usercmd_t *cmd,
                         pm_trace_fn_t traceFunc)
{
    float previousYaw;
    float commandYaw;
    float delta;
    float candidate;
    float yawLimit;
    qboolean proneBlocked;

    if (ps->pmType == PM_TYPE_INTERMISSION) {
        return;
    }

    if (ps->pmType >= PM_TYPE_DEAD) {
        if (ps->stats[STAT_DEAD_YAW] == PM_DEATH_YAW_UNSET) {
            int16_t packed = (int16_t)((uint16_t)ps->deltaAngles[1] +
                                       (uint16_t)cmd->angles[1]);
            ps->stats[STAT_DEAD_YAW] = (int)((float)packed * PM_SHORT2ANGLE_SCALE);
        }
        PM_UpdateLean(ps, cmd, traceFunc);
        return;
    }

    previousYaw = ps->viewAngles[1];
    {
        int axis = 0;
        for (; axis < 3; ++axis) {
            int16_t packed = (int16_t)((uint16_t)ps->deltaAngles[axis] +
                                       (uint16_t)cmd->angles[axis]);

            if (axis == 0) {
                int32_t limit = PM_PITCH_CLAMP;
                if ((ps->entityStateFlags & EF_IN_VEHICLE) != 0) {
                    limit = PM_VEHICLE_PITCH_CLAMP;
                }
                if ((int32_t)packed > limit) {
                    ps->deltaAngles[0] = limit - cmd->angles[0];
                    packed = (int16_t)limit;
                } else if ((int32_t)packed < -limit) {
                    ps->deltaAngles[0] = -limit - cmd->angles[0];
                    packed = (int16_t)-limit;
                }
            }
            ps->viewAngles[axis] = (float)packed * PM_SHORT2ANGLE_SCALE;
        }
    }
    commandYaw = ps->viewAngles[1];

    if ((ps->entityStateFlags & EF_IN_VEHICLE) != 0) {
        if (pm != NULL &&
            (pm->viewClampMaxDeltas[0] != 0.0f ||
             pm->viewClampMaxDeltas[1] != 0.0f ||
             pm->viewClampMaxDeltas[2] != 0.0f)) {
            {
                int axis = 0;
                for (; axis < 3; ++axis) {
                    /* 0x3000ca40..0x3000ca57: FABS; FCOMP double 1.0; JNP skip —
                     * the axis is skipped whenever |limit| < 1.0, not only at 0. */
                    if (fabs((double)pm->viewClampMaxDeltas[axis]) < 1.0) {
                        continue;
                    }
                    delta = AngleDelta(pm->viewClampTargetAngles[axis], ps->viewAngles[axis]);
                    if (fabs((double)delta) > fabs((double)pm->viewClampMaxDeltas[axis])) {
                        if (delta > pm->viewClampMaxDeltas[axis]) {
                            delta -= pm->viewClampMaxDeltas[axis];
                        } else {
                            delta += pm->viewClampMaxDeltas[axis];
                        }
                        PM_ADD_DELTA_ANGLE(ps, axis, delta);
                        if (delta > 0.0f) {
                            ps->viewAngles[axis] = AngleNormalize360Accurate(
                                pm->viewClampTargetAngles[axis] - pm->viewClampMaxDeltas[axis]);
                        } else {
                            ps->viewAngles[axis] = AngleNormalize360Accurate(
                                pm->viewClampTargetAngles[axis] + pm->viewClampMaxDeltas[axis]);
                        }
                    }
                }
            }
        }
    } else if ((ps->playerStateFlags & PMF_LADDER) != 0 &&
               ps->groundEntityNum == ENTITYNUM_NONE &&
               bg_ladder_yawcap.integer != 0) {
               float limit;

        float target = vectoyaw(ps->ladderNormal) + 180.0f;
        delta = AngleDelta(target, ps->viewAngles[1]);
        limit = (float)bg_ladder_yawcap.integer;
        if (delta > limit || delta < -bg_ladder_yawcap.integer) {
            if (delta > limit) {
                delta -= limit;
            } else {
                delta = limit + delta;
            }
            PM_ADD_DELTA_ANGLE(ps, 1, delta);
            if (delta > 0.0f) {
                ps->viewAngles[1] = AngleNormalize360Accurate(target - bg_ladder_yawcap.integer);
            } else {
                ps->viewAngles[1] = AngleNormalize360Accurate(target + bg_ladder_yawcap.integer);
            }
        }
    }

    if ((ps->entityStateFlags & EF_RESTRICTED_MASK) != 0 ||
        ((ps->playerStateFlags & PMF_PRONE) == 0 &&
         ((ps->playerStateFlags & PMF_ADS) == 0 ||
          BG_GetInfoForWeapon(ps->currentWeapon)->weaponClass != WEAPCLASS_LMG))) {
        goto update_lean;
    }

    if (bg_debugProneCheck.integer != 0) {
        /* 0x3000cc53..0x3000cd9f: debug line and prone-yaw arc. */
        vec3_t start;
        vec3_t end;
        vec3_t forward;

        _VectorCopy(ps->psOrigin, start);
        start[2] += ps->proneViewHeight;

        /* 0x3000cca0/0x3000ccd6 each execute one FSINCOS and store its two
         * binary32 outputs. AngleVectors supplies the paired sine/cosine
         * calculations; the period compiler inlines its forward-only path. */
        AngleVectors(ps->viewAngles, forward, NULL, NULL);
        /* The direction products round to binary32 before the line scale and
         * origin add. The forward vector retains those float assignments. */
        _VectorMA(start, PM_PRONE_DEBUG_LINE_LENGTH, forward, end);
        BG_PM_DEBUG_LINE(start, end);
        BG_PM_DEBUG_ARC(
            start, PM_PRONE_DEBUG_ARC_RADIUS,
            ps->proneDirection - bg_prone_yawcap.value,
            ps->proneDirection + bg_prone_yawcap.value);
    }

    proneBlocked = qfalse;
    delta = AngleDelta(ps->proneDirection, ps->viewAngles[1]);
    yawLimit = (float)bg_prone_yawcap.integer;
    if (BG_GetInfoForWeapon(ps->currentWeapon)->weaponClass == WEAPCLASS_LMG) {
        yawLimit = (float)bg_lmg_yawcap.integer;
    }

    if ((ps->playerStateFlags & PMF_PRONE) != 0 &&
        !(BG_GetInfoForWeapon(ps->currentWeapon)->weaponClass == WEAPCLASS_LMG &&
          (ps->playerStateFlags & PMF_ADS) != 0) &&
        (delta > yawLimit - 5.0f || delta < -(yawLimit - 5.0f) ||
         ((cmd->forwardmove != 0 || cmd->rightmove != 0) && delta != 0.0f))) {
         qboolean keepSearching;

            /* 0x3000ce76..0x3000ce87: FCOMPP; TEST AH,0x41; JNZ — equality goes
             * to the +/-maxStep branch, so this test is strict. */
            if (fabs((double)delta) < pml.frametime * 55.0f) {
                candidate = ps->viewAngles[1];
            } else if (delta > 0.0f) {
                candidate = ps->proneDirection - pml.frametime * 55.0f;
            } else {
                candidate = pml.frametime * 55.0f + ps->proneDirection;
            }

            keepSearching = qtrue;
            while (BG_CheckProneTurned(ps, candidate, traceFunc) == 0) {
                if (!keepSearching) {
                    goto candidate_search_done;
                }

                {
                    /* This search keeps the subtraction live through the packed-angle conversion. */
                    float normalized = AngleNormalize360(ps->proneDirection - candidate);
                    if (normalized > PM_ANGLE_HALF_CIRCLE) {
                        normalized -= PM_ANGLE_FULL_CIRCLE;
                    }
                    delta = normalized;
                }
                keepSearching = fabs((double)delta) > 1.0;
                if (keepSearching) {
                    if (delta > 0.0f) {
                        delta = 1.0f;
                    } else {
                        delta = -1.0f;
                    }
                } else {
                    proneBlocked = qtrue;
                }
                candidate = AngleNormalize360Accurate(candidate + delta);
            }

            /* 0x3000cfb6..0x3000d052: the candidate must pass both prone
             * validity checks, in this exact order. */
            if (BG_CheckProne(
                    ps->psClientNum, ps->psOrigin, ps->playerMaxs[0],
                    30.0f, ps->viewAngles[1], NULL, NULL, NULL,
                    /* 0x3000cfed PUSH 0x1: skipInitialTrace */
                    qtrue, ps->groundEntityNum != ENTITYNUM_NONE, NULL,
                    traceFunc, NULL, qfalse, 45.0f, NULL) &&
                BG_CheckProne(
                        ps->psClientNum, ps->psOrigin, ps->playerMaxs[0],
                        30.0f, candidate, NULL, NULL, NULL,
                        /* 0x3000d037 PUSH 0x1: skipInitialTrace */
                        qtrue,
                        ps->groundEntityNum != ENTITYNUM_NONE, NULL,
                        traceFunc, NULL, qfalse, 45.0f, NULL)) {
                ps->proneDirection = candidate;
            } else {
                proneBlocked = qtrue;
            }
candidate_search_done:
            ;
    }

    delta = AngleDelta(ps->proneDirection, ps->viewAngles[1]);

    if (delta != 0.0f &&
        (ps->playerStateFlags & PMF_PRONE) != 0 &&
        BG_GetInfoForWeapon(ps->currentWeapon)->weaponClass != WEAPCLASS_LMG) {
        qboolean maySearch;

        candidate = ps->proneDirection;
        maySearch = qtrue;

        for (;;) {
            int bodyFits = BG_CheckProne(
                ps->psClientNum, ps->psOrigin, ps->playerMaxs[0], 30.0f,
                candidate, NULL, NULL, NULL,
                /* 0x3000d10b PUSH 0x1: skipInitialTrace */
                qtrue,
                ps->groundEntityNum != ENTITYNUM_NONE, NULL, traceFunc, NULL,
                qfalse, 45.0f, NULL);

            if (bodyFits && BG_CheckProneTurned(ps, candidate, traceFunc) != 0) {
                ps->proneDirection = candidate;
                break;
            }
            if (!maySearch) {
                break;
            }

            /* 0x3000d14d..0x3000d15e: the stop test clears maySearch for
             * |delta| <= 1 and for an unordered delta. */
            maySearch = fabs((double)delta) > 1.0;
            if (maySearch) {
                if (delta > 0.0f) {
                    delta = 1.0f;
                } else {
                    delta = -1.0f;
                }
            }
            proneBlocked = qtrue;
            PM_ADD_DELTA_ANGLE(ps, 1, delta);
            ps->viewAngles[1] = AngleNormalize360Accurate(ps->viewAngles[1] + delta);
            /* 0x3000d1c8..0x3000d1e7: the remaining delta is recomputed into the
             * SAME slot the next iteration's stop test and the candidate advance
             * read — delta is refreshed every failing iteration. */
            delta = AngleDelta(ps->proneDirection, ps->viewAngles[1]);
            if (!bodyFits) {
                /* 0x3000d1f3..0x3000d20c: advances by the recomputed delta. */
                candidate = AngleNormalize360Accurate(candidate + delta);
            }
        }
    }

    /* 0x3000d221 (proneDirection store) falls straight into the clamp at
     * 0x3000d227 FLD [ESP+0x10] — the delta is NOT recomputed against the
     * possibly re-seated proneDirection; the last value of `delta`
     * (0x3000d081 or 0x3000d1e7) is what gets clamped. */
    if (delta > yawLimit || delta < -yawLimit) {
        if (delta > yawLimit) {
            delta -= yawLimit;
        } else {
            delta = yawLimit + delta;
        }
        PM_ADD_DELTA_ANGLE(ps, 1, delta);
        if (delta > 0.0f) {
            ps->viewAngles[1] = AngleNormalize360Accurate(ps->proneDirection - yawLimit);
        } else {
            ps->viewAngles[1] = AngleNormalize360Accurate(ps->proneDirection + yawLimit);
        }
    }

    if (proneBlocked) {
        float previousCorrection;
        ps->playerStateFlags |= PMF_PRONE_BLOCKED;
        previousCorrection = AngleDelta(previousYaw, ps->viewAngles[1]);
        /* 0x3000d2f7..0x3000d308 skips only for > 1 or unordered; equality
         * remains on the softening path. */
        if (fabs((double)previousCorrection) <= 1.0) {
            float commandCorrection = AngleDelta(commandYaw, ps->viewAngles[1]);
            if (commandCorrection * previousCorrection > 0.0f) {
                previousCorrection *= 0.98f;
                ps->viewAngles[1] = AngleNormalize360Accurate(ps->viewAngles[1] + previousCorrection);
                /* 0x3000d339..0x3000d37c: the 0.98 product overwrites the
                 * previousCorrection slot; the deltaAngles add at 0x3000d363
                 * reloads the SOFTENED value. */
                PM_ADD_DELTA_ANGLE(ps, 1, previousCorrection);
            }
        }
    }

    {
        delta = AngleDelta(ps->proneTorsoPitch, ps->viewAngles[0]);
        if (delta > 45.0f || delta < -45.0f) {
            if (delta > 45.0f) {
                delta -= 45.0f;
            } else {
                delta += 45.0f;
            }
            PM_ADD_DELTA_ANGLE(ps, 0, delta);
            if (delta > 0.0f) {
                ps->viewAngles[0] = AngleNormalize180Accurate(ps->proneTorsoPitch - 45.0f);
            } else {
                ps->viewAngles[0] = AngleNormalize180Accurate(ps->proneTorsoPitch + 45.0f);
            }
        }
    }

update_lean:
    if (ps->pmType != PM_TYPE_UFO && ps->pmType != PM_TYPE_NOCLIP &&
        ps->pmType != PM_TYPE_SPECTATOR) {
        PM_UpdateLean(ps, cmd, traceFunc);
    }
}
