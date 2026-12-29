#include <math.h>
#include <float.h>
#include "bg_bob.h"

#include "bg_bob_binding.h"


#include <stdint.h>

#pragma intrinsic(sin)

#define BOB_CYCLE_MASK 255
#define BOB_CYCLE_DIVISOR 255.0f
#define BOB_PHASE_TWO_PI 6.2831855f
#define BOB_PHASE_HALF_PI 1.5707964f
#define BOB_HARMONIC_SCALE 0.2f
#define BOB_VERTICAL_SCALE 0.75f


/*
 * Complete BG bob-wave subsystem.  The Windows cgame/game bodies are
 * instruction-identical after relocating constants and cvar globals:
 *
 *   uo_cgame_mp_x86.dll  0x30014db0, 0x30014dd0, 0x30014e50
 *   uo_game_mp_x86.dll   0x20014cf0, 0x20014d10, 0x20014d90
 *
 * Linux game retains the same state tests and waveforms at RVAs 0x00037b2d,
 * 0x00037b7c, and 0x00037c5f.  Its original source/compiler boundary stores
 * the public results and intermediate sine terms as binary32, while Windows
 * returns live PC=53 x87 values.  Native float expressions and the compiler's
 * intrinsic math lowering produce those Windows evaluation boundaries.
 */


float BG_GetBobCycle(const playerState_t *ps)
{
    return (ps->bobCycle & BOB_CYCLE_MASK) / BOB_CYCLE_DIVISOR * BOB_PHASE_TWO_PI + BOB_PHASE_TWO_PI;
}

float BG_GetVerticalBobFactor(const playerState_t *ps, float phase, float amplitude, float maxAmplitude)
{
    float clampedAmplitude;

    if (ps->viewHeightTarget == ps->proneViewHeight) {
        clampedAmplitude = amplitude * BG_BOB_AMPLITUDE_PRONE;
    } else if (ps->viewHeightTarget == ps->crouchViewHeight) {
        clampedAmplitude = amplitude * BG_BOB_AMPLITUDE_DUCKED;
    } else {
        clampedAmplitude = amplitude * BG_BOB_AMPLITUDE_STANDING;
    }

    if (clampedAmplitude > maxAmplitude) {
        clampedAmplitude = maxAmplitude;
    }

    return ((float)sin((double)(phase * 4.0f + BOB_PHASE_HALF_PI)) * BOB_HARMONIC_SCALE +
            (float)sin((double)(phase * 2.0f))) * clampedAmplitude * BOB_VERTICAL_SCALE;
}

float BG_GetHorizontalBobFactor(const playerState_t *ps, float phase, float amplitude, float maxAmplitude)
{
    float clampedAmplitude;

    if (ps->viewHeightTarget == ps->proneViewHeight) {
        clampedAmplitude = amplitude * BG_BOB_AMPLITUDE_PRONE;
    } else if (ps->viewHeightTarget == ps->crouchViewHeight) {
        clampedAmplitude = amplitude * BG_BOB_AMPLITUDE_DUCKED;
    } else {
        clampedAmplitude = amplitude * BG_BOB_AMPLITUDE_STANDING;
    }

    if (clampedAmplitude > maxAmplitude) {
        clampedAmplitude = maxAmplitude;
    }
    return (float)sin((double)phase) * clampedAmplitude;
}


#undef BG_BOB_AMPLITUDE_STANDING
#undef BG_BOB_AMPLITUDE_DUCKED
#undef BG_BOB_AMPLITUDE_PRONE
