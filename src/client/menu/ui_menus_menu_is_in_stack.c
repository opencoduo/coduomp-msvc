/* Menus_MenuIsInStack: retail cgame ui_shared (split from ui_menu_queries.c). */
#include "ui_runtime.h"

#include "qcommon/q_string.h"
#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

qboolean Menus_MenuIsInStack(menuDef_t *menu)
{
    int32_t index = openMenuCount - 1;

    while (index >= 0) {
        if (menuStack[index] == menu) {
            return qtrue;
        }
        --index;
    }
    return qfalse;
}

menuDef_t *Menus_FindByName(const char *name)
{
    int32_t index;

    /* Q_stricmp (0x3004e6c0) is inlined with its null-input checks. */
    for (index = 0; index < menuCount; ++index) {
        if (Q_stricmp(Menus[index].window.name, name) == 0) {
            return &Menus[index];
        }
    }
    return NULL;
}
