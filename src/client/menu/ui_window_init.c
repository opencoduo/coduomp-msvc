/* Window_Init: retail cgame ui_shared (split from ui_runtime.c). */
#include "ui_runtime.h"
#include "ui_memory.h"
#include "ui_parse.h"


#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern displayContextDef_t *DC;

void Window_Init(windowDef_t *window)
{
    memset(window, 0, sizeof(*window));
    window->borderSize = 1.0f;
    window->foreColor[3] = 1.0f;
    window->foreColor[2] = 1.0f;
    window->foreColor[1] = 1.0f;
    window->foreColor[0] = 1.0f;
    window->cinematic = -1;
}

/*
 * This foundation cluster is retained independently in both authoritative
 * Windows client modules.  After rebasing image-local globals, strings, and
 * calls, the paired bodies have identical instruction flow and field access:
 *
 *                              cgame       UI
 * Fade                         0x30050a60  0x40012580
 * Window_Init                  0x30050a30  0x40012550
 * Rect_ContainsPoint           0x30051130  0x40012c50
 * IsVisible                    0x30051110  0x40012c30
 * Item_GetListBoxDef           0x30052aa0  0x400145f0
 * Item_IsEditFieldDef          0x30052ac0  0x40014610
 * Item_GetEditFieldDef         0x30052b00  0x40014650
 * Item_GetMultiDef             0x30052b40  0x40014690
 * Item_GetModelDef             0x30052b60  0x400146b0
 * Menu_Init                    0x30058750  0x4001a2c0
 * Item_Init                    0x300589c0  0x4001a530
 * Item_ValidateTypeData        0x30058d20  0x4001a890
 *
 * The supporting Mac cgame and UI traceback tables independently retain all
 * of these exact source names.  In particular, IsVisible supersedes the
 * cgame reconstruction's local Window_IsVisible spelling.
 */

void Fade(int32_t *flags, float *alpha, float clamp, int32_t *nextTime,
          int32_t offsetTime, qboolean clearFlags, float fadeAmount,
          float fadeInAmount)
{
    /* Q3 ui_shared.c Fade with separate fade-in and fade-out steps. The
     * fade-out test compares against a double 0.0 (inlined copy at
     * 0x30057e93). */
    if (*flags & (WINDOW_FADINGOUT | WINDOW_FADINGIN)) {
        if (DC->realTime > *nextTime) {
            *nextTime = DC->realTime + offsetTime;
            if (*flags & WINDOW_FADINGOUT) {
                *alpha -= fadeAmount;
                if (clearFlags && *alpha <= 0.0) {
                    *flags &= ~(WINDOW_FADINGOUT | WINDOW_VISIBLE);
                }
            } else {
                *alpha += fadeInAmount;
                if (*alpha >= clamp) {
                    *alpha = clamp;
                    if (clearFlags) {
                        *flags &= ~WINDOW_FADINGIN;
                    }
                }
            }
        }
    }
}
