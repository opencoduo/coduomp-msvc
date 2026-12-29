#include "q_math.h"



/*
 * DObjSkelMatrixMultiply43 composes a padded 0x40-byte DObj skeleton matrix
 * with a compact 0x30-byte affine matrix and writes a compact matrix.  The
 * four authoritative Windows bodies are byte-identical:
 *
 *   CoDUOMP.exe                 0x004328a0
 *   uo_cgame_mp_x86.dll        0x3004aa00
 *   uo_ui_mp_x86.dll           0x400029d0
 *   uo_game_mp_x86.dll         0x20017a50
 *
 * The Linux engine body at 0x080682e5 is byte-identical to the Linux game
 * module symbol at RVA 0x0003bef1.  Both platform families implement the same
 * affine composition and column-major store order, but Windows retains an
 * irregular compiler-selected term order under PC=53 while Linux folds every
 * dot in X,Y,Z order under PC=64.  The supporting PowerPC game_mp.dll body at
 * file offset 0x00016810 has the same mixed matrix layouts, composition, and
 * store order, expressed with PPC fused multiply-add instructions.  Preserve
 * complete authoritative platform bodies.
 *
 * This independent MSVC reference uses ordinary float dot products. The
 * period compiler selects the instruction order described above.
 */

void DObjSkelMatrixMultiply43(const DObjSkelMat *left, const matrix43_t *right, matrix43_t *output)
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

/*
 * DObjSkel2MatrixMultiply43 composes a padded 0x40-byte DObj skeleton matrix
 * with a compact 0x30-byte affine matrix and writes a padded record, on every
 * platform.  The Windows bodies the world-tag/bone lookups actually call are
 * byte-identical over their complete 0x14a-byte extent (SHA-256
 * 02a097d103dfe6540225f27cb9bff507b031f537857a6371c7ebbed08ece119e):
 *
 *   CoDUOMP.exe                 0x004329d0
 *   uo_cgame_mp_x86.dll        0x3004ab30
 *   uo_ui_mp_x86.dll           0x40002b00
 *   uo_game_mp_x86.dll         0x20017b80
 *
 * uo_game_mp_x86.dll's only two calls of 0x20017b80 are
 * G_DObjGetWorldBoneIndexMatrix (0x20052920) and G_DObjGetWorldTagMatrix
 * (0x20052a10); the cgame/ui copies are the same body.
 * A compact-row sibling (CoDUOMP.exe 0x00432640, uo_cgame_mp_x86.dll
 * 0x3004a7a0, uo_ui_mp_x86.dll 0x40002770, uo_game_mp_x86.dll 0x200177f0;
 * SHA-256 c644b145...) also exists byte-identical in all four binaries but has
 * ZERO callers in uo_game_mp_x86.dll; an earlier reconstruction adapted the
 * two game-module call sites to that dead body through a row-conversion shim,
 * which reversed the composition (entity-first instead of bone-first, with the
 * translation rotated by the inverse entity axis).
 *
 * The irregular term order below is 0x20017b80's.  Native x87 builds state
 * that order directly; the portable Windows path uses binary64 intermediates
 * to model the process PC=53 control-word policy.  The homogeneous 1.0f lane
 * is stored before the final origin-Z store, as in the original.
 *
 * In this independent MSVC reference, ordinary float X/Y/Z expressions
 * reproduce that instruction order and scheduling without an adapter.
 */
void DObjSkel2MatrixMultiply43(const DObjSkelMat *left, const matrix43_t *right, DObjSkelMat *output)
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

    output->axis[0][3] = 0.0f;
    output->axis[1][3] = 0.0f;
    output->axis[2][3] = 0.0f;

    output->origin[0] = left->origin[0] * right->axis[0][0] + left->origin[1] * right->axis[1][0] + left->origin[2] * right->axis[2][0] + right->origin[0];
    output->origin[1] = left->origin[0] * right->axis[0][1] + left->origin[1] * right->axis[1][1] + left->origin[2] * right->axis[2][1] + right->origin[1];
    output->origin[2] = left->origin[0] * right->axis[0][2] + left->origin[1] * right->axis[1][2] + left->origin[2] * right->axis[2][2] + right->origin[2];
    output->origin[3] = 1.0f;
}
