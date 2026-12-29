#include "ui_runtime.h"

#include <math.h>
#include <string.h>

#define ITEM_TEXTSTYLE_BLINK 1
#define PULSE_DIVISOR 75
#define BLINK_DIVISOR 256

/* Original instruction twins: uo_cgame_mp_x86.dll 0x30055890 and
 * uo_ui_mp_x86.dll 0x400173f0. */
extern displayContextDef_t *DC;

void Item_TextColor(itemDef_t *item, vec4_t newColor)
{
    vec4_t lowLight;
    menuDef_t *parent = item->parent;

    Fade(&item->window.flags, &item->window.foreColor[3], parent->fadeClamp, &item->window.nextTime, parent->fadeCycle, qtrue, parent->fadeAmount, parent->fadeInAmount);

    if (item->window.flags & WINDOW_HASFOCUS) {
        lowLight[0] = parent->focusColor[0] * 0.8f;
        lowLight[1] = parent->focusColor[1] * 0.8f;
        lowLight[2] = parent->focusColor[2] * 0.8f;
        lowLight[3] = parent->focusColor[3] * 0.8f;
        LerpColor(parent->focusColor, lowLight, newColor, ((float)sin(DC->realTime / PULSE_DIVISOR) + 1.0f) * 0.5f);
    } else if (item->textStyle == ITEM_TEXTSTYLE_BLINK && !((DC->realTime / BLINK_DIVISOR) & 1)) {
        lowLight[0] = item->window.foreColor[0] * 0.8f;
        lowLight[1] = item->window.foreColor[1] * 0.8f;
        lowLight[2] = item->window.foreColor[2] * 0.8f;
        lowLight[3] = item->window.foreColor[3] * 0.8f;
        LerpColor(item->window.foreColor, lowLight, newColor, ((float)sin(DC->realTime / PULSE_DIVISOR) + 1.0f) * 0.5f);
    } else {
        memcpy(newColor, &item->window.foreColor, sizeof(vec4_t));
    }

    // items can be enabled and disabled based on cvars
    if (item->enableCvar && *item->enableCvar && item->cvarTest && *item->cvarTest) {
        if (item->cvarFlags & (ITEM_CVAR_ENABLE | ITEM_CVAR_DISABLE) && !Item_EnableShowViaCvar(item, ITEM_CVAR_ENABLE)) {
            memcpy(newColor, &parent->disableColor, sizeof(vec4_t));
        }
    }
}
