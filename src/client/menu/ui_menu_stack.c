#include "ui_runtime.h"

#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>

extern displayContextDef_t *DC;

void Window_CloseCinematic(windowDef_t *window)
{
    if (window->style == WINDOW_STYLE_CINEMATIC && window->cinematic >= 0) {
        DC->stopCinematic(window->cinematic);
        window->cinematic = -1;
    }
}

void Menu_CloseCinematics(menuDef_t *menu)
{
    if (menu) {
        int i;

        Window_CloseCinematic(&menu->window);
        for (i = 0; i < menu->itemCount; i++) {
            Window_CloseCinematic(&menu->items[i]->window);
            if (menu->items[i]->type == ITEM_TYPE_OWNERDRAW) {
                DC->stopCinematic(0 - menu->items[i]->window.ownerDraw);
            }
        }
    }
}

void Display_CloseCinematics(void)
{
    uint32_t indexBits = (uint32_t)openMenuCount - 1u;

    while ((int32_t)indexBits >= 0) {
        Menu_CloseCinematics(menuStack[indexBits]);
        indexBits -= 1u;
    }
}

void Menus_Open(menuDef_t *menu)
{
    int i;

    for (i = openMenuCount - 1; i >= 0; i--) {
        menuStack[i]->window.flags &= ~WINDOW_HASFOCUS;
    }

    Menus_AddToStack(menu);
    menu->window.flags |= (WINDOW_HASFOCUS | WINDOW_VISIBLE);
    if (menu->onOpen) {
        itemDef_t item;

        item.parent = menu;
        Item_RunScript(&item, menu->onOpen);
    }

    if (menu->soundName && *menu->soundName) {
        DC->startLocalSound(menu->soundName);
    }

    Display_CloseCinematics();
    Display_MouseMove(NULL, DC->cursorx, DC->cursory);
}

qboolean Menus_OpenByName(const char *name)
{
    menuDef_t *menu = Menus_FindByName(name);

    if (menu == NULL) {
        return qfalse;
    }
    Menus_Open(menu);
    return qtrue;
}

int32_t Menus_VisibleCount(void)
{
    int32_t remaining = menuCount;
    menuDef_t *menu = &Menus[0];
    uint32_t countBits = 0u;

    while (remaining > 0) {
        if ((menu->window.flags & WINDOW_MOUSE_ACTIVE) != 0) {
            countBits += 1u;
        }
        ++menu;
        remaining = (int32_t)((uint32_t)remaining - 1u);
    }
    return (int32_t)countBits;
}
