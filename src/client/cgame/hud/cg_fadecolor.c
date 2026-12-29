// Source: uo_cgame_mp_x86.dll 0x3001d200..0x3001d264
//
// CG_FadeColor(startMsec, totalMsec) — the shared Quake3/CoD "fade a HUD element
// out over time" helper. Returns a pointer to a static vec4_t RGBA color whose
// RGB is white and whose alpha ramps 1.0 -> 0.0 during the final CG_FADE_TIME
// (100) ms of the effect's life, or NULL when the effect has not started or has
// fully expired. See client_recovered.h for the full identity/ABI evidence.
//
// PM_AddTouchEnt is pmove touch-list bookkeeping (void,
// no x87); this reads cg.time (0x304831b0), does elapsed-time fade math, and
// returns a color pointer, matching the PPC CG_FadeColor and its many HUD/overlay
// callers. Corroborated by CG_CheckForCursorHints (0x3001a5b0), which latches
// (cg.time, duration) as this function's (startMsec, totalMsec).
//
// Register-argument ABI (custom regparm): EDX = startMsec, ECX = totalMsec
// (caller-set; e.g. 0x3001af46: MOV EDX,startMsec / MOV ECX,100). `RET` with no
// immediate. Modeled as two int parameters in source order.

#include <stddef.h>  /* NULL */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

vec_t *CG_FadeColor(int32_t startMsec, int32_t totalMsec)
{
    int32_t t;
    float frac;

    if (startMsec == 0) {
        return NULL;
    }

    t = cg.time - startMsec;
    if (t >= totalMsec) {
        return NULL;
    }

    // Fade only during the last CG_FADE_TIME ms; the fraction stays live in st0
    // and is discarded after the alpha store.
    if (totalMsec - t < CG_FADE_TIME) {
        frac = (totalMsec - t) * (1.0f / CG_FADE_TIME);
    } else {
        frac = 1.0f;
    }

    cg_fadeColor[0] = cg_fadeColor[1] = cg_fadeColor[2] = 1.0f;
    cg_fadeColor[3] = cg_hudAlpha.value * frac;
    return cg_fadeColor;
}
