// Source: uo_cgame_mp_x86.dll 0x3001d3a0..0x3001d6c6

#include "../client_recovered.h"
#include "../globals.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(fabs)

/*
 * CG_UpdateCompassOrientation (0x3001d3a0) — advance the angle of the time-animated
 * spinning HUD element (cg.hudSpinAngle, 0x3048b5cc) toward a target angle using a
 * critically-damped angular spring, integrated in fixed <= 5 ms substeps.
 * This function touches no
 * pmove/playerState/weapon state; it reads cg.time and HUD spin globals and writes
 * cg.hudSpinAngle. Role name CG_UpdateCompassOrientation (already in client_recovered.h).
 *
 * ABI (proven from this body, superseding the earlier caller-observed guess): NO
 * arguments. The sole caller CG_DrawPlayerCompass (0x3002f910) pre-stores four scaled
 * floats in the outgoing stack frame, but this function reads NONE of the incoming
 * argument slots — verified exhaustively: every [ESP + n] access resolves to one of
 * this function's own four locals (see the entry/prologue map below), never to the
 * caller args at entry+4/+8/+0xc. The return value in EAX is undefined and ignored.
 * Bare RET (no callee stack cleanup).
 *
 * Frame: SUB ESP,0x10 reserves four float locals; the function then PUSHes ESI/EBP/
 * EDI as saved registers around the AngleSubtract call. Mapping the reserved slots
 * to entry-relative offsets E-0x4, E-0x8, E-0xc, E-0x10:
 *   E-0x4  = `target`     : SHORT2ANGLE(ANGLE2SHORT(cg.refdefViewAngles[1] - baseTime))
 *   E-0x8  = `delta`      : signed shortest angle from current angle to `target`
 *   E-0xc  = `stepSec`    : substep length in seconds (step_ms / 1000)
 *   E-0x10 = `foldedDelta`: `delta` re-folded to (-180, 180] after each integration
 *
 * State globals (all exclusively owned by this function):
 *   cg.hudSpinAngle   (0x3048b5cc, float deg)  — output angle
 *   cg.hudSpinVel     (0x3048b5d0, float deg/s) — angular velocity being integrated
 *   cg_hudSpinPrevTime(0x30134ce0, int32 ms)    — cg.time of the previous advance
 * Inputs:
 *   cg.refdefViewAngles[1]  (0x30487acc, float deg) — animated source angle
 *   cg.hudSpinBaseTime  (0x3048b5c8, float)     — angle offset subtracted from it
 *   cg.time             (0x304831b0, ms)        — current client time
 */

/* .rdata float constants used by this function (dumped at the exact addresses). */
#define ANGLE2SHORT   (182.04445f)      /* 0x3007bd60 = 65536/360 */
#define SHORT2ANGLE   (0.0054931641f)   /* 0x3007bd5c = 360/65536 */
#define HUDSPIN_MAX_DELTA_MS (500.0f)   /* 0x3007beec: snap if elapsed > 500 ms */
#define MS_PER_SEC           (0.001f)   /* 0x3007bd94: ms -> seconds */
#define ANGLE_HALF           (180.0f)   /* 0x3007bd50 */
#define ANGLE_FULL           (360.0f)   /* 0x3007bd54 */
#define SETTLE_DELTA         (0.25)     /* 0x3007be30 (double): settle if |delta| < 0.25 */
#define SETTLE_VEL           (1.0)      /* 0x3007bcf8 (double): ... and |vel| < 1.0 */
#define MS_PER_SEC_INV       (1000.0f)  /* 0x3007be88: seconds -> ms (== step_ms) */
#define SPRING_DAMP          (2.0f)     /* FADD ST0,ST0 doubles the vel*sec term */
#define OVERSHOOT_DAMP       (3.5f)     /* 0x3007bef8: extra damping when vel and delta share sign */
#define HUDSPIN_VEL_MAX      (30000.0f) /* 0x3007bef4 / +0x46ea6000 */
#define HUDSPIN_VEL_MIN      (-30000.0f)/* 0x3007bef0 / +0xc6ea6000 */

void CG_UpdateCompassOrientation(void)
{
    float target;
    float delta;
    float sec;
    int32_t elapsed;
    int32_t ms;

    target = AngleNormalize360(cg.refdefViewAngles[1] - cg.hudSpinBaseTime);
    if (cg_hudSpinPrevTime > cg.time || cg.time - cg_hudSpinPrevTime > HUDSPIN_MAX_DELTA_MS) {
        cg_hudSpinPrevTime = cg.time;
        cg.hudSpinAngle = target;
        cg.hudSpinVel = 0.0f;
        return;
    }

    elapsed = cg.time - cg_hudSpinPrevTime;
    cg_hudSpinPrevTime = cg.time;
    delta = AngleSubtract(cg.hudSpinAngle, target);

    while (elapsed > 0) {
        if (elapsed > 5) {
            ms = 5;
            elapsed -= 5;
        } else {
            ms = elapsed;
            elapsed = 0;
        }
        sec = ms * MS_PER_SEC;

        if (fabs(delta) < SETTLE_DELTA && fabs(cg.hudSpinVel) < SETTLE_VEL) {
            cg.hudSpinVel = 0.0f;
            cg.hudSpinAngle = target;
            return;
        }

        delta = AngleNormalize180(cg.hudSpinVel * sec + delta);
        if (delta > 0.0f) {
            cg.hudSpinVel -= sec * MS_PER_SEC_INV;
        } else if (delta < 0.0f) {
            cg.hudSpinVel += sec * MS_PER_SEC_INV;
        }
        cg.hudSpinVel -= cg.hudSpinVel * sec * SPRING_DAMP;

        if (cg.hudSpinVel > 0.0f) {
            if (delta > 0.0f) {
                cg.hudSpinVel -= cg.hudSpinVel * sec * OVERSHOOT_DAMP;
            }
            cg.hudSpinVel -= sec;
            if (cg.hudSpinVel < 0.0f) {
                cg.hudSpinVel = 0.0f;
            }
        } else {
            if (delta < 0.0f) {
                cg.hudSpinVel -= cg.hudSpinVel * sec * OVERSHOOT_DAMP;
            }
            cg.hudSpinVel += sec;
            if (cg.hudSpinVel > 0.0f) {
                cg.hudSpinVel = 0.0f;
            }
        }

        if (cg.hudSpinVel > HUDSPIN_VEL_MAX) {
            cg.hudSpinVel = HUDSPIN_VEL_MAX;
        } else if (cg.hudSpinVel < HUDSPIN_VEL_MIN) {
            cg.hudSpinVel = HUDSPIN_VEL_MIN;
        }
    }

    cg.hudSpinAngle = AngleNormalize360(delta + target);
}
