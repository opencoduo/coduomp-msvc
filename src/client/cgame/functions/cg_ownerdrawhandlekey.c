/* CG_OwnerDrawHandleKey: retail cgame cg_main (split from recovered_small_accessors.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "client/menu/ui_display_context_types.h"

// 0x3002d470: default owner-draw key handler never consumes a key.
qboolean CG_OwnerDrawHandleKey(int32_t ownerDraw, int32_t flags,
                               float *special, int32_t key)
{
    (void)ownerDraw; (void)flags; (void)special; (void)key;
    return 0;
}
