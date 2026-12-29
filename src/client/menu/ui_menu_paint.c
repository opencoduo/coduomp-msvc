/* Menu_Paint: retail cgame ui_shared (split from ui_menu_paint_all.c). */

#include "ui_runtime.h"

#include "ui_menu_globals.h"

extern displayContextDef_t *DC;

void Menu_Paint(menuDef_t *menu, qboolean forcePaint)
{
    displayContextDef_t *display;
    int32_t index;

    if (menu == NULL) {
        return;
    }
    if (((uint32_t)menu->window.flags & WINDOW_VISIBLE) == 0u && !forcePaint) {
        return;
    }
    if (menu->window.ownerDrawFlags != 0) {
        int32_t ownerDrawFlags = menu->window.ownerDrawFlags;
        ui_ownerDrawVisible_t ownerDrawVisible;

        display = DC;
        ownerDrawVisible = display->ownerDrawVisible;
        if (ownerDrawVisible != NULL && !ownerDrawVisible(ownerDrawFlags)) {
            return;
        }
    }

    if (forcePaint) {
        menu->window.flags |= (int32_t)WINDOW_MOUSE_INTERACTIVE;
        Menus_AddToStack(menu);
    }
    if (menu->fullScreen != 0) {
        qhandle_t background = menu->window.background;

        display = DC;
        display->drawHandlePic(0.0f, 0.0f, 640.0f, 480.0f, background);
    }

    Window_Paint(&menu->window, menu->fadeAmount, menu->fadeInAmount,
                 menu->fadeClamp, (float)menu->fadeCycle);
    for (index = 0; index < menu->itemCount; ++index) {
        Item_Paint(menu->items[index]);
    }

    if (debugMode != 0) {
        vec4_t color;

        color[0] = color[2] = color[3] = 1;
        color[1] = 0;
        display = DC;
        display->drawRect(menu->window.rect.x, menu->window.rect.y,
                          menu->window.rect.w, menu->window.rect.h,
                          1.0f, color);
    }
}
