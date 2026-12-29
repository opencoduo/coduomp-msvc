#include "ui_runtime.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

void Item_MouseEnter(itemDef_t *item, float x, float y)
{
    rectDef_t r;

    if (item) {
        r = item->textRect;
        r.y -= r.h;

        if (item->cvarFlags & ITEM_CVAR_ENABLE_MASK && !Item_EnableShowViaCvar(item, ITEM_CVAR_ENABLE)) {
            return;
        }

        if (item->cvarFlags & ITEM_CVAR_SHOW_MASK && !Item_EnableShowViaCvar(item, ITEM_CVAR_SHOW)) {
            return;
        }

        if (Rect_ContainsPoint(&r, x, y)) {
            if (!(item->window.flags & WINDOW_MOUSEOVERTEXT)) {
                Item_RunScript(item, item->mouseEnterText);
                item->window.flags |= WINDOW_MOUSEOVERTEXT;
            }
            if (!(item->window.flags & WINDOW_MOUSEOVER)) {
                Item_RunScript(item, item->mouseEnter);
                item->window.flags |= WINDOW_MOUSEOVER;
            }
        } else {
            if (item->window.flags & WINDOW_MOUSEOVERTEXT) {
                Item_RunScript(item, item->mouseExitText);
                item->window.flags &= ~WINDOW_MOUSEOVERTEXT;
            }
            if (!(item->window.flags & WINDOW_MOUSEOVER)) {
                Item_RunScript(item, item->mouseEnter);
                item->window.flags |= WINDOW_MOUSEOVER;
            }

            if (item->type == ITEM_TYPE_LISTBOX) {
                Item_ListBox_MouseEnter(item, x, y);
            }
        }
    }
}

void Item_MouseLeave(itemDef_t *item)
{
    if (item == NULL) {
        return;
    }
    if ((item->window.flags & WINDOW_MOUSEOVERTEXT) != 0) {
        Item_RunScript(item, item->mouseExitText);
        item->window.flags &= ~WINDOW_MOUSEOVERTEXT;
    }
    Item_RunScript(item, item->mouseExit);
    item->window.flags &= ~(WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW);
}

itemDef_t *Menu_GetItemUnderCursor(menuDef_t *menu, float x, float y)
{
    int i;

    for (i = 0; i < menu->itemCount; i++) {
        if (Rect_ContainsPoint(&menu->items[i]->window.rect, x, y)) {
            return menu->items[i];
        }
    }
    return NULL;
}

void Item_SetMouseOver(itemDef_t *item, qboolean mouseOver)
{
    if (item == NULL) {
        return;
    }
    if (mouseOver) {
        item->window.flags |= WINDOW_MOUSEOVER;
    } else {
        item->window.flags &= ~WINDOW_MOUSEOVER;
    }
}
