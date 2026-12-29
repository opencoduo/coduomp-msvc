#include "ui_runtime.h"

#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern displayContextDef_t *DC;
void Com_Printf(const char *format, ...);

enum {
    LISTBOX_SCROLLBAR_HALF_PIXELS = 8
};

/*
 * Complete shared listbox geometry and hover subsystem.  Each cgame/UI pair is
 * instruction-identical after rebasing only image-local calls, globals, and
 * constants:
 *
 *                                  cgame       UI
 * Item_ListBox_MaxScroll           0x30052b90  0x400146e0
 * Item_ListBox_ThumbPosition       0x30052c00  0x40014750
 * Item_ListBox_ThumbDrawPosition   0x30052cd0  0x40014820
 * Item_ListBox_OverLB              0x30052ed0  0x40014a20
 * Item_ListBox_MouseEnter          0x30053110  0x40014c60
 *
 * The shared input and paint bodies use a target boundary for the UI DLL's
 * additional server-list selection synchronization.
 */

int Item_ListBox_MaxScroll(itemDef_t *item)
{
    listBoxDef_t *listPtr = Item_GetListBoxDef(item);
    int count = DC->feederCount(item->special);
    int max;

    if (!listPtr) {
        return 0;
    }

    if (item->window.flags & WINDOW_HORIZONTAL) {
        max = count - (int)(item->window.rect.w / listPtr->elementWidth) + 1;
    } else {
        max = count - (int)(item->window.rect.h / listPtr->elementHeight) + 1;
    }
    if (max < 0) {
        return 0;
    }
    return max;
}

int Item_ListBox_ThumbPosition(itemDef_t *item)
{
    float pos, size;
    int max;
    listBoxDef_t *listPtr = Item_GetListBoxDef(item);

    if (!listPtr) {
        return 0;
    }

    max = Item_ListBox_MaxScroll(item);
    if (item->window.flags & WINDOW_HORIZONTAL) {
        size = item->window.rect.w - (SCROLLBAR_SIZE * 2) - 2;
        if (max > 0) {
            pos = (size - SCROLLBAR_SIZE) / max;
        } else {
            pos = 0;
        }
        return listPtr->startPos * pos + item->window.rect.x + (SCROLLBAR_SIZE + 1);
    } else {
        size = item->window.rect.h - (SCROLLBAR_SIZE * 2) - 2;
        if (max > 0) {
            pos = (size - SCROLLBAR_SIZE) / max;
        } else {
            pos = 0;
        }
        return listPtr->startPos * pos + item->window.rect.y + (SCROLLBAR_SIZE + 1);
    }
}

int Item_ListBox_ThumbDrawPosition(itemDef_t *item)
{
    int min, max;

    if (captureItem == item) {
        if (item->window.flags & WINDOW_HORIZONTAL) {
            min = item->window.rect.x + (SCROLLBAR_SIZE + 1);
            max = item->window.rect.w + item->window.rect.x - SCROLLBAR_SIZE * 2 - 1;
            if (DC->cursorx >= min + LISTBOX_SCROLLBAR_HALF_PIXELS && DC->cursorx <= max + LISTBOX_SCROLLBAR_HALF_PIXELS) {
                return DC->cursorx - LISTBOX_SCROLLBAR_HALF_PIXELS;
            } else {
                return Item_ListBox_ThumbPosition(item);
            }
        } else {
            min = item->window.rect.y + (SCROLLBAR_SIZE + 1);
            max = item->window.rect.h + item->window.rect.y - SCROLLBAR_SIZE * 2 - 1;
            if (DC->cursory >= min + LISTBOX_SCROLLBAR_HALF_PIXELS && DC->cursory <= max + LISTBOX_SCROLLBAR_HALF_PIXELS) {
                return DC->cursory - LISTBOX_SCROLLBAR_HALF_PIXELS;
            } else {
                return Item_ListBox_ThumbPosition(item);
            }
        }
    } else {
        return Item_ListBox_ThumbPosition(item);
    }
}
