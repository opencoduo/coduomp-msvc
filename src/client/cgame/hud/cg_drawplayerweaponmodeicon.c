// Source: uo_cgame_mp_x86.dll 0x3002eec0..0x3002efb9
//
// CG_DrawPlayerWeaponModeIcon — owner draws CG_PLAYER_WEAPON_MODE_ICON
// (vehicle 0) and CG_PLAYER_WEAPON_MODE_ICON_VEHICLE (vehicle 1): draws the
// selected weapon's mode icon in the owner-draw color. The stance/vehicle gates
// are the CG_DrawPlayerAmmoBackdrop (0x3002eb90) shape; without a current
// weapon the icon is drawn only while the weapon-select fade is live. The
// selected weapon falls back to cg.currentWeaponInfo unless cg_weaponSelect
// names a held weapon. Under LTCG `vehicle` arrives in ECX and the rect in EDI.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stddef.h>

#define CG_WEAPON_SELECT_FADE_TIME 1800

void CG_DrawPlayerWeaponModeIcon(const rectDef_t *rect, int vehicle, const float *color)
{
    const weaponInfo_t *weapInfo;
    cgWeaponInfo_t *cgWeapInfo;
    int weapon;
    int index;

    if (cg.predictedPlayerState.entityStateFlags & EF_FORCED_STANCE_MASK) {
        return;
    }
    if (!vehicle) {
        if (cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) {
            return;
        }
    } else if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)) {
        return;
    }
    /* Mac CG_DrawPlayerWeaponModeIcon calls these helpers by name; LTCG
     * inlines them here. */
    if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)
        && !BG_AllowPlayerWeaponAtVehiclePos(cg.predictedPlayerState.vehicleType,
                                             cg.predictedPlayerState.vehiclePosition)) {
        return;
    }
    if (!cg.predictedPlayerState.currentWeapon && !CG_FadeColor(cg.weaponSelectTime, CG_WEAPON_SELECT_FADE_TIME)) {
        return;
    }

    weapon = cg_weaponSelect.integer;
    if (weapon >= 0 && weapon < BG_GetNumWeapons() && Com_BitCheck(cg.predictedPlayerState.weaponBits, weapon)) {
        weapInfo = BG_GetInfoForWeapon(weapon);
    } else {
        weapInfo = cg.currentWeaponInfo;
    }
    index = weapInfo->weaponIndex;
    if (!index) {
        return;
    }

    cgWeapInfo = &cg_weapons[index];
    if (!cgWeapInfo->modeIconShader) {
        return;
    }
    trap_R_SetColor(color);
    CG_DrawPic(rect->x, rect->y, rect->w, rect->h, cgWeapInfo->modeIconShader);
    trap_R_SetColor(NULL);
}
