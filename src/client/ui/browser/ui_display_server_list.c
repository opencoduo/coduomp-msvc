#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x4000d790..0x4000d7df
// Mac UI_BinaryServerInsertion (0x5ad0) calls this body at 0x5c90 as
// UI_InsertServerIntoDisplayList(num, position): Quake 3 name and order.
void UI_InsertServerIntoDisplayList(int num, int position)
{
    int i;

    if (position < 0 || position > uiInfo.serverStatus.numDisplayServers) {
        return;
    }
    if (position <= uiInfo.serverStatus.currentServer) {
        uiInfo.serverStatus.currentServer++;
    }
    /* Retail (0xd790) shifts from the new count, one slot past the last
     * entry, without a capacity check. */
    uiInfo.serverStatus.numDisplayServers++;
    for (i = uiInfo.serverStatus.numDisplayServers; i > position; i--) {
        uiInfo.serverStatus.displayServers[i] = uiInfo.serverStatus.displayServers[i - 1];
    }
    uiInfo.serverStatus.displayServers[position] = num;
}

// Source: uo_ui_mp_x86.dll 0x4000d7e0..0x4000d82a
// Exact same-module PPC symbol: UI_RemoveServerFromDisplayList.
void UI_RemoveServerFromDisplayList(int32_t server)
{
    int i, j;

    for (i = 0; i < uiInfo.serverStatus.numDisplayServers; i++) {
        if (uiInfo.serverStatus.displayServers[i] == server) {
            uiInfo.serverStatus.numDisplayServers--;
            for (j = i; j < uiInfo.serverStatus.numDisplayServers; j++) {
                uiInfo.serverStatus.displayServers[j] = uiInfo.serverStatus.displayServers[j + 1];
            }
            return;
        }
    }
}

// Source: uo_ui_mp_x86.dll 0x4000d830..0x4000d8a6
// Mac symbol UI_BinaryServerInsertion (0x5ad0): the binary search.
void UI_BinaryServerInsertion(int num)
{
    int mid, offset, res, len;

    len = uiInfo.serverStatus.numDisplayServers;
    mid = len;
    offset = 0;
    res = 0;
    while (mid > 0) {
        mid = len >> 1;
        res = trap_LAN_CompareServers(ui_netSource.integer, uiInfo.serverStatus.sortKey, uiInfo.serverStatus.sortDir, num, uiInfo.serverStatus.displayServers[offset + mid]);
        if (res == 0) {
            UI_InsertServerIntoDisplayList(num, offset + mid);
            return;
        } else if (res > 0) {
            offset += mid;
            len -= mid;
        } else {
            len -= mid;
        }
    }
    if (res > 0) {
        offset++;
    }
    UI_InsertServerIntoDisplayList(num, offset);
}
