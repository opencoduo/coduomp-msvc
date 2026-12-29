#include "../module/ui_functions.h"

enum {
    UI_SERVER_STATUS_FEEDER = 13,
    UI_SERVER_STATUS_RETRY_MILLISECONDS = 500
};

// Source: uo_ui_mp_x86.dll 0x4000e8f0..0x4000e9df
// Exact same-module PPC symbol: UI_BuildServerStatus.
void UI_BuildServerStatus(qboolean force)
{

    if (uiInfo.nextFindPlayerRefresh != 0) {
        return;
    }
    if (!force) {
        if (!uiInfo.nextServerStatusRefresh || uiInfo.nextServerStatusRefresh > uiInfo.uiDC.realTime) {
            return;
        }
    } else {
        Menu_SetFeederSelection(NULL, NULL, UI_SERVER_STATUS_FEEDER, 0);
        uiInfo.serverStatusInfo.numLines = 0;
        trap_LAN_ServerStatus(NULL, NULL, 0);
    }

    UI_UpdateDisplayServers();

    if (uiInfo.serverStatus.currentServer < 0 ||
        uiInfo.serverStatus.currentServer > uiInfo.serverStatus.numDisplayServers ||
        uiInfo.serverStatus.numDisplayServers == 0) {
        return;
    }
    if (UI_GetServerStatusInfo(uiInfo.serverStatusAddress,
                               &uiInfo.serverStatusInfo)) {
        uiInfo.nextServerStatusRefresh = 0;
        trap_LAN_ServerStatus(uiInfo.serverStatusAddress, NULL, 0);
        return;
    }
    uiInfo.nextServerStatusRefresh = uiInfo.uiDC.realTime + UI_SERVER_STATUS_RETRY_MILLISECONDS;
}
