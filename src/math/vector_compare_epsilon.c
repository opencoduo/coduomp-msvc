#include "q_math.h"
#include "qcommon/q_shared_types.h"



#ifdef VECTOR_COMPARE_EPSILON_POOLED
/* The game module reads the pooled literal (retail 0x2007d090) and keeps no
 * file-static object; cgame and ui read theirs too (0x3007bd80,
 * 0x40035970). The engine body reads the pool as well (fcomp [0x005b9ca0],
 * q_math's pass before -pi): pooled. */
#define s_vectorCompareEpsilonSquared 1.0000001111620804e-6f
#else
static const float s_vectorCompareEpsilonSquared =
    1.0000001111620804e-6f;
#endif

/*
 * The four original Windows bodies have identical instructions except for
 * the relocated address of the shared 0x358637be threshold:
 *
 *   CoDUOMP.exe                 0x004313b0
 *   uo_cgame_mp_x86.dll        0x30049510
 *   uo_ui_mp_x86.dll           0x400014e0
 *   uo_game_mp_x86.dll         0x20016560
 *
 * They subtract first[i] - second[i], store that difference to binary32,
 * reload and square it. Unordered inputs follow the continue path. The Linux
 * bodies at coduo_lnxded
 * 0x080664a8 and game.mp.uo.i386.so RVA 0x00039ed9 instead compute the
 * subtraction twice without a spill and multiply the two x87 results. Preserve
 * the platform arithmetic variants because the binary32 spill changes the
 * squared value. FCOMP versus FUCOMPP is compiler lowering, not a second
 * source-level behavior distinction; both take the same unordered path.
 */
int32_t VectorCompareEpsilon(const vec3_t first, const vec3_t second)
{
    {
        int32_t component = 0;
        for (; component < 3; ++component) {
            if ((first[component] - second[component]) * (first[component] - second[component]) > s_vectorCompareEpsilonSquared) {
                return qfalse;
            }
        }
    }

    return qtrue;
}
