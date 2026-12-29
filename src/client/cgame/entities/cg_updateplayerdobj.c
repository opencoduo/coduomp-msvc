// Source: uo_cgame_mp_x86.dll 0x30034830..0x3003487f

#include "../client_recovered.h"
#include "../globals.h"

/* The Mac CG_UpdatePlayerDObj follows the corresponding valid-entity, DObj-handle,
 * and player-model update path, resolving the source name. */


void CG_UpdatePlayerDObj(centity_t *cent)
{
    entityState_t *es;

    if (!cent->currentValid)
        return;

    es = &cent->nextState;
    BG_UpdatePlayerDObj(trap_GetDObj(es->clientNum), es, &bgs.clientinfo[es->clientNum], cent->corpseTagState);
}
