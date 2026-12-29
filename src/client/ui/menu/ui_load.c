#include "../module/ui_functions.h"
#include "reference_client_crt.h"

enum {
    UI_SAVED_MENU_NAME_SIZE = 1024,
    UI_MENU_LOAD_ALL = 2
};

// Source: uo_ui_mp_x86.dll 0x400098e0..0x400099de
// Exact same-module PPC symbol and call graph: UI_Load.
void UI_Load(void)
{
    char lastName[UI_SAVED_MENU_NAME_SIZE];
    menuDef_t *menu = Menu_GetFocused();
    const char *menuSet = UI_Cvar_VariableString("ui_menuFiles");

    /* Retail (0x98e0) leaves lastName unset without a focused named menu and
     * reopens it by name unconditionally. */
    if (menu && menu->window.name) {
        strcpy(lastName, menu->window.name);
    }
    if (menuSet == NULL || menuSet[0] == '\0') {
        menuSet = "ui_mp/menus.txt";
    }

    String_Init();
    UI_GetGameTypesList();
    UI_LoadArenas();
    UI_LoadMenus(menuSet, qtrue, UI_MENU_LOAD_ALL);
    Menus_CloseAll();
    Menus_OpenByName(lastName);
}
