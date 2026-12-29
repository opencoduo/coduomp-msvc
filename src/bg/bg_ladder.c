#include <float.h>
#include "bg_pmove.h"

#include "math/q_math.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#pragma intrinsic(fabs)

#define PM_LADDER_VIEW_PITCH_OFFSET 0.25f
#define PM_LADDER_VIEW_PITCH_SCALE 2.5f
#define PM_LADDER_STRAFE_SCALE 0.2f
#define PM_LADDER_MIN_LATERAL_STEP 1.0f
#define PM_LADDER_AIR_ATTACH_UPWARD (-500.0f)
#define PM_LADDER_AIR_ATTACH_OTHER (-250.0f)
#define PM_LADDER_YAW_OFFSET 180.0f

enum {
    PM_LADDER_MOVEMENT_DIR_LIMIT = 75
};

/* Defined at the top of the unit by the game module (retail .rdata
 * order); other units define them here. */
#ifndef BG_PMOVE_UNIT_CONSTANTS
const float pm_ladderPushOff = 128.0f;
const int32_t pm_ladderJumpTime = 300;
const float pm_ladderScale = 0.5f;
const float pm_ladderfriction = 16.0f;
#endif

/*
 * Complete ladder-contact and ladder-movement subsystem. The Windows module
 * pairs are instruction-identical apart from relocations:
 *
 *   uo_cgame_mp_x86.dll  PM_CheckLadderMove 0x3000d920..0x3000dc62
 *   uo_game_mp_x86.dll   PM_CheckLadderMove 0x2000d6d0..0x2000da12
 *   uo_cgame_mp_x86.dll  PM_LadderMove      0x3000dc70..0x3000e04f
 *   uo_game_mp_x86.dll   PM_LadderMove      0x2000da20..0x2000ddff
 *
 * Linux game retains the same state machines at RVAs 0x0002c9a6 and
 * 0x0002cebc. Its unoptimized PM_CheckLadderMove calls helpers that Windows
 * inlines. PM_LadderMove has proved compiler spill/association differences at
 * the forward, strafe, and gravity expressions. This reference targets the
 * Windows bodies; the maintained product retains the Linux realization.
 */

void PM_LadderMove(void)
{
    float scale;
    vec3_t horizontalRight;
    float commandScale;
    vec3_t wishVelocity;
    vec3_t wishDirection;

    if (PM_CheckJump() != qfalse) {
        PM_AirMove();
        pm->ps->lastJumpCommandTime = pm->command.commandTime;
        return;
    }


    scale = (pml.forward[2] + PM_LADDER_VIEW_PITCH_OFFSET) * PM_LADDER_VIEW_PITCH_SCALE;
    if (scale > 1.0f) {
        scale = 1.0f;
    } else if (scale < -1.0f) {
        scale = -1.0f;
    }

    pml.forward[2] = 0.0f;
    (void)VectorNormalize(pml.forward);
    pml.right[2] = 0.0f;


    (void)VectorNormalize2(pml.right, horizontalRight);
    ProjectPointOnPlane(pml.right, horizontalRight, pm->ps->ladderNormal);

    commandScale = PM_CmdScale(&pm->command);

    wishVelocity[0] = wishVelocity[1] = wishVelocity[2] = 0.0f;

    if (pm->command.forwardmove != 0) {
        const float forwardMove = (float)pm->command.forwardmove;
        wishVelocity[2] = forwardMove * commandScale * scale * pm_ladderScale;
    }

    if (pm->command.rightmove != 0) {
        wishVelocity[0] += (float)(pm->command.rightmove * commandScale * PM_LADDER_STRAFE_SCALE) * pml.right[0];
        wishVelocity[1] += (float)(pm->command.rightmove * commandScale * PM_LADDER_STRAFE_SCALE) * pml.right[1];
        wishVelocity[2] += (float)(pm->command.rightmove * commandScale * PM_LADDER_STRAFE_SCALE) * pml.right[2];
    }


    {
        const float wishSpeed = VectorNormalize2(wishVelocity, wishDirection);
        int32_t movementDir;

        PM_Accelerate(wishDirection, wishSpeed, 9.0f);

        if (pm->command.forwardmove == 0) {
            playerState_t *ps = pm->ps;
            if (ps->velocity[2] > 0.0f) {
                ps->velocity[2] -= (float)ps->gravity * pml.frametime;
                if (pm->ps->velocity[2] < 0.0f) {
                    pm->ps->velocity[2] = 0.0f;
                }
            } else {
                ps->velocity[2] += (float)ps->gravity * pml.frametime;
                if (pm->ps->velocity[2] > 0.0f) {
                    pm->ps->velocity[2] = 0.0f;
                }
            }
        }

        if (pm->command.rightmove == 0) {
        float sideSpeed;

            vec2_t ladderRight = {pml.right[0], pml.right[1]};
            (void)VectorNormalize2D(ladderRight);
            sideSpeed = ladderRight[0] * pm->ps->velocity[0] + ladderRight[1] * pm->ps->velocity[1];

            if (sideSpeed != 0.0f) {
            float sideDrop;

                const float negativeSpeed = -sideSpeed;
                pm->ps->velocity[0] += negativeSpeed * ladderRight[0];
                pm->ps->velocity[1] += negativeSpeed * ladderRight[1];

                sideDrop = sideSpeed * pml.frametime * pm_ladderfriction;
                if (fabs((double)sideDrop) < fabs((double)sideSpeed)) {
                    if (fabs((double)sideDrop) < PM_LADDER_MIN_LATERAL_STEP) {
                        sideDrop = (float)PM_FloatSign(sideDrop);
                    }
                    sideSpeed -= sideDrop;
                    pm->ps->velocity[0] += ladderRight[0] * sideSpeed;
                    pm->ps->velocity[1] += ladderRight[1] * sideSpeed;
                }
            }
        }

        if (pml.walking == 0) {
            scale = pm->ps->ladderNormal[0] * pm->ps->velocity[0] + pm->ps->ladderNormal[1] * pm->ps->velocity[1];
            {
                const float negativeSpeed = -scale;
                pm->ps->velocity[0] += negativeSpeed * pm->ps->ladderNormal[0];
                pm->ps->velocity[1] += negativeSpeed * pm->ps->ladderNormal[1];

                scale = wishVelocity[2] > 0.0f ? PM_LADDER_AIR_ATTACH_UPWARD : PM_LADDER_AIR_ATTACH_OTHER;
                pm->ps->velocity[0] += pm->ps->ladderNormal[0] * scale;
                pm->ps->velocity[1] += pm->ps->ladderNormal[1] * scale;
                }
    }

        PM_StepSlideMove(qfalse);

        commandScale = vectoyaw(pm->ps->ladderNormal) + PM_LADDER_YAW_OFFSET;
        movementDir = (int32_t)AngleDelta(commandScale, pm->ps->viewAngles[1]);
        if (abs(movementDir) > PM_LADDER_MOVEMENT_DIR_LIMIT) {
            movementDir = movementDir > 0 ? PM_LADDER_MOVEMENT_DIR_LIMIT
                                          : -PM_LADDER_MOVEMENT_DIR_LIMIT;
        }
        pm->ps->movementDir = (int8_t)movementDir;
    }
}
