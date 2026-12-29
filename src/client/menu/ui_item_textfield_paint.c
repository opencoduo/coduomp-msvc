#include "ui_runtime.h"

#include "ui_menu_globals.h"

#include <math.h>
#include <string.h>

#define PULSE_DIVISOR 75

/* Original instruction twins: uo_cgame_mp_x86.dll 0x30056120 and
 * uo_ui_mp_x86.dll 0x40017c80. */
extern displayContextDef_t *DC;

void Item_TextField_Paint(itemDef_t *item)
{
    char buff[1024];
    vec4_t newColor, lowLight;
    int offset;
    menuDef_t *parent;
    editFieldDef_t *editPtr = Item_GetEditFieldDef(item);

    if (!editPtr) {
        return;
    }

    Item_Text_Paint(item);

    buff[0] = '\0';

    if (item->cvar) {
        DC->getCVarString(item->cvar, buff, sizeof(buff));
    }

    parent = item->parent;

    if (item->window.flags & WINDOW_HASFOCUS) {
        lowLight[0] = parent->focusColor[0] * 0.8f;
        lowLight[1] = parent->focusColor[1] * 0.8f;
        lowLight[2] = parent->focusColor[2] * 0.8f;
        lowLight[3] = parent->focusColor[3] * 0.8f;
        LerpColor(parent->focusColor, lowLight, newColor, ((float)sin(DC->realTime / PULSE_DIVISOR) + 1.0f) * 0.5f);
    } else {
        memcpy(&newColor, &item->window.foreColor, sizeof(vec4_t));
    }

    offset = (item->text && *item->text) ? 8 : 0;
    if (item->window.flags & WINDOW_HASFOCUS && g_editingField) {
        char cursor = DC->getOverstrikeMode() ? '_' : '|';
        DC->drawTextWithCursor(item->textRect.x + item->textRect.w + offset, item->textRect.y, item->font, item->textscale, newColor, buff + editPtr->paintOffset, item->cursorPos - editPtr->paintOffset, cursor, editPtr->maxPaintChars, item->textStyle);
    } else {
        DC->drawText(item->textRect.x + item->textRect.w + offset, item->textRect.y, item->font, item->textscale, newColor, buff + editPtr->paintOffset, 0, editPtr->maxPaintChars, item->textStyle);
    }
}
