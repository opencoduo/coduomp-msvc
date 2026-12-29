#include "../module/ui_functions.h"

enum {
    UI_SERVER_REBUILD_FORCE = 1
};

// Source: uo_ui_mp_x86.dll 0x4000b470..0x4000b4ee
// Exact same-module PPC symbol: UI_JoinGameType_HandleKey.
qboolean UI_JoinGameType_HandleKey(int32_t flags, float *special, int32_t key)
{
    if (key == K_MOUSE1 || key == K_MOUSE2 || key == K_ENTER || key == K_KP_ENTER) {
        if (key == K_MOUSE2) {
            ui_joinGameType.integer--;
        } else {
            ui_joinGameType.integer++;
        }
        if (ui_joinGameType.integer < 0) {
            ui_joinGameType.integer = uiInfo.numJoinGameTypes - 1;
        } else if (ui_joinGameType.integer >= uiInfo.numJoinGameTypes) {
            ui_joinGameType.integer = 0;
        }
        trap_Cvar_Set("ui_joinGameType", va("%d", ui_joinGameType.integer));
        UI_BuildServerDisplayList(UI_SERVER_REBUILD_FORCE);
        return qtrue;
    }
    return qfalse;
}
