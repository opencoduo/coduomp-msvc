/* Retail ui win32 display translation unit (0x40001000..0x40001150). */
#include "win32_display.h"

/* Unit-local storage: retail .bss 0x40041800 and 0x40041804, as in
 * game. These declarations give the shared definitions in
 * win32_display.c internal linkage here; restoreWindows is the spelling that
 * reproduces retail's name-hashed .bss order. */
#define restoreGammaWindows restoreWindows
static int restoreGammaWindowCount;
static HWND restoreGammaWindows[4];

#include "platform/win32_display.c"
