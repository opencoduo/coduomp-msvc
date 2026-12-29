#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

#include <string.h>

enum {
    UI_SERVERINFO_CONFIG_STRING = 0,
    UI_SERVERINFO_BUFFER_SIZE = 1024,
    UI_MAP_FEEDER = 4
};

// Source: uo_ui_mp_x86.dll 0x4000d690..0x4000d78b
// Exact same-module PPC symbol: UI_SelectCurrentMap.
void UI_SelectCurrentMap(void)
{
    uiClientState_t state;
    char serverInfo[UI_SERVERINFO_BUFFER_SIZE];
    char mapName[MAX_QPATH];
    int32_t mapIndex;
    int32_t activeIndex;

    trap_GetClientState(&state);
    if (state.connState != CA_ACTIVE) {
        return;
    }

    serverInfo[0] = '\0';
    if (!trap_GetConfigString(UI_SERVERINFO_CONFIG_STRING, serverInfo,
                              (int32_t)sizeof(serverInfo))) {
        return;
    }

    strcpy(mapName, Info_ValueForKey(serverInfo, "mapname"));
    activeIndex = 0;
    for (mapIndex = 0; mapIndex < uiInfo.mapCount; mapIndex++) {
        if (uiInfo.mapList[mapIndex].active) {
            if (Q_stricmp(mapName, uiInfo.mapList[mapIndex].displayName) == 0) {
                Menu_SetFeederSelection(NULL, NULL, UI_MAP_FEEDER, activeIndex);
                return;
            }
            activeIndex++;
        }
    }
}
