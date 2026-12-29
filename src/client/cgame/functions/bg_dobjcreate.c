/* BG_DObjCreate: retail cgame bg_animation (split from recovered_small_forwarders.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x30004d80. The 16-bit model count is widened for trap 0xa7.
void BG_DObjCreate(DObjModel *models, uint16_t modelCount, XAnimTree *animTree, int entityNum)
{
    trap_DObjCreate(models, modelCount, animTree, entityNum);
}
