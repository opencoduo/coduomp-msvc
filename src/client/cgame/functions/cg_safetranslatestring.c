/* CG_SafeTranslateString: retail cgame cg_main (split from recovered_small_forwarders.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x3002d7f0
const char *CG_SafeTranslateString(const char *reference)
{
    /* EAX is the exact shared 0x30077b28 localization-domain object. */
    return CG_SafeTranslateString_Internal(reference, cg_localizationContext);
}
