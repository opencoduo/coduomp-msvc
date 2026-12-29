#include "q_math.h"



/*
 * The four authoritative Windows bodies are byte-identical:
 *
 *   CoDUOMP.exe                 0x004333c0
 *   uo_cgame_mp_x86.dll        0x3004b520
 *   uo_ui_mp_x86.dll           0x400034f0
 *   uo_game_mp_x86.dll         0x20018570
 *
 * Windows folds the X output in Y,Z,X order and the remaining outputs in
 * X,Y,Z order under the process PC=53 policy. The two authoritative Linux
 * bodies are likewise byte-identical at coduo_lnxded 0x080692a8 and
 * game.mp.uo.i386.so RVA 0x0003ceeb, but fold every output in X,Y,Z order
 * under PC=64. Each output is stored to binary32 before the next lane begins,
 * preserving the original progressive behavior when input and output overlap.
 *
 * The supporting Mac cgame and game modules retain the exact
 * MatrixTransformVector43 name and the compact 0x30-byte layout.
 */
void MatrixTransformVector43(const vec3_t input,
                             const matrix43_t *matrix, vec3_t output)
{
    output[0] = input[0] * matrix->axis[0][0] + input[1] * matrix->axis[1][0] + input[2] * matrix->axis[2][0] + matrix->origin[0];
    output[1] = input[0] * matrix->axis[0][1] + input[1] * matrix->axis[1][1] + input[2] * matrix->axis[2][1] + matrix->origin[1];
    output[2] = input[0] * matrix->axis[0][2] + input[1] * matrix->axis[1][2] + input[2] * matrix->axis[2][2] + matrix->origin[2];
}
