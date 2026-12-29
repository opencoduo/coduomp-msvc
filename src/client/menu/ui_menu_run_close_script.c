/* Menu_RunCloseScript: retail cgame ui_shared (split from ui_menu_stack.c). */
#include "ui_runtime.h"

#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>

/*
 * The authoritative Windows cgame/UI bodies in this menu-lifecycle cluster are
 * instruction-identical after rebasing image-local globals, strings, and calls:
 *
 *                                   cgame       UI
 * Menu_RunCloseScript               0x30051930  0x40013450
 * Menus_RemoveFromStack             0x300517e0  0x40013300
 * Menus_AddToStack                  0x30051830  0x40013350
 * Menus_Close                       0x30051970  0x40013490
 * Menus_CloseByName                 0x30051a10  0x40013530
 * Menus_CloseAll                    0x30051a30  0x40013550
 * Window_CloseCinematic             0x30054ca0  0x40016800
 * Menu_CloseCinematics              0x30054cd0  0x40016830
 * Display_CloseCinematics           0x30054d70  0x400168d0
 * Menus_Open                        0x30054da0  0x40016900
 * Menus_OpenByName                  0x30054e70  0x400169d0
 * Menus_VisibleCount                0x30054e90  0x400169f0
 *
 * The Mac cgame and UI traceback tables independently retain the canonical
 * source names for the shared cluster.  In particular, cgame's reconstructed
 * Menus_Activate spelling was wrong: both Mac modules name the exact stack
 * operation Menus_AddToStack.
 */

void Menu_RunCloseScript(menuDef_t *menu)
{
    if (menu && menu->window.flags & WINDOW_VISIBLE && menu->onClose) {
        itemDef_t item;

        item.parent = menu;
        Item_RunScript(&item, menu->onClose);
    }
}

void Menus_Close(menuDef_t *menu)
{
    Menu_RunCloseScript(menu);
    Menus_RemoveFromStack(menu);
    if (menu->window.flags & WINDOW_HASFOCUS && openMenuCount) {
        menuStack[openMenuCount - 1]->window.flags |= WINDOW_HASFOCUS;
    }
    menu->window.flags &= ~(WINDOW_VISIBLE | WINDOW_HASFOCUS);
}

void Menus_CloseByName(const char *name)
{
    menuDef_t *menu = Menus_FindByName(name);

    if (menu != NULL) {
        Menus_Close(menu);
    }
}

void Menus_CloseAll(void)
{
    int32_t index = 0;

    while (index < menuCount) {
        Menus_Close(&Menus[index]);
        ++index;
    }
}
