#include "ui_runtime.h"
#include "ui_menu_globals.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>

/* Quake 3's file-local scroll state; the name reproduces retail's
 * name-hashed .bss slot in both DLLs. */
static scrollInfo_t scrollInfo;

void Com_Printf(const char *format, ...);
qboolean Item_ListBox_HandleKey(itemDef_t *item, int32_t key,
                                qboolean force);
int32_t Item_Slider_OverSlider(itemDef_t *item, float x, float y);

enum {
    CAPTURE_SCROLL_INITIAL_DELAY = 500,
    CAPTURE_SCROLL_ADJUST_DELAY = 150,
    CAPTURE_SCROLL_MINIMUM_DELAY = 20,
    CAPTURE_SCROLL_DELAY_STEP = 40,
    CAPTURE_SCROLL_TRACK_INSET = 17,
    CAPTURE_SCROLL_DOUBLE_THUMB = 32,
    CAPTURE_SCROLL_HALF_THUMB = 8,
    CAPTURE_SLIDER_TRACK_WIDTH = 96
};

/*
 * The retained Windows client functions below are instruction twins after
 * rebasing their module-local calls, globals, strings, and float constants:
 *
 *                              cgame       UI
 * Scroll_ListBox_AutoFunc      0x30054420  0x40015f80
 * Scroll_ListBox_ThumbFunc     0x30054490  0x40015ff0
 * Scroll_Slider_ThumbFunc      0x30054660  0x400161c0
 * Item_StartCapture            0x30054740  0x400162a0
 * Item_StopCapture             0x30054870  0x400163d0
 * Item_HandleKey               0x300549a0  0x40016500
 *
 * The corresponding Mac cgame and UI symbol banks independently retain the
 * same six names.  Each DLL owns separate capture globals, but the state and
 * operation graph are one common ui_shared subsystem.
 */

void Scroll_ListBox_AutoFunc(void *captureDataValue)
{
    scrollInfo_t *info = (scrollInfo_t *)captureDataValue;
    displayContextDef_t *context = DC;

    if (context->realTime > info->nextScrollTime) {
        Item_ListBox_HandleKey(info->item, info->scrollKey, qfalse);
        context = DC;
        info->nextScrollTime = (int32_t)((uint32_t)context->realTime + (uint32_t)info->adjustValue);
    }
    if (context->realTime > info->nextAdjustTime) {
        info->nextAdjustTime = (int32_t)((uint32_t)context->realTime + CAPTURE_SCROLL_ADJUST_DELAY);
        if (info->adjustValue > CAPTURE_SCROLL_MINIMUM_DELAY) {
            info->adjustValue = (int32_t)((uint32_t)info->adjustValue - CAPTURE_SCROLL_DELAY_STEP);
        }
    }
}

void Scroll_ListBox_ThumbFunc(void *p)
{
    scrollInfo_t *si = (scrollInfo_t *)p;
    rectDef_t r;
    int pos, max;
    listBoxDef_t *listPtr = Item_GetListBoxDef(si->item);

    if (!listPtr) {
        return;
    }

    if (si->item->window.flags & WINDOW_HORIZONTAL) {
        if (DC->cursorx == si->xStart) {
            return;
        }
        r.x = si->item->window.rect.x + SCROLLBAR_SIZE + 1;
        r.y = si->item->window.rect.y + si->item->window.rect.h - SCROLLBAR_SIZE - 1;
        r.h = SCROLLBAR_SIZE;
        r.w = si->item->window.rect.w - (SCROLLBAR_SIZE * 2) - 2;
        max = Item_ListBox_MaxScroll(si->item);
        pos = (DC->cursorx - r.x - SCROLLBAR_SIZE / 2) * max / (r.w - SCROLLBAR_SIZE);
        if (pos < 0) {
            pos = 0;
        } else if (pos > max) {
            pos = max;
        }
        listPtr->startPos = pos;
        si->xStart = DC->cursorx;
    } else if (DC->cursory != si->yStart) {
        r.x = si->item->window.rect.x + si->item->window.rect.w - SCROLLBAR_SIZE - 1;
        r.y = si->item->window.rect.y + SCROLLBAR_SIZE + 1;
        r.h = si->item->window.rect.h - (SCROLLBAR_SIZE * 2) - 2;
        r.w = SCROLLBAR_SIZE;
        max = Item_ListBox_MaxScroll(si->item);
        pos = (DC->cursory - r.y - SCROLLBAR_SIZE / 2) * max / (r.h - SCROLLBAR_SIZE);
        if (pos < 0) {
            pos = 0;
        } else if (pos > max) {
            pos = max;
        }
        listPtr->startPos = pos;
        si->yStart = DC->cursory;
    }

    if (DC->realTime > si->nextScrollTime) {
        /* need to scroll which is done by simulating a click to the item */
        Item_ListBox_HandleKey(si->item, si->scrollKey, qfalse);
        si->nextScrollTime = DC->realTime + si->adjustValue;
    }

    if (DC->realTime > si->nextAdjustTime) {
        si->nextAdjustTime = DC->realTime + CAPTURE_SCROLL_ADJUST_DELAY;
        if (si->adjustValue > CAPTURE_SCROLL_MINIMUM_DELAY) {
            si->adjustValue -= CAPTURE_SCROLL_DELAY_STEP;
        }
    }
}

void Scroll_Slider_ThumbFunc(void *p)
{
    float x, value, cursorx;
    scrollInfo_t *si = (scrollInfo_t *)p;
    editFieldDef_t *editDef = Item_GetEditFieldDef(si->item);

    if (!editDef) {
        return;
    }

    if (si->item->text) {
        x = si->item->textRect.x + si->item->textRect.w + 8;
    } else {
        x = si->item->window.rect.x;
    }

    cursorx = DC->cursorx;

    if (cursorx < x) {
        cursorx = x;
    } else if (cursorx > x + CAPTURE_SLIDER_TRACK_WIDTH) {
        cursorx = x + CAPTURE_SLIDER_TRACK_WIDTH;
    }
    value = cursorx - x;
    value /= CAPTURE_SLIDER_TRACK_WIDTH;
    value *= (editDef->maxVal - editDef->minVal);
    value += editDef->minVal;
    DC->setCVar(si->item->cvar, va("%f", value));
}

void Item_StartCapture(itemDef_t *item, int32_t key)
{
    int flags;

    switch (item->type) {
    case ITEM_TYPE_LISTBOX:
        flags = Item_ListBox_OverLB(item, DC->cursorx, DC->cursory);
        if (flags & (WINDOW_LB_LEFTARROW | WINDOW_LB_RIGHTARROW)) {
            scrollInfo.nextScrollTime = DC->realTime + CAPTURE_SCROLL_INITIAL_DELAY;
            scrollInfo.nextAdjustTime = DC->realTime + CAPTURE_SCROLL_ADJUST_DELAY;
            scrollInfo.adjustValue = CAPTURE_SCROLL_INITIAL_DELAY;
            scrollInfo.scrollKey = key;
            scrollInfo.scrollDir = (flags & WINDOW_LB_LEFTARROW) ? qtrue : qfalse;
            scrollInfo.item = item;
            captureData = &scrollInfo;
            captureFunc = &Scroll_ListBox_AutoFunc;
            captureItem = item;
        } else if (flags & WINDOW_LB_THUMB) {
            /* Retail shares the stores after captureFunc between both thumb
             * captures (0x30054830). */
            scrollInfo.scrollKey = key;
            scrollInfo.item = item;
            scrollInfo.xStart = DC->cursorx;
            scrollInfo.yStart = DC->cursory;
            captureData = &scrollInfo;
            captureFunc = &Scroll_ListBox_ThumbFunc;
            captureItem = item;
        }
        break;
    case ITEM_TYPE_SLIDER:
        flags = Item_Slider_OverSlider(item, DC->cursorx, DC->cursory);
        if (flags & WINDOW_LB_THUMB) {
            scrollInfo.scrollKey = key;
            scrollInfo.item = item;
            scrollInfo.xStart = DC->cursorx;
            scrollInfo.yStart = DC->cursory;
            captureData = &scrollInfo;
            captureFunc = &Scroll_Slider_ThumbFunc;
            captureItem = item;
        }
        break;
    }
}

void Item_StopCapture(void)
{
}
