#include "ui_runtime.h"

enum {
    ITEM_ALIGN_CENTER = 1,
    ITEM_ALIGN_RIGHT = 2,
    /* centred like ITEM_ALIGN_CENTER, with the caller's text width counted
     * twice (retail 0x30055768) */
    ITEM_ALIGN_CENTER_WITH_VALUE = 3
};

/* Original instruction twins: uo_cgame_mp_x86.dll 0x30055630 and
 * uo_ui_mp_x86.dll 0x40017190. */
extern displayContextDef_t *DC;

void Item_SetTextExtents(itemDef_t *item, int *width, int *height, const char *text)
{
    const char *textPtr = (text) ? text : item->text;

    if (textPtr == NULL) {
        return;
    }

    *width = item->textRect.w;
    *height = item->textRect.h;

    // keeps us from computing the widths and heights more than once
    if (*width == 0 || ((item->type == ITEM_TYPE_OWNERDRAW || item->cvar) && item->textalignment == ITEM_ALIGN_CENTER) || item->textalignment == ITEM_ALIGN_CENTER_WITH_VALUE) {
        int originalWidth = DC->textWidth(textPtr, item->font, item->textscale, 0);

        if (item->type == ITEM_TYPE_OWNERDRAW && (item->textalignment == ITEM_ALIGN_CENTER || item->textalignment == ITEM_ALIGN_RIGHT)) {
            originalWidth += DC->ownerDrawWidth(item->window.ownerDraw, item->font, item->textscale);
        } else if ((item->type == ITEM_TYPE_EDITFIELD || item->type == ITEM_TYPE_NUMERICFIELD || item->type == ITEM_TYPE_UPREDITFIELD) && item->textalignment == ITEM_ALIGN_CENTER && item->cvar) {
            char buff[256];
            DC->getCVarString(item->cvar, buff, 256);
            originalWidth += DC->textWidth(buff, item->font, item->textscale, 0);
        } else if (item->textalignment == ITEM_ALIGN_CENTER_WITH_VALUE) {
            originalWidth += DC->textWidth(text, item->font, item->textscale, 0);
        }

        *width = DC->textWidth(textPtr, item->font, item->textscale, 0);
        *height = DC->textHeight(item->font, item->textscale);
        item->textRect.w = *width;
        item->textRect.h = *height;
        item->textRect.x = item->textalignx;
        item->textRect.y = item->textaligny;
        if (item->textalignment == ITEM_ALIGN_RIGHT) {
            item->textRect.x = item->textalignx - originalWidth;
        } else if (item->textalignment == ITEM_ALIGN_CENTER || item->textalignment == ITEM_ALIGN_CENTER_WITH_VALUE) {
            item->textRect.x = item->textalignx - originalWidth / 2;
        }

        ToWindowCoords(&item->textRect.x, &item->textRect.y, &item->window);
    }
}
