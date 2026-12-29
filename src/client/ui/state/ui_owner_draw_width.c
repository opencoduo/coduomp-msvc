#include "../module/ui_functions.h"
#include "reference_client_crt.h"

#include <stdint.h>
#include <stdlib.h>

enum {
    UI_OWNERDRAW_HANDICAP = 200,
    UI_OWNERDRAW_GAMETYPE = 205,
    UI_OWNERDRAW_NETSOURCE = 220,
    UI_OWNERDRAW_SERVERFILTER = 222,
    UI_OWNERDRAW_REFRESH_DATE = 247,
    UI_OWNERDRAW_KEY_STATUS = 250,
    UI_OWNERDRAW_REFRESH_TOTALS = 251,
    UI_OWNERDRAW_TEXT_LIMIT = 0,
    UI_HANDICAP_MINIMUM = 5,
    UI_HANDICAP_MAXIMUM = 100,
    UI_HANDICAP_STEP = 5,
    UI_HANDICAP_LABEL_LAST_INDEX = 20
};

// Source: uo_ui_mp_x86.dll 0x4000a1a0..0x4000a392
// Exact same-module PPC symbol: UI_OwnerDrawWidth.
int32_t UI_OwnerDrawWidth(int32_t ownerDraw, int32_t font, float scale)
{
    static char buff[64];
    const char *text = NULL;

    switch (ownerDraw) {
    case UI_OWNERDRAW_HANDICAP: {
        /* CALL 0x40006100 at 0x4000a1d8: Com_Clamp stays a call here
         * while LTCG inlines it at its other ui call sites. */
        float handicap = Com_Clamp(
            (float)UI_HANDICAP_MINIMUM, (float)UI_HANDICAP_MAXIMUM,
            trap_Cvar_VariableValue("handicap"));
        text = ui_handicapLabels[
            UI_HANDICAP_LABEL_LAST_INDEX -
            (int)(handicap) /
                UI_HANDICAP_STEP];
        break;
    }
    case UI_OWNERDRAW_GAMETYPE:
        text = uiInfo.gameTypes[ui_gameType.integer].displayName;
        break;
    case UI_OWNERDRAW_NETSOURCE:
        /* Retail (0xa219) bounds the net source by the join game-type
         * count (an original-source slip), not by the source count. */
        if (ui_netSource.integer < LAN_SERVER_SOURCE_LOCAL ||
            ui_netSource.integer > uiInfo.numJoinGameTypes) {
            ui_netSource.integer = LAN_SERVER_SOURCE_LOCAL;
        }
        text = trap_SE_LocalizeMessage(
            va("EXE_NETSOURCE\x14%s", netSources[ui_netSource.integer]),
            "net source");
        break;
    case UI_OWNERDRAW_SERVERFILTER:
        if (ui_serverFilterType.integer < 0 ||
            ui_serverFilterType.integer > UI_SERVER_FILTER_COUNT) {
            ui_serverFilterType.integer = 0;
        }
        text = trap_SE_LocalizeMessage(
            va("EXE_SERVERFILTER\x14%s",
               ui_serverFilters[ui_serverFilterType.integer].label),
            "server filter");
        break;
    case UI_OWNERDRAW_KEY_STATUS:
        if (Display_KeyBindPending()) {
            text = UI_SafeTranslateString("EXE_KEYWAIT");
        } else {
            text = UI_SafeTranslateString("EXE_KEYCHANGE");
        }
        break;
    case UI_OWNERDRAW_REFRESH_DATE:
        text = UI_Cvar_VariableString(
            va("ui_lastServerRefresh_%i", ui_netSource.integer));
        break;
    case UI_OWNERDRAW_REFRESH_TOTALS: {
        int32_t servers = coduo_crt_atoi(UI_Cvar_VariableString(
            va("ui_lastServerRefreshServers_%i", ui_netSource.integer)));
        int32_t players = coduo_crt_atoi(UI_Cvar_VariableString(
            va("ui_lastServerRefreshPlayers_%i", ui_netSource.integer)));
        Com_sprintf(buff,
                    sizeof(buff),
                    UI_SafeTranslateString("GMI_EXE_REFRESHTOTALS"),
                    players, servers);
        text = buff;
        break;
    }
    default:
        break;
    }

    if (text) {
        return trap_R_Text_Width(text, font, scale, UI_OWNERDRAW_TEXT_LIMIT);
    }
    return 0;
}
