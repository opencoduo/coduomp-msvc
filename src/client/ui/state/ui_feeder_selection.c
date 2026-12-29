#include <string.h>

#include "../module/ui_functions.h"

#define UI_FEEDER_TEAMS 0.0f
#define UI_FEEDER_ACTIVE_MAPS 1.0f
#define UI_FEEDER_SERVERS 2.0f
#define UI_FEEDER_ACTIVE_MAPS_ALT 4.0f
#define UI_FEEDER_PLAYERS 7.0f
#define UI_FEEDER_TEAM_PLAYERS 8.0f
#define UI_FEEDER_MODS 9.0f
#define UI_FEEDER_DEMOS 10.0f
#define UI_FEEDER_SERVER_STATUS 13.0f
#define UI_FEEDER_FOUND_PLAYER_SERVERS 14.0f
#define UI_FEEDER_MOVIES 15.0f

enum {
    UI_SERVER_INFO_SIZE = 1024,
    UI_SERVER_STATUS_FEEDER = 13,
    UI_CINEMATIC_UNINITIALIZED = -1,
    UI_SERVER_ADDRESS_COPY_SIZE = 63
};

// Source: uo_ui_mp_x86.dll 0x4000f1c0..0x4000f530
// Exact same-module PPC symbol: UI_FeederSelection.
void UI_FeederSelection(float feeder, int32_t index)
{
    static char info[MAX_STRING_CHARS];
    if (feeder == UI_FEEDER_TEAMS) {
        if (index >= 0 && index < uiInfo.characterCount) {
            trap_Cvar_Set("team_model", uiInfo.characterList[index].female ? "janet" : "james");
            trap_Cvar_Set("team_headmodel", va("*%s", uiInfo.characterList[index].name));
        }
    } else if (feeder == UI_FEEDER_ACTIVE_MAPS || feeder == UI_FEEDER_ACTIVE_MAPS_ALT) {
        int actual, map;

        map = (feeder == UI_FEEDER_ACTIVE_MAPS_ALT) ? ui_currentNetMap.integer : ui_currentMap.integer;
        if (uiInfo.mapList[map].cinematic >= 0) {
            trap_CIN_StopCinematic(uiInfo.mapList[map].cinematic);
            uiInfo.mapList[map].cinematic = UI_CINEMATIC_UNINITIALIZED;
        }
        UI_SelectedMap(index, &actual);
        trap_Cvar_Set("ui_mapIndex", va("%d", index));
        ui_mapIndex.integer = index;

        if (feeder == UI_FEEDER_ACTIVE_MAPS_ALT) {
            ui_currentMap.integer = actual;
            trap_Cvar_Set("ui_currentMap", va("%d", actual));
        }
        if (feeder == UI_FEEDER_ACTIVE_MAPS) {
            ui_currentMap.integer = actual;
            trap_Cvar_Set("ui_currentMap", va("%d", actual));
        } else {
            ui_currentNetMap.integer = actual;
            trap_Cvar_Set("ui_currentNetMap", va("%d", actual));
        }
    } else if (feeder == UI_FEEDER_SERVERS) {
        const char *mapName;

        uiInfo.serverStatus.currentServer = index;
        trap_LAN_GetServerInfo((int32_t)ui_netSource.integer, uiInfo.serverStatus.displayServers[index], info, UI_SERVER_INFO_SIZE);
        mapName = Info_ValueForKey(info, "mapname");
        uiInfo.serverStatus.currentServerPreview = trap_R_RegisterShaderNoMip(va("levelshots/%s", mapName), R_IMAGE_TRACK_UI);
        if (uiInfo.serverStatus.currentServerCinematic >= 0) {
            trap_CIN_StopCinematic(uiInfo.serverStatus.currentServerCinematic);
            uiInfo.serverStatus.currentServerCinematic = UI_CINEMATIC_UNINITIALIZED;
        }
    } else if (feeder == UI_FEEDER_SERVER_STATUS) {
        //
    } else if (feeder == UI_FEEDER_FOUND_PLAYER_SERVERS) {
        uiInfo.currentFoundPlayerServer = index;
        //
        if (index < uiInfo.numFoundPlayerServers - 1) {
            // build a new server status for this server
            Q_strncpyz(uiInfo.serverStatusAddress, uiInfo.foundPlayerServerAddresses[uiInfo.currentFoundPlayerServer], UI_SERVER_ADDRESS_COPY_SIZE + 1);
            
            Menu_SetFeederSelection(NULL, NULL, UI_SERVER_STATUS_FEEDER, 0);
            UI_BuildServerStatus(qtrue);
        }
    } else if (feeder == UI_FEEDER_PLAYERS) {
        uiInfo.playerIndex = index;
    } else if (feeder == UI_FEEDER_TEAM_PLAYERS) {
        uiInfo.teamIndex = index;
    } else if (feeder == UI_FEEDER_MODS) {
        uiInfo.modIndex = index;
    } else if (feeder == UI_FEEDER_MOVIES) {
        uiInfo.movieIndex = index;
        if (uiInfo.previewMovie >= 0) {
            trap_CIN_StopCinematic(uiInfo.previewMovie);
        }
        uiInfo.previewMovie = UI_CINEMATIC_UNINITIALIZED;
    } else if (feeder == UI_FEEDER_DEMOS) {
        uiInfo.demoIndex = index;
    }
}
