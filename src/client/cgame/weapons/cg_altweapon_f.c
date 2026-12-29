/* CG_AltWeapon_f: retail cgame cg_weapons (split from console_commands.c). */

#include <stdint.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_AltWeapon_f(void) /* 0x30047400 */
{
    int original;
    int num;

    if (!cg.snap) {
        return;
    }
    if (cg.predictedPlayerState.playerStateFlags & PMF_FOLLOW) {
        return;
    }
    if (!(cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER)) {
        return;
    }
    if ((cg.predictedPlayerState.entityStateFlags & 0x106000) &&
        !BG_AllowPlayerWeaponAtVehiclePos(cg.predictedPlayerState.vehicleType, cg.predictedPlayerState.vehiclePosition)) {
        return;
    }
    if (cg.time - cg.weaponSelectTime < cg_weaponCycleDelay.integer) {
        return;
    }

    original = cg_weaponSelect.integer;
    num = BG_GetInfoForWeapon(original)->altWeapon;
    if (!num) {
        CG_GameMessage(trap_SE_LocalizeMessage("CGAME_THIS_WEAPON_HAS_NO_ALTERNATE", "game message"));
        return;
    }
    if (CG_WeaponSelectable(num)) {
        CG_FinishWeaponChange(num, original);
    }
}
