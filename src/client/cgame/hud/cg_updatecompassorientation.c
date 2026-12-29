// Source: uo_cgame_mp_x86.dll 0x3001d6d0..0x3001d965

#include "../client_recovered.h"
#include "../globals.h"

#include <math.h>
#include <stdint.h>

/*
 * CG_UpdateCompPointerOrientation (0x3001d6d0) — advance the compass/objective-pointer
 * reference yaw (cg.compassRefYaw) toward the animated effect spin angle
 * (cg.refdefViewAngles[1]) using a critically-damped angular spring, integrated in
 * fixed <= 5 ms substeps. The velocity/angle twin of CG_UpdateCompassOrientation
 * (0x3001d3a0): same integrator shape, different tuning constants, plus a one-shot
 * initialization flag and a per-frame max chase-rate clamp of 10 deg.
 * This function touches no vehicle/client-push state; it reads cg.time and
 * compass-spin globals and writes cg.compassRefYaw. The Mac
 * CG_UpdateCompPointerOrientation has the corresponding angle-spring integration
 * call graph, resolving the source name.
 *
 * ABI (proven from this body): NO arguments, no return (bare RET). The stack frame
 * is just SUB ESP,0x8 for two float/int locals plus a saved ESI; no incoming
 * argument slot is ever read.
 *
 * Callees (all with existing client_recovered.h decls):
 *   AngleSubtract(a,b)              0x3004bd70 — signed shortest a-b in (-180,180]
 *   AngleNormalize180(x)    0x3004be60 — BAMS fold to (-180,180]
 *   AngleNormalize360(x)            0x3004be30 — SHORT2ANGLE(ANGLE2SHORT(x)&0xffff)
 *
 * State globals (all owned by this function):
 *   cg_hudCompassSpringyPointers.integer (0x30450fec, int)    — one-shot init flag
 *   cg_compassSpinPrevTime    (0x30134ce4, int ms)  — cg.time of prev advance
 *   cg.compassRefYaw          (0x3048b5d4, float deg)— output reference yaw
 *   cg.compassRefVel          (0x3048b5d8, float deg/s)— spring velocity
 * Inputs:
 *   cg.refdefViewAngles[1] (0x30487acc, float deg) — animated target angle
 *   cg.time            (0x304831b0, ms)        — current client time
 */

/* .rdata float/double constants used by this function (dumped at the exact
 * addresses via objdump -s -j .rdata). */
#define COMPASS_MAX_DELTA_MS (500.0f)   /* 0x3007beec: snap if elapsed > 500 ms */
#define COMPASS_MAX_STEP     (10.0)     /* 0x3007bd30 (double): cap chased error to 10 deg */
#define COMPASS_STEP_NEG     (-10.0f)   /* 0x3007bda0: clamped step, negative side */
#define COMPASS_STEP_POS     (10.0f)    /* 0x3007bda4: clamped step, positive side */
#define MS_PER_SEC           (0.001f)   /* 0x3007bd94: ms -> seconds */
#define SETTLE_DELTA         (0.5)      /* 0x3007bd28 (double): settle if |step| < 0.5 */
#define SETTLE_VEL           (2.0)      /* 0x3007bde8 (double): ... and |vel| < 2.0 */
#define SPRING_ACCEL         (1500.0f)  /* 0x3007bee8: velocity push per second */
#define SPRING_DAMP          (3.0f)     /* 0x3007be5c: base damping vel*(1 - 3*stepSec) */
#define OVERSHOOT_DAMP       (5.0f)     /* 0x3007bde0: extra damping when vel,step share sign */
#define BIAS_DAMP            (2.0f)     /* FADD ST0,ST0 doubles the stepSec bias term */
#define COMPASS_VEL_MAX      (2000.0f)  /* 0x3007bee4 / imm 0x44fa0000 */
#define COMPASS_VEL_MIN      (-2000.0f) /* 0x3007bee0 / imm 0xc4fa0000 */
#define FZERO                (0.0f)     /* 0x3007bcec */

void CG_UpdateCompPointerOrientation(void)
{
    float target;
    float delta;
    float sec;
    int32_t elapsed;
    int32_t ms;

    if (!cg_hudCompassSpringyPointers.integer) {
        cg.compassRefYaw = cg.refdefViewAngles[1];
        return;
    }

    if ((int32_t)cg_compassSpinPrevTime == cg.time) {
        return;
    }

    target = cg.refdefViewAngles[1];
    if ((int32_t)cg_compassSpinPrevTime > cg.time ||
        cg.time - (int32_t)cg_compassSpinPrevTime > COMPASS_MAX_DELTA_MS) {
        cg_compassSpinPrevTime = cg.time;
        cg.compassRefYaw = target;
        cg.compassRefVel = 0.0f;
        return;
    }

    elapsed = cg.time - (int32_t)cg_compassSpinPrevTime;
    cg_compassSpinPrevTime = cg.time;
    delta = AngleSubtract(cg.compassRefYaw, target);
    if (fabs(delta) > COMPASS_MAX_STEP) {
        /* 0x3001d754: the sign is read from the stored float bits. */
        union {
            float f;
            int32_t i;
        } bits;

        bits.f = delta;
        if (bits.i < 0) {
            delta = COMPASS_STEP_NEG;
        } else {
            delta = COMPASS_STEP_POS;
        }
    }

    while (elapsed > 0) {
        if (elapsed > 5) {
            ms = 5;
            elapsed -= 5;
        } else {
            ms = elapsed;
            elapsed = 0;
        }
        sec = ms * MS_PER_SEC;

        if (fabs(delta) < SETTLE_DELTA && fabs(cg.compassRefVel) < SETTLE_VEL) {
            cg.compassRefYaw = target;
            cg.compassRefVel = 0.0f;
            return;
        }

        delta = AngleNormalize180(cg.compassRefVel * sec + delta);
        if (delta > 0.0f) {
            cg.compassRefVel -= sec * SPRING_ACCEL;
        } else if (delta < 0.0f) {
            cg.compassRefVel += sec * SPRING_ACCEL;
        }
        cg.compassRefVel -= sec * cg.compassRefVel * SPRING_DAMP;

        if (cg.compassRefVel > 0.0f) {
            if (delta > 0.0f) {
                cg.compassRefVel -= sec * cg.compassRefVel * OVERSHOOT_DAMP;
            }
            cg.compassRefVel -= sec * BIAS_DAMP;
            if (cg.compassRefVel < 0.0f) {
                cg.compassRefVel = 0.0f;
            }
        } else {
            if (delta < 0.0f) {
                cg.compassRefVel -= sec * cg.compassRefVel * OVERSHOOT_DAMP;
            }
            cg.compassRefVel += sec * BIAS_DAMP;
            if (cg.compassRefVel > 0.0f) {
                cg.compassRefVel = 0.0f;
            }
        }

        if (cg.compassRefVel > COMPASS_VEL_MAX) {
            cg.compassRefVel = COMPASS_VEL_MAX;
        } else if (cg.compassRefVel < COMPASS_VEL_MIN) {
            cg.compassRefVel = COMPASS_VEL_MIN;
        }
    }

    cg.compassRefYaw = AngleNormalize360(delta + target);
}
