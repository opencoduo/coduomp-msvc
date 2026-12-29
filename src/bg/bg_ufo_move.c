#include <math.h>
#include <string.h>
#include <float.h>
// Sources: uo_cgame_mp_x86.dll 0x300098c0..0x30009bb8,
//          uo_game_mp_x86.dll  0x20009670..0x20009968,
//          game.mp.uo.i386.so  0x000256ed..0x00025b9a

#include "bg_pmove.h"

#include "math/q_math.h"


#include <stdint.h>

#define PM_UFO_COMMAND_MAX 127
#define PM_UFO_STOP_SPEED 100.0f
#define PM_UFO_FRICTION 8.25f
#define PM_UFO_ACCELERATE 9.0f
#define PM_UFO_VERTICAL_SCALE 2.0f

#pragma intrinsic(sqrt)

/*
 * PM_UFOMove — pmType UO_PM_TYPE_UFO's collision-free flight step. The exact
 * spelling comes from the same-module PPC name bank; PmoveSingle dispatches this
 * address for pmType 3, matching the isolated server pmType_t bank.
 *
 * The Windows cgame and game bodies have the same instruction stream apart
 * from relocated globals and callees. Linux retains the same decisions but
 * stores the speed and every friction/wish/integration stage as binary32.
 */
void PM_UFOMove(void)
{
    pmove_t *move = pm;
    playerState_t *ps = move->ps;
    float speed;

    ps->viewHeightTarget = bg_viewheight_standing.integer;
    move->ps->standViewHeight = bg_viewheight_standing.integer;

    /*
     * The Windows compiler combines both button contributions into one byte
     * expression. The final signed-byte assignment retains the original
     * modulo-256 IMUL/ADD result with this compiler.
     */
    {
        const uint8_t wbuttons = move->command.wbuttons;
        move->command.upmove += ((wbuttons & PM_WBUTTON_LEAN_LEFT) - (wbuttons & PM_WBUTTON_LEAN_RIGHT)) * PM_UFO_COMMAND_MAX;
    }

    if (move->command.forwardmove == 0 && move->command.rightmove == 0) {
        if ((float)move->command.upmove == 0.0f) {
            speed = 0.0f;
        } else {
            move->ps->velocity[1] = 0.0f;
            move->ps->velocity[0] = 0.0f;
            move->ps->velocity[2] = (float)move->command.upmove;
            speed = PM_UFO_COMMAND_MAX;
        }
    } else {
        /*
         * _CIsqrt consumes the live X/Y/Z x87 sum and the caller then stores
         * its result as binary32. There is no binary64 argument boundary.
         */
        float z = move->ps->velocity[2];
        float y = move->ps->velocity[1];
        float x = move->ps->velocity[0];
        volatile float length = (float)sqrt((double)(x * x + y * y + z * z));
        speed = length;
    }

    if (speed < 1.0f) {
        move->ps->velocity[0] = 0.0f;
        move->ps->velocity[1] = 0.0f;
        move->ps->velocity[2] = 0.0f;
    } else {
        const float control = speed < PM_UFO_STOP_SPEED ? PM_UFO_STOP_SPEED : speed;
        float drop = 0.0f;
        float newSpeed;

        /*
         * Drop is stored as binary32 before the subtraction; newSpeed and its
         * quotient are also stored before the next stage consumes them.
         */
        drop += pml.frametime * control * PM_UFO_FRICTION;
        newSpeed = speed - drop;
        if (newSpeed < 0.0f) {
            newSpeed = 0.0f;
        }
        newSpeed /= speed;
        {
            int32_t lane = 0;
            for (; lane < 3; ++lane) {
                move->ps->velocity[lane] *= newSpeed;
            }
        }
    }

    {
        const float commandScale = PM_CmdScale(&move->command);
        float rightMove;
        float forwardMove;
        const vec3_t upAxis = {0.0f, 0.0f, 1.0f};
        vec3_t forwardBasis;
        vec3_t wishvel;
        vec3_t wishdir;
        float wishSpeed;
        forwardMove = (float)move->command.forwardmove;
        rightMove = (float)move->command.rightmove;

        /*
         * The optimized Windows bodies inline CrossProduct({0,0,1},
         * pml.right): each multiply/subtract result is stored as binary32.
         * Retain those operations because signed zero and NaN behavior are
         * observable even though the ordinary finite result is {-right.y,
         * right.x, 0}.
         */
        CrossProduct(upAxis, pml.right, forwardBasis);

        wishvel[0] = forwardBasis[0] * forwardMove + pml.right[0] * rightMove;
        wishvel[1] = forwardBasis[1] * forwardMove + pml.right[1] * rightMove;
        wishvel[2] = forwardBasis[2] * forwardMove + pml.right[2] * rightMove;

        /*
         * The right/forward Z partial is already binary32 before the doubled
         * up-move is added.
         */
        wishvel[2] += PM_UFO_VERTICAL_SCALE * move->command.upmove;

        memcpy(wishdir, wishvel, sizeof(wishdir));
        wishSpeed = VectorNormalize(wishdir);
        wishSpeed *= commandScale;
        PM_Accelerate(wishdir, wishSpeed, PM_UFO_ACCELERATE);
    }

    {
        int32_t lane = 0;
        for (; lane < 3; ++lane) {
            move->ps->psOrigin[lane] += pml.frametime * move->ps->velocity[lane];
        }
    }
}
