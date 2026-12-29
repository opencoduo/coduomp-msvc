/* CG_DrawSavedScreenBlend: retail cgame cg_draw (split from recovered_small_forwarders.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x3001c100
qboolean CG_DrawSavedScreenBlend(void)
{
    return CG_DrawShellShockSavedScreenBlend(cg.shellShockSwayParams,
                                cg.shellShockSwayStartTime,
                                cg.shellShockSwayDuration);
}
