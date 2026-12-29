#include "ui_runtime.h"

#include <string.h>

#define ITEM_ALIGN_CENTER 1
#define ITEM_ALIGN_RIGHT 2

/* Original instruction twins: uo_cgame_mp_x86.dll 0x30055d50 and
 * uo_ui_mp_x86.dll 0x400178b0. */
extern displayContextDef_t *DC;

void Item_Text_Wrapped_Paint(itemDef_t *item, const char *text, const vec4_t color)
{
    const char *p, *start;
    char buff[1024];
    int height;
    float x, y;

    height = DC->textHeight(item->font, item->textscale);
    y = item->textRect.y;
    start = text;
    p = strchr(text, '\r');
    while (p && *p) {
        strncpy(buff, start, p - start + 1);
        buff[p - start] = '\0';
        if (item->textalignment == ITEM_ALIGN_CENTER) {
            x = item->textRect.x + (item->textRect.w - DC->textWidth(buff, item->font, item->textscale, 0)) * 0.5f;
        } else if (item->textalignment == ITEM_ALIGN_RIGHT) {
            x = item->textRect.x + item->textRect.w - DC->textWidth(buff, item->font, item->textscale, 0);
        } else {
            x = item->textRect.x;
        }
        DC->drawText(x, y, item->font, item->textscale, color, buff, 0, 0, item->textStyle);
        y += height + 5;
        start += p - start + 1;
        p = strchr(p + 1, '\r');
    }
    if (item->textalignment == ITEM_ALIGN_CENTER) {
        x = item->textRect.x + (item->textRect.w - DC->textWidth(start, item->font, item->textscale, 0)) * 0.5f;
    } else if (item->textalignment == ITEM_ALIGN_RIGHT) {
        x = item->textRect.x + item->textRect.w - DC->textWidth(start, item->font, item->textscale, 0);
    } else {
        x = item->textRect.x;
    }
    DC->drawText(x, y, item->font, item->textscale, color, start, 0, 0, item->textStyle);
}
