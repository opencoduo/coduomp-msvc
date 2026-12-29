/* CG_ColorForTeam: retail cgame cg_drawtools (split from recovered_dobj_effect_state_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

const vec4_t *CG_ColorForTeam(int32_t team) /* 0x3001dc90 */
{
    switch (team) {
    case 1:
        return &cg_teamColorRed;
    case 2:
        return &cg_teamColorBlue;
    case 3:
        return &cg_teamColorSpectator;
    default:
        return &cg_teamColorOther;
    }
}
