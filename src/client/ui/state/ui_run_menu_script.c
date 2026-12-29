#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../module/ui_functions.h"
#include "../module/ui_globals.h"
#include "reference_client_crt.h"

enum {
    UI_FEEDER_ALLMAPS = 4,
    UI_FEEDER_FINDPLAYER = 14,
    UI_CDKEY_BUFFER_SIZE = 1024,
    UI_LANGUAGE_BUFFER_SIZE = 8,
};

#define UI_FEEDER_SERVERS 2.0f

// Source: uo_ui_mp_x86.dll 0x4000c1b0..0x4000d570
// Exact same-module PPC symbol: UI_RunMenuScript.
void UI_RunMenuScript(char **args)
{
    const char *name, *name2;
    char buff[1024];

    /* A NULL name does not return: LTCG inlines the first five Q_stricmp
     * calls with one merged null test (0x4000c1e8 JZ 0x4000c564), and the
     * chain ends at the "unknown UI script" Com_Printf with a NULL argument. */
    if (String_Parse(args, &name)) {
        if (Q_stricmp(name, "StartServer") == 0) {
            if (!ui_dedicated.integer) {
                float svPunkbuster = trap_Cvar_VariableValue("sv_punkbuster");
                float clPunkbuster = trap_Cvar_VariableValue("cl_punkbuster");

                if ((int)svPunkbuster && !(int)clPunkbuster) {
                    menuDef_t *menu = Menus_FindByName("startpb_popmenu");
                    if (menu) {
                        Menus_Open(menu);
                    }
                    return;
                }
            }
            /* Retail (0xc27c) indexes the game-type and map tables without a
             * range check. */
            trap_Cvar_Set("cg_thirdPerson", "0");
            trap_Cvar_SetValue("dedicated", Com_Clamp(0, 2, ui_dedicated.integer));
            trap_Cvar_Set("g_gametype", uiInfo.gameTypes[ui_netGameType.integer].gameType);
            trap_Cmd_ExecuteText(EXEC_APPEND, va("wait ; wait ; map %s\n", uiInfo.mapList[ui_currentNetMap.integer].mapName));
        } else if (Q_stricmp(name, "resetDefaults") == 0) {
            trap_Cmd_ExecuteText(EXEC_NOW, "cvar_restart\n");
            trap_Cmd_ExecuteText(EXEC_NOW, "exec default_mp.cfg\n");
            trap_Cmd_ExecuteText(EXEC_NOW, "exec language.cfg\n");
            trap_Cmd_ExecuteText(EXEC_NOW, "setRecommended\n");
            Controls_SetDefaults();
            trap_Cvar_Set("com_introPlayed", "1");
            trap_Cvar_Set("com_recommendedSet", "1");
            trap_Cmd_ExecuteText(EXEC_APPEND, "vid_restart\n");
        } else if (Q_stricmp(name, "getCDKey") == 0) {
        } else if (Q_stricmp(name, "verifyCDKey") == 0) {
            char checksum[UI_CDKEY_BUFFER_SIZE];

            buff[0] = '\0';
            Q_strcat(buff, UI_CDKEY_BUFFER_SIZE, UI_Cvar_VariableString("cdkey1"));
            Q_strcat(buff, UI_CDKEY_BUFFER_SIZE, UI_Cvar_VariableString("cdkey2"));
            Q_strcat(buff, UI_CDKEY_BUFFER_SIZE, UI_Cvar_VariableString("cdkey3"));
            Q_strcat(buff, UI_CDKEY_BUFFER_SIZE, UI_Cvar_VariableString("cdkey4"));
            checksum[0] = '\0';
            Q_strcat(checksum, UI_CDKEY_BUFFER_SIZE, UI_Cvar_VariableString("cdkey5"));
            if (trap_VerifyCDKey(buff, checksum)) {
                trap_Cvar_Set("ui_cdkeyvalid", UI_SafeTranslateString("EXE_CDKEYVALID"));
                trap_SetCDKey(buff, checksum);
            } else {
                trap_Cvar_Set("ui_cdkeyvalid", UI_SafeTranslateString("EXE_CDKEYINVALID"));
            }
        } else if (Q_stricmp(name, "loadArenas") == 0) {
            UI_LoadArenas();
            UI_SelectCurrentGameType();
            UI_MapCountByGameType();
            Menu_SetFeederSelection(NULL, "createserver_maps", UI_FEEDER_ALLMAPS, 0);
            UI_SelectCurrentMap();
        } else if (Q_stricmp(name, "saveControls") == 0) {
            Controls_SetConfig();
        } else if (Q_stricmp(name, "loadControls") == 0) {
            Controls_GetConfig();
        } else if (Q_stricmp(name, "clearError") == 0) {
            trap_Cvar_Set("com_errorMessage", "");
        } else if (Q_stricmp(name, "loadGameInfo") == 0) {
            UI_GetGameTypesList();
        } else if (Q_stricmp(name, "resetScores") == 0) {
        } else if (Q_stricmp(name, "RefreshServers") == 0) {
            UI_StartServerRefresh(qtrue);
            UI_BuildServerDisplayList(qtrue);
        } else if (Q_stricmp(name, "RefreshFilter") == 0) {
            UI_StartServerRefresh(qfalse);
            UI_BuildServerDisplayList(qtrue);
        } else if (Q_stricmp(name, "RunSPDemo") == 0) {
            if (uiInfo.demoAvailable) {
                trap_Cmd_ExecuteText(EXEC_APPEND, va("demo %s_%s\n", uiInfo.mapList[ui_currentMap.integer].mapName, uiInfo.gameTypes[ui_gameType.integer].gameType));
            }
        } else if (Q_stricmp(name, "LoadDemos") == 0) {
            UI_LoadDemos();
        } else if (Q_stricmp(name, "LoadMovies") == 0) {
            UI_LoadMovies();
        } else if (Q_stricmp(name, "LoadMods") == 0) {
            UI_LoadMods();
        } else if (Q_stricmp(name, "playMovie") == 0) {
            if (uiInfo.previewMovie >= 0) {
                trap_CIN_StopCinematic(uiInfo.previewMovie);
            }
            trap_Cmd_ExecuteText(EXEC_APPEND, va("cinematic %s.roq 2\n", uiInfo.movieList[uiInfo.movieIndex]));
        } else if (Q_stricmp(name, "RunMod") == 0) {
            if (uiInfo.modList[uiInfo.modIndex].directory && uiInfo.modList[uiInfo.modIndex].directory[0]) {
                trap_Cvar_Set("fs_game", uiInfo.modList[uiInfo.modIndex].directory);
                trap_Cmd_ExecuteText(EXEC_APPEND, "vid_restart;");
            }
        } else if (Q_stricmp(name, "RunDemo") == 0) {
            trap_Cmd_ExecuteText(EXEC_APPEND, va("demo %s\n", uiInfo.demoList[uiInfo.demoIndex]));
        } else if (Q_stricmp(name, "Quake3") == 0) {
            trap_Cvar_Set("fs_game", "");
            trap_Cmd_ExecuteText(EXEC_APPEND, "vid_restart;");
        } else if (Q_stricmp(name, "closeJoin") == 0) {
            if (uiInfo.serverStatus.refreshActive) {
                UI_StopServerRefresh();
                uiInfo.serverStatus.nextDisplayRefresh = 0;
                uiInfo.nextServerStatusRefresh = 0;
                uiInfo.nextFindPlayerRefresh = 0;
                UI_BuildServerDisplayList(qtrue);
            } else {
                Menus_CloseByName("joinserver");
                Menus_OpenByName("main");
            }
        } else if (Q_stricmp(name, "StopRefresh") == 0) {
            UI_StopServerRefresh();
            uiInfo.serverStatus.nextDisplayRefresh = 0;
            uiInfo.nextServerStatusRefresh = 0;
            uiInfo.nextFindPlayerRefresh = 0;
        } else if (Q_stricmp(name, "UpdateFilter") == 0) {
            if (ui_netSource.integer == LAN_SERVER_SOURCE_LOCAL) {
                UI_StartServerRefresh(qtrue);
            }
            UI_BuildServerDisplayList(qtrue);
            UI_FeederSelection(UI_FEEDER_SERVERS, 0);
        } else if (Q_stricmp(name, "ServerStatus") == 0) {
            UI_UpdateDisplayServers();
            if (uiInfo.serverStatus.currentServer >= 0 && uiInfo.serverStatus.currentServer < uiInfo.serverStatus.numDisplayServers) {
                trap_LAN_GetServerAddressString(ui_netSource.integer, uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer], uiInfo.serverStatusAddress, sizeof(uiInfo.serverStatusAddress));
                UI_BuildServerStatus(qtrue);
            }
        } else if (Q_stricmp(name, "FoundPlayerServerStatus") == 0) {
            /* The retail producer and every reader use a deliberate one-based
             * result layout: slot 0 is reserved and selection index zero reads
             * the first populated record at +0x40. */
            Q_strncpyz(uiInfo.serverStatusAddress, uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer], sizeof(uiInfo.serverStatusAddress));
            UI_BuildServerStatus(qtrue);
            Menu_SetFeederSelection(NULL, NULL, UI_FEEDER_FINDPLAYER, 0);
        } else if (Q_stricmp(name, "FindPlayer") == 0) {
            UI_BuildFindPlayerList(qtrue);
            // clear the displayed server status info
            uiInfo.serverStatusInfo.numLines = 0;
            Menu_SetFeederSelection(NULL, NULL, UI_FEEDER_FINDPLAYER, 0);
        } else if (Q_stricmp(name, "JoinServer") == 0) {
            trap_Cvar_Set("cg_thirdPerson", "0");
            UI_UpdateDisplayServers();
            if (uiInfo.serverStatus.currentServer >= 0 && uiInfo.serverStatus.currentServer < uiInfo.serverStatus.numDisplayServers) {
                if (trap_LAN_GetServerPunkBuster(ui_netSource.integer, uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer]) == qtrue && !(int)trap_Cvar_VariableValue("cl_punkbuster")) {
                    Menus_OpenByName("joinpb_popmenu");
                } else {
                    trap_LAN_GetServerAddressString(ui_netSource.integer, uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer], buff, 1024);
                    trap_Cmd_ExecuteText(EXEC_APPEND, va("connect %s\n", buff));
                }
            }
        } else if (Q_stricmp(name, "FoundPlayerJoinServer") == 0) {
            if (uiInfo.currentFoundPlayerServer >= 0 && uiInfo.currentFoundPlayerServer < uiInfo.numFoundPlayerServers) {
                /* Reads the reserved-slot-0 scheme described above. */
                trap_Cmd_ExecuteText(EXEC_APPEND, va("connect %s\n", uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer]));
            }
        } else if (Q_stricmp(name, "Quit") == 0) {
            trap_Cmd_ExecuteText(EXEC_NOW, "quit");
        } else if (Q_stricmp(name, "Controls") == 0) {
            trap_Cvar_Set("cl_paused", "1");
            trap_Key_SetCatcher(KEYCATCH_UI);
            Menus_CloseAll();
            Menus_OpenByName("setup_menu2");
        } else if (Q_stricmp(name, "Leave") == 0) {
            trap_Cmd_ExecuteText(EXEC_APPEND, "disconnect\n");
            trap_Key_SetCatcher(KEYCATCH_UI);
            Menus_CloseAll();
            Menus_OpenByName("main");
        } else if (Q_stricmp(name, "ServerSort") == 0) {
            int sortColumn;
            if (Int_Parse(args, &sortColumn)) {
                // if same column we're already sorting on then flip the direction
                if (sortColumn == uiInfo.serverStatus.sortKey) {
                    uiInfo.serverStatus.sortDir = !uiInfo.serverStatus.sortDir;
                }
                // make sure we sort again
                UI_ServersSort(sortColumn, qtrue);
            }
        } else if (Q_stricmp(name, "nextSkirmish") == 0) {
            UI_StartSkirmish(qtrue);
        } else if (Q_stricmp(name, "SkirmishStart") == 0) {
            UI_StartSkirmish(qfalse);
        } else if (Q_stricmp(name, "closeingame") == 0) {
            trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
            trap_Key_ClearStates();
            trap_Cvar_Set("cl_paused", "0");
            Menus_CloseAll();
        } else if (Q_stricmp(name, "voteTypeMap") == 0) {
            trap_Cmd_ExecuteText(EXEC_APPEND, va("callvote typemap %s %s\n", uiInfo.gameTypes[ui_netGameType.integer].gameType, uiInfo.mapList[ui_currentNetMap.integer].mapName));
        } else if (Q_stricmp(name, "voteMap") == 0) {
            if (ui_currentNetMap.integer >= 0 && ui_currentNetMap.integer < uiInfo.mapCount) {
                trap_Cmd_ExecuteText(EXEC_APPEND, va("callvote map %s\n", uiInfo.mapList[ui_currentNetMap.integer].mapName));
            }
        } else if (Q_stricmp(name, "voteKick") == 0) {
            if (uiInfo.playerIndex >= 0 && uiInfo.playerIndex < uiInfo.playerCount) {
                trap_Cmd_ExecuteText(EXEC_APPEND, va("callvote kick \"%s\"\n", uiInfo.playerNames[uiInfo.playerIndex]));
            }
        } else if (Q_stricmp(name, "voteTempBan") == 0) {
            if (uiInfo.playerIndex >= 0 && uiInfo.playerIndex < uiInfo.playerCount) {
                trap_Cmd_ExecuteText(EXEC_APPEND, va("callvote tempBanUser \"%s\"\n", uiInfo.playerNames[uiInfo.playerIndex]));
            }
        } else if (Q_stricmp(name, "voteGame") == 0) {
            trap_Cmd_ExecuteText(EXEC_APPEND, va("callvote g_gametype %s\n", uiInfo.gameTypes[ui_netGameType.integer].gameType));
        } else if (Q_stricmp(name, "addFavorite") == 0) {
            if (ui_netSource.integer != LAN_SERVER_SOURCE_FAVORITES) {
                char name[MAX_NAME_LENGTH];
                char addr[MAX_NAME_LENGTH];

                name[0] = addr[0] = '\0';
                UI_UpdateDisplayServers();
                if (uiInfo.serverStatus.currentServer >= 0 && uiInfo.serverStatus.currentServer < uiInfo.serverStatus.numDisplayServers) {
                    trap_LAN_GetServerInfo(ui_netSource.integer, uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer], buff, MAX_STRING_CHARS);
                    Q_strncpyz(name, Info_ValueForKey(buff, "hostname"), MAX_NAME_LENGTH);
                    Q_strncpyz(addr, Info_ValueForKey(buff, "addr"), MAX_NAME_LENGTH);
                }
                UI_AddServerToFavoritesList(name, addr);
            }
        } else if (Q_stricmp(name, "deleteFavorite") == 0) {
            if (ui_netSource.integer == LAN_SERVER_SOURCE_FAVORITES && uiInfo.serverStatus.currentServer >= 0 && uiInfo.serverStatus.currentServer < uiInfo.serverStatus.numDisplayServers) {
                char addr[MAX_NAME_LENGTH];

                UI_UpdateDisplayServers();
                trap_LAN_GetServerInfo(ui_netSource.integer, uiInfo.serverStatus.displayServers[uiInfo.serverStatus.currentServer], buff, MAX_STRING_CHARS);
                addr[0] = '\0';
                Q_strncpyz(addr, Info_ValueForKey(buff, "addr"), MAX_NAME_LENGTH);
                if (strlen(addr) > 0) {
                    trap_LAN_RemoveServer(LAN_SERVER_SOURCE_FAVORITES, addr);
                }
            }
        } else if (Q_stricmp(name, "createFavorite") == 0) {
            if (ui_netSource.integer == LAN_SERVER_SOURCE_FAVORITES) {
                char name[MAX_NAME_LENGTH];
                char addr[MAX_NAME_LENGTH];

                name[0] = addr[0] = '\0';
                Q_strncpyz(name, UI_Cvar_VariableString("ui_favoriteName"), MAX_NAME_LENGTH);
                Q_strncpyz(addr, UI_Cvar_VariableString("ui_favoriteAddress"), MAX_NAME_LENGTH);
                UI_AddServerToFavoritesList(name, addr);
            }
        } else if (Q_stricmp(name, "orders") == 0) {
            /* Retail (0xd09f) copies the template and formats it through va
             * without validating it, then closes the menus in each script. */
            const char *orders;
            if (String_Parse(args, &orders)) {
                int selectedPlayer = trap_Cvar_VariableValue("cg_selectedPlayer");
                if (selectedPlayer < uiInfo.myTeamCount) {
                    strcpy(buff, orders);
                    trap_Cmd_ExecuteText(EXEC_APPEND, va(buff, uiInfo.teamClientNums[selectedPlayer]));
                    trap_Cmd_ExecuteText(EXEC_APPEND, "\n");
                } else {
                    int i;
                    for (i = 0; i < uiInfo.myTeamCount; i++) {
                        if (Q_stricmp(UI_Cvar_VariableString("name"), uiInfo.teamNames[i]) == 0) {
                            continue;
                        }
                        strcpy(buff, orders);
                        trap_Cmd_ExecuteText(EXEC_APPEND, va(buff, uiInfo.teamNames[i]));
                        trap_Cmd_ExecuteText(EXEC_APPEND, "\n");
                    }
                }
                trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
                trap_Key_ClearStates();
                trap_Cvar_Set("cl_paused", "0");
                Menus_CloseAll();
            }
        } else if (Q_stricmp(name, "voiceOrdersTeam") == 0) {
            const char *orders;
            if (String_Parse(args, &orders)) {
                int selectedPlayer = trap_Cvar_VariableValue("cg_selectedPlayer");
                if (selectedPlayer == uiInfo.myTeamCount) {
                    trap_Cmd_ExecuteText(EXEC_APPEND, orders);
                    trap_Cmd_ExecuteText(EXEC_APPEND, "\n");
                }
                trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
                trap_Key_ClearStates();
                trap_Cvar_Set("cl_paused", "0");
                Menus_CloseAll();
            }
        } else if (Q_stricmp(name, "voiceOrders") == 0) {
            const char *orders;
            if (String_Parse(args, &orders)) {
                int selectedPlayer = trap_Cvar_VariableValue("cg_selectedPlayer");
                if (selectedPlayer < uiInfo.myTeamCount) {
                    strcpy(buff, orders);
                    trap_Cmd_ExecuteText(EXEC_APPEND, va(buff, uiInfo.teamClientNums[selectedPlayer]));
                    trap_Cmd_ExecuteText(EXEC_APPEND, "\n");
                }
                trap_Key_SetCatcher(trap_Key_GetCatcher() & ~KEYCATCH_UI);
                trap_Key_ClearStates();
                trap_Cvar_Set("cl_paused", "0");
                Menus_CloseAll();
            }
        } else if (Q_stricmp(name, "update") == 0) {
            if (String_Parse(args, &name2)) {
                UI_Update(name2);
            }
        } else if (Q_stricmp(name, "showSpecScores") == 0) {
            if (atoi(UI_Cvar_VariableString("ui_isSpectator"))) {
                trap_Cmd_ExecuteText(EXEC_APPEND, "+scores\n");
            }
        } else if (Q_stricmp(name, "setPbClStatus") == 0) {
            int stat;
            if (Int_Parse(args, &stat)) {
                trap_SetPbClStatus(stat);
            }
        } else if (Q_stricmp(name, "startSingleplayer") == 0) {
            trap_Cmd_ExecuteText(EXEC_APPEND, "startSingleplayer\n");
        } else if (Q_stricmp(name, "getLanguage") == 0) {
            char language[UI_LANGUAGE_BUFFER_SIZE];

            language[0] = '\0';
            Q_strncpyz(language, UI_Cvar_VariableString("cl_language"), sizeof(language));
            trap_Cvar_Set("ui_language", language);
            UI_VerifyLanguage();
        } else if (Q_stricmp(name, "verifyLanguage") == 0) {
            UI_VerifyLanguage();
        } else if (Q_stricmp(name, "updateLanguage") == 0) {
            char language[UI_LANGUAGE_BUFFER_SIZE];

            language[0] = '\0';
            Q_strncpyz(language, UI_Cvar_VariableString("ui_language"), sizeof(language));
            trap_Cvar_Set("cl_language", language);
            UI_VerifyLanguage();
            trap_Cmd_ExecuteText(EXEC_APPEND, "vid_restart\n");
        } else {
            Com_Printf("unknown UI script %s\n", name);
        }
    }
}
