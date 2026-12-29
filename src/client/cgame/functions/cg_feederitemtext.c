/* CG_FeederItemText: retail cgame cg_main (split from recovered_small_accessors.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "client/menu/ui_display_context_types.h"

// 0x3002d500 / 0x3002d510: empty feeder providers.
// Source RVA: 0x3002d500
const char *CG_FeederItemText(float feederID, int32_t index,
                              int32_t column, int32_t *handleOut)
{
    /* Retail 0x3002d500 leaves *handleOut untouched. */
    (void)feederID; (void)index; (void)column; (void)handleOut;
    /* 0x3002d500 returns the shared .rdata object at 0x30074a0c, not an
     * arbitrary equal-content literal. */
    return g_str_empty;
}

// Source RVA: 0x3002d510
int32_t CG_FeederItemImage(float feederID, int32_t index)
{
    (void)feederID; (void)index;
    return 0;
}
