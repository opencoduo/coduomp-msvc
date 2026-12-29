#include "ui_runtime.h"

#include "qcommon/q_string.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern displayContextDef_t *DC;

void Com_Printf(const char *format, ...);

/*
 * Except for the explicitly marked compatibility behavior below, this complete
 * multi-item runtime is instruction-identical between the two original Windows
 * client modules after rebasing image-local strings, globals, and calls:
 *
 *                                   cgame       UI
 * Item_Multi_CountSettings          0x30053ac0  0x40015620
 * Item_Multi_FindCvarByValue        0x30053af0  0x40015650
 * Item_Multi_Setting                0x30053c00  0x40015760
 * Item_Multi_HandleKey              0x30053d10  0x40015870
 * Item_Multi_Paint                  0x30056560  0x400180c0
 */
int Item_Multi_CountSettings(itemDef_t *item)
{
    multiDef_t *multiPtr = Item_GetMultiDef(item);

    if (multiPtr == NULL) {
        return 0;
    }
    return multiPtr->count;
}

int32_t Item_Multi_FindCvarByValue(itemDef_t *item)
{
    char buff[1024];
    float value = 0;
    int i;
    multiDef_t *multiPtr = Item_GetMultiDef(item);

    if (multiPtr) {
        if (multiPtr->strDef) {
            DC->getCVarString(item->cvar, buff, sizeof(buff));
        } else {
            value = DC->getCVarValue(item->cvar);
        }
        for (i = 0; i < multiPtr->count; i++) {
            if (multiPtr->strDef) {
                if (Q_stricmp(buff, multiPtr->cvarStr[i]) == 0) {
                    return i;
                }
            } else {
                if (multiPtr->cvarValue[i] == value) {
                    return i;
                }
            }
        }
    }
    return 0;
}

const char *Item_Multi_Setting(itemDef_t *item)
{
    char buff[1024];
    float value = 0;
    int i;
    multiDef_t *multiPtr = Item_GetMultiDef(item);

    if (multiPtr) {
        if (multiPtr->strDef) {
            DC->getCVarString(item->cvar, buff, sizeof(buff));
        } else {
            value = DC->getCVarValue(item->cvar);
        }
        for (i = 0; i < multiPtr->count; i++) {
            if (multiPtr->strDef) {
                if (Q_stricmp(buff, multiPtr->cvarStr[i]) == 0) {
                    return multiPtr->cvarList[i];
                }
            } else {
                if (multiPtr->cvarValue[i] == value) {
                    return multiPtr->cvarList[i];
                }
            }
        }
    }
    return "";
}

qboolean Item_Multi_HandleKey(itemDef_t *item, int32_t key)
{
    multiDef_t *multiPtr = Item_GetMultiDef(item);

    if (multiPtr) {
        if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && item->window.flags & WINDOW_HASFOCUS && item->cvar) {
            if (key == K_MOUSE1 || key == K_ENTER || key == K_MOUSE2 || key == K_MOUSE3) {
                int current = Item_Multi_FindCvarByValue(item) + 1;
                int max = Item_Multi_CountSettings(item);

                if (current < 0 || current >= max) {
                    current = 0;
                }
                if (multiPtr->strDef) {
                    DC->setCVar(item->cvar, multiPtr->cvarStr[current]);
                } else {
                    float value = multiPtr->cvarValue[current];

                    if (((float)((int)value)) == value) {
                        DC->setCVar(item->cvar, va("%i", (int)value));
                    } else {
                        DC->setCVar(item->cvar, va("%f", value));
                    }
                }
                return qtrue;
            }
        }
    }
    return qfalse;
}
