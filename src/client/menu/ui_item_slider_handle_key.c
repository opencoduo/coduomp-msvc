/* Item_Slider_HandleKey: retail cgame ui_shared (split from ui_item_slider.c). */
#include "ui_runtime.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

qboolean Item_Slider_HandleKey(itemDef_t *item, int32_t key)
{
    float x, value, width, work;

    if (item->window.flags & WINDOW_HASFOCUS && item->cvar && Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory)) {
        if (key == K_MOUSE1 || key == K_ENTER || key == K_MOUSE2 || key == K_MOUSE3) {
            editFieldDef_t *editDef = Item_GetEditFieldDef(item);

            if (editDef) {
                width = UI_SLIDER_TRACK_WIDTH;
                if (item->text) {
                    x = item->textRect.x + item->textRect.w + UI_SLIDER_TEXT_GAP;
                } else {
                    x = item->window.rect.x;
                }

                if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory)) {
                    work = DC->cursorx - x;
                    value = work / width;
                    value *= (editDef->maxVal - editDef->minVal);
                    value += editDef->minVal;
                    DC->setCVar(item->cvar, va("%f", value));
                    return qtrue;
                }
            }
        }
    }
    return qfalse;
}
