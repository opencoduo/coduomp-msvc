// Source: uo_cgame_mp_x86.dll 0x3003f390..0x3003f400

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * The test origin is a float VectorMA from the view origin along the forward
 * axis: each component is stored as soon as it is formed, and the print
 * arguments are the stored floats (the last one reused from the FPU).
 */
void CG_FxSetTestPosition(void)
{
    enum { FX_TEST_DISTANCE = 100 };

    cg.periodicEffectOrigin[0] = cg.refdef.vieworg[0] + cg.refdef.viewaxis[0][0] * FX_TEST_DISTANCE;
    cg.periodicEffectOrigin[1] = cg.refdef.vieworg[1] + cg.refdef.viewaxis[0][1] * FX_TEST_DISTANCE;
    cg.periodicEffectOrigin[2] = cg.refdef.vieworg[2] + cg.refdef.viewaxis[0][2] * FX_TEST_DISTANCE;

    Com_Printf("\n\nFX Testing position set to: (%f, %f, %f)\n\n",
               cg.periodicEffectOrigin[0], cg.periodicEffectOrigin[1], cg.periodicEffectOrigin[2]);
}
