#include "bg_pmove.h"

#include <stdint.h>
#include <string.h>

/*
 * Shared pmove scalar/state helpers.  Windows cgame and game bodies are
 * instruction-identical apart from relocations:
 *
 *   uo_cgame_mp_x86.dll  PM_FloatAbs         0x30008230
 *   uo_game_mp_x86.dll   PM_FloatAbs         0x20007fe0
 *   uo_cgame_mp_x86.dll  PM_FloatIsNegative 0x30008250
 *   uo_game_mp_x86.dll   PM_FloatIsNegative 0x20008000
 *   uo_cgame_mp_x86.dll  PM_FloatSign        0x30008260
 *   uo_game_mp_x86.dll   PM_FloatSign        0x20008010
 *
 * Linux game retains the canonical symbols at RVAs 0x0002e342,
 * 0x0002e381, and 0x0002e35b.  Its PM_GetEffectiveStance is at 0x000233e1;
 * the optimized Windows modules inline the same two field comparisons.
 */

/* Retail game and cgame keep this as their only abs body; their Q_fabs
 * callers inline it (the module units spell Q_fabs as PM_FloatAbs). The
 * pointer-cast form into a separate float is Q_fabs's: it gives the inlined
 * copy in CG_CalculateWeaponPosition retail's schedule. */
float PM_FloatAbs(float value)
{
    float tmp;
    *(int *)&tmp = *(int *)&value & 0x7FFFFFFF;
    return tmp;
}

int32_t PM_FloatIsNegative(float value)
{
    /* The Windows bodies test the stored binary32 sign bit. Linux RVA
     * 0x0002e381 instead compares with zero, but that differs only for
     * negative zero and negative NaNs. Those are not intentional pmove input
     * domains, so retain the main-platform Windows behavior for all builds. */
    return *(int32_t *)&value < 0;
}

int32_t PM_FloatSign(float value)
{
    return 1 - PM_FloatIsNegative(value) * 2;
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_effective_stance.c"
#endif

