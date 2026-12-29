#include "q_math.h"

/* uo_game_mp_x86.dll RVA 0x164f0: three ordered raw-word copies. */
void _VectorCopy(const vec3_t source, vec3_t destination)
{
    {
        int lane = 0;
        for (; lane < 3; ++lane) {
            destination[lane] = source[lane];
        }
    }
}
