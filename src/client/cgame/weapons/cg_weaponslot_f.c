/* CG_WeaponSlot_f: retail cgame cg_weapons (split from console_commands.c). */

#include <stdint.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_WeaponSlot_f(void) /* 0x30047750 */
{
    int slot;
    int num;

    if (!cg.snap) {
        return;
    }
    if (cg.predictedPlayerState.playerStateFlags & PMF_FOLLOW) {
        return;
    }
    if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) &&
        !BG_AllowPlayerWeaponAtVehiclePos(cg.snap->ps.vehicleType, cg.snap->ps.vehiclePosition)) {
        return;
    }
    if (!(cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER)) {
        return;
    }
    if (cg.time - cg.weaponSelectTime < cg_weaponCycleDelay.integer) {
        return;
    }
    cg.weaponSelectTime = cg.time;

    slot = BG_GetWeaponSlotForName(CG_Argv(1));
    if (!slot) {
        slot = coduo_crt_atoi(CG_Argv(1));
    }
    if (slot <= 0 || slot >= WEAPSLOT_COUNT) {
        return;
    }
    num = cg.predictedPlayerState.weaponSlots[slot];
    if (num && CG_WeaponSelectable(num)) {
        CG_FinishWeaponChange(num, cg_weaponSelect.integer);
    }
}
