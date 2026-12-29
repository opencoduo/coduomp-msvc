#include "bg_pmove.h"

#include "math/q_math.h"

#include <math.h>
#include <stdint.h>
#pragma intrinsic(fabs)

#define PM_SHORT_TO_ANGLE 0.0054931640625f

/* Float objects preserve the original binary32 operands even when the native
 * x87 compiler carries promoted decimal literals at excess precision. */
#define PM_SPREAD_TURN_SCALE 0.01f /* LTCG folds the static; retail keeps one pooled 0.01 */
#ifdef BG_AIM_SPREAD_POOLED
/* A literal: a file-static const keeps an unreferenced .rdata object retail
 * lacks (game, cgame). */
#define PM_SPREAD_AIR_GROWTH 1.28f
#else
static const float PM_SPREAD_AIR_GROWTH = 1.28f;
#endif

/*
 * The authoritative Windows cgame/game bodies are instruction-identical at
 * 0x30013a90 and 0x200139d0.  The Linux game body at RVA 0x00035dcb retains
 * the same decisions, but the supported results depend on different rounding
 * boundaries. Windows rounds a frame-time reciprocal and retains the final
 * turn contribution through movement growth and the spread update. Linux
 * divides each contribution by frame time and spills each accumulator update.
 * This reference uses the period compiler's ordinary float evaluation.
 */
void PM_AdjustAimSpreadScale(void)
{
    const weaponInfo_t *const weaponInfo = pml.weaponInfo;
    float decay;
    float growth;
    float decayRate = weaponInfo->aimSpreadDecayRate;

    if (decayRate != 0.0f) {
        playerState_t *const ps = pm->ps;
        if (ps->groundEntityNum == ENTITYNUM_NONE && ps->pmType != PM_TYPE_LINKED) {
            decayRate *= 0.5f;
        } else if ((ps->entityStateFlags & EF_PRONE) != 0) {
            decayRate *= weaponInfo->aimSpreadProneScale;
        } else if ((ps->entityStateFlags & EF_CROUCHING) != 0) {
            decayRate *= weaponInfo->aimSpreadCrouchScale;
        }

        /* The stance product remains wide until the frame-time product is stored. */
        decay = decayRate * pml.frametime;

        if (ps->adsFraction == 1.0f) {
            growth = 0.0f;
        } else {
            growth = 0.0f;
            if (weaponInfo->aimSpreadTurnRate != 0.0f) {
                const float inverseFrameTime = 1.0f / pml.frametime;
                {
                    int32_t axis = 0;
                    for (; axis < 2; ++axis) {
                        const float currentAngle = pm->command.angles[axis] * PM_SHORT_TO_ANGLE;
                        const float previousAngle = pm->oldCommand.angles[axis] * PM_SHORT_TO_ANGLE;
                        const float delta = (float)fabs((double)AngleSubtract(currentAngle, previousAngle));
                        const float turnGrowth = delta * weaponInfo->aimSpreadTurnRate * PM_SPREAD_TURN_SCALE;
                        growth = turnGrowth * inverseFrameTime + growth;
                    }
                }
                /* Only the next axis reloads the rounded accumulator. The last
                 * axis remains wide through all following additions and products. */
            }

            if (weaponInfo->aimSpreadMoveAdd != 0.0f &&
                (pm->command.forwardmove != 0 || pm->command.rightmove != 0)) {
                growth += weaponInfo->aimSpreadMoveAdd;
            }
            if (ps->groundEntityNum == ENTITYNUM_NONE && ps->pmType != PM_TYPE_LINKED) {
                {
                    int32_t axis = 0;
                    for (; axis < 2; ++axis) {
                        growth += PM_SPREAD_AIR_GROWTH;
                    }
                }
            }
            growth *= pml.frametime;
        }
    } else {
        decay = 1.0f;
        growth = 0.0f;
    }

    pm->ps->aimSpreadScale = (growth - decay) * PM_AIM_SPREAD_SCALE_MAX + pm->ps->aimSpreadScale;

    if (pm->ps->aimSpreadScale < 0.0f) {
        pm->ps->aimSpreadScale = 0.0f;
    } else if (pm->ps->aimSpreadScale > (float)PM_AIM_SPREAD_SCALE_MAX) {
        pm->ps->aimSpreadScale = (float)PM_AIM_SPREAD_SCALE_MAX;
    }
}
