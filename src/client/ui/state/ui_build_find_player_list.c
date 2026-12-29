#include <string.h>

#include "../module/ui_functions.h"

enum {
    UI_FIND_PLAYER_RESULT_LIMIT = UI_MAX_FOUND_PLAYER_SERVERS - 1,
    UI_FIND_PLAYER_RETRY_MILLISECONDS = 25,
    UI_FIND_PLAYER_MINIMUM_RESEND = 50,
    UI_FIND_PLAYER_RESEND_BIAS = 10,
    UI_STATUS_LINE_PING = 2,
    UI_STATUS_LINE_NAME = 3
};

#define UI_FEEDER_FINDPLAYER 14.0f

// Source: uo_ui_mp_x86.dll 0x4000e3e0..0x4000e8ed
// Exact same-module PPC symbol: UI_BuildFindPlayerList.
void UI_BuildFindPlayerList(qboolean force)
{
    static int numFound;
    static int numTimeOuts;
    int i, j, resend;
    uiServerStatusInfo_t info;
    char name[MAX_NAME_LENGTH + 2];
    char infoString[MAX_STRING_CHARS];

    if (!force) {
        if (!uiInfo.nextFindPlayerRefresh || uiInfo.nextFindPlayerRefresh > uiInfo.uiDC.realTime) {
            return;
        }
    } else {
        memset(&uiInfo.pendingServerStatus, 0, sizeof(uiInfo.pendingServerStatus));
        uiInfo.numFoundPlayerServers = 0;
        uiInfo.currentFoundPlayerServer = 0;
        trap_Cvar_VariableStringBuffer("ui_findPlayer", uiInfo.findPlayerName, sizeof(uiInfo.findPlayerName));
        Q_CleanStr(uiInfo.findPlayerName);
        // should have a string of some length
        if (!strlen(uiInfo.findPlayerName)) {
            uiInfo.nextFindPlayerRefresh = 0;
            return;
        }
        // set resend time
        resend = ui_serverStatusTimeOut.integer / 2 - UI_FIND_PLAYER_RESEND_BIAS;
        if (resend < UI_FIND_PLAYER_MINIMUM_RESEND) {
            resend = UI_FIND_PLAYER_MINIMUM_RESEND;
        }
        trap_Cvar_Set("cl_serverStatusResendTime", va("%d", resend));
        // reset all server status requests
        trap_LAN_ServerStatus(NULL, NULL, 0);
        //
        uiInfo.numFoundPlayerServers = 1;
        Com_sprintf(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1], sizeof(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1]), "searching %d...", uiInfo.pendingServerStatus.num);
        numFound = 0;
        numTimeOuts++;
    }
    UI_UpdateDisplayServers();
    for (i = 0; i < UI_MAX_FOUND_PLAYER_SERVERS; i++) {
        // if this pending server is valid
        if (uiInfo.pendingServerStatus.server[i].active) {
            // try to get the server status for this server
            if (UI_GetServerStatusInfo(uiInfo.pendingServerStatus.server[i].address, &info)) {
                //
                numFound++;
                // parse through the server status lines
                for (j = 0; j < info.numLines; j++) {
                    // should have ping info
                    if (!info.lines[j].column[UI_STATUS_LINE_PING] || !info.lines[j].column[UI_STATUS_LINE_PING][0]) {
                        continue;
                    }
                    // clean string first
                    Q_strncpyz(name, info.lines[j].column[UI_STATUS_LINE_NAME], sizeof(name));
                    Q_CleanStr(name);
                    // if the player name is a substring
                    if (stristr(name, uiInfo.findPlayerName)) {
                        // add to found server list if we have space (always leave space for a line with the number found)
                        if (uiInfo.numFoundPlayerServers < UI_FIND_PLAYER_RESULT_LIMIT) {
                            //
                            Q_strncpyz(uiInfo.foundPlayerServerAddresses[uiInfo.numFoundPlayerServers - 1], uiInfo.pendingServerStatus.server[i].address, sizeof(uiInfo.foundPlayerServerAddresses[0]));
                            Q_strncpyz(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1], uiInfo.pendingServerStatus.server[i].name, sizeof(uiInfo.foundPlayerServerNames[0]));
                            uiInfo.numFoundPlayerServers++;
                        } else {
                            // can't add any more so we're done
                            uiInfo.pendingServerStatus.num = uiInfo.serverStatus.numDisplayServers;
                        }
                    }
                }
                Com_sprintf(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1], sizeof(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1]), "searching %d/%d...", uiInfo.pendingServerStatus.num, numFound);
                // retrieved the server status so reuse this spot
                uiInfo.pendingServerStatus.server[i].active = qfalse;
            }
        }
        // if empty pending slot or timed out
        if (!uiInfo.pendingServerStatus.server[i].active || uiInfo.pendingServerStatus.server[i].startTime < uiInfo.uiDC.realTime - ui_serverStatusTimeOut.integer) {
            if (uiInfo.pendingServerStatus.server[i].active) {
                numTimeOuts++;
            }
            // reset server status request for this address
            UI_GetServerStatusInfo(uiInfo.pendingServerStatus.server[i].address, NULL);
            // reuse pending slot
            uiInfo.pendingServerStatus.server[i].active = qfalse;
            UI_UpdateDisplayServers();
            // if we didn't try to get the status of all servers in the main browser yet
            if (uiInfo.pendingServerStatus.num < uiInfo.serverStatus.numDisplayServers) {
                uiInfo.pendingServerStatus.server[i].startTime = uiInfo.uiDC.realTime;
                trap_LAN_GetServerAddressString(ui_netSource.integer, uiInfo.serverStatus.displayServers[uiInfo.pendingServerStatus.num], uiInfo.pendingServerStatus.server[i].address, sizeof(uiInfo.pendingServerStatus.server[i].address));
                trap_LAN_GetServerInfo(ui_netSource.integer, uiInfo.serverStatus.displayServers[uiInfo.pendingServerStatus.num], infoString, sizeof(infoString));
                Q_strncpyz(uiInfo.pendingServerStatus.server[i].name, Info_ValueForKey(infoString, "hostname"), sizeof(uiInfo.pendingServerStatus.server[0].name));
                uiInfo.pendingServerStatus.server[i].active = qtrue;
                uiInfo.pendingServerStatus.num++;
                Com_sprintf(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1], sizeof(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1]), "searching %d/%d...", uiInfo.pendingServerStatus.num, numFound);
            }
        }
    }
    for (i = 0; i < UI_MAX_FOUND_PLAYER_SERVERS; i++) {
        if (uiInfo.pendingServerStatus.server[i].active) {
            break;
        }
    }
    // if still trying to retrieve server status info
    if (i < UI_MAX_FOUND_PLAYER_SERVERS) {
        uiInfo.nextFindPlayerRefresh = uiInfo.uiDC.realTime + UI_FIND_PLAYER_RETRY_MILLISECONDS;
    } else {
        // add a line that shows the number of servers found
        if (!uiInfo.numFoundPlayerServers) {
            Com_sprintf(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1], sizeof(uiInfo.foundPlayerServerAddresses[0]), "no servers found");
        } else {
            Com_sprintf(uiInfo.foundPlayerServerNames[uiInfo.numFoundPlayerServers - 1], sizeof(uiInfo.foundPlayerServerAddresses[0]), "%d server%s found with player %s", uiInfo.numFoundPlayerServers - 1, uiInfo.numFoundPlayerServers == 2 ? "" : "s", uiInfo.findPlayerName);
        }
        uiInfo.nextFindPlayerRefresh = 0;
        // show the server status info for the selected server
        UI_FeederSelection(UI_FEEDER_FINDPLAYER, uiInfo.currentFoundPlayerServer);
    }
}
