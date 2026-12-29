/* AngleVectors: retail-order piece of angle_vectors.c; angle_vectors.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * AngleVectors is shared by every authoritative image.  The four Windows
 * bodies are instruction-identical apart from relocated constants:
 *
 *   CoDUOMP.exe                 0x004320a0
 *   uo_cgame_mp_x86.dll        0x3004a200
 *   uo_ui_mp_x86.dll           0x400021d0
 *   uo_game_mp_x86.dll         0x20017250
 *
 * They multiply angles by a binary32 pi/180 constant and spill sr*sp and cr*sp
 * before reusing those products.  The two Linux bodies at coduo_lnxded
 * 0x080674ad and game.mp.uo.i386.so RVA 0x0003b068 instead load a binary64
 * pi/180 constant and retain the longer right/up multiply chains.  Their
 * instruction graphs agree after accounting for the game module's PIC base.
 * The Windows operation graph is the reconstruction target. The Linux
 * differences are comparative evidence, not a supported behavior choice.
 *
 * The right/up expressions are Quake 3's (`-1 * sr * sp * cy + -1 * cr * -sy`
 * and so on; the Linux bodies keep those -1 products).  MSVC 7.1 compiles them
 * to the Windows bodies above, and the parenthesised right[0]/right[1] sums
 * leave two code-free records in every inlined copy: CG_OffsetFirstPersonView's
 * bob window needs them to cut before the land-delta store (0x3003fece).
 */

void AngleVectors(const vec3_t angles, vec3_t forward, vec3_t right,
                  vec3_t up)
{
    float sy;
    float cy;
    float sr;
    float cr;
    float sp;
    float cp;
    float angle;

    angle = angles[1] * 0.017453292f;
    BG_SinCos(angle, &sy, &cy);

    angle = angles[0] * 0.017453292f;
    BG_SinCos(angle, &sp, &cp);

    if (forward != NULL) {
        forward[0] = cp * cy;
        forward[1] = cp * sy;
        forward[2] = -sp;
    }

    if (right != NULL || up != NULL) {
        angle = angles[2] * 0.017453292f;
        BG_SinCos(angle, &sr, &cr);

        if (right != NULL) {
            right[0] = (-1 * sr * sp * cy + -1 * cr * -sy);
            right[1] = (-1 * sr * sp * sy + -1 * cr * cy);
            right[2] = -1 * sr * cp;
        }

        if (up != NULL) {
            up[0] = (cr * sp * cy + -sr * -sy);
            up[1] = (cr * sp * sy + -sr * cy);
            up[2] = cr * cp;
        }
    }
}
