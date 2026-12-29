#include <stdlib.h>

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
    UI_SERVER_INFO_REFRESH_WINDOW = 5000,
    UI_SERVER_COLUMN_PASSWORD = 0,
    UI_SERVER_COLUMN_HARDWARE = 1,
    UI_SERVER_COLUMN_NAME = 2,
    UI_SERVER_COLUMN_MAP = 3,
    UI_SERVER_COLUMN_CLIENTS = 4,
    UI_SERVER_COLUMN_GAMETYPE = 5,
    UI_SERVER_COLUMN_PUNKBUSTER = 6,
    UI_SERVER_COLUMN_MOD = 7,
    UI_SERVER_COLUMN_PING = 8,
    UI_STATUS_COLUMN_COUNT = 4
};

// Source: uo_ui_mp_x86.dll 0x4000ebf0..0x4000f033
// Exact same-module PPC symbol: UI_FeederItemText.
const char *UI_FeederItemText(float feeder, int32_t index, int32_t column,
                              int32_t *imageHandle)
{
    static char info[MAX_STRING_CHARS];
    static char clientBuff[32];
    *imageHandle = UI_FEEDER_IMAGE_HANDLE_NONE;
    if (feeder == UI_FEEDER_TEAMS) {
        if (index >= 0 && index < uiInfo.characterCount) {
            return uiInfo.characterList[index].name;
        }
    } else if (feeder == UI_FEEDER_ACTIVE_MAPS || feeder == UI_FEEDER_ACTIVE_MAPS_ALT) {
        int actual;
        return UI_SelectedMap(index, &actual);
    } else if (feeder == UI_FEEDER_SERVERS) {
        UI_UpdateDisplayServers();
        if (index >= 0 && index < uiInfo.serverStatus.numDisplayServers) {
            int ping, hardware;
            if (ui_cachedServerInfoColumn != column || ui_cachedServerInfoTime > uiInfo.uiDC.realTime + UI_SERVER_INFO_REFRESH_WINDOW) {
                trap_LAN_GetServerInfo(ui_netSource.integer, uiInfo.serverStatus.displayServers[index], info, UI_SERVER_INFO_SIZE);
                ui_cachedServerInfoColumn = column;
                ui_cachedServerInfoTime = uiInfo.uiDC.realTime;
            }
            ping = atoi(Info_ValueForKey(info, "ping"));
            switch (column) {
            case UI_SERVER_COLUMN_PASSWORD:
                if (atoi(Info_ValueForKey(info, "pswrd"))) {
                    return "X";
                }
                return "";
            case UI_SERVER_COLUMN_HARDWARE:
                hardware = atoi(Info_ValueForKey(info, "hw"));
                if (hardware >= 0 && hardware < UI_SERVER_HARDWARE_SHADER_COUNT) {
                    *imageHandle = uiInfo.serverHardwareShaders[hardware];
                }
                return "";
            case UI_SERVER_COLUMN_NAME:
                if (ping <= 0) {
                    return Info_ValueForKey(info, "addr");
                }
                return Info_ValueForKey(info, "hostname");
            case UI_SERVER_COLUMN_MAP:
                return Info_ValueForKey(info, "mapname");
            case UI_SERVER_COLUMN_CLIENTS:
                Com_sprintf(clientBuff, sizeof(clientBuff), "%s (%s)", Info_ValueForKey(info, "clients"), Info_ValueForKey(info, "sv_maxclients"));
                return clientBuff;
            case UI_SERVER_COLUMN_GAMETYPE:
                if (Info_ValueForKey(info, "gametype") && *Info_ValueForKey(info, "gametype")) {
                    return Info_ValueForKey(info, "gametype");
                }
                return "?";
            case UI_SERVER_COLUMN_PUNKBUSTER:
                if (atoi(Info_ValueForKey(info, "pb"))) {
                    *imageHandle = uiInfo.punkbusterShader;
                }
                return "";
            case UI_SERVER_COLUMN_MOD:
                if (atoi(Info_ValueForKey(info, "mod"))) {
                    return "X";
                }
                return "";
            case UI_SERVER_COLUMN_PING:
                if (ping <= 0) {
                    return "...";
                }
                return Info_ValueForKey(info, "ping");
            }
        }
    } else if (feeder == UI_FEEDER_SERVER_STATUS) {
        if (index >= 0 && index < uiInfo.serverStatusInfo.numLines) {
            if (column >= 0 && column < UI_STATUS_COLUMN_COUNT) {
                const char *text = uiInfo.serverStatusInfo.lines[index].column[column];
                if (*text == '@') {
                    return UI_SafeTranslateString(text + 1);
                }
                return text;
            }
        }
    } else if (feeder == UI_FEEDER_FOUND_PLAYER_SERVERS) {
        if (index >= 0 && index < uiInfo.numFoundPlayerServers) {
            return uiInfo.foundPlayerServerNames[index];
        }
    } else if (feeder == UI_FEEDER_PLAYERS) {
        if (index >= 0 && index < uiInfo.playerCount) {
            return uiInfo.playerNames[index];
        }
    } else if (feeder == UI_FEEDER_TEAM_PLAYERS) {
        if (index >= 0 && index < uiInfo.myTeamCount) {
            return uiInfo.teamNames[index];
        }
    } else if (feeder == UI_FEEDER_MODS) {
        if (index >= 0 && index < uiInfo.modCount) {
            if (uiInfo.modList[index].description && *uiInfo.modList[index].description) {
                return uiInfo.modList[index].description;
            } else {
                return uiInfo.modList[index].directory;
            }
        }
    } else if (feeder == UI_FEEDER_MOVIES) {
        if (index >= 0 && index < uiInfo.movieCount) {
            return uiInfo.movieList[index];
        }
    } else if (feeder == UI_FEEDER_DEMOS) {
        if (index >= 0 && index < uiInfo.demoCount) {
            return uiInfo.demoList[index];
        }
    }
    return "";
}
