// Source: uo_cgame_mp_x86.dll 0x3000a970..0x3000aa68
//
// PM_GetViewHeightLerp - return the [0,1] time fraction of the player's current
// viewheight (stance) transition. The Windows game body at 0x2000a730 is
// instruction-identical to this cgame body apart from relocations.
//
// Custom register ABI (proven by the entry: MOV ESI,EAX then ECX used directly,
// no stack args referenced, plain RET): EAX = fromViewheight, ECX = toViewheight;
// the result float is produced in ST0. The SUB ESP,8 / ADD ESP,8 frame holds two
// x87 spill dwords ([ESP+8] = duration, [ESP+0xc] = elapsed), not arguments, so
// the register inputs are modeled here as ordinary C parameters.
// It reads the playerState viewheight-
// lerp fields (viewHeightLerpTime +0xfc, viewHeightLerpTarget +0x100,
// viewHeightLerpDown +0x104) and the stance viewheights (proneViewHeight +0x574,
// crouchViewHeight +0x578, standViewHeight +0x57c) and returns a clamped
// (now - startTime) / durationMs fraction. Name adopted from the cgame_mp pmove
// viewheight cluster (PM_GetViewHeightLerp); both Mac modules retain that name.

#include "bg_pmove.h"


/* -1 sentinel meaning "this viewheight argument is unspecified" (CMP r,-1). */
enum {
    VIEWHEIGHT_NONE = -1
};

float PM_GetViewHeightLerp(int32_t fromViewheight, int32_t toViewheight)
{
    /* pm = [0x30539850], ps = [EDI] in the original cgame body. */

    /* EDX = ps->viewHeightLerpTime; if it is 0 there is no lerp in flight. */
    if (pm->ps->viewHeightLerpTime == 0) {        /* +0xfc; TEST EDX,EDX / JNZ */
        return 0.0f;                             /* FLD [0x3007bcec] == 0.0f */
    }

    /*
     * Gate at 0x3000a995..0x3000a9d3: decide whether the (from,to) viewheight
     * pair describes a recognized stance transition. A -1 in either argument
     * skips the check straight to the fraction computation. This mirrors the JZ/
     * JNZ structure exactly; the two "compute" exits fall through to the block at
     * 0x3000a9df, the "reject" exits return 0.0f.
     */
    if (fromViewheight == VIEWHEIGHT_NONE || toViewheight == VIEWHEIGHT_NONE ||
        (toViewheight == pm->ps->viewHeightLerpTarget &&
         (toViewheight != pm->ps->crouchViewHeight ||
          (fromViewheight == pm->ps->proneViewHeight && !pm->ps->viewHeightLerpDown) ||
          (fromViewheight == pm->ps->standViewHeight && pm->ps->viewHeightLerpDown)))) {

        /*
         * 0x3000a9df: select the transition duration from the from-stance recorded in
         * viewHeightLerpTarget (+0x100).
         */
        /* Linux RVA 0x27173 calls the shared duration helper; MSVC inlines it. */
        int32_t durationMs = PM_GetViewHeightLerpTime(pm->ps, pm->ps->viewHeightLerpTarget, pm->ps->viewHeightLerpDown);

        /*
         * 0x3000aa21: fraction = (move->command.commandTime - lerpStartTime) / durationMs.
         * ECX = [EDI+0x4] = move->command.commandTime; SUB ECX,EDX; FILD elapsed; FIDIV durationMs
         * (integer divisor loaded from the [ESP+8] slot).
         */
        int32_t elapsed = pm->command.commandTime - pm->ps->viewHeightLerpTime;
        /* FILD elapsed / FIDIV durationMs (integer divisor):
         * the quotient is never stored to a float slot before the clamp/return, so
         * the original compiler retains the float expression in x87 registers. */
        float frac = (float)elapsed / durationMs;

        /*
         * 0x3000aa32..: clamp to [0,1] with the x87 FCOM/FNSTSW/TEST-AH idioms.
         *   FCOM 0.0f; TEST AH,0x5; JP  -> frac < 0.0f returns 0.0f (the JP-not-taken
         *                                  path; frac == 0.0f and frac > 0.0f continue)
         *   FCOM 1.0f; TEST AH,0x41; JNZ -> frac > 1.0f returns 1.0f (the JNZ-not-taken
         *                                   path; frac <= 1.0f returns frac)
         * The two stages compose to an ordinary clamp01.
         */
        if (frac < 0.0f) {                            /* FLD [0x3007bcec] == 0.0f */
            frac = 0.0f;
        } else if (frac > 1.0f) {                     /* FLD [0x3007bce0] == 1.0f */
            frac = 1.0f;
        }
        return frac;
    }
    return 0.0f;
}
