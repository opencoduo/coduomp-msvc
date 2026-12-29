#include "bg_pmove.h"


#include <math.h>
#include <stdint.h>

/*
 * This complete footstep-event cluster is shared by the cgame and game
 * modules.  The retained Windows bodies agree instruction for instruction
 * apart from relocations and the pm global address:
 *
 *   uo_cgame_mp_x86.dll  PM_FootstepEvent       0x3000b950
 *   uo_game_mp_x86.dll   PM_FootstepEvent       0x2000b710
 *   uo_cgame_mp_x86.dll  PM_ShouldMakeFootsteps 0x3000bb60
 *   uo_game_mp_x86.dll   PM_ShouldMakeFootsteps 0x2000b920
 *
 * The Linux game module retains the same decisions at RVAs 0x0002937c and
 * 0x00029756. Its unoptimized body spills more temporaries, but does not
 * define a different result. The native compiler must reproduce the original
 * x87 load/multiply/subtract/store chain in the Windows body.
 */

void PM_FootstepEvent(int32_t oldBobCycle, int32_t newBobCycle,
                      int32_t shouldMake)
{
    oldBobCycle += 64;
    newBobCycle += 64;
    if (((oldBobCycle ^ newBobCycle) & 128) == 0) {
        return;
    }

    if (pm->waterlevel == 0) {
        if (pm->ps->groundEntityNum == ENTITYNUM_NONE) {
            if (shouldMake != 0 &&
                (pm->ps->playerStateFlags & PMF_LADDER) != 0) {
                int32_t traceMask;
                float traceDistance;

                vec3_t mins;
                vec3_t maxs;
                vec3_t end;
                trace_t trace;
                int32_t surfaceType;

                mins[0] = pm->mins[0];
                mins[1] = pm->mins[1];
                mins[2] = pm->mins[2];
                mins[0] += 6.0f;
                mins[1] += 6.0f;
                mins[2] = 8.0f;
                maxs[0] = pm->maxs[0];
                maxs[1] = pm->maxs[1];
                maxs[2] = pm->maxs[2];
                maxs[0] -= 6.0f;
                maxs[1] -= 6.0f;
                if (maxs[2] < mins[2]) {
                    maxs[2] = mins[2];
                }

                traceMask = pm->traceMask & ~PM_FOOTSTEP_TRACE_MASK_CLEAR;
                traceDistance = -31.0f;
                end[0] = pm->ps->psOrigin[0] + pm->ps->ladderNormal[0] * traceDistance;
                end[1] = pm->ps->psOrigin[1] + pm->ps->ladderNormal[1] * traceDistance;
                end[2] = pm->ps->psOrigin[2] + pm->ps->ladderNormal[2] * traceDistance;

                PM_trace(&trace, pm->ps->psOrigin, mins, maxs, end,
                         pm->ps->psClientNum,
                         traceMask);
                surfaceType =
                    (trace.surfaceFlags >> SURFACE_TYPE_SHIFT) &
                    SURFACE_TYPE_MASK;
                if (trace.fraction == 1.0f || surfaceType == 0) {
                    surfaceType = PM_FOOTSTEP_DEFAULT_SURFACE;
                }
                PM_AddEvent(surfaceType + EV_FOOTSTEP_RUN_DEFAULT);
            }
        } else if (shouldMake != 0) {
            PM_AddEvent(PM_FootstepForSurface(pm->ps->playerStateFlags));
        }
        return;
    }

    if (pm->waterlevel == 1 || pm->waterlevel == 2) {
        if ((pm->ps->playerStateFlags & PMF_PRONE) != 0) {
            PM_AddEvent(EV_FOOTSTEP_PRONE_WATER);
        } else if ((pm->ps->playerStateFlags & PMF_WALKING) != 0 ||
                   pm->ps->leanFraction != 0.0f) {
            PM_AddEvent(EV_FOOTSTEP_WALK_WATER);
        } else if ((pm->ps->playerStateFlags & PMF_SPRINTING) != 0) {
            PM_AddEvent(EV_JUMP_WATER);
        } else {
            PM_AddEvent(EV_FOOTSTEP_RUN_WATER);
        }
    }
}

int32_t PM_ShouldMakeFootsteps(void)
{
    int32_t walking = pm->ps->playerStateFlags & PMF_WALKING;
    effectiveStance_t stance = PM_GetEffectiveStance(pm->ps);

    if (stance != EFFECTIVE_STANCE_CROUCH && stance != EFFECTIVE_STANCE_PRONE) {
        if (pm->ps->playerStateFlags & PMF_BACKPEDAL) {
            if (!walking) {
                return 1;
            }
        } else if (!walking) {
            return 1;
        }
    }
    return 0;
}
