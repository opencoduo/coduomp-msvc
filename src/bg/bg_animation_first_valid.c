#include "bg_animation.h"
#include "bg_animation_services.h"

#include <stddef.h>
#include <stdint.h>

/*
 * Mac symbols retain BG_FirstValidItem. Windows cgame/game bodies at
 * 0x30002f40/0x20002f20 and Linux game RVA 0x0001bf35 agree on signed count,
 * first-match order, and the unchecked client-info row selection.
 */
bg_anim_script_t *BG_FirstValidItem(int32_t clientNum,
                                    const bg_anim_script_list_t *scriptList)
{
    int32_t index;
    bg_anim_script_t *const *item = scriptList->scripts;

    for (index = 0; index < scriptList->count; ++index, ++item) {
        if (BG_EvaluateConditions(&bgs.clientinfo[clientNum], *item)) {
            return *item;
        }
    }
    return NULL;
}
