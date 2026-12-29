#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x400135e0..0x40013638
// Exact same-module PPC symbol: Script_FadeIn.
// This UI body contains the fade loop inline; cgame's same-named body calls
// Menu_FadeItemByName, so this function intentionally remains module-local.
void Script_FadeIn(itemDef_t *item, char **arguments)
{
    const char *name;

    if (!String_Parse(arguments, &name)) {
        return;
    }

    Menu_FadeItemByName(item->parent, name, qfalse);
}
