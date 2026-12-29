#include "q_math.h"


#include <stdint.h>


/*
 * Complete orientation transform bank.  The 0x138-byte Windows cluster is
 * byte-identical in all four authoritative images:
 *
 *   CoDUOMP.exe                 0x004506f0..0x00450828
 *   uo_cgame_mp_x86.dll        0x3004f4e0..0x3004f618
 *   uo_ui_mp_x86.dll           0x40007510..0x40007648
 *   uo_game_mp_x86.dll         0x20058d00..0x20058e38
 *
 * The Linux engine functions at 0x08087ab5, 0x08087b63, 0x08087bfe, and
 * 0x08087ca7 have the same instruction-level arithmetic as the game-module
 * functions at RVAs 0x0009474a, 0x000947f8, 0x00094893, and 0x0009493c.
 * Linux deliberately stores the origin-relative position deltas as binary32;
 * Windows keeps those three values live in x87 registers.  The platforms also
 * retain different addition orders, so each platform body remains whole.
 */


void OrientationPosToWorldPos(const orientation_t *orientation,
                              const vec3_t position, vec3_t worldPosition)
{
    worldPosition[0] = position[0] * orientation->axis[0][0] + position[1] * orientation->axis[1][0] +
                       position[2] * orientation->axis[2][0] + orientation->origin[0];
    worldPosition[1] = position[0] * orientation->axis[0][1] + position[1] * orientation->axis[1][1] +
                       position[2] * orientation->axis[2][1] + orientation->origin[1];
    worldPosition[2] = position[0] * orientation->axis[0][2] + position[1] * orientation->axis[1][2] +
                       position[2] * orientation->axis[2][2] + orientation->origin[2];
}

void OrientationDirToWorldDir(const orientation_t *orientation,
                              const vec3_t direction, vec3_t worldDirection)
{
    worldDirection[0] = direction[0] * orientation->axis[0][0] + direction[1] * orientation->axis[1][0] + direction[2] * orientation->axis[2][0];
    worldDirection[1] = direction[0] * orientation->axis[0][1] + direction[1] * orientation->axis[1][1] + direction[2] * orientation->axis[2][1];
    worldDirection[2] = direction[0] * orientation->axis[0][2] + direction[1] * orientation->axis[1][2] + direction[2] * orientation->axis[2][2];
}

void OrientationPosFromWorldPos(const orientation_t *orientation,
                                const vec3_t worldPosition, vec3_t position)
{
    const float translated0 = worldPosition[0] - orientation->origin[0];
    const float translated1 = worldPosition[1] - orientation->origin[1];
    const float translated2 = worldPosition[2] - orientation->origin[2];

    {
        int32_t component = 0;
        for (; component < 3; ++component) {
            position[component] =
                (orientation->axis[component][2] * translated2 +
                 orientation->axis[component][1] * translated1) +
                orientation->axis[component][0] * translated0;
        }
    }
}

void OrientationDirFromWorldDir(const orientation_t *orientation,
                                const vec3_t worldDirection, vec3_t direction)
{
    direction[0] = worldDirection[0] * orientation->axis[0][0] + worldDirection[1] * orientation->axis[0][1] + worldDirection[2] * orientation->axis[0][2];
    direction[1] = worldDirection[0] * orientation->axis[1][0] + worldDirection[1] * orientation->axis[1][1] + worldDirection[2] * orientation->axis[1][2];
    direction[2] = worldDirection[0] * orientation->axis[2][0] + worldDirection[1] * orientation->axis[2][1] + worldDirection[2] * orientation->axis[2][2];
}
