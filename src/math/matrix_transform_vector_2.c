/* MatrixTransformVector: retail-order piece of matrix_transform_vector.c; matrix_transform_vector.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

/*
 * MatrixTransformVector is present in every authoritative image.  The four
 * Windows bodies are instruction-identical:
 *
 *   CoDUOMP.exe                 0x00433320
 *   uo_cgame_mp_x86.dll        0x3004b480
 *   uo_ui_mp_x86.dll           0x40003450
 *   uo_game_mp_x86.dll         0x200184d0
 *
 * Windows evaluates output lane zero in Y,Z,X product order; lanes one and
 * two use X,Y,Z order.  Linux coduo_lnxded 0x08069154 and game module RVA
 * 0x0003cd97 are instruction-equivalent after ABI setup and use X,Y,Z for all
 * lanes.  The ordinary XYZ source below reproduces the Windows operation
 * graph with the period compiler.  Each dot remains unspilled until its final
 * binary32 store.
 */
void MatrixTransformVector(const vec3_t input, const axis_t matrix,
                           vec3_t output)
{
    output[0] = input[0] * matrix[0][0] + input[1] * matrix[1][0] + input[2] * matrix[2][0];
    output[1] = input[0] * matrix[0][1] + input[1] * matrix[1][1] + input[2] * matrix[2][1];
    output[2] = input[0] * matrix[0][2] + input[1] * matrix[1][2] + input[2] * matrix[2][2];
}
