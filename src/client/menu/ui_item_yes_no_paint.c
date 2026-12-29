/* Item_YesNo_Paint: retail cgame ui_shared (split from ui_item_yesno.c). */
#include "ui_runtime.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    UI_YESNO_VALUE_GAP = 8,
    UI_YESNO_PULSE_PERIOD = 75
};

void Item_Text_Paint(itemDef_t *item);

void Item_YesNo_Paint(itemDef_t *item)
{
    vec4_t newColor, lowLight;
    float value;
    const char *text;
    menuDef_t *parent = item->parent;

    value = (item->cvar) ? DC->getCVarValue(item->cvar) : 0;

    if (item->window.flags & WINDOW_HASFOCUS) {
        lowLight[0] = parent->focusColor[0] * 0.8f;
        lowLight[1] = parent->focusColor[1] * 0.8f;
        lowLight[2] = parent->focusColor[2] * 0.8f;
        lowLight[3] = parent->focusColor[3] * 0.8f;
        LerpColor(parent->focusColor, lowLight, newColor, ((float)sin(DC->realTime / UI_YESNO_PULSE_PERIOD) + 1.0f) * 0.5f);
    } else {
        memcpy(&newColor, &item->window.foreColor, sizeof(vec4_t));
    }

    text = (value != 0) ? DC->getLocalizedString("EXE_YES") : DC->getLocalizedString("EXE_NO");
    if (item->text) {
        Item_Text_Paint(item);
        DC->drawText(item->textRect.w + item->textRect.x + UI_YESNO_VALUE_GAP, item->textRect.y, item->font, item->textscale, newColor, text, 0, 0, item->textStyle);
    } else {
        DC->drawText(item->textRect.x, item->textRect.y, item->font, item->textscale, newColor, text, 0, 0, item->textStyle);
    }
}
