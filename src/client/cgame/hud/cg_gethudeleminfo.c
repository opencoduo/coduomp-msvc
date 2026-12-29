#include "../client_recovered.h"
#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x30029c00..0x30029efa
//
// Build the 0x40-byte aligned HUD draw descriptor: select/format its strings,
// evaluate its animated value tracks and coordinates, and resolve packed RGBA
// fading. The register/stack ABI is described by the shared declaration.
// The Mac cgame symbol CG_GetHudElemInfo shares the four timer/string-formatting
// callees and performs the same descriptor-building role, resolving the name.

/* The evaluator declarations are centralized in client_recovered.h. The
 * coordinate evaluators receive this exact cgAlignedDrawItem; their original
 * owner+0x08/+0x0c reads are item->width/item->height. */

enum {
    HUD_FONT_SMALL = 0,
    HUD_FONT_BIG = 1,
    HUD_FONT_CONSOLE = 2
};

void CG_GetHudElemInfo(cgAlignedDrawItem *item, hudElem_t *elem, char *scratch, int32_t scratchLen)
{
    int fadeElapsed;
    float frac;

    switch (elem->font) {
    case HUD_FONT_SMALL:
        item->font = 0;
        item->fontScale = elem->fontScale * 0.25f;
        item->fontHeight = trap_R_Text_Height(item->font, item->fontScale);
        item->fontWidth = 0;
        break;
    case HUD_FONT_BIG:
        item->font = 4;
        item->fontScale = elem->fontScale * (1.0f / 3.0f);
        item->fontHeight = 16.0f;
        item->fontWidth = 16.0f;
        break;
    case HUD_FONT_CONSOLE:
        item->font = 5;
        item->fontScale = elem->fontScale * (1.0f / 3.0f);
        item->fontHeight = 16.0f;
        item->fontWidth = 8.0f;
        break;
    }

    if (elem->label) {
        item->label = (char *)CG_SafeTranslateHudElemString(elem->label);
    } else {
        item->label = (char *)"";
    }

    switch (elem->type) {
    case HE_TYPE_TEXT:
        if (elem->text) {
            item->text = (char *)CG_SafeTranslateHudElemString(elem->text);
            break;
        }
        item->text = (char *)"";
        break;
    case HE_TYPE_TIMER:
    case HE_TYPE_TIMER_UP:
        item->text = (char *)CG_HudElemTimerString(elem);
        break;
    case HE_TYPE_TENTHS_TIMER:
    case HE_TYPE_TENTHS_TIMER_UP:
        item->text = (char *)CG_HudElemTenthsTimerString(elem);
        break;
    case HE_TYPE_VALUE:
        item->text = va("%g", elem->value);
        break;
    default:
        item->text = (char *)"";
        break;
    }

    if (item->label[0] && item->text[0]) {
        CG_ConsolidateHudElemText(item, scratchLen, scratch);
    }
    if (item->label[0]) {
        item->labelWidth = CG_HudElemStringWidth(item->label, item);
    } else {
        item->labelWidth = 0;
    }
    if (item->text[0]) {
        item->textWidth = CG_HudElemStringWidth(item->text, item);
    } else {
        item->textWidth = 0;
    }

    item->width = CG_HudElemWidth(elem, item);
    item->height = CG_HudElemHeight(elem, item);
    item->x = CG_HudElemX(elem, item);
    item->y = CG_HudElemY(elem, item);

    if (elem->fadeTime > 0 && (fadeElapsed = cg.time - elem->fadeStartTime) < elem->fadeTime) {
        frac = (float)fadeElapsed / elem->fadeTime;
        item->color[0] = ((elem->color.components.red - elem->fromColor.components.red) * frac
                          + elem->fromColor.components.red) / 255.0f;
        item->color[1] = ((elem->color.components.green - elem->fromColor.components.green) * frac
                          + elem->fromColor.components.green) / 255.0f;
        item->color[2] = ((elem->color.components.blue - elem->fromColor.components.blue) * frac
                          + elem->fromColor.components.blue) / 255.0f;
        item->color[3] = ((elem->color.components.alpha - elem->fromColor.components.alpha) * frac
                          + elem->fromColor.components.alpha) / 255.0f;
    } else {
        item->color[0] = elem->color.components.red / 255.0f;
        item->color[1] = elem->color.components.green / 255.0f;
        item->color[2] = elem->color.components.blue / 255.0f;
        item->color[3] = elem->color.components.alpha / 255.0f;
    }
}
