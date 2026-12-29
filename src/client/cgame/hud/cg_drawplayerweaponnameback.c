// Source: uo_cgame_mp_x86.dll 0x3002ed60..0x3002eebf
//
// CG_DrawPlayerWeaponNameBack — owner draw CG_OD_SELECTED_WEAPON_BACKGROUND:
// the backdrop plate behind CG_DrawPlayerWeaponName (0x3002ec10). Same gates,
// fade color and name text; the plate is the measured name width plus 36
// units, right-aligned in the rect. Under LTCG the color arrives in EAX and
// the rect in ESI.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stddef.h>

#define CG_WEAPON_NAME_VEHICLE_POSITION 3
#define CG_WEAPON_SELECT_FADE_TIME 1800
#define CG_WEAPON_NAME_BACK_PAD 36.0f

void CG_DrawPlayerWeaponNameBack(const vec3_t color, rectDef_t *rect, int32_t font, float scale, qhandle_t hShader)
{
    float *fadeColor;
    vec4_t drawColor;
    weaponInfo_t *weapInfo;
    cgWeaponInfo_t *cgWeapInfo;
    const char *text;
    float x;
    float w;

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
    w = trap_R_Text_Width(text, font, scale, 0) + CG_WEAPON_NAME_BACK_PAD;
    x = rect->w + rect->x - w;
    trap_R_SetColor(drawColor);
    CG_DrawPic(x, rect->y, w, rect->h, hShader);
    trap_R_SetColor(NULL);
}
