#include "q_math.h"

#include <math.h>
#include <stdint.h>

/* With /Op (in every module, the engine included), sqrt selects the CRT's
 * x87 intrinsic entry rather than the ordinary stack-argument entry. Its argument remains explicitly double;
 * the double fabs scan below uses FABS and binary64 scratch stores. */
#pragma intrinsic(sqrt, fabs)

/*
 * Each Windows function below is byte-identical across CoDUOMP.exe, cgame,
 * UI, and game after normalizing only relocated calls/constants.  Addresses:
 *
 *                         EXE          cgame       UI          game
 *   VectorNormalize       0x004315a0   0x30049700  0x400016d0  0x20016750
 *   VectorNormalize2D     0x00431620   0x30049780  0x40001750  0x200167d0
 *   VectorNormalize4D     0x00431690   0x300497f0  0x400017c0  0x20016840
 *   VectorNormalizeFast   0x00431730   0x30049890  0x40001860  0x200168e0
 *   VectorNormalize2      0x004317c0   0x30049920  0x400018f0  0x20016970
 *
 * VectorNormalize and VectorNormalize2 round the complete three-term squared
 * sum to binary32, pass that value through sqrt, round the length to binary32,
 * and round the reciprocal and each scaled lane to binary32.  A NaN length
 * follows the nonzero branch.  VectorNormalize2 zeroes all output lanes only
 * for an exactly zero length.
 *
 * Linux retains the same store boundaries and branch behavior at engine
 * addresses 0x08066755/0x080667f2/0x0806686a/0x0806692c/0x080669a0 and game
 * RVAs 0x0003a1c3/0x0003a278/0x0003a308/0x0003a3e2/0x0003a466.  The Linux
 * symbols establish VectorNormalize4D as the canonical name; UI's
 * Vector4Normalize and the engine reconstruction's VectorNormalize4 were
 * local naming drift.  Every dimensional body rounds the complete squared
 * sum, square root, reciprocal, and scaled lanes to binary32 at the same
 * points.  Returning float is therefore the common contract even though the
 * i386 ABI carries that already-rounded value in x87 ST0.
 *
 * Linux native bodies evaluate algebra under PC=64; the Windows bodies use
 * PC=53.  Linux VectorNormalizeFast calls its Q_rsqrt body while the optimized
 * Windows bodies inline it.  Both store the half value and final estimate, but
 * the retained multiply chain is genuinely reassociated: Windows uses
 * (estimate * estimate) * halfValue, while Linux uses
 * (halfValue * estimate) * estimate. The period compiler must reproduce this
 * difference when inlining Q_rsqrt under this file's evaluation settings.
 */
float VectorNormalize2D(vec2_t vector)
{
    float length;

    length = vector[0] * vector[0] + vector[1] * vector[1];
    length = (float)sqrt((double)length);
    if (length != 0.0f) {
        const float inverseLength = 1.0f / length;

        vector[0] = vector[0] * inverseLength;
        vector[1] = vector[1] * inverseLength;
    }
    return length;
}
#ifndef Q_UNIT_PIECES
#include "math/vector_normalize.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/vector_normalize4d.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/make_normal_vectors.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/perpendicular_vector.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/plane_from_points.c"
#endif

