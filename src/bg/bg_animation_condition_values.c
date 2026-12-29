/* BG_UpdateConditionValue, BG_GetConditionValue: the retail unit piece split from bg_animation_conditions.c; bg_animation_conditions.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_animation.h"
#include "bg_animation_services.h"
#include "qcommon/q_bits.h"

#include <stddef.h>
#include <stdint.h>

/* Windows cgame/game 0x30003490/0x20003470; Linux game RVA 0x0001c718. */
void BG_UpdateConditionValue(int32_t clientNum, int32_t conditionType,
                             int32_t value, qboolean checkConversion)
{
    if (checkConversion &&
        bgAnimConditionTypes[conditionType].mode == ANIM_CONDMODE_BITMASK) {
        bgs.clientinfo[clientNum].conditionWords[conditionType][0] = 0;
        bgs.clientinfo[clientNum].conditionWords[conditionType][1] = 0;
        Com_BitSet(bgs.clientinfo[clientNum].conditionWords[conditionType], value);
    } else {
        bgs.clientinfo[clientNum].conditionWords[conditionType][0] = (uint32_t)value;
    }
}

/* Windows cgame/game 0x30003500/0x200034e0; Linux game RVA 0x0001c7ce. */
int32_t BG_GetConditionValue(clientInfo_t *clientInfo,
                             int32_t conditionType,
                             qboolean convertBitset)
{
    int32_t value = clientInfo->conditionWords[conditionType][0];
    int32_t bit;

    if (convertBitset && bgAnimConditionTypes[conditionType].mode == ANIM_CONDMODE_BITMASK) {
        for (bit = 0; bit < sizeof(clientInfo->conditionWords[conditionType]) * 8; ++bit) {
            if (Com_BitCheck(clientInfo->conditionWords[conditionType], bit)) {
                return bit;
            }
        }
        return 0;
    }
    return value;
}
