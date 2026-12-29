/* Retail cgame unit before bg_animation: Q_rsqrt and BG_SinCos form one object
 * (ui links ten objects only with them together). */
/* Shared math and qcommon files include their retail-order pieces in place
 * unless the unit includes them itself. */
#define Q_UNIT_PIECES
#include "math/q_rsqrt.c"
#include "math/bg_sincos.c"
