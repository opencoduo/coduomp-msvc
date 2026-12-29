#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x4000bb70..0x4000bc0e
// Exact same-module PPC symbol: UI_CheckExecKey.
qboolean UI_CheckExecKey(int32_t key)
{
    menuDef_t *menu = Menu_GetFocused();

    if (g_editingField) {
        return qtrue;
    }
    /* Retail (0xbb70) is a signed test above MAX_KEYS (`cmp edx,0x100; jg`):
     * key MAX_KEYS reads one past onKey. */
    if (key > MAX_KEYS) {
        return qfalse;
    }
    if (menu == NULL) {
        if (trap_Cvar_VariableValue("cl_bypassMouseInput") == 0.0f) {
            trap_Cvar_Set("cl_bypassMouseInput", "0");
        }
        return qfalse;
    }
    return menu->onKey[key] != NULL;
}
