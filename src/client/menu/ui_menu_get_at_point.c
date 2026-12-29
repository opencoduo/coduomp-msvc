/* Menu_GetAtPoint: retail cgame ui_shared (split from ui_menu_queries.c). */
#include "ui_runtime.h"

#include "qcommon/q_string.h"
#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

menuDef_t *Menu_GetAtPoint(int32_t x, int32_t y)
{
    int i;

    for (i = openMenuCount - 1; i >= 0; i--) {
        if (Rect_ContainsPoint(&menuStack[i]->window.rect, x, y)) {
            return menuStack[i];
        }
    }
    return NULL;
}
