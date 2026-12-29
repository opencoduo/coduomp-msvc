/* Menus_AnyFullScreenVisible: retail cgame ui_shared (split from ui_menu_queries.c). */
#include "ui_runtime.h"

#include "qcommon/q_string.h"
#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

qboolean Menus_AnyFullScreenVisible(void)
{
    int32_t index = openMenuCount - 1;

    while (index >= 0) {
        menuDef_t *menu = menuStack[index];

        if ((menu->window.flags & WINDOW_VISIBLE) != 0 &&
            menu->fullScreen != 0) {
            return qtrue;
        }
        --index;
    }
    return qfalse;
}
