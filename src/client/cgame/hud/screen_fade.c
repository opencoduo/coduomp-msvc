#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x3001a7c0..0x3001a8db
//
// CG_DrawFlashFade — advance the cgs.scrFade alpha toward its target by real
// elapsed milliseconds (only for a 1..499 ms step), snap it once the fade
// window has passed, and fill the virtual screen black at a positive alpha.
// The real-time stamp is cleared whenever no step was taken.

#define CG_SCREEN_FADE_MAX_STEP_MS 500
#define CG_SCREEN_WIDTH 640
#define CG_SCREEN_HEIGHT 480

void CG_DrawFlashFade(void)
{
    int time = 0;
    int msec;
    vec4_t color;

    if (cgs.scrFadeStartTime + cgs.scrFadeDuration < cg.time) {
        cgs.scrFadeAlphaCurrent = cgs.scrFadeAlpha;
    } else if (cgs.scrFadeAlphaCurrent != cgs.scrFadeAlpha) {
        time = trap_Milliseconds();
        msec = time - cg_screenFadeLastMs;
        if (msec < CG_SCREEN_FADE_MAX_STEP_MS && msec > 0) {
            if (cgs.scrFadeAlphaCurrent > cgs.scrFadeAlpha) {
                cgs.scrFadeAlphaCurrent -= (float)msec / cgs.scrFadeDuration;
                if (cgs.scrFadeAlphaCurrent < cgs.scrFadeAlpha) {
                    cgs.scrFadeAlphaCurrent = cgs.scrFadeAlpha;
                }
            } else {
                cgs.scrFadeAlphaCurrent += (float)msec / cgs.scrFadeDuration;
                if (cgs.scrFadeAlphaCurrent > cgs.scrFadeAlpha) {
                    cgs.scrFadeAlphaCurrent = cgs.scrFadeAlpha;
                }
            }
        }
    }
    cg_screenFadeLastMs = time;

    if (cgs.scrFadeAlphaCurrent > 0.0) {
        color[0] = color[1] = color[2] = 0;
        color[3] = cgs.scrFadeAlphaCurrent;
        CG_FillRect(0, 0, CG_SCREEN_WIDTH, CG_SCREEN_HEIGHT, color);
    }
}
