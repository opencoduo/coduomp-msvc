/* Menu_FindItemByName: retail cgame ui_shared (split from ui_menu_queries.c). */
#include "ui_runtime.h"

#include "qcommon/q_string.h"
#include "ui_menu_globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * The authoritative Windows cgame/UI pairs below are instruction-identical
 * after rebasing the image-local string and Q-string call addresses:
 *
 *                                   cgame       UI
 * Menu_ItemsMatchingGroup           0x30051180  0x40012ca0
 * Menu_GetMatchingItemByNumber      0x300512a0  0x40012dc0
 * Menu_FindItemByName               0x30051520  0x40013040
 * Menu_GetFocusedItem               0x300587d0  0x4001a340
 * Menus_MenuIsInStack               0x300518b0  0x400133d0
 * Menus_FindByName                  0x300518e0  0x40013400
 * Menu_GetFocused                   0x30058810  0x4001a380
 * Menus_AnyFullScreenVisible        0x30058980  0x4001a4f0
 * Menu_GetAtPoint                   0x3005b120  0x4001ce40
 *
 * Mac cgame and UI traceback tables independently retain the four menu-local
 * names plus Menus_MenuIsInStack, Menus_FindByName, and Menu_GetFocused; UI's
 * table also retains Menus_AnyFullScreenVisible.  The exact Windows pair and
 * the UI symbol resolve Menu_GetAtPoint.  The semantic menu/name argument order
 * follows those retained source interfaces; the cgame reconstruction's name-
 * first spelling merely exposed one compiler-selected register assignment as
 * source order.  The wildcard literals are at cgame 0x3007baa8 and UI
 * 0x4003568c.
 */

itemDef_t *Menu_FindItemByName(menuDef_t *menu, const char *p)
{
    int i;

    if (menu == NULL || p == NULL) {
        return NULL;
    }

    for (i = 0; i < menu->itemCount; i++) {
        if (Q_stricmp(p, menu->items[i]->window.name) == 0) {
            return menu->items[i];
        }
    }

    return NULL;
}
