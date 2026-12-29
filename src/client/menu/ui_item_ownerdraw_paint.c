// Sources: uo_cgame_mp_x86.dll 0x30057e20..0x3005824f and
//          uo_ui_mp_x86.dll    0x40019990..0x40019dbf

#include "ui_runtime.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern displayContextDef_t *DC;

/*
 * Item_OwnerDraw_Paint — update and paint one owner-draw menu item (Q3
 * ui_shared.c shape; Fade is inlined at 0x30057e3d..0x30057ed3).
 * The
 * same-module PPC name bank corroborates Item_OwnerDraw_Paint. The item pointer
 * arrives in EDI and there are no stack arguments.
 */

enum {
    UI_PULSE_PERIOD_MS = 75,
    UI_BLINK_PERIOD_MS = 256,
    ITEM_TEXTSTYLE_PULSE = 1
};

void Item_OwnerDraw_Paint(itemDef_t *item)
{
    menuDef_t *parent;
    vec4_t color;
    vec4_t lowLight;

    if (item == NULL) {
        return;
    }
    if (!DC->ownerDrawItem) {
        return;
    }

    parent = (menuDef_t *)item->parent;
    Fade(&item->window.flags, &item->window.foreColor[3], parent->fadeClamp, &item->window.nextTime,
         parent->fadeCycle, qtrue, parent->fadeAmount, parent->fadeInAmount);
    memcpy(color, item->window.foreColor, sizeof(color));
    if (item->numColors > 0 && DC->ownerDrawValue) {
        int i;
        float f = DC->ownerDrawValue(item->window.ownerDraw, item->colorRangeType);

        for (i = 0; i < item->numColors; i++) {
            if (f >= item->colorRanges[i].low && f <= item->colorRanges[i].high) {
                memcpy(color, item->colorRanges[i].color, sizeof(color));
                break;
            }
        }
    }

    if (!(item->window.flags & WINDOW_NO_HUD_ALPHA)) {
        color[3] *= DC->getCVarValue("cg_hudAlpha");
    }

    if (item->window.flags & WINDOW_HASFOCUS) {
        lowLight[0] = parent->focusColor[0] * 0.8f;
        lowLight[1] = parent->focusColor[1] * 0.8f;
        lowLight[2] = parent->focusColor[2] * 0.8f;
        lowLight[3] = parent->focusColor[3] * 0.8f;
        LerpColor(parent->focusColor, lowLight, color, ((float)sin(DC->realTime / UI_PULSE_PERIOD_MS) + 1.0f) * 0.5f);
    } else if (item->textStyle == ITEM_TEXTSTYLE_PULSE && !((DC->realTime / UI_BLINK_PERIOD_MS) & 1)) {
        lowLight[0] = item->window.foreColor[0] * 0.8f;
        lowLight[1] = item->window.foreColor[1] * 0.8f;
        lowLight[2] = item->window.foreColor[2] * 0.8f;
        lowLight[3] = item->window.foreColor[3] * 0.8f;
        LerpColor(item->window.foreColor, lowLight, color, ((float)sin(DC->realTime / UI_PULSE_PERIOD_MS) + 1.0f) * 0.5f);
    }

    if ((item->cvarFlags & ITEM_CVAR_ENABLE_MASK) && !Item_EnableShowViaCvar(item, ITEM_CVAR_ENABLE)) {
        memcpy(color, parent->disableColor, sizeof(vec4_t));
    }

    if (item->text) {
        Item_Text_Paint(item);
        if (item->text[0]) {
            /* +8 aligns owner draws that have text combined with them. */
            DC->ownerDrawItem(item->textRect.x + item->textRect.w + 8, item->window.rect.y, item->window.rect.w,
                              item->window.rect.h, 0, item->textaligny, item->window.ownerDraw,
                              item->window.ownerDrawFlags, item->alignment, item->special, item->font,
                              item->textscale, color, item->window.background, item->textStyle);
        } else {
            DC->ownerDrawItem(item->textRect.x + item->textRect.w, item->window.rect.y, item->window.rect.w,
                              item->window.rect.h, 0, item->textaligny, item->window.ownerDraw,
                              item->window.ownerDrawFlags, item->alignment, item->special, item->font,
                              item->textscale, color, item->window.background, item->textStyle);
        }
    } else {
        DC->ownerDrawItem(item->window.rect.x, item->window.rect.y, item->window.rect.w, item->window.rect.h,
                          item->textalignx, item->textaligny, item->window.ownerDraw, item->window.ownerDrawFlags,
                          item->alignment, item->special, item->font, item->textscale, color,
                          item->window.background, item->textStyle);
    }
}
