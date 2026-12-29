#include "q_math.h"



/*
 * XSurface row transform.  The point, weighted-point and normal transforms
 * that precede it (CoDUOMP.exe 0x0049e8e0..0x0049e9e6) are defined beside
 * XSurfaceGetVerts in xmodel_assets.c.
 *
 * The Windows client body is CoDUOMP.exe 0x0049e9f0.
 * The Linux dedicated bodies are coduo_lnxded 0x080c5086..0x080c5337.
 * They share signatures, DObjSkelMat layout, output-store order, and the same
 * transformations.  Windows uses compiler-selected lane-specific x87 fold
 * orders under PC=53; Linux folds every dot product in X,Y,Z order under
 * PC=64.  The complete platform bodies preserve that genuine arithmetic
 * distinction.  Each lane is stored to binary32 before the next lane starts.
 */


void XSurfaceTransformVectorRows43(
    const vec3_t vector, const DObjSkelMat *matrix,
    vec3_t out)
{
    out[0] = (float)(
        ((long double)vector[1] * matrix->axis[0][1] +
         (long double)vector[2] * matrix->axis[0][2]) +
        (long double)vector[0] * matrix->axis[0][0]);
    out[1] = (float)(
        ((long double)vector[0] * matrix->axis[1][0] +
         (long double)vector[1] * matrix->axis[1][1]) +
        (long double)vector[2] * matrix->axis[1][2]);
    out[2] = (float)(
        ((long double)vector[0] * matrix->axis[2][0] +
         (long double)vector[1] * matrix->axis[2][1]) +
        (long double)vector[2] * matrix->axis[2][2]);
}
