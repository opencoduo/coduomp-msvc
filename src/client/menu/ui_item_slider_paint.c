/* Item_Slider_Paint: retail cgame ui_shared (split from ui_item_slider.c). */
#include "ui_runtime.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

void Item_Text_Paint(itemDef_t *item);

void Item_Slider_Paint(itemDef_t *item)
{
    vec4_t newColor, lowLight;
    float x, y, value;
    menuDef_t *parent = item->parent;

    value = (item->cvar) ? DC->getCVarValue(item->cvar) : 0;

    if (item->window.flags & WINDOW_HASFOCUS) {
        lowLight[0] = parent->focusColor[0] * 0.8f;
        lowLight[1] = parent->focusColor[1] * 0.8f;
        lowLight[2] = parent->focusColor[2] * 0.8f;
        lowLight[3] = parent->focusColor[3] * 0.8f;
        LerpColor(parent->focusColor, lowLight, newColor, ((float)sin(DC->realTime / UI_SLIDER_PULSE_PERIOD) + 1.0f) * 0.5f);
    } else {
        memcpy(&newColor, &item->window.foreColor, sizeof(vec4_t));
    }

    y = item->window.rect.y;
    if (item->text) {
        Item_Text_Paint(item);
        x = item->textRect.w + item->textRect.x + UI_SLIDER_TEXT_GAP;
    } else {
        x = item->window.rect.x;
    }
    DC->setColor(newColor);
    DC->drawHandlePic(x, y, UI_SLIDER_TRACK_WIDTH, 16, DC->sliderBar);

    x = Item_Slider_ThumbPosition(item);
    DC->drawHandlePic(x - (UI_SLIDER_THUMB_WIDTH / 2), y - UI_SLIDER_THUMB_TOP_OFFSET, UI_SLIDER_THUMB_WIDTH, UI_SLIDER_THUMB_HEIGHT, DC->sliderThumb);
}
