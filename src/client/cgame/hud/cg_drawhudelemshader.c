// Source: uo_cgame_mp_x86.dll 0x3002a1d0..0x3002a309

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>

/*
 * CG_DrawHudElemShader (0x3002a1d0) — render a SHADER-type HUD element (the
 * type-3 branch of CG_DrawSingleHudElem at 0x3002a3c6). Looks up the shader
 * config string for elem->materialIndex, registers it, interpolates the
 * element's animated size, places it vertically by elem->alignY and draws it
 * in the item color: a full CG_DrawPic when both texcoords are 1, otherwise a
 * CG_DrawCroppedPic whose S range is mirrored for a negative right texcoord.
 * The stretch path places the picture at item->y, not the aligned y.
 *
 * The 64-byte name buffer carries the /GS cookie (units.mk); the cookie's EAX
 * use leaves the item to ECX under LTCG. The element arrives in EDI.
 */
void CG_DrawHudElemShader(cgAlignedDrawItem *item, hudElem_t *elem)
{
    char shaderName[MAX_QPATH];
    qhandle_t hShader;
    float w;
    float h;
    float y;

    if (!CG_ServerShaderName(elem->materialIndex, shaderName, sizeof(shaderName))) {
        return;
    }
    hShader = trap_R_RegisterShader(shaderName, R_IMAGE_TRACK_HUD);
    w = CG_HudElemShaderWidth(elem, item);
    h = CG_HudElemShaderHeight(elem, item);

    y = CG_HudElemAlignY(elem, item, h);

    trap_R_SetColor(item->color);
    if (elem->shaderRightTexcoord == 1.0f && elem->shaderBottomTexcoord == 1.0f) {
        CG_DrawPic(item->x, y, w, h, hShader);
    } else if (elem->shaderRightTexcoord < 0) {
        CG_DrawCroppedPic(item->x, item->y, w, h, -elem->shaderRightTexcoord, 0, 0, elem->shaderBottomTexcoord,
                          hShader);
    } else {
        CG_DrawCroppedPic(item->x, item->y, w, h, 0, 0, elem->shaderRightTexcoord, elem->shaderBottomTexcoord,
                          hShader);
    }
    trap_R_SetColor(NULL);
}
