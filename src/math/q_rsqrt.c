#include "q_math.h"

#define Q_RSQRT_MAGIC 0x5f3759df

/*
 * The four Windows Q_rsqrt bodies are instruction-identical except for the
 * relocated 0.5f and 1.5f addresses:
 *
 *   CoDUOMP.exe                 0x00431020
 *   uo_cgame_mp_x86.dll        0x30001150
 *   uo_ui_mp_x86.dll           0x40001150
 *   uo_game_mp_x86.dll         0x20001150
 *
 * They return the Newton result directly in x87 ST0 under the Windows PC=53
 * policy.  The two Linux bodies use the same bit seed and Newton graph, but
 * store the half-value and final estimate to binary32 under PC=64 before
 * reloading the return value (coduo_lnxded 0x080660af and
 * game.mp.uo.i386.so RVA 0x00039a6f).  The supporting PowerPC executable,
 * cgame, and game modules retain the canonical Q_rsqrt symbol.
 */
float Q_rsqrt(float value)
{
    long bits;
    float halfValue, estimate;
    const float threeHalves = 1.5f;

    halfValue = value * 0.5f;
    estimate = value;
    bits = *(long *)&estimate;
    bits = Q_RSQRT_MAGIC - (bits >> 1);
    estimate = *(float *)&bits;
    estimate = estimate * (threeHalves - halfValue * estimate * estimate);

    /* The i386 excess-precision return intentionally has no binary32 spill. */
    return estimate;
}
