#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x4000d8b0..0x4000d8d3
// The same-module PPC symbol and unique displayed/player-count reset identify
// this function as UI_ClearDisplayedServers.
void UI_ClearDisplayedServers(void)
{
    uiInfo.serverStatus.numDisplayServers = 0;
    uiInfo.serverStatus.numPlayersOnServers = 0;
    uiInfo.serverStatus.serverCount = trap_LAN_GetServerCount(ui_netSource.integer);
}
