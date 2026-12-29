#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x4000d640..0x4000d68b
// Exact same-module PPC symbol: UI_MapCountByGameType.
int32_t UI_MapCountByGameType(void)
{
    int i, c, game;

    c = 0;
    game = ui_netGameType.integer;
    for (i = 0; i < uiInfo.mapCount; i++) {
        uiInfo.mapList[i].active = qfalse;
        if (uiInfo.mapList[i].typeBits & (1 << game)) {
            c++;
            uiInfo.mapList[i].active = qtrue;
        }
    }
    return c;
}
