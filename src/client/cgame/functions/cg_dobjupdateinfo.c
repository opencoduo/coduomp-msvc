/* CG_DObjUpdateInfo: retail cgame cg_ents (split from recovered_dobj_effect_state_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* 0x3001fb80. The Mac cgame names it CG_DObjUpdateInfo (called by
 * CG_AddPacketEntities for each animated entity); every Windows site inlines
 * it and /OPT:NOREF keeps this body. 0x3001fb81: FILD cg.frametime;
 * FMUL 0.001f; the float is pushed after the DObj. */
void CG_DObjUpdateInfo(DObj *obj)
{
    trap_DObjUpdateInfo(obj, cg.frametime * 0.001f);
}
