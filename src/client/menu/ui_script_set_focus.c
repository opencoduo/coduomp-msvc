/* Script_SetFocus: retail cgame ui_shared (split from ui_focus.c). */
#include "ui_runtime.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern displayContextDef_t *DC;

void Script_SetFocus(itemDef_t *item, char **args)
{
    const char *name;
    itemDef_t *focusItem;

    if (String_Parse(args, &name)) {
        focusItem = Menu_FindItemByName(item->parent, name);
        if (focusItem && !(focusItem->window.flags & WINDOW_DECORATION) && !(focusItem->window.flags & WINDOW_HASFOCUS)) {
            Menu_ClearFocus(item->parent);
            focusItem->window.flags |= WINDOW_HASFOCUS;
            if (focusItem->onFocus) {
                Item_RunScript(focusItem, focusItem->onFocus);
            }
            if (DC->itemFocusSound) {
                DC->startLocalSound(DC->itemFocusSound);
            }
        }
    }
}
