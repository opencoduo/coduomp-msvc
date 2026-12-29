/* Menu_Init: retail cgame ui_shared (split from ui_runtime.c). */
#include "ui_runtime.h"
#include "ui_memory.h"
#include "ui_parse.h"


#include <stddef.h>
#include <stdint.h>
#include <string.h>

void Menu_Init(menuDef_t *menu, int32_t loadMode)
{
    displayContextDef_t *display;

    memset(menu, 0, sizeof(*menu));
    display = DC;
    menu->cursorItem = -1;
    menu->fadeAmount = display->menuFadeAmountOut;
    menu->fadeInAmount = display->menuFadeAmountIn;
    menu->fadeClamp = display->menuFadeClamp;
    menu->fadeCycle = display->menuFadeCycle;
    menu->loadMode = loadMode;

    /* Window_Init is inlined in both originals after the outer record clear. */
    Window_Init(&menu->window);
}
