#include "ui_runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * The authoritative Windows cgame/UI pairs are instruction-identical after
 * rebasing the image-local call and scratch-record addresses:
 *
 *                              cgame       UI
 * Item_SetScreenCoords         0x30050f30  0x40012a50
 * Item_UpdatePosition          0x30050f80  0x40012aa0
 * Menu_UpdatePosition          0x30050fd0  0x40012af0
 * Item_CorrectedTextRect       0x30055020  0x40016b80
 * ToWindowCoords              0x300555d0  0x40017130
 * Rect_ToWindowCoords         0x30055600  0x40017160
 *
 * The supporting Mac cgame and UI traceback tables independently retain all
 * four source names.  The geometry functions intentionally preserve the
 * asymmetric x87 stores visible in both PE32 modules.
 */

void Item_SetScreenCoords(itemDef_t *item, float x, float y)
{
    if (item == NULL) {
        return;
    }

    if (item->window.border != 0) {
        x += item->window.borderSize;
        y += item->window.borderSize;
    }

    item->window.rect.x = x + item->window.rectClient.x;
    item->window.rect.y = y + item->window.rectClient.y;
    item->window.rect.w = item->window.rectClient.w;
    item->window.rect.h = item->window.rectClient.h;

    /* force the text rects to recompute */
    item->textRect.w = 0;
    item->textRect.h = 0;
}

void Item_UpdatePosition(itemDef_t *item)
{
    menuDef_t *menu;
    float x;
    float y;

    if (item == NULL || item->parent == NULL) {
        return;
    }

    menu = item->parent;
    x = menu->window.rect.x;
    y = menu->window.rect.y;
    if (menu->window.border != 0) {
        x += menu->window.borderSize;
        y += menu->window.borderSize;
    }
    Item_SetScreenCoords(item, x, y);
}

void Menu_UpdatePosition(menuDef_t *menu)
{
    int i;
    float x, y;

    if (menu == NULL) {
        return;
    }

    x = menu->window.rect.x;
    y = menu->window.rect.y;
    if (menu->window.border != 0) {
        x += menu->window.borderSize;
        y += menu->window.borderSize;
    }

    for (i = 0; i < menu->itemCount; i++) {
        Item_SetScreenCoords(menu->items[i], x, y);
    }
}
