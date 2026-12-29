/* Menu_GetFocusedItem: retail cgame ui_shared (split from ui_menu_queries.c). */
#include "ui_runtime.h"

#include "qcommon/q_string.h"
#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

itemDef_t *Menu_GetFocusedItem(menuDef_t *menu)
{
    int i;

    if (menu) {
        for (i = 0; i < menu->itemCount; i++) {
            if (menu->items[i]->window.flags & WINDOW_HASFOCUS) {
                return menu->items[i];
            }
        }
    }
    return NULL;
}

menuDef_t *Menu_GetFocused(void)
{
    int32_t index = openMenuCount - 1;

    while (index >= 0) {
        int32_t flags = menuStack[index]->window.flags;

        if ((flags & WINDOW_HASFOCUS) != 0 &&
            (flags & WINDOW_VISIBLE) != 0) {
            return menuStack[index];
        }
        --index;
    }
    return NULL;
}
