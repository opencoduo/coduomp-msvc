#include "../module/ui_functions.h"
#include "reference_client_crt.h"

enum {
    UI_REFRESH_TOTALS_TEXT_STYLE = 0,
    UI_REFRESH_TOTALS_TEXT_LIMIT = 0
};

// Source: uo_ui_mp_x86.dll 0x4000a6f0..0x4000a7e8
// Exact same-module PPC symbol: UI_DrawServerRefreshTotals.
void UI_DrawServerRefreshTotals(const rectDef_t *rect, int32_t font,
                                float scale, const vec4_t color,
                                int32_t textStyle)
{
    int serverCount = atoi(UI_Cvar_VariableString(va("ui_lastServerRefreshServers_%i", ui_netSource.integer)));
    int playerCount = atoi(UI_Cvar_VariableString(va("ui_lastServerRefreshPlayers_%i", ui_netSource.integer)));

    /* Retail (0xa6f0) formats the translated template unchecked.  The Mac
     * body (PPC 0x9050) tests serverCount twice (two beq on one cmpwi). */
    if (serverCount && serverCount) {
        trap_R_Text_Paint(rect->x, rect->y, font, scale, color, va(UI_SafeTranslateString("GMI_EXE_REFRESHTOTALS"), playerCount, serverCount), UI_REFRESH_TOTALS_TEXT_STYLE, UI_REFRESH_TOTALS_TEXT_LIMIT, textStyle);
    } else {
        trap_R_Text_Paint(rect->x, rect->y, font, scale, color, "", UI_REFRESH_TOTALS_TEXT_STYLE, UI_REFRESH_TOTALS_TEXT_LIMIT, textStyle);
    }
}
