#include "bg_pmove.h"

#include "math/q_math.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#pragma intrinsic(sqrt)

enum {
    PM_MOVEMENT_DIR_LIMIT = 90
};

#define PM_MOVEMENT_DIR_DISTANCE_FACTOR 5.0f
#define PM_MOVEMENT_DIR_YAW_FLIP 180.0f

/*
 * Canonical Quake3/CoD post-move direction helper.  The two authoritative
 * Windows module bodies are instruction-identical apart from relocated globals
 * and callees:
 *
 *   uo_cgame_mp_x86.dll  0x300089f0..0x30008bfe
 *   uo_game_mp_x86.dll   0x200087a0..0x200089ae
 *
 * Linux game retains the same prone, ladder, displacement, backpedal, clamp,
 * signed-byte, and zero-result decisions at 0x00023f62..0x000242b1.  Its only
 * material arithmetic difference here is the displacement length: Windows
 * calls the CRT square-root intrinsic with the live z+y+x x87 sum, whereas
 * Linux stores its x+y+z sum as binary64 for glibc sqrt. Both narrow the
 * returned length to binary32.
 */
void PM_SetMovementDir(void)
{
    playerState_t *const ps = pm->ps;
    const uint32_t playerStateFlags = ps->playerStateFlags;

    if ((playerStateFlags & PMF_PRONE) != 0 &&
        (ps->entityStateFlags & EF_RESTRICTED_MASK) == 0) {
        int32_t direction = (int32_t)AngleDelta(ps->proneDirection, ps->viewAngles[1]);

        if (abs(direction) > PM_MOVEMENT_DIR_LIMIT) {
            direction = direction > 0 ? PM_MOVEMENT_DIR_LIMIT
                                      : -PM_MOVEMENT_DIR_LIMIT;
        }
        ps->movementDir = (int32_t)(int8_t)direction;
        return;
    }

    if ((playerStateFlags & PMF_LADDER) != 0) {
        const float ladderYaw = vectoyaw(ps->ladderNormal) + PM_MOVEMENT_DIR_YAW_FLIP;
        int32_t direction = (int32_t)AngleDelta(ladderYaw, ps->viewAngles[1]);

        if (abs(direction) > PM_MOVEMENT_DIR_LIMIT) {
            direction = direction > 0 ? PM_MOVEMENT_DIR_LIMIT
                                      : -PM_MOVEMENT_DIR_LIMIT;
        }
        ps->movementDir = (int32_t)(int8_t)direction;
        return;
    }

    {
    float distance;
    volatile float length;

        vec3_t displacement;
        const int8_t forwardMove = pm->command.forwardmove;

        displacement[0] = ps->psOrigin[0] - pml.previousOrigin[0];
        displacement[1] = ps->psOrigin[1] - pml.previousOrigin[1];
        displacement[2] = ps->psOrigin[2] - pml.previousOrigin[2];

        if ((forwardMove == 0 && pm->command.rightmove == 0) ||
            ps->groundEntityNum == ENTITYNUM_NONE) {
            ps->movementDir = 0;
            return;
        }


        /* Preserve the root's float store/reload before the distance local. */
        length = (float)sqrt((double)(displacement[0] * displacement[0] + displacement[1] * displacement[1] + displacement[2] * displacement[2]));
        distance = length;

        if (distance == 0.0f ||
            !(pml.frametime * PM_MOVEMENT_DIR_DISTANCE_FACTOR < distance)) {
            ps->movementDir = 0;
            return;
        }

        {
            vec3_t directionVector;
            int32_t direction;

            (void)VectorNormalize2(displacement, directionVector);
            vectoangles(directionVector, directionVector);
            direction = (int32_t)AngleDelta(directionVector[1], ps->viewAngles[1]);

            if (forwardMove < 0) {
                direction = (int32_t)AngleNormalize180(direction + PM_MOVEMENT_DIR_YAW_FLIP);
            }

            if (abs(direction) > PM_MOVEMENT_DIR_LIMIT) {
                direction = direction > 0 ? PM_MOVEMENT_DIR_LIMIT
                                          : -PM_MOVEMENT_DIR_LIMIT;
            }
            ps->movementDir = (int32_t)(int8_t)direction;
        }
    }
}
