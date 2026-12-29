#include "bg_pmove.h"

#include "qcommon/entity_event_types.h"
#include "qcommon/player_state_types.h"
#include "qcommon/q_collision_types.h"

/*
 * The complete movement surface-event selector family agrees behaviorally in
 * Windows cgame, Windows game, and Linux game.  The Windows modules inline the
 * common PM_GroundSurfaceType operation into the six selectors and produce
 * instruction-identical selector bodies apart from global addresses:
 *
 *   function                    cgame       Windows game   Linux game RVA
 *   PM_GroundSurfaceType        0x30008c00  0x200089b0     0x000242b2
 *   PM_JumpForSurface           0x30008c30  0x200089e0     0x00024328
 *   PM_FootstepForSurface       0x30009bc0  0x20009970     0x00025b9b
 *   PM_LightLandingForSurface   0x30009c30  0x200099e0     0x00025c34
 *   PM_MediumLandingForSurface  0x30009c70  0x20009a20     0x00025c5f
 *   PM_HardLandingForSurface    0x30009cb0  0x20009a60     0x00025c88
 *   PM_DamageLandingForSurface  0x30009cf0  0x20009aa0     0x00025c9e
 *
 * Linux retains PM_GroundSurfaceType as a local function and calls it.  That
 * compilation-shape difference does not change the shared source contract.
 */

enum {
    /* Ladder jumps deliberately select the metal member of the jump-event
     * range in all three binaries. */
    PM_LADDER_JUMP_EVENT = EV_JUMP_METAL
};

int32_t PM_GroundSurfaceType(void)
{
    int32_t surfaceFlags = pml.groundTrace.surfaceFlags;
    int32_t surfaceType;

    if ((surfaceFlags & SURF_NOSTEPS) != 0) {
        return 0;
    }

    surfaceType = (surfaceFlags >> SURFACE_TYPE_SHIFT) & SURFACE_TYPE_MASK;
    if (pm != NULL && pm->waterlevel != 0) {
        surfaceType = SURFACE_TYPE_WATER;
    }
    return surfaceType;
}

int32_t PM_JumpForSurface(void)
{
    int32_t surfaceType;

    if ((pm->ps->playerStateFlags & PMF_LADDER) != 0) {
        return PM_LADDER_JUMP_EVENT;
    }

    surfaceType = PM_GroundSurfaceType();
    if (surfaceType == 0) {
        return 0;
    }
    return surfaceType + EV_JUMP_DEFAULT;
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_landing_surface_events.c"
#endif

