// Source: uo_cgame_mp_x86.dll 0x3002ec10..0x3002ed53
//
// CG_DrawPlayerWeaponName — owner draw CG_OD_SELECTED_WEAPON_NAME: while the
// weapon-select fade is live, paints the selected weapon's display name (and
// its mode name when the weapon has one) right-aligned 28 units inside the
// rect, in the owner-draw RGB with the fade alpha. Hidden in a vehicle seat
// other than the jeep gunner. The selected weapon falls back to
// cg.currentWeaponInfo unless cg_weaponSelect names a held weapon. Under LTCG
// the color arrives in EAX, the rect in EDI and the font in EBX.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#define CG_WEAPON_NAME_VEHICLE_POSITION 3
#define CG_WEAPON_SELECT_FADE_TIME 1800
#define CG_WEAPON_NAME_RIGHT_MARGIN 28

void CG_DrawPlayerWeaponName(rectDef_t *rect, int32_t font, float scale, const vec3_t color, int32_t textStyle)
{
    float *fadeColor;
    vec4_t drawColor;
    weaponInfo_t *weapInfo;
    cgWeaponInfo_t *cgWeapInfo;
    const char *text;
    int w;

    if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)
        && !BG_AllowPlayerWeaponAtVehiclePos(cg.predictedPlayerState.vehicleType, cg.predictedPlayerState.vehiclePosition)) {
        return;
    }
    fadeColor = CG_FadeColor(cg.weaponSelectTime, CG_WEAPON_SELECT_FADE_TIME);
    if (!fadeColor) {
        return;
    }
    drawColor[0] = color[0];
    drawColor[1] = color[1];
    drawColor[2] = color[2];
    drawColor[3] = fadeColor[3];

    if (cg_weaponSelect.integer >= 0 && cg_weaponSelect.integer < BG_GetNumWeapons()
        && Com_BitCheck(cg.predictedPlayerState.weaponBits, cg_weaponSelect.integer)) {
        weapInfo = (weaponInfo_t *)BG_GetInfoForWeapon(cg_weaponSelect.integer);
    } else {
        weapInfo = cg.currentWeaponInfo;
    }
    if (!weapInfo->weaponIndex) {
        return;
    }

    cgWeapInfo = &cg_weapons[weapInfo->weaponIndex];
    if (*weapInfo->modeName) {
        text = va("%s / %s", cgWeapInfo->displayName, cgWeapInfo->modeName);
    } else {
        text = va("%s", cgWeapInfo->displayName);
    }
    w = trap_R_Text_Width(text, font, scale, 0);
    trap_R_Text_Paint(rect->w + rect->x - w - CG_WEAPON_NAME_RIGHT_MARGIN, rect->y, font, scale, drawColor, text, 0, 0,
                      textStyle);
}
