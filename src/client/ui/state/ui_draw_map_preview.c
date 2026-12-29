#include "../module/ui_functions.h"

enum {
    UI_MAP_SHADER_UNREGISTERED = -1
};

// Source: uo_ui_mp_x86.dll 0x40009d90..0x40009e59
// Exact same-module PPC symbol: UI_DrawMapPreview.
void UI_DrawMapPreview(const rectDef_t *rect, qboolean netMap)
{
    int32_t map = netMap ? ui_currentNetMap.integer : ui_currentMap.integer;

    /* Retail (0x9d90) resets only above the map count. */
    if (map < 0 || map > uiInfo.mapCount) {
        if (netMap) {
            ui_currentNetMap.integer = 0;
            trap_Cvar_Set("ui_currentNetMap", "0");
        } else {
            ui_currentMap.integer = 0;
            trap_Cvar_Set("ui_currentMap", "0");
        }
        map = 0;
    }
    if (uiInfo.mapList[map].imageShader == UI_MAP_SHADER_UNREGISTERED) {
        uiInfo.mapList[map].imageShader = trap_R_RegisterShaderNoMip(uiInfo.mapList[map].imageName, R_IMAGE_TRACK_UI);
    }
    if (uiInfo.mapList[map].imageShader > 0) {
        UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, uiInfo.mapList[map].imageShader);
    } else {
        UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, trap_R_RegisterShaderNoMip("menu/art/unknownmap", R_IMAGE_TRACK_UI));
    }
}
