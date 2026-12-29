/* CG_FloatSign: retail cgame cg_view (split from recovered_small_math_state_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x30042a10
int CG_FloatSign(float value)
{
    return 1 - 2 * (PASSFLOAT(value) < 0);
}
