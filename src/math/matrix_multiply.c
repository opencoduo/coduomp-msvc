#include "q_math.h"

#include <string.h>



/*
 * The four authoritative Windows MatrixMultiply bodies are byte-identical:
 *
 *   CoDUOMP.exe                 0x00432450
 *   uo_cgame_mp_x86.dll        0x3004a5b0
 *   uo_ui_mp_x86.dll           0x40002580
 *   uo_game_mp_x86.dll         0x20017600
 *
 * The corresponding MatrixMultiplyEquals bodies are likewise byte-identical
 * at 0x00432530, 0x3004a690, 0x40002660, and 0x200176e0. Windows retains the
 * compiler-selected term order for every output cell and evaluates each
 * unspilled x87 chain under the process PC=53 policy.
 *
 * The two authoritative Linux MatrixMultiply bodies are byte-identical at
 * coduo_lnxded 0x080678fc and game.mp.uo.i386.so RVA 0x0003b508. Their
 * MatrixMultiplyEquals bodies are byte-identical at 0x08067b08 and RVA
 * 0x0003b714. Linux folds every dot in k=0,1,2 order under PC=64.
 *
 * All targets store output cells in row-major order. MatrixMultiplyEquals
 * first buffers rows 0 and 1, writes row 2 directly, then copies the buffered
 * binary32 values back with integer moves. That order is part of its in-place
 * behavior and is retained below.
 */

void MatrixMultiply(axis_t left, axis_t right, axis_t output)
{
    output[0][0] = left[0][0] * right[0][0] + left[0][1] * right[1][0] + left[0][2] * right[2][0];
    output[0][1] = left[0][0] * right[0][1] + left[0][1] * right[1][1] + left[0][2] * right[2][1];
    output[0][2] = left[0][0] * right[0][2] + left[0][1] * right[1][2] + left[0][2] * right[2][2];
    output[1][0] = left[1][0] * right[0][0] + left[1][1] * right[1][0] + left[1][2] * right[2][0];
    output[1][1] = left[1][0] * right[0][1] + left[1][1] * right[1][1] + left[1][2] * right[2][1];
    output[1][2] = left[1][0] * right[0][2] + left[1][1] * right[1][2] + left[1][2] * right[2][2];
    output[2][0] = left[2][0] * right[0][0] + left[2][1] * right[1][0] + left[2][2] * right[2][0];
    output[2][1] = left[2][0] * right[0][1] + left[2][1] * right[1][1] + left[2][2] * right[2][1];
    output[2][2] = left[2][0] * right[0][2] + left[2][1] * right[1][2] + left[2][2] * right[2][2];
}

void MatrixMultiplyEquals(axis_t left, axis_t right)
{
    vec3_t buffered[2];

    buffered[0][0] = left[0][0] * right[0][0] + left[0][1] * right[1][0] + left[0][2] * right[2][0];
    buffered[0][1] = left[0][0] * right[0][1] + left[0][1] * right[1][1] + left[0][2] * right[2][1];
    buffered[0][2] = left[0][0] * right[0][2] + left[0][1] * right[1][2] + left[0][2] * right[2][2];
    buffered[1][0] = left[1][0] * right[0][0] + left[1][1] * right[1][0] + left[1][2] * right[2][0];
    buffered[1][1] = left[1][0] * right[0][1] + left[1][1] * right[1][1] + left[1][2] * right[2][1];
    buffered[1][2] = left[1][0] * right[0][2] + left[1][1] * right[1][2] + left[1][2] * right[2][2];
    right[2][0] = left[2][0] * right[0][0] + left[2][1] * right[1][0] + left[2][2] * right[2][0];
    right[2][1] = left[2][0] * right[0][1] + left[2][1] * right[1][1] + left[2][2] * right[2][1];
    right[2][2] = left[2][0] * right[0][2] + left[2][1] * right[1][2] + left[2][2] * right[2][2];

    memcpy(&right[0][0], &buffered[0][0], sizeof(right[0][0]));
    memcpy(&right[0][1], &buffered[0][1], sizeof(right[0][1]));
    memcpy(&right[0][2], &buffered[0][2], sizeof(right[0][2]));
    memcpy(&right[1][0], &buffered[1][0], sizeof(right[1][0]));
    memcpy(&right[1][1], &buffered[1][1], sizeof(right[1][1]));
    memcpy(&right[1][2], &buffered[1][2], sizeof(right[1][2]));
}
