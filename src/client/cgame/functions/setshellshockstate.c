/* SetShellshockState: retail cgame cg_shellshock (split from recovered_math_transform_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x3003c7a0
void SetShellshockState(shellshock_t *params,
                                     int32_t startTime, int32_t duration)
{
    cg.shellShockSwayParams = params;
    cg.shellShockSwayStartTime = startTime;
    cg.shellShockSwayDuration = duration;
}
