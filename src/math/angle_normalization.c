#include "q_math.h"

#include <stdint.h>
#ifndef ANGLE_NORMALIZATION_C_DECLS
#define ANGLE_NORMALIZATION_C_DECLS

enum {
    ANGLE_SHORT_MASK = 65535
};
#endif

#define ANGLE_SHORT_SCALE 182.04445f
#define ANGLE_SHORT_TO_DEGREES 0.0054931640625f
#define ANGLE_HALF_CIRCLE 180.0f
#define ANGLE_FULL_CIRCLE 360.0f

/*
 * The BAMS bodies agree across the authoritative binaries:
 *
 *   CoDUOMP.exe                 0x00433cd0, 0x00433d00
 *   uo_cgame_mp_x86.dll        0x3004be30, 0x3004be60
 *   uo_ui_mp_x86.dll           0x40003e00, 0x40003e30
 *   uo_game_mp_x86.dll         0x20018e80, 0x20018eb0
 *   coduo_lnxded               0x08069f27, 0x08069f7a
 *   game.mp.uo.i386.so         RVA 0x0003dc8c, 0x0003dcdf
 *
 * The multiply of two binary32 operands is exact at both original x87
 * precision settings. The native integer cast uses Windows' `_ftol2`
 * conversion before the common low-16-bit mask. Every module compiles this
 * unit /Op, which stores the converted value to binary32 before the scale.
 */
float AngleNormalize360(float angle)
{
    const int packed = (int)(angle * ANGLE_SHORT_SCALE) & ANGLE_SHORT_MASK;

    return (float)packed * ANGLE_SHORT_TO_DEGREES;
}
#ifndef Q_UNIT_PIECES
#include "math/angle_normalize360_accurate.c"
#endif

