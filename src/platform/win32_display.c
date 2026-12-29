#include "win32_display.h"

#include <string.h>

#define RESTORE_GAME_WINDOW_TITLE "CoD:United Offensive Multiplayer"

enum {
    RESTORE_WINDOW_TITLE_CAPACITY = 1024,
    RESTORE_WINDOW_CAPACITY = 4,
    RESTORE_DISPLAY_DEFAULT = 0,
    RESTORE_WINDOW_CONTEXT_NONE = 0,
    RESTORE_GAMMA_CHANNELS = 3,
    RESTORE_GAMMA_ENTRIES = 256,
    RESTORE_GAMMA_BYTE_SCALE = 257
};

/* Game DLL 0x8d0a0 / 0x8d0a4. The following identified global at 0x8d0b4
 * bounds the window array at four entries. The original append is unchecked. */
int restoreGammaWindowCount;
HWND restoreGammaWindows[RESTORE_WINDOW_CAPACITY];

/* Win32 game RVA 0x1000. The maintained engine counterpart supplies this
 * provisional callback name. Empty titles and exact game titles both enter
 * the style path; visible windows are recorded before their styles change. */
BOOL __stdcall RestoreGammaWindowState(HWND window, LPARAM context)
{
    char title[RESTORE_WINDOW_TITLE_CAPACITY];
    LONG style;
    LONG extendedStyle;
    (void)context;

    if (GetWindowTextA(window, title, sizeof(title)) != 0 &&
        strcmp(title, RESTORE_GAME_WINDOW_TITLE) != 0) {
        return TRUE;
    }

    style = GetWindowLongA(window, GWL_STYLE);
    extendedStyle = GetWindowLongA(window, GWL_EXSTYLE);
    if ((style & WS_VISIBLE) != 0) {
        restoreGammaWindows[restoreGammaWindowCount++] = window;
        style &= ~WS_VISIBLE;
        SetWindowLongA(window, GWL_STYLE, style);
        extendedStyle &= ~WS_EX_TOPMOST;
        SetWindowLongA(window, GWL_EXSTYLE, extendedStyle);
    }
    return TRUE;
}

/* Win32 game RVA 0x10b0. The matching maintained engine function supplies
 * the name. This retained game body has no identified incoming reference. */
void RestoreSystemGammas(void)
{
    struct {
        WORD red[RESTORE_GAMMA_ENTRIES];
        WORD green[RESTORE_GAMMA_ENTRIES];
        WORD blue[RESTORE_GAMMA_ENTRIES];
    } linearRamp;
    HWND desktopWindow;
    HDC desktopDeviceContext;
    int entry;
    int value;

    ChangeDisplaySettingsA(NULL, RESTORE_DISPLAY_DEFAULT);
    EnumThreadWindows(GetCurrentThreadId(), RestoreGammaWindowState, RESTORE_WINDOW_CONTEXT_NONE);
    desktopWindow = GetDesktopWindow();
    desktopDeviceContext = GetDC(desktopWindow);
    /* The original loop advances a middle-channel pointer and stores the
     * other channels at fixed -256/+256 element offsets. */
    value = 0;
    for (entry = RESTORE_GAMMA_ENTRIES; entry != 0; --entry) {
        linearRamp.red[RESTORE_GAMMA_ENTRIES - entry] = (WORD)value;
        linearRamp.green[RESTORE_GAMMA_ENTRIES - entry] = (WORD)value;
        linearRamp.blue[RESTORE_GAMMA_ENTRIES - entry] = (WORD)value;
        value += RESTORE_GAMMA_BYTE_SCALE;
    }
    SetDeviceGammaRamp(desktopDeviceContext, &linearRamp);
    ReleaseDC(desktopWindow, desktopDeviceContext);
}
