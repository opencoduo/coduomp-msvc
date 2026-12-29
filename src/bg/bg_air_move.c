#include "bg_pmove.h"

#include "math/q_math.h"

#include <stdint.h>


/* The unoptimized Linux module loads this exported constant through the GOT.
 * Both optimized Windows modules propagate the same binary32 value directly
 * into the PM_Accelerate call. */
/* Defined at the top of the unit by the game module (retail .rdata
 * order); other units define them here. */
#ifndef BG_PMOVE_UNIT_CONSTANTS
const float pm_airaccelerate = 1.0f;
#endif

/*
 * The authoritative Windows bodies are instruction-identical apart from
 * relocated globals and callees:
 *
 *   uo_cgame_mp_x86.dll  0x30009060..0x300091dd
 *   uo_game_mp_x86.dll   0x20008e10..0x20008f8d
 *
 * Linux game retains the same movement decisions at
 * 0x000249cc..0x00024b7b. Its unoptimized body stores the normalized wish
 * length before scaling and calls its independently shared PM_ClipVelocity;
 * Windows keeps those values live and inlines the target-specific clip graph.
 */
void PM_AirMove(void)
{
    PM_Friction();

    {
        const float forwardMove = (float)pm->command.forwardmove;
        vec3_t wishVelocity;

        const float rightMove = (float)pm->command.rightmove;
        usercmd_t command = pm->command;
        const float commandScale = PM_CmdScale(&command);

        pml.forward[2] = 0.0f;
        pml.right[2] = 0.0f;
        (void)VectorNormalize(pml.forward);
        (void)VectorNormalize(pml.right);


        {
            int32_t lane = 0;
            for (; lane < 2; ++lane) {
                wishVelocity[lane] = pml.forward[lane] * forwardMove + pml.right[lane] * rightMove;
            }
        }
        wishVelocity[2] = 0.0f;
        {
            vec3_t wishDirection = {wishVelocity[0], wishVelocity[1], wishVelocity[2]};

            float wishSpeed = VectorNormalize(wishDirection);
            wishSpeed *= commandScale;
            PM_Accelerate(wishDirection, wishSpeed, pm_airaccelerate);

            if (pml.groundPlane != 0) {
                PM_ClipVelocity(pm->ps->velocity, pml.groundTrace.normal, pm->ps->velocity, 1.001f);
            }

            PM_StepSlideMove(1);
            PM_SetMovementDir();
        }
    }
}
