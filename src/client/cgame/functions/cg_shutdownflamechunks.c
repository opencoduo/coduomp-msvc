/* CG_ShutdownFlameChunks: retail cgame cg_flamethrower (split from recovered_dobj_effect_state_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_ShutdownFlameChunks(void) /* 0x30027ab0 */
{
    (void)trap_Z_FreeInternal(cg_flameChunks);
    cg_flameChunks = 0;
}
