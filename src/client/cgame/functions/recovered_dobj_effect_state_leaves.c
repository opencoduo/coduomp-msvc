// Complete DObj/effect/scoreboard leaves recovered from their exact instruction
// records. Address-shaped names remain where the original symbol is unproven.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x30016400
void CG_SetDObjInfo(int32_t entityNum, uint32_t key,
                    XModel *model)
{
    cg.dObjInfoKeys[entityNum] = key;
    cg.dObjInfoHandles[entityNum] = model;
}

// Source RVA: 0x30016410
qboolean CG_CheckDObjInfoMatches(int32_t entityNum, uint32_t key,
                                 const XModel *model)
{
    return cg.dObjInfoKeys[entityNum] == key &&
                   cg.dObjInfoHandles[entityNum] == model
               ? qtrue
               : qfalse;
}

// Source RVA: 0x30016440
void CG_SafeDObjFree(int32_t entityNum)
{
    trap_SafeDObjFree(entityNum, qtrue);
    CG_SetDObjInfo(entityNum, 0, NULL);
}
