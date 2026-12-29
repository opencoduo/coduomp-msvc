/* CG_TransitionEntity: retail cgame cg_snapshot (split from recovered_small_dispatch_helpers.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include <string.h>

void CG_TransitionEntity(centity_t *cent) /* 0x3003c9a0 */
{
    cent->currentState = cent->nextState;
    cent->currentValid = 1;
    CG_CheckEvents(cent);
}
