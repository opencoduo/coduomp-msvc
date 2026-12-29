/* PM_GetEffectiveStance: the retail unit piece split from bg_pmove_helpers.c; bg_pmove_helpers.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include <stdint.h>
#include <string.h>

effectiveStance_t PM_GetEffectiveStance(const playerState_t *ps)
{
    if (ps->viewHeightTarget == (int32_t)ps->crouchViewHeight) {
        return EFFECTIVE_STANCE_CROUCH;
    }
    if (ps->viewHeightTarget == (int32_t)ps->proneViewHeight) {
        return EFFECTIVE_STANCE_PRONE;
    }
    return EFFECTIVE_STANCE_STAND;
}
