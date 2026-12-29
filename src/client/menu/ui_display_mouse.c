// Sources: uo_cgame_mp_x86.dll 0x3005b1a0..0x3005b24c and
//          uo_ui_mp_x86.dll    0x4001cec0..0x4001cf6c
//
// Display_MouseMove — route cursor motion through the UI menu stack.

#include "ui_runtime.h"

#include "ui_menu_globals.h"

qboolean Display_MouseMove(menuDef_t *menu, int32_t x, int32_t y)
{
    int32_t i;

    if (menu == NULL) {
        menu = Menu_GetFocused();
        if (menu && (menu->window.flags & WINDOW_MODAL)) {
            Menu_HandleMouseMove(menu, x, y);
            return qtrue;
        }
        for (i = openMenuCount - 1; i >= 0; i--) {
            if (Menu_HandleMouseMove(menuStack[i], x, y)) {
                break;
            }
        }
    } else {
        menu->window.rect.x += x;
        menu->window.rect.y += y;
        Menu_UpdatePosition(menu);
    }
    return qtrue;
}
