#include "bg_animation.h"
#include "bg_animation_services.h"
#include "reference_crt.h"

#include <stddef.h>
#include <stdint.h>

enum {
    BG_ANIM_TIMER_PAD_MS = 50,
    BG_ANIM_RESTART_MIN_TIMER_MS = 50,
    BG_ANIM_UNAVAILABLE = -1
};

/*
 * The authoritative Windows cgame/game bodies are instruction-identical at
 * 0x30002f90/0x20002f70. Linux game BG_PlayAnim at RVA 0x0001bfb9 retains the
 * same timer gates, animation-toggle operation, and legs-only success result.
 */
int32_t BG_PlayAnim(playerState_t *player, uint32_t animationIndex,
                    uint32_t bodyPart, int32_t duration, qboolean setTimer,
                    qboolean restartSame, qboolean force)
{
    qboolean legsStarted = qfalse;

    if (duration == 0) {
        duration = bgAnimStaticTable->entries[animationIndex].duration + BG_ANIM_TIMER_PAD_MS;
    }

    switch (bodyPart) {
    case ANIM_BP_LEGS:
    case ANIM_BP_BOTH:
        if (player->legsTimer < BG_ANIM_RESTART_MIN_TIMER_MS || force) {
            if (!restartSame ||
                (player->legsAnim & ~ANIM_TOGGLEBIT) != animationIndex) {
                legsStarted = qtrue;
                player->legsAnim = ((player->legsAnim & ANIM_TOGGLEBIT) ^ ANIM_TOGGLEBIT) | animationIndex;
                if (setTimer) {
                    player->legsTimer = duration;
                }
            } else if (setTimer &&
                       (bgAnimStaticTable->entries[animationIndex].flags &
                        BG_ANIM_ENTRY_LOOPED) != 0) {
                player->legsTimer = duration;
            }
        }

        if (bodyPart != ANIM_BP_BOTH) {
            break;
        }
        animationIndex = 0;

    case ANIM_BP_TORSO:
        if (player->torsoTimer < BG_ANIM_RESTART_MIN_TIMER_MS || force) {
            if (!restartSame ||
                (player->torsoAnim & ~ANIM_TOGGLEBIT) != animationIndex) {
                player->torsoAnim = ((player->torsoAnim & ANIM_TOGGLEBIT) ^ ANIM_TOGGLEBIT) | animationIndex;
                if (setTimer) {
                    player->torsoTimer = duration;
                }
            } else if (setTimer &&
                       (bgAnimStaticTable->entries[animationIndex].flags &
                        BG_ANIM_ENTRY_LOOPED) != 0) {
                player->torsoTimer = duration;
            }
        }
        break;
    }

    return legsStarted ? duration : BG_ANIM_UNAVAILABLE;
}

/* Windows cgame/game 0x30003080/0x20003060; Linux game RVA 0x0001c151. */
int32_t BG_PlayAnimName(playerState_t *player, const char *animationName,
                        uint32_t bodyPart, qboolean setTimer,
                        qboolean restartSame, qboolean force)
{
    return BG_PlayAnim(player,
                       (uint32_t)BG_AnimationIndexForString(animationName),
                       bodyPart, 0, setTimer, restartSame, force);
}

/*
 * Windows retains BG_ExecuteCommand for this command runner at
 * 0x300030a0/0x20003080. Linux emits the same operation graph at RVA
 * 0x0001c1a9 under the swapped symbol BG_AnimScriptAnimation.
 */
int32_t BG_ExecuteCommand(const bg_anim_script_command_t *command,
                               playerState_t *player, qboolean setTimer,
                               qboolean restartSame, qboolean force)
{
    int32_t duration = BG_ANIM_UNAVAILABLE;
    qboolean legsStarted = qfalse;

    if (command->bodyPart[0] != ANIM_BP_UNUSED) {
        duration = (int32_t)command->duration[0] + BG_ANIM_TIMER_PAD_MS;
        if (command->bodyPart[0] == ANIM_BP_LEGS ||
            command->bodyPart[0] == ANIM_BP_BOTH) {
            legsStarted = BG_PlayAnim(player, command->animIndex[0], command->bodyPart[0], duration,
                                     setTimer, restartSame, force) > BG_ANIM_UNAVAILABLE;
        } else {
            BG_PlayAnim(player, command->animIndex[0], command->bodyPart[0], duration, setTimer, restartSame, force);
        }
    }

    if (command->bodyPart[1] != ANIM_BP_UNUSED) {
        duration = (int32_t)command->duration[0] + BG_ANIM_TIMER_PAD_MS;
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        if (command->bodyPart[0] == ANIM_BP_LEGS ||
            command->bodyPart[0] == ANIM_BP_BOTH) {
            legsStarted = BG_PlayAnim(player, command->animIndex[1], command->bodyPart[1], duration,
                                     setTimer, restartSame, force) > BG_ANIM_UNAVAILABLE;
        } else {
            BG_PlayAnim(player, command->animIndex[1], command->bodyPart[1], duration, setTimer, restartSame, force);
        }
    }

    if (command->soundAliasName != NULL) {
        bgs_t *animationState = (bgs_t *)(void *)bgAnimStaticTable;
        animationState->soundEventCallback(player->psClientNum,
                                           command->soundAliasName);
    }

    if (!legsStarted) {
        return BG_ANIM_UNAVAILABLE;
    }
    return duration;
}

/*
 * Windows retains BG_AnimScriptAnimation for this selector at
 * 0x300031d0/0x200031b0. Linux emits the same operation graph at RVA
 * 0x0001c377 under the swapped symbol BG_ExecuteCommand.
 */
int32_t BG_AnimScriptAnimation(playerState_t *player, int32_t stateIndex,
                          int32_t animGroup, qboolean restartSame)
{
    bg_anim_script_list_t *scriptList = NULL;
    bg_anim_script_t *script = NULL;
    const bg_anim_script_command_t *command = NULL;

    if (player->pmType >= PM_TYPE_DEAD) {
        return -1;
    }

    while (script == NULL && stateIndex >= 0) {
        scriptList = &bgAnimStaticTable->animations[stateIndex][animGroup];

        if (scriptList->count == 0) {
            --stateIndex;
            continue;
        }
        script = BG_FirstValidItem(player->psClientNum, scriptList);
        if (script == NULL) {
            --stateIndex;
        }
    }

    if (script == NULL) {
        return -1;
    }
    if (script->commandCount == 0) {
        return -1;
    }

    BG_UpdateConditionValue(player->psClientNum, ANIM_COND_MOVETYPE, animGroup, qtrue);
    command = &script->commands[player->psClientNum % script->commandCount];
    return BG_ExecuteCommand(command, player, qfalse, restartSame, qfalse) != -1;
}

/* Windows cgame/game 0x30003360/0x20003340; Linux game RVA 0x0001c4e3. */
int32_t BG_AnimScriptStateChange(playerState_t *player, int32_t fromState,
                                 int32_t toState)
{
    bg_anim_script_list_t *scriptList;
    bg_anim_script_t *script;
    const bg_anim_script_command_t *command;

    if (player->pmType >= PM_TYPE_DEAD) {
        return -1;
    }

    scriptList = &bgAnimStaticTable->statechanges[toState][fromState];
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
    return BG_ExecuteCommand(command, player, qtrue, qfalse, qfalse);
}

/* Windows cgame/game 0x300033e0/0x200033c0; Linux game RVA 0x0001c5e3. */
int32_t BG_AnimScriptEvent(playerState_t *player, bg_anim_event_t event,
                           qboolean restartSame, qboolean force)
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
    return BG_ExecuteCommand(command, player, qtrue, restartSame, force);
}

/*
 * Windows cgame/game 0x30003460/0x20003440 and Linux game RVA 0x0001c6d5.
 * Linux's unused leading client number is absent from both Windows interfaces
 * and all maintained callers, so the common source exposes the live index only.
 */
char *BG_GetAnimString(uint32_t animationIndex)
{
    if (animationIndex >= (uint32_t)bgAnimStaticTable->entryCount) {
        BG_AnimParseError("BG_GetAnimString: anim index is out of range");
    }
    return bgAnimStaticTable->entries[animationIndex].name;
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_animation_event_lookup.c"
#endif

