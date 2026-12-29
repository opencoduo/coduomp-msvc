#include "bg_pmove.h"

/*
 * The Windows cgame/game helpers are instruction-identical:
 *
 *   uo_cgame_mp_x86.dll  0x3000e810..0x3000e831
 *   uo_game_mp_x86.dll   0x2000e5c0..0x2000e5e1
 *
 * They add the binary64 2^-30 tie-breaking bias to a binary32 input and use a
 * nearest-mode FISTP m32. The cgame also calls this original helper from its
 * shell-shock parameter loader, so it remains externally visible rather than
 * being reduced to a PM_StepSlideMove-local extraction.
 */
int32_t Script_RoundToNearestInt(float value)
{
    const double bias = 9.313225746154785e-10;
    int32_t result;

    __asm {
        fld value
        fadd bias
        fistp result
    }
    return result;
}

