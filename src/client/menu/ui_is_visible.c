/* IsVisible: retail cgame ui_shared (split from ui_runtime.c). */
#include "ui_runtime.h"
#include "ui_memory.h"
#include "ui_parse.h"


#include <stddef.h>
#include <stdint.h>
#include <string.h>

qboolean IsVisible(int32_t flags)
{
    return (flags & WINDOW_VISIBLE) != 0 &&
           (flags & WINDOW_FADINGOUT) == 0;
}

qboolean Rect_ContainsPoint(const rectDef_t *rect, float x, float y)
{
    if (rect == NULL) {
        return qfalse;
    }

    /* Positive ordered comparisons preserve the originals' NaN rejection. */
    return (x >= rect->x && x <= rect->x + rect->w &&
            y >= rect->y && y <= rect->y + rect->h)
               ? qtrue
               : qfalse;
}
