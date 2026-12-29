/* PM_SetProneMovementOverride: the retail unit piece split from bg_weapon_firing.c; bg_weapon_firing.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "bg_vehicle.h"
#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

#define PM_WEAPON_NO_AMMO_TIME_PENALTY 500
#define PM_WEAPON_AMMO_PER_SHOT 1
#define PM_WEAPON_AMMO_NO_CONSUMPTION -1
#define PM_WEAPON_TIMER_HOLD_MSEC 1

void PM_SetProneMovementOverride(void)
{
    if ((pm->ps->playerStateFlags & PMF_PRONE) != 0) {
        pm->ps->playerStateFlags |= PMF_PRONE_MOVEMENT_OVERRIDE;
    }
}
