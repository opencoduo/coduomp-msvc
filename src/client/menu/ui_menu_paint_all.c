// Sources: uo_cgame_mp_x86.dll 0x3005adc0..0x3005b0f6 and
//          uo_ui_mp_x86.dll    0x4001cae0..0x4001ce16.
//
// Q3 ui_shared.c Menu_PaintAll with UO's two passes: closed visible menus
// first, then the open-menu stack from its topmost full-screen menu up.
// Menus_MenuIsInStack and Menu_Paint are inlined in both images.

#include "ui_runtime.h"

#include "ui_menu_globals.h"

void Menu_PaintAll(void)
{
    int i, start;

    if (captureFunc) {
        captureFunc(captureData);
    }

    for (i = 0; i < Menu_Count(); i++) {
        if (!Menus_MenuIsInStack(&Menus[i])) {
            Menu_Paint(&Menus[i], qfalse);
        }
    }

    start = 0;
    for (i = openMenuCount - 1; i >= 0; i--) {
        if (menuStack[i]->fullScreen) {
            start = i;
            break;
        }
    }
    for (i = start; i < openMenuCount; i++) {
        Menu_Paint(menuStack[i], qfalse);
    }

    if (debugMode) {
        vec4_t v = {1, 1, 1, 1};
        DC->drawText(5, 25, 0, .5, v, va("fps: %f", DC->fps), 0, 0, 0);
    }
}
