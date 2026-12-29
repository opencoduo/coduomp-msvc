/* CG_AddCEntity: retail cgame cg_ents (split from recovered_tiny_routing_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

void CG_AddCEntity(centity_t *cent) /* 0x3001f6f0 */
{
    if (cent->currentState.eType < ET_EVENTS) {
        CG_CalcEntityLerpPositions(cent);
        CG_ProcessEntity(cent);
    }
}
