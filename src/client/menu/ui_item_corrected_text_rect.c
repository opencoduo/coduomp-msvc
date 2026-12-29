/* Item_CorrectedTextRect: retail cgame ui_shared (split from ui_geometry.c). */
#include "ui_runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

rectDef_t *Item_CorrectedTextRect(itemDef_t *item)
{
    /* Each original module owns one 16-byte static scratch rectangle
     * (cgame 0x30133c18, UI 0x401c35e8). */
    static rectDef_t rect;

    memset(&rect, 0, sizeof(rectDef_t));
    if (item) {
        rect = item->textRect;
        if (rect.w) {
            rect.y -= rect.h;
        }
    }
    return &rect;
}
