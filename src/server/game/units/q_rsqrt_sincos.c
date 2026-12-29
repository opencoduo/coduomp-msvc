/* Retail game unit before bg_animation: Q_rsqrt and BG_SinCos form one object,
 * as in cgame and ui (string runs). Retail game keeps no Q_fabs body
 * (its one abs body is PM_FloatAbs, bg_pmove; Q_fabs callers inline it) and
 * emits CG_SinCos first in q_math. */
#define Q_UNIT_PIECES
#include "math/q_rsqrt.c"
#include "math/bg_sincos.c"
