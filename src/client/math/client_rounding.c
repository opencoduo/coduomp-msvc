#include "client_math.h"


#include <limits.h>
#include <math.h>
#include <stdint.h>

/*
 * The Windows cgame body at 0x3003b4b0 and UI body at 0x40011850 are
 * instruction-identical after rebasing.  Both load the binary64 constant
 * 0x3fdfffffff000000 into a local binary64 slot (FLD/FSTP QWORD; also where
 * CG_ShellShockCalcVibrate 0x3c630 inlines it), subtract it from the binary32
 * argument in x87, and use
 * the active round-to-nearest FISTP conversion without an intervening store.
 */
int32_t Script_BiasedRoundToInt(float value)
{
    const double bias = 0.499999999068677425384521484375;

    int32_t result;

    /* Masked x87 FISTP returns the signed indefinite value for NaN and
     * out-of-range inputs. */
    __asm {
        fld value
        fsub bias
        fistp result
    }
    return result;
}
