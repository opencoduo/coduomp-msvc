#include "bg_bullet.h"

#include "reference_crt.h"
#include "math/q_math.h"

#include <math.h>
#include <stdint.h>
#pragma intrinsic(tan)


enum {
    BG_BULLET_VECTOR_LANES = 3
};

#define BG_BULLET_TRACE_DISTANCE 10000.0f

/*
 * Complete random bullet-spread subsystem.  The Windows cgame/game bodies are
 * instruction-identical after relocating constants, calls, and data:
 *
 *   uo_cgame_mp_x86.dll  gunrandom 0x30049270, BG_Bullet_Endpos 0x3000fa20
 *   uo_game_mp_x86.dll   gunrandom 0x200162c0, BG_Bullet_Endpos 0x2000f7d0
 *
 * Linux game retains the same random-disk and endpoint geometry at RVAs
 * 0x000399e0 and 0x0003011c.  Whole platform bodies preserve the genuine CRT,
 * constant-width, tangent boundary, and lateral-product spill differences.
 */

void BG_Bullet_Endpos(float spread, vec3_t end,
                      const float *muzzlePoints)
{
    const float *const forward = muzzlePoints;
    const float *const right = muzzlePoints + 3;
    const float *const up = muzzlePoints + 6;
    const float *const origin = muzzlePoints + 9;
    float randomRight;
    float randomUp;
    float radius;

    float radians = spread * 3.1415927f;

    radians *= 0.0055555557f;
    radius = (float)tan((double)radians);
    radius *= BG_BULLET_TRACE_DISTANCE;

    gunrandom(&randomRight, &randomUp);

    {
        const float lateralRight = randomRight * radius;
        const float lateralUp = randomUp * radius;

        {
            int32_t lane = 0;
            for (; lane < BG_BULLET_VECTOR_LANES; ++lane) {
                end[lane] = forward[lane] * BG_BULLET_TRACE_DISTANCE + origin[lane];
            }
        }
        {
            int32_t lane = 0;
            for (; lane < BG_BULLET_VECTOR_LANES; ++lane) {
                end[lane] = lateralRight * right[lane] + end[lane];
            }
        }
        {
            int32_t lane = 0;
            for (; lane < BG_BULLET_VECTOR_LANES; ++lane) {
                end[lane] = lateralUp * up[lane] + end[lane];
            }
        }
    }
}

#undef BG_BULLET_TRACE_DISTANCE
