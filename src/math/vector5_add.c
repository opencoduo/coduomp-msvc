/* _Vector5Add, _Vector5Scale, _Vector53Copy: retail-order piece of vector_lane_ops.c; vector_lane_ops.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <stdint.h>

void _Vector5Add(const float first[5], const float second[5],
                 float result[5])
{
    {
        int32_t lane = 0;
        for (; lane < 5; ++lane) {
            result[lane] = first[lane] + second[lane];
        }
    }
}

void _Vector5Scale(const float input[5], float scale, float result[5])
{
    {
        int32_t lane = 0;
        for (; lane < 5; ++lane) {
            result[lane] = input[lane] * scale;
        }
    }
}

void _Vector53Copy(const uint32_t input[3], uint32_t result[3])
{
    {
        int32_t lane = 0;
        for (; lane < 3; ++lane) {
            result[lane] = input[lane];
        }
    }
}
