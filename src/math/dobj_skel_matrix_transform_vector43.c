#include "q_math.h"



/*
 * DObjSkelMatrixTransformVector43 is the exact Linux game-module name for the
 * padded 0x40-byte DObjSkelMat transform at RVA 0x0003cfad. The Linux engine
 * body at 0x0806936a is byte-identical. The corresponding Windows game-module
 * body at 0x200185c0 is byte-identical to the client-family bodies, whose
 * source name is LocalMatrixTransformVector43.
 *
 * Windows folds X as Z,Y,X and Y/Z as X,Z,Y under PC=53. Linux folds every
 * lane X,Y,Z under PC=64. Both operation graphs store each completed lane to
 * binary32 before beginning the next.
 */
void DObjSkelMatrixTransformVector43(const vec3_t input,
                                     const float matrix[16], vec3_t output)
{
    output[0] = input[0] * matrix[0] + input[1] * matrix[4] + input[2] * matrix[8] + matrix[12];
    output[1] = input[0] * matrix[1] + input[1] * matrix[5] + input[2] * matrix[9] + matrix[13];
    output[2] = input[0] * matrix[2] + input[1] * matrix[6] + input[2] * matrix[10] + matrix[14];
}
