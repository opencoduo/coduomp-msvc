#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x4000d580..0x4000d63d
// Exact same-module PPC symbol: UI_SelectCurrentGameType.
void UI_SelectCurrentGameType(void)
{
    char gameType[MAX_STRING_CHARS];
    int i;

    trap_Cvar_VariableStringBuffer("g_gametype", gameType, sizeof(gameType));
    for (i = 0; i < uiInfo.numGameTypes; i++) {
        if (!Q_stricmp(gameType, uiInfo.gameTypes[i].gameType)) {
            trap_Cvar_Set("ui_netGameType", va("%d", i));
            trap_Cvar_Set("ui_netGameTypeName", uiInfo.gameTypes[i].gameType);
            return;
        }
    }
}
