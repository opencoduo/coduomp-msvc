#include "../module/ui_functions.h"

enum {
    UI_SERVER_REBUILD_FORCE = 1
};

// Source: uo_ui_mp_x86.dll 0x4000b4f0..0x4000b58f
// Exact same-module PPC symbol: UI_NetSource_HandleKey.
qboolean UI_NetSource_HandleKey(int32_t flags, float *special, int32_t key)
{
    if (key == K_MOUSE1 || key == K_MOUSE2 || key == K_ENTER || key == K_KP_ENTER) {
        if (key == K_MOUSE2) {
            ui_netSource.integer--;
        } else {
            ui_netSource.integer++;
        }
        if (ui_netSource.integer >= LAN_SERVER_SOURCE_COUNT) {
            ui_netSource.integer = LAN_SERVER_SOURCE_LOCAL;
        } else if (ui_netSource.integer < LAN_SERVER_SOURCE_LOCAL) {
            ui_netSource.integer = LAN_SERVER_SOURCE_FAVORITES;
        }
        UI_BuildServerDisplayList(UI_SERVER_REBUILD_FORCE);
        if (ui_netSource.integer != LAN_SERVER_SOURCE_GLOBAL) {
            UI_StartServerRefresh(qtrue);
        }
        trap_Cvar_Set("ui_netSource", va("%d", ui_netSource.integer));
        return qtrue;
    }
    return qfalse;
}
