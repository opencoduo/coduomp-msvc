/* Retail cgame gamma translation unit: the module units in retail address order. */
#include "client/cgame/globals.c"
#include "win32_display.h"

/* Unit-local storage: retail .bss 0x3008bf20 and 0x3008bf24, as in game. These declarations give the shared definitions in win32_display.c
 * internal linkage here; restoreWindows reproduces retail's name-hashed .bss
 * order. */
#define restoreGammaWindows restoreWindows
static int restoreGammaWindowCount;
static HWND restoreGammaWindows[4];

#include "platform/win32_display.c"
