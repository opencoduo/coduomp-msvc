#include "../module/ui_functions.h"

enum {
    UI_CREATE_SERVER_MAP_FEEDER = 4
};

// Source: uo_ui_mp_x86.dll 0x4000b3a0..0x4000b466
// Exact same-module PPC symbol: UI_NetGameType_HandleKey.
qboolean UI_NetGameType_HandleKey(int32_t flags, float *special,
                                  int32_t key)
{
    if (key == K_MOUSE1 || key == K_MOUSE2 || key == K_ENTER || key == K_KP_ENTER) {
        if (key == K_MOUSE2) {
            ui_netGameType.integer--;
        } else {
            ui_netGameType.integer++;
        }
        if (ui_netGameType.integer < 0) {
            ui_netGameType.integer = uiInfo.numGameTypes - 1;
        } else if (ui_netGameType.integer >= uiInfo.numGameTypes) {
            ui_netGameType.integer = 0;
        }
        trap_Cvar_Set("ui_netGameType", va("%d", ui_netGameType.integer));
        trap_Cvar_Set("ui_netGameTypeName", uiInfo.gameTypes[ui_netGameType.integer].gameType);
        trap_Cvar_Set("ui_currentNetMap", "0");
        UI_MapCountByGameType();
        UI_FeederSelection((float)UI_CREATE_SERVER_MAP_FEEDER, 0);
        Menu_SetFeederSelection(NULL, "createserver_maps", UI_CREATE_SERVER_MAP_FEEDER, 0);
        UI_SelectCurrentMap();
        return qtrue;
    }
    return qfalse;
}
