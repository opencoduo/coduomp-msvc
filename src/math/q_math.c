#include "q_math.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#pragma intrinsic(acos, sqrt)
#ifndef Q_MATH_C_DECLS
#define Q_MATH_C_DECLS

/* Canonical Quake all-zero vector.  The original images retain identical
 * three-binary32 storage at CoDUOMP.exe 0x0058ec58,
 * uo_cgame_mp_x86.dll 0x30071f58, coduo_lnxded 0x080dd708, and in both game
 * modules.  Consumers take its address as a const vec3_t. */
const vec3_t vec3_origin = {0.0f, 0.0f, 0.0f};
#endif

/*
 * The four authoritative Windows Q_acos bodies are instruction-identical
 * apart from their image-local CRT and constant addresses:
 *
 *   CoDUOMP.exe                 0x004311c0
 *   uo_cgame_mp_x86.dll        0x30049320
 *   uo_ui_mp_x86.dll           0x400012f0
 *   uo_game_mp_x86.dll         0x20016370
 *
 * They narrow the CRT result to binary32 and compare it with binary32 +/-pi.
 * The two Linux bodies at coduo_lnxded 0x08066133 and game.mp.uo.i386.so RVA
 * 0x00039b03 use binary64 +/-pi instead.  Positive rounded pi takes a
 * different branch but returns the same bits.  The negative threshold cannot
 * distinguish any finite acos result because acos is nonnegative, and both
 * bodies pass an unordered NaN through.  The comparison lowering therefore
 * does not require behavior-specific recovered source.
 * The supporting PowerPC executable and game module retain the Windows graph
 * at PEF file offsets 0x000dd4b0 and 0x00017b50 respectively.
 */
float Q_acos(float value)
{
    const float pi = 3.1415927410125732f;
    const float angle = (float)acos((double)value);

    if (angle > pi) {
        return pi;
    }
    if (angle < -pi) {
        return pi;
    }
    return angle;
}
#ifndef Q_UNIT_PIECES
#include "math/dot_product.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/vector_length.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/vector_max.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/vector_distance.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/q_log2.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/clamp_char.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/vector_subtract.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/vector_scale.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/vector_inverse.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/clear_bounds.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/matrix_transpose.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/quat_inverse.c"
#endif

