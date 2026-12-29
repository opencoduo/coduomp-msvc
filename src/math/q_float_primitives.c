#include "q_math.h"
#include "q_shared_leaf_binding.h"


#include <math.h>
#include <stdint.h>
#include <string.h>


/*
 * The retained Windows Q_fabs bodies are instruction-identical apart from
 * their image addresses: CoDUOMP.exe 0x00425d50, uo_cgame_mp_x86.dll
 * 0x30008230, and uo_ui_mp_x86.dll 0x400060d0.  Clearing the binary32 sign bit
 * preserves every other bit, including a NaN payload.  The period
 * pointer-cast form into a separate float keeps the standalone bodies and
 * gives the inlined copy in CG_CalculateWeaponPosition (cgame 0x30045290)
 * retail's schedule; a memcpy or union form moves one store past the FMUL.
 */
#if Q_SHARED_LEAF_Q_FABS
float Q_fabs(float f)
{
    float tmp;
    *(int *)&tmp = *(int *)&f & 0x7FFFFFFF;
    return tmp;
}
#endif

#ifndef Q_UNIT_PIECES
#include "math/bg_sincos.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/cg_sincos.c"
#endif
