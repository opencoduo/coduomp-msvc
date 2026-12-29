/* UI_IsFullscreen: retail ui ui_main (split from ui_lifecycle.c). */
#include "../abi/ui_module_abi.h"
#include "ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40010410..0x40010444
// Windows inlines the reverse menu-stack scan and tests window flags 0x4 plus
// the menu +0xbc full-screen field; PPC retains Menus_AnyFullScreenVisible.
qboolean UI_IsFullscreen(void)
{
    return Menus_AnyFullScreenVisible();
}
