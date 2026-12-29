#include "ui_runtime.h"
#include "ui_menu_globals.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>

enum {
    UI_CINEMATIC_UNINITIALIZED = -1,
    UI_CINEMATIC_FAILED = -2
};

void Window_Paint(windowDef_t *w, float fadeAmount, float fadeInAmount, float fadeClamp, float fadeCycle)
{
    vec4_t color;
    rectDef_t fillRect = w->rect;

    if (debugMode) {
        color[0] = color[1] = color[2] = color[3] = 1;
        DC->drawRect(w->rect.x, w->rect.y, w->rect.w, w->rect.h, 1, color);
    }

    if (w == NULL || (w->style == WINDOW_STYLE_EMPTY && w->border == WINDOW_BORDER_NONE)) {
        return;
    }

    if (w->border != WINDOW_BORDER_NONE) {
        fillRect.x += w->borderSize;
        fillRect.y += w->borderSize;
        fillRect.w -= w->borderSize + 1;
        fillRect.h -= w->borderSize + 1;
    }

    if (w->style == WINDOW_STYLE_FILLED) {
        // box, but possible a shader that needs filled
        if (w->background) {
            Fade(&w->flags, &w->backColor[3], fadeClamp, &w->nextTime, fadeCycle, qtrue, fadeAmount, fadeInAmount);
            DC->setColor(w->backColor);
            DC->drawHandlePic(fillRect.x, fillRect.y, fillRect.w, fillRect.h, w->background);
            DC->setColor(NULL);
        } else {
            DC->fillRect(fillRect.x, fillRect.y, fillRect.w, fillRect.h, w->backColor);
        }
    } else if (w->style == WINDOW_STYLE_GRADIENT) {
        GradientBar_Paint(&fillRect, w->backColor);
        // gradient bar
    } else if (w->style == WINDOW_STYLE_SHADER) {
        if (w->flags & WINDOW_FORECOLORSET) {
            DC->setColor(w->foreColor);
        }
        DC->drawHandlePic(fillRect.x, fillRect.y, fillRect.w, fillRect.h, w->background);
        DC->setColor(NULL);
    } else if (w->style == WINDOW_STYLE_TEAMCOLOR) {
        if (DC->getTeamColor) {
            DC->getTeamColor(color);
            DC->fillRect(fillRect.x, fillRect.y, fillRect.w, fillRect.h, color);
        }
    } else if (w->style == WINDOW_STYLE_CINEMATIC) {
        if (w->cinematic == UI_CINEMATIC_UNINITIALIZED) {
            w->cinematic = DC->playCinematic(w->cinematicName, fillRect.x, fillRect.y, fillRect.w, fillRect.h);
            if (w->cinematic == UI_CINEMATIC_UNINITIALIZED) {
                w->cinematic = UI_CINEMATIC_FAILED;
            }
        }
        if (w->cinematic >= 0) {
            DC->runCinematicFrame(w->cinematic);
            DC->drawCinematic(w->cinematic, fillRect.x, fillRect.y, fillRect.w, fillRect.h);
        }
    } else if (w->style == WINDOW_STYLE_SHADER_NO_TINT) {
        if (w->background) {
            if (w->flags & WINDOW_FORECOLORSET) {
                DC->setColor(w->foreColor);
            }
            DC->drawHandlePic(fillRect.x, fillRect.y, fillRect.w, fillRect.h, w->background);
            DC->setColor(NULL);
        }
    }

    if (w->border == WINDOW_BORDER_FULL) {
        // full
        // HACK HACK HACK
        if (w->style == WINDOW_STYLE_TEAMCOLOR) {
            if (color[0] > 0) {
                // red
                color[0] = 1;
                color[1] = color[2] = .5;
            } else {
                color[2] = 1;
                color[0] = color[1] = .5;
            }
            color[3] = 1;
            DC->drawRect(w->rect.x, w->rect.y, w->rect.w, w->rect.h, w->borderSize, color);
        } else {
            DC->drawRect(w->rect.x, w->rect.y, w->rect.w, w->rect.h, w->borderSize, w->borderColor);
        }
    } else if (w->border == WINDOW_BORDER_HORIZONTAL) {
        // top/bottom
        DC->setColor(w->borderColor);
        DC->drawTopBottom(w->rect.x, w->rect.y, w->rect.w, w->rect.h, w->borderSize);
        DC->setColor(NULL);
    } else if (w->border == WINDOW_BORDER_VERTICAL) {
        // left right
        DC->setColor(w->borderColor);
        DC->drawSides(w->rect.x, w->rect.y, w->rect.w, w->rect.h, w->borderSize);
        DC->setColor(NULL);
    } else if (w->border == WINDOW_BORDER_KCGRADIENT) {
        // this is just two gradient bars along each horz edge
        rectDef_t r = w->rect;
        r.h = w->borderSize;
        GradientBar_Paint(&r, w->borderColor);
        r.y = w->rect.y + w->rect.h - 1;
        GradientBar_Paint(&r, w->borderColor);
    }
}
