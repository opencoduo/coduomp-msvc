/* ToWindowCoords: retail cgame ui_shared (split from ui_geometry.c). */
#include "ui_runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

void ToWindowCoords(float *x, float *y, const windowDef_t *window)
{
    if (window->border != 0) {
        *x += window->borderSize;
        *y += window->borderSize;
    }
    *x += window->rect.x;
    *y = window->rect.y + *y;
}

void Rect_ToWindowCoords(rectDef_t *rect, const windowDef_t *window)
{
    ToWindowCoords(&rect->x, &rect->y, window);
}
