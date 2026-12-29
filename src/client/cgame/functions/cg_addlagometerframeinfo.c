/* CG_AddLagometerFrameInfo: retail cgame cg_draw (split from recovered_cgame_ui_state_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>

void CG_AddLagometerFrameInfo(void) /* 0x30018a10 */
{
    int offset;

    offset = cg.time - cg.latestSnapshotTime;
    lagometer.frameSamples[lagometer.frameCount & (LAG_SAMPLES - 1)] = offset;
    lagometer.frameCount++;
}
