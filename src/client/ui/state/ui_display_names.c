#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x4000a100..0x4000a14f
// Same-module PPC symbol: UI_GetMapDisplayName.
const char *UI_GetMapDisplayName(const char *mapName)
{
    int i;

    for (i = 0; i < uiInfo.mapCount; i++) {
        if (Q_stricmp(mapName, uiInfo.mapList[i].mapName) == 0) {
            return uiInfo.mapList[i].displayName;
        }
    }
    return mapName;
}

// Source: uo_ui_mp_x86.dll 0x4000a150..0x4000a193
// Same-module PPC symbol: UI_GetGameTypeDisplayName.
const char *UI_GetGameTypeDisplayName(const char *gameType)
{
    int i;

    for (i = 0; i < uiInfo.numGameTypes; i++) {
        if (Q_stricmp(gameType, uiInfo.gameTypes[i].gameType) == 0) {
            return uiInfo.gameTypes[i].displayName;
        }
    }
    return gameType;
}
