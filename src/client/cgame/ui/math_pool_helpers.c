// Complete UI/common leaves recovered from exact machine-code bodies.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x3001c490
void CG_AdjustFrom640(float *x, float *y, float *w, float *h)
{
    *x *= cgs.screenXScale;
    *y *= cgs.screenYScale;
    *w *= cgs.screenXScale;
    *h *= cgs.screenYScale;
}
