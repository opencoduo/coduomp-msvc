#include "q_math.h"



/*
 * LocalMatrixTransformVector43 is the client-family name for the padded
 * 0x40-byte DObjSkelMat transform. The authoritative Windows bodies are
 * byte-identical:
 *
 *   CoDUOMP.exe                 0x00433410 and 0x0045d410
 *   uo_cgame_mp_x86.dll        0x3004b570
 *   uo_ui_mp_x86.dll           0x40003540
 *
 * The Windows game-module body at 0x200185c0 has the same machine code, but
 * the exact Linux game-module symbol identifies the server-family source name
 * as DObjSkelMatrixTransformVector43; that entry point is retained separately.
 * Windows folds X as Z,Y,X and Y/Z as X,Z,Y under PC=53. The Linux operation
 * graph folds every lane X,Y,Z under PC=64.
 */
/* CoDUOMP.exe 0x0045d410..0x0045d45f (server game unit; Mac sv_game order
 * SV_XModelDebugBoxes, LocalMatrixTransformVector43, SV_DObjGetTree). The
 * plain sums give retail's z,y,x / x,z,y folds, as in the identical
 * DObjSkelMatrixTransformVector43 body at 0x00433410. */
void LocalMatrixTransformVector43(const vec3_t input, const DObjSkelMat *mat,
                                  vec3_t output)
{
    output[0] = input[0] * mat->axis[0][0] + input[1] * mat->axis[1][0] + input[2] * mat->axis[2][0] + mat->origin[0];
    output[1] = input[0] * mat->axis[0][1] + input[1] * mat->axis[1][1] + input[2] * mat->axis[2][1] + mat->origin[1];
    output[2] = input[0] * mat->axis[0][2] + input[1] * mat->axis[1][2] + input[2] * mat->axis[2][2] + mat->origin[2];
}
