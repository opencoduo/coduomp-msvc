// Source: uo_cgame_mp_x86.dll 0x3001bbd0..0x3001bd1b

#include "../client_recovered.h"
#include "../globals.h"

/*
 * CG_DrawMatchTimeout (0x3001bbd0) — while a match timeout is pending, draws
 * the localized CGAME_PAUSED banner (with the remaining whole seconds unless
 * the timeout is active) and the timeout string, centered on the virtual
 * screen at scale 0.5 with text style 6.
 */

#define CG_TIMEOUT_SCALE 0.5f
#define CG_TIMEOUT_FONT 0
#define CG_TIMEOUT_STYLE 6
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

void CG_DrawMatchTimeout(void)
{
    vec4_t color;
    int seconds;
    const char *s;
    float x, y;

    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = 1.0f;
    if (!cgs.timeoutEndTime) {
        return;
    }

    seconds = (cgs.timeoutEndTime - trap_Milliseconds()) / 1000;
    if (seconds < 0) {
        seconds = 0;
    }
    if (cgs.timeoutActive) {
        s = va("%s\n%s", CG_SafeTranslateString("CGAME_PAUSED"), cgs.timeoutString);
    } else {
        s = va("%s: %i \n%s", CG_SafeTranslateString("CGAME_PAUSED"), seconds, cgs.timeoutString);
    }

    /* 0x3001bc8c: each measured extent is converted inside its centring
     * expression; a float width/height local moves the Paint argument stores. */
    x = (SCREEN_WIDTH - (float)trap_R_Text_Width(s, CG_TIMEOUT_FONT, CG_TIMEOUT_SCALE, 0)) / 2;
    y = (SCREEN_HEIGHT - (float)trap_R_Text_Height(CG_TIMEOUT_FONT, CG_TIMEOUT_SCALE)) / 2;
    trap_R_Text_Paint(x, y, CG_TIMEOUT_FONT, CG_TIMEOUT_SCALE, color, s, 0, 0, CG_TIMEOUT_STYLE);
}

