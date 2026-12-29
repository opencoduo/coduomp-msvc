#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40009b50..0x40009c06
// Exact same-module PPC symbol: UI_DrawNetGameType.
void UI_DrawNetGameType(const rectDef_t *rect, int32_t font, float scale,
                        const vec4_t color, int32_t textStyle)
{
    const char *displayName;

    /* Retail (0x9b50) resets only above the count. */
    if (ui_netGameType.integer < 0 || ui_netGameType.integer > uiInfo.numGameTypes) {
        ui_netGameType.integer = 0;
        trap_Cvar_Set("ui_netGameType", "0");
        trap_Cvar_Set("ui_netGameTypeName", uiInfo.gameTypes[0].gameType);
    }
    displayName = uiInfo.gameTypes[ui_netGameType.integer].displayName;
    if (displayName[0] == '\0') {
        displayName = UI_SafeTranslateString("EXE_ALL");
    } else {
        displayName = UI_SafeTranslateString(displayName);
    }
    trap_R_Text_Paint(rect->x, rect->y, font, scale, color, displayName, 0, 0, textStyle);
}
