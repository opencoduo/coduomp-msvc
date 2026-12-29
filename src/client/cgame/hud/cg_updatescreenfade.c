// Source: uo_cgame_mp_x86.dll 0x3001ab90..0x3001acb6
//
// CG_ScreenFade — RTCW cg_draw.c CG_DrawFlashFade: while a fade is active,
// fills the virtual screen with the lerp from the target color (color) toward
// the source color (fromColor) by the remaining time; once the end time is
// reached the drawn color settles on fromColor, and an invisible settled color
// ends the fade.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

#define CG_SCREEN_WIDTH 640
#define CG_SCREEN_HEIGHT 480

void CG_ScreenFade(void)
{
    int msec;
    int i;
    float t, invt;
    vec4_t color;

    if (!cg.screenFade.rate) {
        return;
    }

    msec = cg.screenFade.endTime - cg.time;
    if (msec <= 0) {
        cg.screenFade.color[0] = cg.screenFade.fromColor[0];
        cg.screenFade.color[1] = cg.screenFade.fromColor[1];
        cg.screenFade.color[2] = cg.screenFade.fromColor[2];
        cg.screenFade.color[3] = cg.screenFade.fromColor[3];

        if (!cg.screenFade.fromColor[3]) {
            cg.screenFade.rate = 0;
            return;
        }

        CG_FillRect(0, 0, CG_SCREEN_WIDTH, CG_SCREEN_HEIGHT, cg.screenFade.color);
    } else {
        t = (float)msec * cg.screenFade.rate;
        invt = 1.0f - t;

        for (i = 0; i < 4; i++) {
            color[i] = cg.screenFade.fromColor[i] * invt + cg.screenFade.color[i] * t;
        }

        if (color[3]) {
            CG_FillRect(0, 0, CG_SCREEN_WIDTH, CG_SCREEN_HEIGHT, color);
        }
    }
}
