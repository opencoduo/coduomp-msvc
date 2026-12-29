#include "ui_runtime.h"
#include "ui_menu_globals.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>

qboolean Menu_OverActiveItem(menuDef_t *menu, float x, float y);

/*
 * The authoritative Windows cgame/UI bodies are instruction twins after
 * rebasing their calls, globals, strings, and switch-table addresses:
 *
 *                          cgame       UI
 * Menus_HandleOOBClick     0x30054ec0  0x40016a20
 * Menu_HandleKey           0x300550a0  0x40016c00
 *
 * Each pair also has the same byte extent (0x155 and 0x440 respectively), and
 * the supporting Mac modules retain both exact source names.
 */

void Menus_HandleOOBClick(menuDef_t *menu, int32_t key, qboolean down)
{
    if (menu) {
        int i, j;

        /* basically the behaviour we are looking for is if there are windows in the stack.. see if
         * the cursor is within any of them.. if not close them otherwise activate them and pass the
         * key on.. force a mouse move to activate focus and script stuff */
        if (down && menu->window.flags & WINDOW_OOB_CLICK) {
            Menu_RunCloseScript(menu);
            menu->window.flags &= ~(WINDOW_HASFOCUS | WINDOW_VISIBLE);
        }

        for (i = openMenuCount - 1; i >= 0; i--) {
            if (Menu_OverActiveItem(menuStack[i], DC->cursorx, DC->cursory)) {
                for (j = openMenuCount - 1; j >= 0; j--) {
                    menuStack[j]->window.flags &= ~WINDOW_HASFOCUS;
                }
                menuStack[i]->window.flags |= (WINDOW_HASFOCUS | WINDOW_VISIBLE);
                Display_MouseMove(NULL, DC->cursorx, DC->cursory);
                Menu_HandleMouseMove(menuStack[i], DC->cursorx, DC->cursory);
                Menu_HandleKey(menuStack[i], key, down);
                break;
            }
        }

        if (Menus_VisibleCount() == 0) {
            if (DC->pause) {
                DC->pause(qfalse);
            }
        }
        Display_CloseCinematics();
    }
}
