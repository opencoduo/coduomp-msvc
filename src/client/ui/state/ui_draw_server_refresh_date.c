#include "../module/ui_functions.h"

#include <math.h>

enum {
    UI_REFRESH_PULSE_DIVISOR = 75,
    UI_REFRESH_DATE_BUFFER_SIZE = 64,
    UI_REFRESH_DATE_COPY_SIZE = 63,
    UI_REFRESH_TEXT_STYLE = 0,
    UI_REFRESH_TEXT_LIMIT = 0
};

// Source: uo_ui_mp_x86.dll 0x4000a4d0..0x4000a6e2
// Exact same-module PPC symbol: UI_DrawServerRefreshDate.
void UI_DrawServerRefreshDate(const rectDef_t *rect, int32_t font,
                              float scale, const vec4_t color,
                              int32_t textStyle)
{
    vec4_t dimmedColor;
    vec4_t pulseColor;
    char refreshDate[UI_REFRESH_DATE_BUFFER_SIZE];

    if (uiInfo.serverStatus.refreshActive) {
        dimmedColor[0] = 0.8 * color[0];
        dimmedColor[1] = 0.8 * color[1];
        dimmedColor[2] = 0.8 * color[2];
        dimmedColor[3] = 0.8 * color[3];
        LerpColor(color, dimmedColor, pulseColor, (sin(uiInfo.uiDC.realTime / UI_REFRESH_PULSE_DIVISOR) + 1) * 0.5);

        trap_LAN_GetServerCount(ui_netSource.integer);
        /* Retail (0xa4d0) paints in each arm and formats the translated
         * templates unchecked. */
        if (!trap_LAN_WaitServerResponse(ui_netSource.integer)) {
            int serverCount = trap_LAN_GetServerCount(ui_netSource.integer);
            trap_R_Text_Paint(rect->x, rect->y, font, scale, pulseColor, va(UI_SafeTranslateString("EXE_GETTINGINFOFORSERVERS"), serverCount), UI_REFRESH_TEXT_STYLE, UI_REFRESH_TEXT_LIMIT, textStyle);
        } else {
            trap_R_Text_Paint(rect->x, rect->y, font, scale, pulseColor, UI_SafeTranslateString("EXE_WAITINGFORMASTERSERVERRESPONSE"), UI_REFRESH_TEXT_STYLE, UI_REFRESH_TEXT_LIMIT, textStyle);
        }
    } else {
        /* strncpy(dst, src, 0x3f) + dst[0x3f] = 0: 63 characters survive. */
        Q_strncpyz(refreshDate, UI_Cvar_VariableString(va("ui_lastServerRefresh_%i", ui_netSource.integer)), UI_REFRESH_DATE_COPY_SIZE + 1);
        trap_R_Text_Paint(rect->x, rect->y, font, scale, color, va(UI_SafeTranslateString("EXE_REFRESHTIME"), refreshDate), UI_REFRESH_TEXT_STYLE, UI_REFRESH_TEXT_LIMIT, textStyle);
    }
}
