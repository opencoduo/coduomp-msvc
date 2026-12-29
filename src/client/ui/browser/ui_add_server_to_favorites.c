#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

enum {
    UI_LAN_ADD_SERVER_DUPLICATE = 0,
    UI_LAN_ADD_SERVER_LIST_FULL = -1,
    UI_LAN_ADD_SERVER_BAD_ADDRESS = -2
};

// Source: uo_ui_mp_x86.dll 0x4000c010..0x4000c166
// Exact same-module PPC symbol: UI_AddServerToFavoritesList.
void UI_AddServerToFavoritesList(const char *name, const char *address)
{
    int32_t result;

    if (strlen(name) <= 0) {
        Com_Printf("%s\n", UI_SafeTranslateString("EXE_FAVORITENAMEEMPTY"));
        trap_Cvar_Set("ui_favorite_message", "@EXE_FAVORITENAMEEMPTY");
        return;
    }
    if (strlen(address) <= 0) {
        Com_Printf("%s\n", UI_SafeTranslateString("EXE_FAVORITEADDRESSEMPTY"));
        trap_Cvar_Set("ui_favorite_message", "@EXE_FAVORITEADDRESSEMPTY");
        return;
    }

    result = trap_LAN_AddServer(LAN_SERVER_SOURCE_FAVORITES, name, address);
    if (result == UI_LAN_ADD_SERVER_DUPLICATE) {
        Com_Printf("%s\n", UI_SafeTranslateString("EXE_FAVORITEINLIST"));
        trap_Cvar_Set("ui_favorite_message", "@EXE_FAVORITEINLIST");
    } else if (result == UI_LAN_ADD_SERVER_LIST_FULL) {
        Com_Printf("%s\n", UI_SafeTranslateString("EXE_FAVORITELISTFULL"));
        trap_Cvar_Set("ui_favorite_message", "@EXE_FAVORITELISTFULL");
    } else if (result == UI_LAN_ADD_SERVER_BAD_ADDRESS) {
        Com_Printf("%s\n", UI_SafeTranslateString("EXE_BADSERVERADDRESS"));
        trap_Cvar_Set("ui_favorite_message", "@EXE_BADSERVERADDRESS");
    } else {
        /* Retail (0xc130): the translated text, newline-terminated by va, is
         * Com_Printf's format and the address its argument. */
        Com_Printf(va("%s\n", UI_SafeTranslateString("EXE_FAVORITEADDED")), address);
        trap_Cvar_Set("ui_favorite_message", "@EXE_FAVORITEADDED");
    }
}
