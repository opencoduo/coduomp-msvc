#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40009c10..0x40009ce4
// Exact same-module PPC symbol: UI_DrawJoinGameType.
void UI_DrawJoinGameType(const rectDef_t *rect, int32_t font, float scale,
                         const vec4_t color, int32_t textStyle)
{
    /* Retail (0x9c10) resets only above the count and translates and paints
     * in each arm. */
    if (ui_joinGameType.integer < 0 || ui_joinGameType.integer > uiInfo.numJoinGameTypes) {
        ui_joinGameType.integer = 0;
        trap_Cvar_Set("ui_joinGameType", "0");
    }
    if (uiInfo.joinGameTypes[ui_joinGameType.integer].displayName[0] == '\0') {
        trap_R_Text_Paint(rect->x, rect->y, font, scale, color, UI_SafeTranslateString("EXE_ALL"), 0, 0, textStyle);
    } else {
        trap_R_Text_Paint(rect->x, rect->y, font, scale, color, UI_SafeTranslateString(uiInfo.joinGameTypes[ui_joinGameType.integer].displayName), 0, 0, textStyle);
    }
}
