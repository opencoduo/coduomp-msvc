/* Retail game win32 display translation unit (0x20001000..0x20001150). */
#include "win32_display.h"

/* Unit-local storage: retail .bss 0x2008d0a0 and 0x2008d0a4. These
 * declarations give the shared definitions in win32_display.c internal
 * linkage here; the extent is its RESTORE_WINDOW_CAPACITY. The unit-local
 * spelling restoreWindows reproduces retail's name-hashed .bss order
 * (the original name is unknown). */
#define restoreGammaWindows restoreWindows
static int restoreGammaWindowCount;
static HWND restoreGammaWindows[4];

#include "platform/win32_display.c"
