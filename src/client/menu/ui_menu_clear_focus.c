/* Menu_ClearFocus: retail cgame ui_shared (split from ui_focus.c). */
#include "ui_runtime.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * The authoritative Windows cgame/UI bodies are instruction-identical after
 * rebasing their module-local calls and display-context global:
 *
 *                              cgame       UI
 * Menu_ClearFocus              0x300510a0  0x40012bc0
 * Script_SetFocus              0x300521b0  0x40013d00
 * Item_SetFocus                0x30052920  0x40014470
 * Menu_GetItemUnderCursor      0x300533d0  0x40014f20
 * Item_SetMouseOver            0x30053440  0x40014f90
 * Item_MouseEnter              0x30053260  0x40014db0
 * Item_MouseLeave              0x30053390  0x40014ee0
 * Menu_SetPrevCursorItem       0x30054ac0  0x40016620
 * Menu_SetNextCursorItem       0x30054ba0  0x40016700
 * Menu_HandleMouseMove         0x30058a10  0x4001a580
 *
 * Both Mac modules retain Menu_ClearFocus and Item_SetMouseOver.  The latter
 * resolves cgame's reconstruction-local Window_SetFlag1 spelling: the original
 * interface takes an itemDef_t, whose leading window owns the +0x48 flag word.
 * The exact PE32 pair and UI interface resolve Menu_GetItemUnderCursor.
 */

itemDef_t *Menu_ClearFocus(menuDef_t *menu)
{
    int i;
    itemDef_t *ret = NULL;

    if (menu == NULL) {
        return NULL;
    }

    for (i = 0; i < menu->itemCount; i++) {
        if (menu->items[i]->window.flags & WINDOW_HASFOCUS) {
            ret = menu->items[i];
        }
        menu->items[i]->window.flags &= ~WINDOW_HASFOCUS;
        if (menu->items[i]->leaveFocus) {
            Item_RunScript(menu->items[i], menu->items[i]->leaveFocus);
        }
    }

    return ret;
}
