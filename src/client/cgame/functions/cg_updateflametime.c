/* CG_UpdateFlameTime: retail cgame cg_flamethrower (split from recovered_cgame_ui_state_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>

// Source RVA: 0x30023af0
void CG_UpdateFlameTime(void)
{
    /* FILD signed cg.time; FADD ST0,ST0; floor; _ftol2. */
    cg_flameTime = (int)floor(cg.time * 2.0);
}
