// Sources: uo_cgame_mp_x86.dll 0x3005b250..0x3005b2fe and
//          uo_ui_mp_x86.dll    0x4001cf70..0x4001d01e
//
// Display_CursorType — select the normal or resize cursor for the registered
// menu set.

#include "ui_runtime.h"

#include "ui_menu_globals.h"

uiCursorType_t Display_CursorType(int32_t x, int32_t y)
{
    int32_t i;

    for (i = 0; i < menuCount; i++) {
        rectDef_t r2;
        r2.x = Menus[i].window.rect.x - 3;
        r2.y = Menus[i].window.rect.y - 3;
        r2.w = r2.h = 7;
        if (Rect_ContainsPoint(&r2, x, y)) {
            return UI_CURSOR_SIZER;
        }
    }
    return UI_CURSOR_ARROW;
}
