#ifndef PLATFORM_GAMMA_C_DECLS
#define PLATFORM_GAMMA_C_DECLS
#include "backend.h"

#include "platform_gamma.h"
#include "renderer_cvars.h"
#include "wgl_debug.h"


#include <stdint.h>
#include <string.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#define WINDOW_CLASS_NAME "CoD:United Offensive Multiplayer"

enum {
    GLIMP_GAMMA_CHANNEL_COUNT = 3,
    GLIMP_GAMMA_ENTRY_COUNT = 256,
    GLIMP_W2K_CLAMP_ENTRY_COUNT = 128,
    GLIMP_W2K_CLAMP_BASE = 128,
    GLIMP_W2K_MAXIMUM_RAMP_VALUE = 254,
    RESTORE_GAMMA_WINDOW_CAPACITY = 5
};

#endif /* PLATFORM_GAMMA_C_DECLS */

#if !defined(PLATFORM_GAMMA_C_PIECE) || PLATFORM_GAMMA_C_PIECE == 1


/* The callback appends only to these original objects at 0x005d06c8 and
 * 0x005d06cc; no other instruction in the executable uses either object. The next
 * original object starts at 0x005d06e0, proving the five-HWND capacity. Retail
 * keeps both in the gamma unit's name-hashed static region (.bss region 1), so
 * they are file statics, as in the modules' copy of this callback. The original names are
 * unknown: `restoreWindows` is the modules' order-chosen spelling, whose c1 key (593) sorts after
 * restoreGammaWindowCount's (236) as retail's addresses require. */
static int32_t restoreGammaWindowCount;
static HWND restoreWindows[RESTORE_GAMMA_WINDOW_CAPACITY];

/* Source: CoDUOMP.exe 0x00401000..0x004010aa.
 * Provisional role name: EnumThreadWindows callback used only by
 * RestoreSystemGammas. An empty window title follows the original matching
 * path; a nonempty title must exactly match all 33 bytes including the NUL. */
BOOL CALLBACK RestoreGammaWindowState(HWND window, LPARAM context)
{
    char title[MAX_STRING_CHARS];
    LONG style;
    LONG extendedStyle;
    (void)context;

    if (GetWindowTextA(window, title, sizeof(title)) != 0 &&
        strcmp(title, WINDOW_CLASS_NAME) != 0) {
        return TRUE;
    }

    style = GetWindowLongA(window, GWL_STYLE);
    extendedStyle = GetWindowLongA(window, GWL_EXSTYLE);
    if ((style & WS_VISIBLE) != 0) {
        /* Retail 0x00401061..0x0040107e appends without a capacity check. */
        restoreWindows[restoreGammaWindowCount] = window;
        ++restoreGammaWindowCount;
        style &= ~WS_VISIBLE;
        SetWindowLongA(window, GWL_STYLE, style);
        extendedStyle &= ~WS_EX_TOPMOST;
        SetWindowLongA(window, GWL_EXSTYLE, extendedStyle);
    }
    return TRUE;
}


/* Source: CoDUOMP.exe 0x004010b0..0x00401145.
 * Name: exact same-module Mac symbol RestoreSystemGammas. The Windows body
 * resets the display mode, normalizes matching thread-window styles through
 * its callback, then installs an exact 0x0000,0x0101,...,0xffff linear ramp
 * on the desktop device context. */
void RestoreSystemGammas(void)
{
    uint16_t linearRamp
        [GLIMP_GAMMA_CHANNEL_COUNT][GLIMP_GAMMA_ENTRY_COUNT];
    HWND desktopWindow;
    HDC desktopDeviceContext;
    uint16_t entry;

    ChangeDisplaySettingsA(NULL, 0);
    EnumThreadWindows(GetCurrentThreadId(),
                      RestoreGammaWindowState, 0);

    desktopWindow = GetDesktopWindow();
    desktopDeviceContext = GetDC(desktopWindow);
    for (entry = 0; entry < GLIMP_GAMMA_ENTRY_COUNT; ++entry) {
        linearRamp[0][entry] = entry * 257;
        linearRamp[1][entry] = entry * 257;
        linearRamp[2][entry] = entry * 257;
    }
    SetDeviceGammaRamp(desktopDeviceContext, linearRamp);
    ReleaseDC(desktopWindow, desktopDeviceContext);
}
#endif

#if !defined(PLATFORM_GAMMA_C_PIECE) || PLATFORM_GAMMA_C_PIECE == 2
/* Quake 3 win_gamma.c `static unsigned short s_oldHardwareGamma[3][256];`: gl_gamma's only region-1 object,
 * 0x0389f6e0..0x0389fcdf, the last object of region 1. GLimp_InitGamma captures the desktop
 * device's ramp here so the platform shutdown path can restore it. */
static uint16_t s_oldHardwareGamma[GLIMP_GAMMA_CHANNEL_COUNT][GLIMP_GAMMA_ENTRY_COUNT];

/* Source: CoDUOMP.exe 0x00523c80..0x00523d65.
 * Name and no-argument source boundary: exact same-module Mac symbol
 * GLimp_InitGamma. The PE imports prove the GetDesktopWindow/GetDC,
 * GetDeviceGammaRamp, and ReleaseDC sequence. */
void GLimp_InitGamma(void)
{
    HDC hDC;

    glConfig.deviceSupportsGamma = qfalse;

    if (!r_ignorehwgamma->integer) {
        hDC = GetDC(GetDesktopWindow());
        glConfig.deviceSupportsGamma = GetDeviceGammaRamp(hDC, s_oldHardwareGamma);
        ReleaseDC(GetDesktopWindow(), hDC);

        if (glConfig.deviceSupportsGamma) {
            /*
             * do a sanity check on the gamma values
             */
            if ((HIBYTE(s_oldHardwareGamma[0][255]) <= HIBYTE(s_oldHardwareGamma[0][0])) ||
                (HIBYTE(s_oldHardwareGamma[1][255]) <= HIBYTE(s_oldHardwareGamma[1][0])) ||
                (HIBYTE(s_oldHardwareGamma[2][255]) <= HIBYTE(s_oldHardwareGamma[2][0]))) {
                glConfig.deviceSupportsGamma = qfalse;
                ri.Printf(R_PRINT_WARNING, "WARNING: device has broken gamma support, generated gamma.dat\n");
            }

            /*
             * make sure that we didn't have a prior crash in the game, and if
             * so we need to restore the gamma values to at least a linear value
             */
            if ((HIBYTE(s_oldHardwareGamma[0][181]) == 255)) {
                int g;

                ri.Printf(R_PRINT_WARNING, "WARNING: suspicious gamma tables, using linear ramp for restoration\n");

                for (g = 0; g < 255; g++) {
                    s_oldHardwareGamma[0][g] = g << 8;
                    s_oldHardwareGamma[1][g] = g << 8;
                    s_oldHardwareGamma[2][g] = g << 8;
                }
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x00523d70..0x0052401c.
 * Name and three 256-byte channel arguments: exact same-module Mac symbol
 * GLimp_SetGamma plus the R_SetColorMappings call at 0x0050a837. */
void GLimp_SetGamma(const uint8_t red[GLIMP_GAMMA_ENTRY_COUNT],
                    const uint8_t green[GLIMP_GAMMA_ENTRY_COUNT],
                    const uint8_t blue[GLIMP_GAMMA_ENTRY_COUNT])
{
    unsigned short table[GLIMP_GAMMA_CHANNEL_COUNT][GLIMP_GAMMA_ENTRY_COUNT];
    int i;
    int j;
    BOOL ret;
    OSVERSIONINFOA vinfo;

    if (!glConfig.deviceSupportsGamma || r_ignorehwgamma->integer ||
        !glw_state.hDC) {
        return;
    }

    for (i = 0; i < GLIMP_GAMMA_ENTRY_COUNT; i++) {
        table[0][i] = (((unsigned short)red[i]) << 8) | red[i];
        table[1][i] = (((unsigned short)green[i]) << 8) | green[i];
        table[2][i] = (((unsigned short)blue[i]) << 8) | blue[i];
    }

    /* Win2K puts this odd restriction on gamma ramps... */
    vinfo.dwOSVersionInfoSize = sizeof(vinfo);
    GetVersionExA(&vinfo);
    if (vinfo.dwMajorVersion == 5 &&
        vinfo.dwPlatformId == VER_PLATFORM_WIN32_NT) {
        Com_DPrintf("performing W2K gamma clamp.\n");
        for (j = 0; j < GLIMP_GAMMA_CHANNEL_COUNT; j++) {
            for (i = 0; i < GLIMP_W2K_CLAMP_ENTRY_COUNT; i++) {
                if (table[j][i] > ((GLIMP_W2K_CLAMP_BASE + i) << 8))
                    table[j][i] = (GLIMP_W2K_CLAMP_BASE + i) << 8;
            }
            if (table[j][127] > GLIMP_W2K_MAXIMUM_RAMP_VALUE << 8)
                table[j][127] = GLIMP_W2K_MAXIMUM_RAMP_VALUE << 8;
        }
    } else {
        Com_DPrintf("skipping W2K gamma clamp.\n");
    }

    /* enforce constantly increasing */
    for (j = 0; j < GLIMP_GAMMA_CHANNEL_COUNT; j++) {
        for (i = 1; i < GLIMP_GAMMA_ENTRY_COUNT; i++) {
            if (table[j][i] < table[j][i - 1])
                table[j][i] = table[j][i - 1];
        }
    }

    ret = SetDeviceGammaRamp((HDC)glw_state.hDC, table);
    if (!ret)
        Com_Printf("SetDeviceGammaRamp failed.\n");
}


/* Source: CoDUOMP.exe 0x00524020..0x00524054.
 * Provisional role name: retained out-of-line body of the gamma restoration
 * helper inlined by the Windows compiler into GLimp_Shutdown at 0x004f6f51.
 * It restores the exact desktop ramp captured by GLimp_InitGamma. */
void GLimp_RestoreGamma(void)
{
    HWND desktopWindow;
    HDC desktopDeviceContext;

    if (glConfig.deviceSupportsGamma == qfalse)
        return;

    desktopWindow = GetDesktopWindow();
    desktopDeviceContext = GetDC(desktopWindow);
    SetDeviceGammaRamp(desktopDeviceContext, s_oldHardwareGamma);
    ReleaseDC(GetDesktopWindow(), desktopDeviceContext);
}
#endif
