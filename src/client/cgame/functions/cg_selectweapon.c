/* CG_SelectWeaponIndex: retail cgame cg_weapons (split from recovered_tiny_routing_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

void CG_SelectWeaponIndex(int32_t weapon) /* 0x300474b0 */
{
    CG_FinishWeaponChange(weapon, cg_weaponSelect.integer);
}
