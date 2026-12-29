#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x4000eb00..0x4000eb42
// Exact same-module PPC symbol: UI_SelectedMap.
const char *UI_SelectedMap(int32_t index, int32_t *actual)
{
    int i, c;

    c = 0;
    *actual = 0;
    for (i = 0; i < uiInfo.mapCount; i++) {
        if (uiInfo.mapList[i].active) {
            if (c == index) {
                *actual = i;
                return uiInfo.mapList[i].displayName;
            } else {
                c++;
            }
        }
    }
    return "";
}
