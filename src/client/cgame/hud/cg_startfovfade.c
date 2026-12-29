// Source: uo_cgame_mp_x86.dll 0x3001ab50..0x3001ab81

#include "../client_recovered.h"
#include "../globals.h"

/*
 * CG_Fade (0x3001ab50) — RTCW CG_Fade: seed the cgs.scrFade alpha animator
 * that CG_DrawFlashFade (0x3001a7c0) advances, and snap the current alpha when
 * the fade has already ended. The Mac traceback names this body CG_Fade and
 * its callers pass (0, 0, 0, 255, cg.time - 10, 1): RTCW's (r, g, b, a,
 * time, duration). The colour is unused; LTCG passes time in ECX, duration
 * in EAX and a on the stack, and the callers evaluate time before pushing a
 * (CG_GetViewFov 0x300400ce, 0x300400fe).
 */
void CG_Fade(int r, int g, int b, int a, int time, int duration)
{
    cgs.scrFadeAlpha = (float)a / 255.0f;
    cgs.scrFadeStartTime = time;
    cgs.scrFadeDuration = duration;
    if (cgs.scrFadeStartTime + cgs.scrFadeDuration <= cg.time) {
        cgs.scrFadeAlphaCurrent = cgs.scrFadeAlpha;
    }
}
