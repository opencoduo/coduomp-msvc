/* Menus_RemoveFromStack: retail cgame ui_shared (split from ui_menu_stack.c). */
#include "ui_runtime.h"

#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>

void Com_Error(errorParm_t level, const char *format, ...);

/* 0x300517e0: the shift down is one rep movsd after openMenuCount drops. */
qboolean Menus_RemoveFromStack(menuDef_t *menu)
{
    int i;

    for (i = openMenuCount - 1; i >= 0; i--) {
        if (menuStack[i] == menu) {
            openMenuCount--;
            for (; i < openMenuCount; i++) {
                menuStack[i] = menuStack[i + 1];
            }
            return qtrue;
        }
    }
    return qfalse;
}

void Menus_AddToStack(menuDef_t *menu)
{
    Menus_RemoveFromStack(menu);
    if (openMenuCount == MAX_OPEN_MENUS) {
        Com_Error(ERR_DROP, "\x15" "Too many menus opened");
    }
    menuStack[openMenuCount++] = menu;
}
