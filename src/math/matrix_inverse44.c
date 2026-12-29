#include "q_math.h"

#include <string.h>

/*
 * The four authoritative Windows bodies are byte-identical except for their
 * image-local binary32 1.0 address:
 *
 *   CoDUOMP.exe                 0x00432d30
 *   uo_cgame_mp_x86.dll        0x3004ae90
 *   uo_ui_mp_x86.dll           0x40002e60
 *   uo_game_mp_x86.dll         0x20017ee0
 *
 * Linux retains the same column extraction, minors, adjugate, determinant,
 * and final scaling at coduo_lnxded 0x08068b35 and game.mp.uo.i386.so RVA
 * 0x0003c76d.  Their x87 sequences agree except for FLD1 in the engine versus
 * a load of the same exact binary32 1.0 in the PIC module.  The supporting Mac
 * executable retains MatrixInverse44 at PEF
 * address 0x000dbeb0 with the same formula but fused binary32 PowerPC
 * arithmetic.  All original bodies intentionally omit a singular-matrix
 * guard and snapshot the complete input before writing output, making
 * identical or overlapping input/output storage safe.
 *
 * Windows keeps each positive and negative three-term cofactor group live and
 * performs one final subtraction before the binary32 store.  Linux stores the
 * positive group to binary32, reloads it, then subtracts the negative group.
 * Their determinant fold orders also differ. With /Op, MSVC reproduces the
 * complete Windows body from the separate float assignments below.
 */
void MatrixInverse44(float input[16], float output[16])
{
    float source[16];
    float products[12];
    float determinant;
    int index;

    for (index = 0; index < 4; ++index) {
        memcpy(&source[index], &input[index * 4], sizeof(source[index]));
        memcpy(&source[index + 4], &input[index * 4 + 1], sizeof(source[index]));
        memcpy(&source[index + 8], &input[index * 4 + 2], sizeof(source[index]));
        memcpy(&source[index + 12], &input[index * 4 + 3], sizeof(source[index]));
    }

    products[0] = source[10] * source[15];
    products[1] = source[11] * source[14];
    products[2] = source[9] * source[15];
    products[3] = source[11] * source[13];
    products[4] = source[9] * source[14];
    products[5] = source[10] * source[13];
    products[6] = source[8] * source[15];
    products[7] = source[11] * source[12];
    products[8] = source[8] * source[14];
    products[9] = source[10] * source[12];
    products[10] = source[8] * source[13];
    products[11] = source[9] * source[12];

    output[0] = products[0] * source[5] + products[3] * source[6] + products[4] * source[7];
    output[0] -= products[1] * source[5] + products[2] * source[6] + products[5] * source[7];
    output[1] = products[1] * source[4] + products[6] * source[6] + products[9] * source[7];
    output[1] -= products[0] * source[4] + products[7] * source[6] + products[8] * source[7];
    output[2] = products[2] * source[4] + products[7] * source[5] + products[10] * source[7];
    output[2] -= products[3] * source[4] + products[6] * source[5] + products[11] * source[7];
    output[3] = products[5] * source[4] + products[8] * source[5] + products[11] * source[6];
    output[3] -= products[4] * source[4] + products[9] * source[5] + products[10] * source[6];
    output[4] = products[1] * source[1] + products[2] * source[2] + products[5] * source[3];
    output[4] -= products[0] * source[1] + products[3] * source[2] + products[4] * source[3];
    output[5] = products[0] * source[0] + products[7] * source[2] + products[8] * source[3];
    output[5] -= products[1] * source[0] + products[6] * source[2] + products[9] * source[3];
    output[6] = products[3] * source[0] + products[6] * source[1] + products[11] * source[3];
    output[6] -= products[2] * source[0] + products[7] * source[1] + products[10] * source[3];
    output[7] = products[4] * source[0] + products[9] * source[1] + products[10] * source[2];
    output[7] -= products[5] * source[0] + products[8] * source[1] + products[11] * source[2];

    products[0] = source[2] * source[7];
    products[1] = source[3] * source[6];
    products[2] = source[1] * source[7];
    products[3] = source[3] * source[5];
    products[4] = source[1] * source[6];
    products[5] = source[2] * source[5];
    products[6] = source[0] * source[7];
    products[7] = source[3] * source[4];
    products[8] = source[0] * source[6];
    products[9] = source[2] * source[4];
    products[10] = source[0] * source[5];
    products[11] = source[1] * source[4];

    output[8] = products[0] * source[13] + products[3] * source[14] + products[4] * source[15];
    output[8] -= products[1] * source[13] + products[2] * source[14] + products[5] * source[15];
    output[9] = products[1] * source[12] + products[6] * source[14] + products[9] * source[15];
    output[9] -= products[0] * source[12] + products[7] * source[14] + products[8] * source[15];
    output[10] = products[2] * source[12] + products[7] * source[13] + products[10] * source[15];
    output[10] -= products[3] * source[12] + products[6] * source[13] + products[11] * source[15];
    output[11] = products[5] * source[12] + products[8] * source[13] + products[11] * source[14];
    output[11] -= products[4] * source[12] + products[9] * source[13] + products[10] * source[14];
    output[12] = products[1] * source[9] + products[2] * source[10] + products[5] * source[11];
    output[12] -= products[0] * source[9] + products[3] * source[10] + products[4] * source[11];
    output[13] = products[0] * source[8] + products[7] * source[10] + products[8] * source[11];
    output[13] -= products[1] * source[8] + products[6] * source[10] + products[9] * source[11];
    output[14] = products[3] * source[8] + products[6] * source[9] + products[11] * source[11];
    output[14] -= products[2] * source[8] + products[7] * source[9] + products[10] * source[11];
    output[15] = products[4] * source[8] + products[9] * source[9] + products[10] * source[10];
    output[15] -= products[5] * source[8] + products[8] * source[9] + products[11] * source[10];

    determinant = source[0] * output[0] + source[1] * output[1]
        + source[2] * output[2] + source[3] * output[3];
    determinant = 1.0f / determinant;
    for (index = 0; index < 16; ++index) {
        output[index] *= determinant;
    }
}
