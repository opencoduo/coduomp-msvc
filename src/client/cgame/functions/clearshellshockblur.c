/* CG_EndShellShockCamera: retail cgame cg_shellshock (split from recovered_small_math_state_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x3003c1b0
void CG_EndShellShockCamera(void)
{
    cg.shellshockScreenBlurX = 0.0f;
    cg.shellshockScreenBlurY = 0.0f;
}
