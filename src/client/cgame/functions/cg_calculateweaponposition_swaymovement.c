/* CG_CalculateWeaponPosition_SwayMovement: retail cgame cg_weapons (split from recovered_math_transform_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x30044cc0
void CG_CalculateWeaponPosition_SwayMovement(vec3_t angles)
{
    angles[1] -= cg.weaponSwayOffset[1];
    angles[2] += cg.weaponSwayOffset[2];
}
