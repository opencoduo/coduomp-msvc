/* CG_GameTypeString: retail cgame cg_newdraw (split from recovered_small_forwarders.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x30031c40
const char *CG_GameTypeString(void)
{
    return cgs.gametype;
}
