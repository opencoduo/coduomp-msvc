#include "bg_animation.h"
#include "bg_animation_services.h"
#include "qcommon/q_bits.h"

#include <stddef.h>
#include <stdint.h>

/*
 * Mac cgame/game symbols retain the canonical BG_EvaluateConditions name. The
 * authoritative Windows bodies are instruction-identical at 0x30002ee0 and
 * 0x20002ec0; Linux game retains the same operation graph at RVA 0x0001be6c.
 */
qboolean BG_EvaluateConditions(clientInfo_t *clientInfo,
                               const bg_anim_script_t *script)
{
    int32_t index;
    const bg_anim_condition_t *condition = script->conditions;

    for (index = 0; index < script->conditionCount; ++index, ++condition) {
        const int32_t type = condition->type;

        switch (bgAnimConditionTypes[type].mode) {
        case ANIM_CONDMODE_BITMASK:
            if (((uint32_t)condition->value[0] &
                 clientInfo->conditionWords[type][0]) != 0 ||
                ((uint32_t)condition->value[1] &
                 clientInfo->conditionWords[type][1]) != 0) {
                continue;
            }
            return qfalse;
        case ANIM_CONDMODE_EQUAL:
            if (clientInfo->conditionWords[type][0] != (uint32_t)condition->value[0]) {
                return qfalse;
            }
            break;
        }
    }

    return qtrue;
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_animation_condition_values.c"
#endif

