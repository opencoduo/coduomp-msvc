/* BG_GetAnimScriptEvent, BG_GetAnimationForIndex: the retail unit piece split from bg_animation_execution.c; bg_animation_execution.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_animation.h"
#include "bg_animation_services.h"
#include "reference_crt.h"

#include <stddef.h>
#include <stdint.h>

/* Windows cgame/game 0x30003550/0x20003530; Linux game RVA 0x0001c85a. */
int32_t BG_GetAnimScriptEvent(playerState_t *player, bg_anim_event_t event)
{
    bg_anim_script_list_t *scriptList;
    bg_anim_script_t *script;
    const bg_anim_script_command_t *command;

    if (event != ANIM_EVENT_DEATH &&
        player->pmType >= PM_TYPE_DEAD) {
        return -1;
    }

    scriptList = &bgAnimStaticTable->events[event];
    if (scriptList->count == 0) {
        return -1;
    }

    script = BG_FirstValidItem(player->psClientNum, scriptList);
    if (script == NULL) {
        return BG_ANIM_UNAVAILABLE;
    }
    if (script->commandCount == 0) {
        return -1;
    }

    command = &script->commands[rand() % script->commandCount];
    return command->animIndex[0];
}

/* Windows cgame/game 0x300035c0/0x200035a0; Linux game RVA 0x0001c928.
 * Linux proves the otherwise-unused clientNum leading argument. */
bg_static_animation_t *BG_GetAnimationForIndex(int32_t clientNum,
                                                uint32_t animationIndex)
{
    (void)clientNum;
    if (animationIndex >= (uint32_t)bgAnimStaticTable->entryCount) {
        Com_Error(ERR_DROP, "\x15" "BG_GetAnimationForIndex: index out of bounds");
    }
    return &bgAnimStaticTable->entries[animationIndex];
}
