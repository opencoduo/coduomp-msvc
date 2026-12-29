/* Item_SetFocus: retail cgame ui_shared (split from ui_focus.c). */
#include "ui_runtime.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

qboolean Item_SetFocus(itemDef_t *item, float x, float y)
{
    int i;
    itemDef_t *oldFocus;
    const char *sfx = DC->itemFocusSound;
    qboolean playSound = qfalse;
    menuDef_t *parent;

    /* sanity check, non-null, not a decoration and does not already have the focus */
    if (item == NULL || item->window.flags & WINDOW_DECORATION || item->window.flags & WINDOW_HASFOCUS
        || !(item->window.flags & WINDOW_VISIBLE)) {
        return qfalse;
    }

    parent = item->parent;

    /* items can be enabled and disabled based on cvars */
    if (item->cvarFlags & ITEM_CVAR_ENABLE_MASK && !Item_EnableShowViaCvar(item, ITEM_CVAR_ENABLE)) {
        return qfalse;
    }

    if (item->cvarFlags & ITEM_CVAR_SHOW_MASK && !Item_EnableShowViaCvar(item, ITEM_CVAR_SHOW)) {
        return qfalse;
    }

    oldFocus = Menu_ClearFocus(item->parent);

    if (item->type == ITEM_TYPE_TEXT) {
        rectDef_t r;

        r = item->textRect;
        r.y -= r.h;
        if (Rect_ContainsPoint(&r, x, y)) {
            item->window.flags |= WINDOW_HASFOCUS;
            if (item->focusSound) {
                sfx = item->focusSound;
            }
            playSound = qtrue;
        } else {
            if (oldFocus) {
                oldFocus->window.flags |= WINDOW_HASFOCUS;
                if (oldFocus->onFocus) {
                    Item_RunScript(oldFocus, oldFocus->onFocus);
                }
            }
        }
    } else {
        item->window.flags |= WINDOW_HASFOCUS;
        if (item->onFocus) {
            Item_RunScript(item, item->onFocus);
        }
        if (item->focusSound) {
            sfx = item->focusSound;
        }
        playSound = qtrue;
    }

    if (playSound && sfx) {
        DC->startLocalSound(sfx);
    }

    for (i = 0; i < parent->itemCount; i++) {
        if (parent->items[i] == item) {
            parent->cursorItem = i;
            break;
        }
    }

    return qtrue;
}
