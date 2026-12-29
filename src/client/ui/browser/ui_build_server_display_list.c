#include <stdint.h>
#include <string.h>

#include "../module/ui_functions.h"
#include "../module/ui_globals.h"
#include "client/common/client_branding.h"
#include "reference_client_crt.h"

enum {
    UI_SERVER_INFO_SIZE = 1024,
    UI_SERVER_FEEDER = 2,
    UI_SERVER_REBUILD_FINAL = 2,
    UI_ALL_SERVERS = -1,
    UI_SERVER_LIST_RETRY_MILLISECONDS = 500
};

// Source: uo_ui_mp_x86.dll 0x4000d8e0..0x4000deca
// Exact same-module PPC symbol: UI_BuildServerDisplayList.
void UI_BuildServerDisplayList(int32_t force)
{
    char serverInfo[UI_SERVER_INFO_SIZE];
    int32_t serverCount;
    int32_t server;
    int len;

    if (force == 0 &&
        uiInfo.uiDC.realTime <= uiInfo.serverStatus.nextDisplayRefresh)
        return;
    if (force == UI_SERVER_REBUILD_FINAL)
        force = 0;

    /* Retail orders numinvisible's .bss slot by a hash that includes its
     * scope: it is declared in the function's first braced block, so the
     * early returns above take no braces. */
    {
        static int numinvisible;

        trap_Cvar_VariableStringBuffer("cl_motdString", uiInfo.serverStatus.motd, sizeof(uiInfo.serverStatus.motd));
        len = strlen(uiInfo.serverStatus.motd);
        if (len == 0) {
            strcpy(uiInfo.serverStatus.motd, va("%s - %s", UI_SafeTranslateString("EXE_COD_MULTIPLAYER"), "1.51"));
            len = strlen(uiInfo.serverStatus.motd);
        }
        if (len != uiInfo.serverStatus.motdLen) {
            uiInfo.serverStatus.motdLen = len;
            uiInfo.serverStatus.motdWidth = -1;
        }

        if (force != 0) {
            numinvisible = 0;
            UI_ClearDisplayedServers();
            if (uiInfo.serverStatus.currentServer >= 0) {
                Menu_SetFeederSelection(NULL, NULL, UI_SERVER_FEEDER, 0);
            }
            trap_LAN_MarkServerDirty((int32_t)ui_netSource.integer, UI_ALL_SERVERS,
                                     qtrue);
        }

        serverCount = trap_LAN_GetServerCount((int32_t)ui_netSource.integer);
        if (trap_LAN_WaitServerResponse((int32_t)ui_netSource.integer) ||
            (ui_netSource.integer == LAN_SERVER_SOURCE_LOCAL && serverCount == 0)) {
            UI_ClearDisplayedServers();
            uiInfo.serverStatus.nextDisplayRefresh =
                uiInfo.uiDC.realTime +
                UI_SERVER_LIST_RETRY_MILLISECONDS;
            return;
        }

        for (server = 0; server < serverCount; ++server) {
            int32_t clients;
            int32_t maxClients;
            int32_t ping;
            int32_t hardware;

            // if we already got info for this server
            if (!trap_LAN_ServerIsDirty(ui_netSource.integer, server)) {
                continue;
            }
            // get the ping for this server
            ping = trap_LAN_GetServerPing(ui_netSource.integer, server);
            if (ping > 0 || ui_netSource.integer == LAN_SERVER_SOURCE_FAVORITES) {
                trap_LAN_GetServerInfo(ui_netSource.integer, server, serverInfo, sizeof(serverInfo));

                clients = atoi(Info_ValueForKey(serverInfo, "clients"));
                uiInfo.serverStatus.numPlayersOnServers += clients;

                if (Q_stricmpn(Info_ValueForKey(serverInfo, "addr"), "000.000.000.000", 15) == 0) {
                    trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                    continue;
                }

                if (ui_browserShowEmpty.integer == 0) {
                    if (clients == 0) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserShowFull.integer == 0) {
                    maxClients = atoi(Info_ValueForKey(serverInfo, "sv_maxclients"));
                    if (clients == maxClients) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserShowPassword.integer == 0) {
                    if (atoi(Info_ValueForKey(serverInfo, "pswrd"))) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserShowNoPassword.integer == 0) {
                    if (!atoi(Info_ValueForKey(serverInfo, "pswrd"))) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserShowPure.integer) {
                    if (!atoi(Info_ValueForKey(serverInfo, "pure"))) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserShowDedicated.integer) {
                    hardware = atoi(Info_ValueForKey(serverInfo, "hw"));
                    if (hardware != 1 && hardware != 2 && hardware != 3) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserMod.integer >= 0) {
                    if (atoi(Info_ValueForKey(serverInfo, "mod")) != ui_browserMod.integer) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserFriendlyfire.integer >= 0) {
                    if (atoi(Info_ValueForKey(serverInfo, "ff")) != ui_browserFriendlyfire.integer) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserKillcam.integer >= 0) {
                    if (atoi(Info_ValueForKey(serverInfo, "kc")) != ui_browserKillcam.integer) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserShowPunkBuster.integer >= 0) {
                    if (atoi(Info_ValueForKey(serverInfo, "pb")) != ui_browserShowPunkBuster.integer) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (uiInfo.joinGameTypes[ui_joinGameType.integer].displayName[0]) {
                    if (Q_stricmp(Info_ValueForKey(serverInfo, "gametype"), uiInfo.joinGameTypes[ui_joinGameType.integer].gameType) != 0) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_serverFilterType.integer > 0) {
                    if (Q_stricmp(Info_ValueForKey(serverInfo, "game"), ui_serverFilters[ui_serverFilterType.integer].gameName) != 0) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserShowJeeps.integer > 0) {
                    if (atoi(Info_ValueForKey(serverInfo, "jps")) != ui_browserShowJeeps.integer) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                if (ui_browserShowTanks.integer > 0) {
                    if (atoi(Info_ValueForKey(serverInfo, "tnk")) != ui_browserShowTanks.integer) {
                        trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                        continue;
                    }
                }

                // make sure we never add a favorite server twice
                if (ui_netSource.integer == LAN_SERVER_SOURCE_FAVORITES) {
                    UI_RemoveServerFromDisplayList(server);
                }
                // insert the server into the list
                UI_BinaryServerInsertion(server);
                // done with this server
                if (ping > 0) {
                    trap_LAN_MarkServerDirty(ui_netSource.integer, server, qfalse);
                    ++numinvisible;
                }
            }
        }

        uiInfo.serverStatus.refreshtime = uiInfo.uiDC.realTime;
    }
}
