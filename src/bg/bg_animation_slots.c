#include "bg_animation.h"
#include "bg_animation_services.h"

#include "math/q_math.h"
#include "math/vector_macros.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#pragma intrinsic(fabs)

enum {
    BG_ANIM_NO_MINIMUM_BLEND_TIME_MS = -1,
    BG_ANIM_RESET_BLEND_TIME_MS = 150,
    BG_ANIM_NO_ANIMATION_BLEND_TIME_MS = 200,
    BG_ANIM_TRANSITION_PAD_MS = 400,
    BG_ANIM_BLEND_MOVING_IN_MS = 120,
    BG_ANIM_BLEND_MOVING_OUT_MS = 250,
    BG_ANIM_BLEND_IDLE_MS = 170,
    BG_ANIM_DEFAULT_CYCLE_MS = 1000,
    BG_ANIM_LENGTH_PAD_MS = 200,
    BG_ANIM_FAST_MOVE_SPEED_THRESHOLD = 150,
    BG_ANIM_RATE_SPEED_BASE = 20
};

#define BG_ANIM_MILLISECONDS_TO_SECONDS 0.001f
#define BG_ANIM_RATE_MIN 0.1f
#define BG_ANIM_RATE_ZERO_EPSILON 0.01f
#define BG_ANIM_RATE_FAST_THRESHOLD 2.0f
#define BG_ANIM_RATE_CAP_SLOW_MOVE 3.0f
#define BG_ANIM_RATE_CAP_FAST_MOVE 2.0f
#define BG_ANIM_RATE_CAP_VERTICAL_MOVE 4.0f
#define BG_ANIM_RATE_SPEED_RANGE 130.0f
#define BG_ANIM_LOOP_CLIENT_PHASE 0.36f

/* 0x1ce5f BG_SetNewAnimation */
void BG_SetNewAnimation(clientInfo_t *ci, bg_anim_slot_t *slot, uint32_t animationWord, qboolean forceDeathRestart)
{
    int minimumBlendTime = BG_ANIM_NO_MINIMUM_BLEND_TIME_MS;
    qboolean firstAnimation = qfalse;
    float startTime = 0.0f;
    bg_static_animation_t *oldAnimation = slot->animation;
    uint32_t oldAnimationWord = slot->animationWord;
    qboolean isLegsSlot = slot == (bg_anim_slot_t *)&ci->legsYawAngle;
    bg_static_animation_t *animation;
    XAnimTree *animTree;
    XAnim *anims;
    scr_anim_t animRef;

    if (slot->animation == NULL) {
        firstAnimation = qtrue;
    }
    slot->animationWord = animationWord;
    animationWord &= ~ANIM_TOGGLEBIT;
    if (animationWord >= (uint32_t)bgs.animationTable.entryCount) {
        Com_Error(ERR_DROP, "\x15Player animation index out of range (%i): %i", bgs.animationTable.entryCount, animationWord);
    }

    animTree = ci->animTree;
    anims = bgs.animationTable.animTreeHandle;
    animRef.treeIndex = Scr_GetAnimsIndex(anims);
    if (animationWord != 0) {
        animation = &bgs.animationTable.entries[animationWord];
        slot->animation = animation;
        slot->blendTime = animation->blendTime;
        /* Retail cgame calls both stance helpers old word first (0x3b4d..0x3b6c);
         * the game twin inlines the crouch test new word first and calls the
         * prone test old word first; the cgame binding selects its form. */
#ifdef BG_ANIM_STANCE_TEST_ONE_EXPRESSION
        if (isLegsSlot && (BG_IsCrouchingAnim(ci, animationWord) != BG_IsCrouchingAnim(ci, oldAnimationWord) ||
                           BG_IsProneAnim(ci, animationWord) != BG_IsProneAnim(ci, oldAnimationWord))) {
            ci->animTransitionTime = bg.time + BG_ANIM_TRANSITION_PAD_MS;
        }
#else
        if (isLegsSlot) {
            qboolean newStance = BG_IsCrouchingAnim(ci, animationWord);
            qboolean oldStance = BG_IsCrouchingAnim(ci, oldAnimationWord);
            if (newStance == oldStance) {
                oldStance = BG_IsProneAnim(ci, oldAnimationWord);
                newStance = BG_IsProneAnim(ci, animationWord);
            }
            if (newStance != oldStance) {
                ci->animTransitionTime = bg.time + BG_ANIM_TRANSITION_PAD_MS;
            }
        }
#endif
    } else {
        animation = NULL;
        slot->animation = NULL;
        slot->blendTime = BG_ANIM_NO_ANIMATION_BLEND_TIME_MS;
    }

    if (firstAnimation && isLegsSlot) {
        slot->blendTime = 0;
    } else {
    int transitionBlendTime;

        if (animation == NULL || slot->blendTime <= 0) {
            if (animation != NULL && animation->moveSpeed != 0) {
                minimumBlendTime = BG_ANIM_BLEND_MOVING_IN_MS;
            } else if (oldAnimation != NULL && oldAnimation->moveSpeed != 0) {
                minimumBlendTime = BG_ANIM_BLEND_MOVING_OUT_MS;
            } else {
                minimumBlendTime = BG_ANIM_BLEND_IDLE_MS;
            }
        }
        transitionBlendTime = ci->animTransitionTime - bg.time;
        if (transitionBlendTime > minimumBlendTime) {
            minimumBlendTime = transitionBlendTime;
        }
        if (slot->blendTime < minimumBlendTime) {
            slot->blendTime = minimumBlendTime;
        }
    }

    if (animation != NULL && animation->moveSpeed != 0) {
        animRef.animIndex = (uint16_t)animationWord;
        if (BG_XANIM_IS_LOOPED(animRef)) {
            animRef.animIndex = (uint16_t)(oldAnimationWord & ~ANIM_TOGGLEBIT);
            if (oldAnimation != NULL && oldAnimation->moveSpeed != 0 && BG_XANIM_IS_LOOPED(animRef)) {
                startTime = BG_XANIM_GET_TIME(animTree, animRef);
            } else {
                int duration;
                float cycleLength;
                if (BG_XANIM_IS_PRIMITIVE(animRef)) {
                    duration = BG_XANIM_GET_LENGTH(anims, animRef.animIndex) + BG_ANIM_LENGTH_PAD_MS;
                } else {
                    duration = BG_ANIM_DEFAULT_CYCLE_MS;
                }
                cycleLength = (float)duration;
                startTime = (float)(bg.time % duration) / cycleLength + (float)ci->clientNum * BG_ANIM_LOOP_CLIENT_PHASE;
                startTime -= (int)startTime;
            }
        }
    }

    if (oldAnimation != NULL) {
        animRef.animIndex = (uint16_t)(oldAnimationWord & ~ANIM_TOGGLEBIT);
        BG_XANIM_CLEAR_GOAL_WEIGHT(animTree, animRef, (float)slot->blendTime * BG_ANIM_MILLISECONDS_TO_SECONDS);
    }

    if (animationWord != 0) {
        if (!isLegsSlot) {
            ci->gunHandLeft = 0;
            ci->dobjNeedsUpdate = 1;
        }
        animRef.animIndex = (uint16_t)animationWord;
        if (animation->flags & BG_ANIM_ENTRY_DEATH) {
            if (BG_XANIM_IS_LOOPED(animRef)) {
                Com_Error(ERR_DROP, "death animation '%s' is looping", animation->name);
            }
            if (forceDeathRestart) {
                BG_XANIM_SET_COMPLETE_GOAL_WEIGHT(animTree, animRef, 1.0f,
                    (float)slot->blendTime * BG_ANIM_MILLISECONDS_TO_SECONDS, 1.0f, 0, 0);
            } else {
                BG_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB_ALL(animTree, animRef, bgs.rootAnimHandle, 1.0f, 0.0f, 1.0f, 0, 0);
                BG_XANIM_SET_TIME(animTree, animRef, 1.0f);
            }
        } else {
            qboolean setStartTime = animation->moveSpeed != 0 && BG_XANIM_GET_WEIGHT(animTree, animRef) == 0.0f;
            BG_XANIM_SET_COMPLETE_GOAL_WEIGHT(animTree, animRef, 1.0f,
                (float)slot->blendTime * BG_ANIM_MILLISECONDS_TO_SECONDS, 1.0f, (uint16_t)animation->usedByScript, !isLegsSlot);
            if (setStartTime) {
                BG_XANIM_SET_TIME(animTree, animRef, startTime);
            }
        }
        if (!isLegsSlot) {
            BG_XANIM_SET_COMPLETE_GOAL_WEIGHT(animTree, bgs.resolvedTorsoAnimHandle, 1.0f,
                (float)slot->blendTime * BG_ANIM_MILLISECONDS_TO_SECONDS, 1.0f, (uint16_t)animation->usedByScript, 0);
            BG_XANIM_SET_COMPLETE_GOAL_WEIGHT(animTree, bgs.resolvedLegsAnimHandle, 0.01f,
                (float)slot->blendTime * BG_ANIM_MILLISECONDS_TO_SECONDS, 1.0f, (uint16_t)animation->usedByScript, 0);
        }
    } else if (!isLegsSlot) {
        BG_XANIM_SET_COMPLETE_GOAL_WEIGHT(animTree, bgs.resolvedTorsoAnimHandle, 0.0f,
            (float)slot->blendTime * BG_ANIM_MILLISECONDS_TO_SECONDS, 1.0f, 0, 0);
        BG_XANIM_SET_COMPLETE_GOAL_WEIGHT(animTree, bgs.resolvedLegsAnimHandle, 1.0f,
            (float)slot->blendTime * BG_ANIM_MILLISECONDS_TO_SECONDS, 1.0f, 0, 0);
    }

    /* Stock falls through to the common debug print even for index zero. */
    if (bg_debugAnim.integer == 1) {
        Com_Printf("Anim-%s: %i, %s, (blend time) %i\n", isLegsSlot ? "legs " : "torso",
                   animationWord, bgs.animationTable.entries[animationWord].name, slot->blendTime);
    }
}

/* 0x1d56d BG_RunLerpFrameRate */
void BG_RunLerpFrameRate(clientInfo_t *ci, bg_anim_slot_t *slot,
                         uint32_t animationWord,
                         const entityState_t *entity)
{
    bg_static_animation_t *slotAnimation = slot->animation;
    const qboolean usesVerticalDelta =
        slotAnimation != NULL &&
        (slotAnimation->flags & BG_ANIM_ENTRY_VERTICAL_MOTION) != 0;
    XAnimTree *animTree = ci->animTree;
    scr_anim_t animRef;
    animRef.treeIndex = Scr_GetAnimsIndex(bgs.animationTable.animTreeHandle);

    if (animationWord != slot->animationWord ||
        (slot->animation == NULL &&
         (animationWord & ~ANIM_TOGGLEBIT) != 0)) {
        BG_SetNewAnimation(ci, slot, animationWord,
                          (entity->eFlags >> 10) & 1u);
    }

    {
        uint32_t animationIndex;
        bg_static_animation_t *animation;

        if (!(animationWord & ~ANIM_TOGGLEBIT)) {
            return;
        }
        animationIndex = animationWord & ~ANIM_TOGGLEBIT;

        animation = slot->animation;
        if (animation->moveSpeed == 0 || slot->lastUpdateTime == 0) {
            slot->animRate = 1.0f;
            slot->lastUpdateTime = bg.levelFrameTime;
            VectorCopy(entity->pos.trBase, slot->lastOrigin);
        } else if (bg.levelFrameTime != slot->lastUpdateTime) {
            float moveSpeed;

            if (usesVerticalDelta) {
                moveSpeed =
                    fabs((double)(slot->lastOrigin[2] - entity->pos.trBase[2]));
            } else {
                moveSpeed =
                    VectorDistance(slot->lastOrigin, entity->pos.trBase);
            }

            /* Win32 0x4118..0x414d keeps the vertical difference, elapsed-seconds
             * product and both divisions live; only the final rate stores float. */
            moveSpeed /= (float)(bg.levelFrameTime - slot->lastUpdateTime) * BG_ANIM_MILLISECONDS_TO_SECONDS;

            slot->animRate = moveSpeed / animation->moveSpeed;
            slot->lastUpdateTime = bg.levelFrameTime;
            VectorCopy(entity->pos.trBase, slot->lastOrigin);

            if (slot->animRate < BG_ANIM_RATE_MIN) {
                if (slot->animRate < BG_ANIM_RATE_ZERO_EPSILON && usesVerticalDelta) {
                    slot->animRate = 0.0f;
                } else {
                    slot->animRate = BG_ANIM_RATE_MIN;
                }
            } else if (slot->animRate > BG_ANIM_RATE_FAST_THRESHOLD) {
                if ((animation->flags & BG_ANIM_ENTRY_VERTICAL_MOTION) == 0) {
                    if (animation->moveSpeed > BG_ANIM_FAST_MOVE_SPEED_THRESHOLD) {
                        slot->animRate = BG_ANIM_RATE_CAP_FAST_MOVE;
                    } else if (animation->moveSpeed < BG_ANIM_RATE_SPEED_BASE) {
                        if (slot->animRate > BG_ANIM_RATE_CAP_SLOW_MOVE) {
                            slot->animRate = BG_ANIM_RATE_CAP_SLOW_MOVE;
                        }
                    } else {
                        const float maxRate =
                            BG_ANIM_RATE_CAP_SLOW_MOVE -
                            (float)(animation->moveSpeed -
                                    BG_ANIM_RATE_SPEED_BASE) /
                                BG_ANIM_RATE_SPEED_RANGE;

                        if (maxRate < slot->animRate) {
                            slot->animRate = maxRate;
                        }
                    }
                } else if (slot->animRate > BG_ANIM_RATE_CAP_VERTICAL_MOVE) {
                    slot->animRate = BG_ANIM_RATE_CAP_VERTICAL_MOVE;
                }
            }

            if (bg_debugAnim.integer == 2) {
                Com_Printf("MoveSpeed: %s, %i, %4.4f : %1.4f\n",
                           bgs.animationTable.entries[animationIndex].name,
                           bgs.animationTable.entries[animationIndex].moveSpeed,
                           moveSpeed, slot->animRate);
            }
        }

        if (slot->animationWord != 0) {
            animRef.animIndex = (uint16_t)(slot->animationWord & ~ANIM_TOGGLEBIT);
            BG_XANIM_SET_ANIM_RATE(animTree, animRef, slot->animRate);
        }
    }
}

/* The authoritative Windows cgame/game bodies are instruction-identical after
 * module addresses are normalized. Linux retains the canonical symbols at
 * BG_PlayerAnimation_VerifyAnim RVA 0x1d922, BG_SetNewAnimation RVA 0x1ce5f,
 * and BG_RunLerpFrameRate RVA 0x1d56d. Supporting Mac cgame/game preserve the
 * same names and call cluster. */

/* 0x1d922 BG_PlayerAnimation_VerifyAnim */
void BG_PlayerAnimation_VerifyAnim(XAnimTree *animTree,
                                   bg_anim_slot_t *slot)
{
    const uint16_t animsIndex =
        Scr_GetAnimsIndex(bgs.animationTable.animTreeHandle);

    if (slot->animationWord != 0) {
        scr_anim_t anim;
        anim.treeIndex = animsIndex;
        anim.animIndex = (uint16_t)(slot->animationWord & ~ANIM_TOGGLEBIT);

        if (bg_compat_animation_get_weight(animTree, anim) == 0.0f) {
            slot->animationWord = 0;
            slot->animation = NULL;
            slot->blendTime = BG_ANIM_RESET_BLEND_TIME_MS;
        }
    }
}
