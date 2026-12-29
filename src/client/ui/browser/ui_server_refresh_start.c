#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

#include <string.h>

enum {
    UI_SERVER_REFRESH_SHORT_MILLISECONDS = 1000,
    UI_SERVER_REFRESH_LONG_MILLISECONDS = 5000,
    UI_ALL_SERVERS = -1,
    UI_DEFAULT_PROTOCOL = 22,
    UI_CALENDAR_YEAR_BASE = 1900
};


// Source: uo_ui_mp_x86.dll 0x40011570..0x4001171d
// Exact same-module PPC symbol: UI_StartServerRefresh.
void UI_StartServerRefresh(qboolean full)
{
    qtime_t time;
    const char *refreshDate;
    const char *refreshCvar;
    const char *debugProtocol;

    trap_RealTime(&time);
    refreshDate = va("%s %i, %i   %i:%02i",
                     UI_SafeTranslateString(
                         ui_monthReferences[time.tm_mon]),
                     time.tm_mday, time.tm_year + UI_CALENDAR_YEAR_BASE,
                     time.tm_hour, time.tm_min);
    refreshCvar = va("ui_lastServerRefresh_%i", ui_netSource.integer);
    trap_Cvar_Set(refreshCvar, refreshDate);

    if (!full) {
        UI_UpdatePendingPings();
        return;
    }

    uiInfo.serverStatus.refreshActive = qtrue;
    uiInfo.serverStatus.nextDisplayRefresh =
        uiInfo.uiDC.realTime +
        UI_SERVER_REFRESH_SHORT_MILLISECONDS;
    UI_ClearDisplayedServers();
    trap_LAN_MarkServerDirty(ui_netSource.integer, UI_ALL_SERVERS, qtrue);
    trap_LAN_ResetPings(ui_netSource.integer);

    if (ui_netSource.integer == LAN_SERVER_SOURCE_LOCAL) {
        trap_Cmd_ExecuteText(EXEC_NOW, "localservers\n");
        uiInfo.serverStatus.refreshtime =
            uiInfo.uiDC.realTime +
            UI_SERVER_REFRESH_SHORT_MILLISECONDS;
        return;
    }

    uiInfo.serverStatus.refreshtime =
        uiInfo.uiDC.realTime +
        UI_SERVER_REFRESH_LONG_MILLISECONDS;
    if (ui_netSource.integer != LAN_SERVER_SOURCE_GLOBAL) {
        return;
    }

    debugProtocol = UI_Cvar_VariableString("debug_protocol");

    if (strlen(debugProtocol)) {
        trap_Cmd_ExecuteText(EXEC_NOW, va("globalservers %d %s full empty\n", 0, debugProtocol));
    } else {
        trap_Cmd_ExecuteText(EXEC_NOW, va("globalservers %d %d full empty\n", 0, UI_DEFAULT_PROTOCOL));
    }
}
