#include "ui_runtime.h"

#include <math.h>

#define ITEM_ALIGN_CENTER 1
#define ITEM_ALIGN_RIGHT 2

/* Original instruction twins: uo_cgame_mp_x86.dll 0x30055ad0 and
 * uo_ui_mp_x86.dll 0x40017630. */
extern displayContextDef_t *DC;

void Item_Text_AutoWrapped_Paint(itemDef_t *item, const char *text, const vec4_t color)
{
    const char *p, *newLinePtr;
    char buff[1024];
    int height, len, textWidth, newLine, newLineWidth, maxWidth;
    float width, y;

    newLinePtr = NULL;

    height = DC->textHeight(item->font, item->textscale);
    textWidth = DC->textWidth(text, item->font, item->textscale, 0);
    width = textWidth;
    // spread the text evenly over the lines it needs
    if (width > item->window.rect.w) {
        maxWidth = width / (int)ceil(width / item->window.rect.w);
    } else {
        maxWidth = item->window.rect.w;
    }

    y = item->textaligny;
    len = 0;
    buff[0] = '\0';
    newLine = 0;
    newLineWidth = 0;
    p = text;
    while (p) {
        if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\0') {
            newLine = len;
            newLinePtr = p + 1;
            newLineWidth = textWidth;
        }
        textWidth = DC->textWidth(buff, item->font, item->textscale, 0);
        if ((newLine && textWidth > item->window.rect.w) || *p == '\n' || *p == '\0' || (*p == ' ' && textWidth > maxWidth)) {
            if (len) {
                if (item->textalignment == ITEM_ALIGN_CENTER) {
                    item->textRect.x = item->textalignx - newLineWidth / 2;
                } else if (item->textalignment == ITEM_ALIGN_RIGHT) {
                    item->textRect.x = item->textalignx - newLineWidth;
                } else {
                    item->textRect.x = item->textalignx;
                }
                item->textRect.y = y;
                /* the block-local pointers give retail's borderSize-first
                 * adds in the inlined ToWindowCoords (0x30055c84) */
                {
                    windowDef_t *w = &item->window;
                    rectDef_t *r = &item->textRect;
                    ToWindowCoords(&r->x, &r->y, w);
                }
                //
                buff[newLine] = '\0';
                DC->drawText(item->textRect.x, item->textRect.y, item->font, item->textscale, color, buff, 0, 0, item->textStyle);
            }
            if (*p == '\0') {
                break;
            }
            //
            y += height + 5;
            p = newLinePtr;
            len = 0;
            newLine = 0;
            newLineWidth = 0;
            continue;
        }
        buff[len++] = *p++;
        if (buff[len - 1] == '\r') {
            buff[len - 1] = ' ';
        }
        buff[len] = '\0';
    }
}
