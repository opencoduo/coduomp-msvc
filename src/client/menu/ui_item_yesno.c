#include "ui_runtime.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern displayContextDef_t *DC;

/*
 * The original Windows yes/no input and paint bodies are instruction twins:
 *
 *                                   cgame       UI
 * Item_YesNo_HandleKey              0x300539e0  0x40015540
 * Item_YesNo_Paint                  0x300563b0  0x40017f10
 */
qboolean Item_YesNo_HandleKey(itemDef_t *item, int32_t key)
{
    if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && item->window.flags & WINDOW_HASFOCUS && item->cvar) {
        if (key == K_MOUSE1 || key == K_ENTER || key == K_MOUSE2 || key == K_MOUSE3) {
            DC->setCVar(item->cvar, va("%i", !DC->getCVarValue(item->cvar)));
            return qtrue;
        }
    }
    return qfalse;
}
