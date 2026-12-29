// Source: uo_cgame_mp_x86.dll 0x30023c30..0x30023d44
//
// CG_FlameAdjustSpeed (0x30023c30) — advance one flame chunk one frame. Given the
// per-frame time delta `dt`, it accumulates the drift timer driftSpeed (+0x94),
// recomputes the size target startSpeedBits (+0x5c) from the chunk's sound/smoke
// rates, clamps the target to the 290.0 maximum, and finally writes the per-frame
// size-advance rate sizeRate (+0x64) either directly (fast path) or via
// CG_FlameGetSizeRate (0x30023b70) once the chunk's start delay has elapsed.
// `this` (the flame chunk) arrives in EAX; `dt` is one caller-cleaned float stack
// arg. No value is returned (POP ESI; RET / RET, no ST(0) result).
//
// The machine code proves it operates on a
// flameChunk_t: driftSpeed (+0x94), kind (+0x2c), deadFlag (+0xa0), smokeDensityRate
// (+0x60), soundAmpRate (+0xb8), startSpeedBits (+0x5c), sizeRate (+0x64), spawnTime
// (+0x48) and birthTime (+0xa4). Its sole caller is CG_MoveFlameChunk
// (0x30025faa), which passes the chunk in EAX and -x as dt, and it shares the flame
// clock cg_flameTime with the rest of the flame subsystem. The role name
// CG_FlameAdjustSpeed (per-frame chunk advance) is provisional-by-role.
//
// Float constants are dumped by exact .rdata address (see #defines); adjacent
// pool slots at 0x3007bce0..bcec are 1.0/2.0/0.5/0.0 respectively — this function
// uses 1.0 (bce0) and 0.0 (bcec) but never 2.0/0.5, so each load is taken from its
// own exact address rather than inferred from a neighbor.

#include "client/cgame/client_recovered.h"

// .rdata float pool @0x3007bce0: 1.0f/2.0f/0.5f/0.0f at bce0/bce4/bce8/bcec.
#define CG_FLAME_ONE   1.0f   /* 0x3007bce0 */
#define CG_FLAME_ZERO  0.0f   /* 0x3007bcec */

// Drift-timer floor: once the accumulated timer is nonzero it is held at no
// less than 30.0 (.rdata 0x3007becc == 30.0f, immediate 0x41f00000 == 30.0f).
#define CG_FLAME_TIMER_MIN 30.0f

// Size-target ceiling: 290.0 (.rdata 0x3007bebc == 290.0f, immediate
// 0x43910000 == 290.0f).
#define CG_FLAME_TARGET_MAX 290.0f

// Size-target base bias: 140.0 (.rdata 0x3007bec8 == 140.0f).
#define CG_FLAME_TARGET_BASE 140.0f

// soundAmpRate weighting for the target: rate*0.75 + 0.25 (0x3007be38 == 0.75f,
// 0x3007be58 == 0.25f).
#define CG_FLAME_SCALE_GAIN 0.75f
#define CG_FLAME_SCALE_BIAS 0.25f

// Timer normalization: driftSpeed * (1/900) then subtracted from 1.0
// (0x3007be00 == 0.0011111111f == 1/900).
#define CG_FLAME_TIMER_INV900 0.0011111111380159855f  /* 1/900 */

// Fast-path size rate coefficient: startSpeedBits * (1/1666)
// (0x3007bec4 == 0.00060024f == 1/1666).
#define CG_FLAME_RATE_INV1666 0.0006002400768920779f   /* 1/1666 */

// The flame-clock snapshot (int32 ms) is read via FILD at 0x30023d10. It is the
// shared global cg_flameTime (declared in globals.h, included via
// client_recovered.h), produced by the subsystem tick at 0x30023b0b / 0x30024105.

/* +0x5c is the float size target, as in CG_FlameGetSizeRate (0x23b70). */
#define CG_FLAME_SIZE_MAX(f) (*(float *)&(f)->startSpeedBits)

void CG_FlameAdjustSpeed(flameChunk_t *f, float dt)
{
    int32_t kind;

    if (f->driftSpeed == CG_FLAME_ZERO && dt == CG_FLAME_ZERO) {
        return;
    }

    f->driftSpeed += dt;
    if (f->driftSpeed != CG_FLAME_ZERO && f->driftSpeed < CG_FLAME_TIMER_MIN) {
        f->driftSpeed = CG_FLAME_TIMER_MIN;
    }

    kind = f->kind;
    if (kind < 2) {
        CG_FLAME_SIZE_MAX(f) = (CG_FLAME_TARGET_BASE - (f->deadFlag == 0 ? CG_FLAME_ONE : CG_FLAME_ZERO) * f->smokeDensityRate) * (f->soundAmpRate * CG_FLAME_SCALE_GAIN + CG_FLAME_SCALE_BIAS) + (CG_FLAME_ONE - f->driftSpeed * CG_FLAME_TIMER_INV900);
    }
    if (CG_FLAME_SIZE_MAX(f) > CG_FLAME_TARGET_MAX) {
        CG_FLAME_SIZE_MAX(f) = CG_FLAME_TARGET_MAX;
    }

    if (f->deadFlag == 0) {
        if (cg_flameTime - f->spawnTime < f->birthTime) {
            f->sizeRate = CG_FLAME_SIZE_MAX(f) * CG_FLAME_RATE_INV1666;
        } else if (kind == 0) {
            f->sizeRate = CG_FlameGetSizeRate(f);
        }
    }
}
