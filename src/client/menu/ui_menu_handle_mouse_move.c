/* Menu_HandleMouseMove: retail cgame ui_shared (split from ui_focus.c). */
#include "ui_runtime.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern itemDef_t *captureItem;
extern int32_t g_waitingForKey;
extern int32_t g_editingField;

qboolean Menu_HandleMouseMove(menuDef_t *menu, float x, float y)
{
    int i, pass;
    qboolean focusSet = qfalse;
    itemDef_t *overItem;
    itemDef_t *focusItem = NULL;

    if (menu == NULL) {
        return qfalse;
    }

    if (!(menu->window.flags & (WINDOW_VISIBLE | WINDOW_MOUSE_INTERACTIVE))) {
        return qfalse;
    }

    if (captureItem) {
        return qfalse;
    }

    if (g_waitingForKey || g_editingField) {
        return qfalse;
    }

    /* Q3 two-pass walk, back to front; the focused item seen on the way is
     * dropped when the cursor leaves it and nothing new takes focus. */
    for (pass = 0; pass < 2; pass++) {
        for (i = menu->itemCount - 1; i >= 0; i--) {
            if (!(menu->items[i]->window.flags & (WINDOW_VISIBLE | WINDOW_MOUSE_INTERACTIVE))) {
                continue;
            }

            /* items can be enabled and disabled based on cvars */
            if (menu->items[i]->cvarFlags & ITEM_CVAR_ENABLE_MASK && !Item_EnableShowViaCvar(menu->items[i], ITEM_CVAR_ENABLE)) {
                continue;
            }

            if (menu->items[i]->cvarFlags & ITEM_CVAR_SHOW_MASK && !Item_EnableShowViaCvar(menu->items[i], ITEM_CVAR_SHOW)) {
                continue;
            }

            overItem = menu->items[i];
            if (overItem->window.flags & WINDOW_HASFOCUS && !focusItem) {
                focusItem = overItem;
            }

            if (Rect_ContainsPoint(&overItem->window.rect, x, y)) {
                if (pass == 1) {
                    if (overItem->type == ITEM_TYPE_TEXT && overItem->text) {
                        if (!Rect_ContainsPoint(Item_CorrectedTextRect(overItem), x, y)) {
                            continue;
                        }
                    }
                    /* if we are over an item */
                    if (IsVisible(overItem->window.flags)) {
                        /* different one */
                        Item_MouseEnter(overItem, x, y);

                        /* if item is not a decoration see if it can take focus */
                        if (!focusSet) {
                            focusSet = Item_SetFocus(overItem, x, y);
                            if (focusSet) {
                                focusItem = overItem;
                            }
                        }
                    }
                }
            } else if (overItem->window.flags & WINDOW_MOUSEOVER) {
                Item_MouseLeave(overItem);
                Item_SetMouseOver(menu->items[i], qfalse);
            }
        }
    }

    if (!focusSet) {
        if (focusItem && !Rect_ContainsPoint(&focusItem->window.rect, x, y)) {
            Menu_ClearFocus(menu);
        }
        return qfalse;
    }
    return qtrue;
}
