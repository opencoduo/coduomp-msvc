#include "../module/ui_functions.h"


// Source: uo_ui_mp_x86.dll 0x40009ec0..0x40009f47
// Exact same-module PPC symbol: UI_DrawNetSource.
void UI_DrawNetSource(const rectDef_t *rect, int32_t font, float scale,
                      const vec4_t color, int32_t textStyle)
{
    const char *sourceName;
    const char *message;

    /* Retail (0x9ec0) resets only above the source count; the count itself
     * indexes one past netSources. */
    if (ui_netSource.integer < LAN_SERVER_SOURCE_LOCAL ||
        ui_netSource.integer > LAN_SERVER_SOURCE_COUNT) {
        ui_netSource.integer = LAN_SERVER_SOURCE_LOCAL;
    }

    sourceName = netSources[ui_netSource.integer];

    message = trap_SE_LocalizeMessage(va("EXE_NETSOURCE\x14%s", sourceName),
                                      "net source");
    trap_R_Text_Paint(rect->x, rect->y, font, scale, color,
                      message, 0, 0, textStyle);
}
