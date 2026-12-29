#include "bg_pmove.h"

#include "qcommon/client_info_types.h"


#include <math.h>
#include <stdint.h>

#pragma intrinsic(sqrt)

// Source: uo_cgame_mp_x86.dll 0x3000bba0..0x3000c103
//
// PM_Footsteps — update the current pmove player's horizontal speed, locomotion
// animation, bob cycle, and footstep event. The mechanical Window_Paint label is
// rejected: the body exclusively reads pm/player-state movement
// fields and calls BG_AnimScriptAnimation, BG_UpdateConditionValue,
// PM_ShouldMakeFootsteps, and PM_FootstepEvent. The same-module PPC name bank carries
// PM_Footsteps in this exact movement cluster.
//
// ABI: no arguments; all state is reached through pm. Plain RET.
//
// The Windows game body at 0x2000b960 is instruction-identical to the cgame
// body above apart from relocations. Linux retains the same state transitions
// at RVA 0x000297e4, but its unoptimized build stores the intermediate speed,
// lerp, and bob-rate values as binary32 where Windows keeps several values live
// in x87 registers. This reference uses ordinary float expressions and the
// original compiler's native evaluation and integer-conversion lowering.

enum {
    PM_FOOTSTEPS_ANIM_CATEGORY = 3,
    PM_FOOTSTEPS_ANIM_IDLE = 1,
    PM_FOOTSTEPS_ANIM_IDLE_CROUCH = 2,
    PM_FOOTSTEPS_ANIM_IDLE_PRONE = 3,
    PM_FOOTSTEPS_ANIM_STAND_A = 4,
    PM_FOOTSTEPS_ANIM_STAND_B = 5,
    PM_FOOTSTEPS_ANIM_CROUCH_A = 6,
    PM_FOOTSTEPS_ANIM_CROUCH_B = 7,
    PM_FOOTSTEPS_ANIM_PRONE_A = 8,
    PM_FOOTSTEPS_ANIM_PRONE_B = 9,
    PM_FOOTSTEPS_ANIM_STAND_C = 10,
    PM_FOOTSTEPS_ANIM_STAND_D = 11,
    PM_FOOTSTEPS_ANIM_CROUCH_C = 12,
    PM_FOOTSTEPS_ANIM_CROUCH_D = 13,
    PM_FOOTSTEPS_ANIM_AIRBORNE_UP = 16,
    PM_FOOTSTEPS_ANIM_AIRBORNE_DOWN = 17,
    PM_FOOTSTEPS_CONDITION_DIRECTION = ANIM_COND_STRAFING,
    PM_FOOTSTEPS_AIRBORNE_DELAY = 300,
    PM_FOOTSTEPS_STANCE_FLAG_MASK = 3,
    PM_FOOTSTEPS_ANIM_UNAVAILABLE = -1
};

#define PM_FOOTSTEPS_BOB_MASK ((uint32_t)0x000000ffu)
#define PM_FOOTSTEPS_SPECIAL_DISABLE_MASK ((uint32_t)0x00006000u)

/* Exact source flag names are unresolved. Their roles are proven here: bit 0x10
 * enables the delayed airborne footstep update and bit 0x40 selects the alternate
 * locomotion-command family. */
#define PM_FOOTSTEPS_FLAG_AIRBORNE_UPDATE ((uint32_t)0x00000010u)
#define PM_FOOTSTEPS_FLAG_ALT_COMMAND     ((uint32_t)0x00000040u)

/* The +0x84 mask suppresses ordinary locomotion commands for special/vehicle
 * states. It is the same machine-proven mask used by weapon-position bob code. */
#define PM_FOOTSTEPS_DISABLE_MASK EF_RESTRICTED_MASK
#define PM_FOOTSTEPS_AIRBORNE_SPEED_UNIT 95.25f
#define PM_FOOTSTEPS_AIRBORNE_RUN_BOB_SCALE 0.45f
#define PM_FOOTSTEPS_AIRBORNE_WALK_BOB_SCALE 0.35f
#define PM_FOOTSTEPS_MOVEMENT_THRESHOLD 10.0f
#define PM_FOOTSTEPS_BOB_RESET_THRESHOLD 1.0f
#define PM_FOOTSTEPS_NO_INPUT_SPEED_LIMIT 120.0f
#define PM_FOOTSTEPS_PRONE_WALK_BOB_SCALE 0.24f
#define PM_FOOTSTEPS_PRONE_RUN_BOB_SCALE 0.25f
#define PM_FOOTSTEPS_CROUCH_WALK_BOB_SCALE 0.315f
#define PM_FOOTSTEPS_CROUCH_RUN_BOB_SCALE 0.34f
#define PM_FOOTSTEPS_STAND_ALT_WALK_BOB_SCALE 0.325f
#define PM_FOOTSTEPS_STAND_ALT_RUN_BOB_SCALE 0.36f
#define PM_FOOTSTEPS_STAND_WALK_BOB_SCALE 0.305f
#define PM_FOOTSTEPS_STAND_RUN_BOB_SCALE 0.335f


void PM_Footsteps(void)
{
    /* The airborne bob rate is kept in st0 across the BG_AnimScriptAnimation call
     * (0x3000bd00) and consumed by the bobCycle FMUL (0x3000bd16) without ever
     * being stored; the original compiler retains the float local in x87. */
    /* 0x3000beb4..0x3000bfd8: the quotient and stance-specific multiplier
     * remain live on the x87 stack across both animation calls. */
    float bobRate;
    int32_t oldBobCycle;
    int32_t animChanged;
    effectiveStance_t stance;
    float movementAmount;
    float lerp;   /* PM_GetViewHeightLerp returns raw st(0); the stance
                   * blend below (FSUB/FMUL) runs on the unrounded value */
    int32_t animResult = PM_FOOTSTEPS_ANIM_UNAVAILABLE;
    int32_t walking, sprinting;
    vec2_t horizontalVelocity;

    if (pm->ps->pmType >= PM_TYPE_DEAD) {
        return;
    }

    /* 0x3000bbbc..0x3000bbce: both m32 velocity components are squared and
     * summed in x87 extended precision; only the final FSQRT is stored m32. */
    horizontalVelocity[1] = pm->ps->velocity[1];
    horizontalVelocity[0] = pm->ps->velocity[0];
    pm->horizontalSpeed = sqrt((double)(horizontalVelocity[0] * horizontalVelocity[0] + horizontalVelocity[1] * horizontalVelocity[1]));

    if ((pm->ps->entityStateFlags & PM_FOOTSTEPS_DISABLE_MASK) != 0) {
        if ((pm->ps->entityStateFlags & PM_FOOTSTEPS_SPECIAL_DISABLE_MASK) != 0) {
            if (pm->ps->viewHeightTarget == pm->ps->proneViewHeight) {
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_IDLE_PRONE, qtrue);
            } else if (pm->ps->viewHeightTarget == pm->ps->crouchViewHeight) {
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_IDLE_CROUCH, qtrue);
            }
        }
        if (animResult < 0) {
            BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_IDLE, qtrue);
        }
        return;
    }

    stance = PM_GetEffectiveStance(pm->ps);
    if (pm->ps->groundEntityNum == ENTITYNUM_NONE && pm->ps->pmType != PM_TYPE_LINKED) {
        if ((pm->ps->playerStateFlags & PM_FOOTSTEPS_FLAG_AIRBORNE_UPDATE) != 0) {
        float verticalSpeed;

            if (pm->command.commandTime - pm->ps->lastJumpCommandTime < PM_FOOTSTEPS_AIRBORNE_DELAY) {
                return;
            }

            /* 0x3000bca4..0x3000bd40: airborne bob uses vertical velocity, chooses
             * an up/down locomotion command, advances bobCycle, and forces the
             * footstep-event phase check. */
            verticalSpeed = pm->ps->velocity[2];
            if ((pm->ps->playerStateFlags & PMF_WALKING) == 0 && pm->ps->leanFraction == 0.0f) {
                bobRate = verticalSpeed /
                    (pm->ps->runSpeedScale * PM_FOOTSTEPS_AIRBORNE_SPEED_UNIT) * PM_FOOTSTEPS_AIRBORNE_RUN_BOB_SCALE;
            } else {
                bobRate = verticalSpeed /
                    (pm->ps->walkSpeedScale * PM_FOOTSTEPS_AIRBORNE_SPEED_UNIT) * PM_FOOTSTEPS_AIRBORNE_WALK_BOB_SCALE;
            }
            if (verticalSpeed >= 0.0f) {
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_AIRBORNE_UP, qtrue);
            } else {
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_AIRBORNE_DOWN, qtrue);
            }
            oldBobCycle = pm->ps->bobCycle;
            /* pml.msec and oldBobCycle enter via bare FILD/FIADD (0x3000bd05/0x3000bd1f)
             * -- no (float) casts. */
            pm->ps->bobCycle = (int32_t)(pml.msec * bobRate + oldBobCycle) & PM_FOOTSTEPS_BOB_MASK;
            PM_FootstepEvent(oldBobCycle, pm->ps->bobCycle, qtrue);
        }

        /* 0x3000bd4b..0x3000bd59: if the current low two movement flags already
         * encode this stance, the airborne update is complete. Otherwise the
         * function deliberately falls through to the ordinary locomotion path. */
        if ((uint32_t)stance ==
            (pm->ps->playerStateFlags & (uint32_t)PM_FOOTSTEPS_STANCE_FLAG_MASK)) {
            return;
        }
    }

    walking = pm->ps->playerStateFlags & PMF_WALKING;
    sprinting = pm->ps->playerStateFlags & PMF_SPRINTING;

    /* 0x3000bd61..0x3000bd94 enters the idle path only for ordered speed < 10;
     * unordered input and exactly 10 both continue through locomotion. */
    if (pm->horizontalSpeed < PM_FOOTSTEPS_MOVEMENT_THRESHOLD || pm->ps->pmType == PM_TYPE_LINKED) {
        if (pm->horizontalSpeed < PM_FOOTSTEPS_BOB_RESET_THRESHOLD) {
            pm->ps->bobCycle = 0;
        }

        if (pm->ps->viewHeightTarget == pm->ps->proneViewHeight) {
            animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY,
                                           PM_FOOTSTEPS_ANIM_IDLE_PRONE,
                                           qtrue);
        } else if (pm->ps->viewHeightTarget == pm->ps->crouchViewHeight) {
            animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY,
                                           PM_FOOTSTEPS_ANIM_IDLE_CROUCH,
                                           qtrue);
        }
        if (animResult < 0) {
            (void)BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY,
                                    PM_FOOTSTEPS_ANIM_IDLE, qtrue);
        }
        return;
    }

    /* 0x3000bd9d..0x3000be3d: derive the input-direction movement amount and
     * publish the direction as animation condition 10 when an input axis exists. */
    movementAmount = pm->ps->speed;
    if (pm->command.forwardmove != 0) {
        if (pm->command.rightmove != 0) {
            float strafeScale = (pm->ps->strafeSpeedScale - 1.0f) * 0.75f + 1.0f;
            movementAmount *= (strafeScale + 1.0f) * 0.5f;
            if (pm->command.forwardmove < 0) {
                movementAmount *= (pm->ps->backSpeedScale + 1.0f) * 0.5f;
            }
        } else if (pm->command.forwardmove < 0) {
            movementAmount *= pm->ps->backSpeedScale;
        }
        BG_UpdateConditionValue(pm->ps->psClientNum, PM_FOOTSTEPS_CONDITION_DIRECTION, 0, qtrue);
    } else if (pm->command.rightmove != 0) {
        movementAmount *= (pm->ps->strafeSpeedScale - 1.0f) * 0.75f + 1.0f;
        if (pm->command.rightmove > 0) {
            BG_UpdateConditionValue(pm->ps->psClientNum, PM_FOOTSTEPS_CONDITION_DIRECTION, 2, qtrue);
        } else {
            BG_UpdateConditionValue(pm->ps->psClientNum, PM_FOOTSTEPS_CONDITION_DIRECTION, 1, qtrue);
        }
    }

    /* The pmove pointer is retained across BG_UpdateConditionValue, but the
     * machine code reloads its player-state pointer before reading the scales. */
    if (walking) {
        movementAmount *= pm->ps->walkSpeedScale;
    } else if (sprinting) {
        movementAmount *= pm->ps->sprintSpeedScale;
    } else {
        movementAmount *= pm->ps->runSpeedScale;
    }
    /* 0x3000be67 is the sole m32 spill of the movement-amount chain. */
    /* The two directed viewheight lerps use opposite endpoint order. A zero
     * result from both falls back to the current stance's fixed scale. */
    lerp = PM_GetViewHeightLerp(pm->ps->crouchViewHeight, pm->ps->proneViewHeight);
    if (lerp != 0.0f) {
        movementAmount *= lerp * pm->ps->proneSpeedScale + (1.0f - lerp) * pm->ps->crouchSpeedScale;
    } else {
        lerp = PM_GetViewHeightLerp(pm->ps->proneViewHeight, pm->ps->crouchViewHeight);
        if (lerp != 0.0f) {
            movementAmount *= lerp * pm->ps->crouchSpeedScale + (1.0f - lerp) * pm->ps->proneSpeedScale;
        } else if (stance == EFFECTIVE_STANCE_PRONE) {
            movementAmount *= pm->ps->proneSpeedScale;
        } else if (stance == EFFECTIVE_STANCE_CROUCH) {
            movementAmount *= pm->ps->crouchSpeedScale;
        }
    }

    if (stance == EFFECTIVE_STANCE_PRONE) {
        if (walking) {
            bobRate = (pm->horizontalSpeed / movementAmount) * PM_FOOTSTEPS_PRONE_WALK_BOB_SCALE;
        } else {
            bobRate = (pm->horizontalSpeed / movementAmount) * PM_FOOTSTEPS_PRONE_RUN_BOB_SCALE;
        }
        if (pm->ps->playerStateFlags & PM_FOOTSTEPS_FLAG_ALT_COMMAND) {
            animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_PRONE_B, qtrue);
        } else {
            animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_PRONE_A, qtrue);
        }
    } else if (stance == EFFECTIVE_STANCE_CROUCH) {
        if (walking) {
            bobRate = (pm->horizontalSpeed / movementAmount) * PM_FOOTSTEPS_CROUCH_WALK_BOB_SCALE;
        } else {
            bobRate = (pm->horizontalSpeed / movementAmount) * PM_FOOTSTEPS_CROUCH_RUN_BOB_SCALE;
        }
        if ((pm->ps->playerStateFlags & PM_FOOTSTEPS_FLAG_ALT_COMMAND) != 0) {
            if (walking) {
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_CROUCH_B, qtrue);
            } else {
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_CROUCH_D, qtrue);
            }
        } else {
            if (walking) {
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_CROUCH_A, qtrue);
            } else {
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_CROUCH_C, qtrue);
            }
        }
    } else {
        if ((pm->ps->playerStateFlags & PM_FOOTSTEPS_FLAG_ALT_COMMAND) != 0) {
            if (walking) {
                bobRate = (pm->horizontalSpeed / movementAmount) * PM_FOOTSTEPS_STAND_ALT_WALK_BOB_SCALE;
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_STAND_B, qtrue);
            } else {
                bobRate = (pm->horizontalSpeed / movementAmount) * PM_FOOTSTEPS_STAND_ALT_RUN_BOB_SCALE;
                animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_STAND_D, qtrue);
            }
        } else if (walking) {
            bobRate = (pm->horizontalSpeed / movementAmount) * PM_FOOTSTEPS_STAND_WALK_BOB_SCALE;
            animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_STAND_A, qtrue);
        } else {
            bobRate = (pm->horizontalSpeed / movementAmount) * PM_FOOTSTEPS_STAND_RUN_BOB_SCALE;
            animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_STAND_C, qtrue);
        }
    }

    animChanged = PM_ShouldMakeFootsteps();

    oldBobCycle = pm->ps->bobCycle;
    /* pml.msec and oldBobCycle enter via bare FILD/FIADD (0x3000bfd8/0x3000bff1)
     * -- no (float) casts. (bobRate itself is a register-carried cluster; see the
     * file note.) */
    pm->ps->bobCycle = (int32_t)(pml.msec * bobRate + oldBobCycle) & PM_FOOTSTEPS_BOB_MASK;

    if (pm->command.forwardmove == 0 && pm->command.rightmove == 0) {
        if (pm->horizontalSpeed > PM_FOOTSTEPS_NO_INPUT_SPEED_LIMIT) {
            return;
        }
        if (pm->ps->viewHeightTarget == pm->ps->proneViewHeight) {
            animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY,
                                           PM_FOOTSTEPS_ANIM_IDLE_PRONE,
                                           qtrue);
        } else if (pm->ps->viewHeightTarget == pm->ps->crouchViewHeight) {
            animResult = BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY,
                                           PM_FOOTSTEPS_ANIM_IDLE_CROUCH,
                                           qtrue);
        }
        if (animResult < 0) {
            BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY, PM_FOOTSTEPS_ANIM_IDLE, qtrue);
        }
        return;
    }
    if (animResult < 0) {
        (void)BG_AnimScriptAnimation(pm->ps, PM_FOOTSTEPS_ANIM_CATEGORY,
                                PM_FOOTSTEPS_ANIM_IDLE, qtrue);
    }

    PM_FootstepEvent(oldBobCycle, pm->ps->bobCycle, animChanged);
}
