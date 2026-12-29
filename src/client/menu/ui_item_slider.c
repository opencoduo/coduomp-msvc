#include "ui_runtime.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    UI_SLIDER_TEXT_GAP = 8,
    UI_SLIDER_TRACK_WIDTH = 96,
    UI_SLIDER_USABLE_WIDTH = 84,
    UI_SLIDER_THUMB_CENTER = 6,
    UI_SLIDER_THUMB_HALF_WIDTH = 5,
    UI_SLIDER_THUMB_WIDTH = 10,
    UI_SLIDER_THUMB_TOP_OFFSET = 2,
    UI_SLIDER_THUMB_HEIGHT = 20,
    UI_SLIDER_PULSE_PERIOD = 75,
    UI_SLIDER_THUMB_REGION = WINDOW_LB_THUMB
};

extern displayContextDef_t *DC;

void Com_Printf(const char *format, ...);

/*
 * This complete slider geometry/input/paint cluster is instruction-identical
 * between the original Windows client modules after rebasing image-local
 * globals, constants, strings, and calls:
 *
 *                                   cgame       UI
 * Item_Slider_ThumbPosition         0x30052d80  0x400148d0
 * Item_Slider_OverSlider            0x30052e50  0x400149a0
 * Item_Slider_HandleKey             0x30054880  0x400163e0
 * Item_Slider_Paint                 0x30056c80  0x400187e0
 */
float Item_Slider_ThumbPosition(itemDef_t *item)
{
    float value, x;
    editFieldDef_t *editDef = Item_GetEditFieldDef(item);

    if (!editDef) {
        return 0;
    }

    if (item->text) {
        x = item->textRect.x + item->textRect.w + UI_SLIDER_TEXT_GAP;
    } else {
        x = item->window.rect.x;
    }

    value = DC->getCVarValue(item->cvar);

    if (value < editDef->minVal) {
        value = editDef->minVal;
    } else if (value > editDef->maxVal) {
        value = editDef->maxVal;
    }

    return (value - editDef->minVal) / (editDef->maxVal - editDef->minVal) * UI_SLIDER_USABLE_WIDTH + x + UI_SLIDER_THUMB_CENTER;
}

int32_t Item_Slider_OverSlider(itemDef_t *item, float x, float y)
{
    rectDef_t r;

    r.x = Item_Slider_ThumbPosition(item) - (UI_SLIDER_THUMB_WIDTH / 2);
    r.y = item->window.rect.y - UI_SLIDER_THUMB_TOP_OFFSET;
    r.w = UI_SLIDER_THUMB_WIDTH;
    r.h = UI_SLIDER_THUMB_HEIGHT;

    if (Rect_ContainsPoint(&r, x, y)) {
        return WINDOW_LB_THUMB;
    }
    return 0;
}
