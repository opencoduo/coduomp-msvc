/* GradientBar_Paint: retail cgame ui_shared (split from ui_window_paint.c). */
#include "ui_runtime.h"
#include "ui_menu_globals.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>

/*
 * The retained Windows cgame/UI bodies are instruction twins after rebasing
 * calls, globals, strings, and constants:
 *
 *                          cgame       UI
 * GradientBar_Paint        0x300509f0  0x40012510
 * Window_Paint             0x30050ad0  0x400125f0
 * Menu_Paint               0x30058bf0  0x4001a760
 *
 * The exact GradientBar_Paint name comes from both Mac client modules.  It
 * supersedes cgame's reconstruction-local CG_OwnerDraw_PaintAssetShader name;
 * the two PE32 helper bodies are byte-for-byte equivalent after relocating DC.
 */

void GradientBar_Paint(const rectDef_t *rect, const vec4_t color)
{
    // gradient bar takes two paints
    DC->setColor(color);
    DC->drawHandlePic(rect->x, rect->y, rect->w, rect->h, DC->gradientBar);
    DC->setColor(NULL);
}
