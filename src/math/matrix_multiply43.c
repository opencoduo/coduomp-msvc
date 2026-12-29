#include "q_math.h"



/*
 * The four authoritative Windows MatrixMultiply43 bodies are byte-identical:
 *
 *   CoDUOMP.exe                 0x00432770
 *   uo_cgame_mp_x86.dll        0x3004a8d0
 *   uo_ui_mp_x86.dll           0x400028a0
 *   uo_game_mp_x86.dll         0x20017920
 *
 * The two Linux bodies are likewise byte-identical at coduo_lnxded
 * 0x08068010 and game.mp.uo.i386.so RVA 0x0003bc1c.  The targets agree on
 * the compact matrix43_t layout, output-store order, and affine formula.
 * Windows retains a compiler-selected product order under PC=53; Linux folds
 * every cell in axis 0,1,2 order under PC=64. MSVC reproduces the complete
 * Windows body from the ordinary unrolled expressions below.
 *
 * The adjacent Linux engine body at 0x08067d3b is MatrixMultiply34, not a
 * second MatrixMultiply43 representation: its 725 bytes exactly match the
 * game module's exported MatrixMultiply34 at RVA 0x0003b947.
 */


void MatrixMultiply43(const matrix43_t *left, const matrix43_t *right,
                      matrix43_t *output)
{
    output->axis[0][0] = left->axis[0][0] * right->axis[0][0] + left->axis[0][1] * right->axis[1][0] + left->axis[0][2] * right->axis[2][0];
    output->axis[1][0] = left->axis[1][0] * right->axis[0][0] + left->axis[1][1] * right->axis[1][0] + left->axis[1][2] * right->axis[2][0];
    output->axis[2][0] = left->axis[2][0] * right->axis[0][0] + left->axis[2][1] * right->axis[1][0] + left->axis[2][2] * right->axis[2][0];
    output->axis[0][1] = left->axis[0][0] * right->axis[0][1] + left->axis[0][1] * right->axis[1][1] + left->axis[0][2] * right->axis[2][1];
    output->axis[1][1] = left->axis[1][0] * right->axis[0][1] + left->axis[1][1] * right->axis[1][1] + left->axis[1][2] * right->axis[2][1];
    output->axis[2][1] = left->axis[2][0] * right->axis[0][1] + left->axis[2][1] * right->axis[1][1] + left->axis[2][2] * right->axis[2][1];
    output->axis[0][2] = left->axis[0][0] * right->axis[0][2] + left->axis[0][1] * right->axis[1][2] + left->axis[0][2] * right->axis[2][2];
    output->axis[1][2] = left->axis[1][0] * right->axis[0][2] + left->axis[1][1] * right->axis[1][2] + left->axis[1][2] * right->axis[2][2];
    output->axis[2][2] = left->axis[2][0] * right->axis[0][2] + left->axis[2][1] * right->axis[1][2] + left->axis[2][2] * right->axis[2][2];
    output->origin[0] = left->origin[0] * right->axis[0][0] + left->origin[1] * right->axis[1][0] + left->origin[2] * right->axis[2][0] + right->origin[0];
    output->origin[1] = left->origin[0] * right->axis[0][1] + left->origin[1] * right->axis[1][1] + left->origin[2] * right->axis[2][1] + right->origin[1];
    output->origin[2] = left->origin[0] * right->axis[0][2] + left->origin[1] * right->axis[1][2] + left->origin[2] * right->axis[2][2] + right->origin[2];
}
