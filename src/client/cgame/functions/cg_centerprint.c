/* CG_CenterPrint: retail cgame cg_draw (split from recovered_small_forwarders.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_CenterPrint(const char *text, float y, float charWidth) /* 0x30019190 */
{
    CG_PriorityCenterPrint(text, y, charWidth, 0);
}
