/* PM_FootstepForSurface, PM_LightLandingForSurface, PM_MediumLandingForSurface, PM_HardLandingForSurface, PM_DamageLandingForSurface: the retail unit piece split from bg_surface_events.c; bg_surface_events.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "qcommon/entity_event_types.h"
#include "qcommon/player_state_types.h"
#include "qcommon/q_collision_types.h"

int32_t PM_FootstepForSurface(uint32_t playerStateFlags)
{
    int32_t surfaceType = PM_GroundSurfaceType();

    if (surfaceType == 0) {
        return 0;
    }
    if ((playerStateFlags & PMF_PRONE) != 0) {
        return surfaceType + EV_FOOTSTEP_PRONE_DEFAULT;
    }
    if ((playerStateFlags & PMF_SPRINTING) != 0) {
        return surfaceType + EV_JUMP_DEFAULT;
    }
    if ((playerStateFlags & PMF_WALKING) != 0 ||
        pm->ps->leanFraction != 0.0f) {
        return surfaceType + EV_FOOTSTEP_WALK_DEFAULT;
    }
    return surfaceType + EV_FOOTSTEP_RUN_DEFAULT;
}

int32_t PM_LightLandingForSurface(void)
{
    int32_t surfaceType = PM_GroundSurfaceType();

    if (surfaceType == 0) {
        return 0;
    }
    return surfaceType + EV_FOOTSTEP_WALK_DEFAULT;
}

int32_t PM_MediumLandingForSurface(void)
{
    int32_t surfaceType = PM_GroundSurfaceType();

    if (surfaceType == 0) {
        return 0;
    }
    return surfaceType + EV_FOOTSTEP_RUN_DEFAULT;
}

int32_t PM_HardLandingForSurface(void)
{
    return PM_GroundSurfaceType() + EV_LANDING_DEFAULT;
}

int32_t PM_DamageLandingForSurface(void)
{
    return PM_GroundSurfaceType() + EV_LANDING_PAIN_DEFAULT;
}
