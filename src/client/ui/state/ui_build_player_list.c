#include "../module/ui_functions.h"
#include "reference_client_crt.h"

#include <stdlib.h>

enum {
    UI_SERVERINFO_CONFIG_STRING = 0,
    UI_SERVERINFO_BUFFER_SIZE = 1024,
    UI_PLAYER_NAME_COPY_SIZE = 31
};

// Source: uo_ui_mp_x86.dll 0x4000a3f0..0x4000a4cf
// Exact same-module PPC symbol: UI_BuildPlayerList.
void UI_BuildPlayerList(void)
{
    uiClientState_t state;
    char serverInfo[UI_SERVERINFO_BUFFER_SIZE];
    char clientName[UI_PLAYER_NAME_SIZE];
    int32_t maxClients;
    int32_t clientNum;

    trap_GetClientState(&state);
    uiInfo.playerNumber = state.clientNum;

    trap_GetConfigString(UI_SERVERINFO_CONFIG_STRING, serverInfo,
                         sizeof(serverInfo));
    maxClients =
        coduo_crt_atoi(Info_ValueForKey(serverInfo, "sv_maxclients"));
    uiInfo.playerCount = 0;

    for (clientNum = 0; clientNum < maxClients; ++clientNum) {
        if (!trap_GetClientName(clientNum, clientName, sizeof(clientName))) {
            continue;
        }

        /* strncpy(dst, src, 0x1f) + dst[0x1f] = 0: 31 characters survive. */
        Q_strncpyz(uiInfo.playerNames[uiInfo.playerCount], clientName, UI_PLAYER_NAME_COPY_SIZE + 1);
        Q_CleanStr(uiInfo.playerNames[uiInfo.playerCount]);
        uiInfo.playerCount++;
    }
}
