// Source: uo_cgame_mp_x86.dll 0x3003b7e0..0x3003b871
//
// CG_DrawShellShockSavedScreenBlend — advance one timed 2D fade overlay for the current frame
// and, while it is visible, drive it through the engine via the CG_R_SAVE_SCREEN /
// CG_R_BLEND_SAVED_SCREEN syscall pair.
//
// Register-arg ABI (custom, proven from both call sites 0x3001c112 and 0x3001c46e,
// which set the registers from cg.snap-derived state and clean nothing on return):
//   EAX = startTime   (the overlay's start time, ms; 0 means "no overlay")
//   ECX = duration    (the overlay's total lifetime, ms)
//   ESI = overlay     (the shellshock_t element read for fadeInTime/targetLevel)
// SUB ESP,0x10 reserves a 16-byte scratch frame; the function cleans it (ADD ESP,0x10)
// and returns with a bare RET (no callee arg cleanup — the args are in registers).
//
// That is rejected — this function parses no menu item and writes
// no color; it computes a time-ramped level and issues the CG_R_SAVE_SCREEN/71 overlay pair.
// The engine trap names behind ids 70/71 are unproven (no cgame syscall-id table
// recovered), so the function and the traps are named by their proven role.
//
// The engine syscall pointer cgame_syscall is the .data slot 0x30085e9c that dllEntry
// (0x3003d470) fills at load time; CG_R_SAVE_SCREEN/71 route through it (see
// client_recovered.h). cg.time is 0x304831b0; cg.fadeOverlayActive is 0x3048bff8.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

qboolean CG_DrawShellShockSavedScreenBlend(shellshock_t *overlay, int32_t startTime,
                              int32_t duration)
{
    int32_t remaining;
    int32_t fadeTime;
    int32_t level;

    if (startTime && duration > 0) {
        remaining = startTime - cg.time + duration;
        if (remaining > 0) {
            /* Reading the level before the fade time keeps EDX free for it, so
             * LTCG passes the overlay in ESI (0x3001c10c, 0x3001c468). */
            level = overlay->screenBlendTime;
            fadeTime = overlay->screenBlendFadeTime;
            if (remaining < fadeTime) {
                /* The float ramp feeds the inlined bias-and-FISTP rounding helper. */
                level = Script_RoundToNearestInt((float)remaining / fadeTime * level);
            }

            if (cg.fadeOverlayActive) {
                trap_R_BlendSavedScreen(level);
            }
            trap_R_SaveScreen();
            cg.fadeOverlayActive = 1;
            return qtrue;
        }
    }

    cg.fadeOverlayActive = 0;
    return qfalse;
}

