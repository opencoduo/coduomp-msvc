#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40009aa0..0x40009b43
// Exact same-module PPC symbol: UI_DrawGameType.
void UI_DrawGameType(const rectDef_t *rect, int32_t font, float scale,
                     const vec4_t color, int32_t textStyle)
{
    const char *displayName = uiInfo.gameTypes[ui_gameType.integer].displayName;

    /* Retail (0x9aa0) indexes the table without a range check and emits one
     * paint call per arm. */
    if (displayName[0] == '\0') {
        trap_R_Text_Paint(rect->x, rect->y, font, scale, color, "All", 0, 0, textStyle);
    } else {
        trap_R_Text_Paint(rect->x, rect->y, font, scale, color, displayName, 0, 0, textStyle);
    }
}
