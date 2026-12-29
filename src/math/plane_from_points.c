/* PlaneFromPoints, ProjectPointOnPlane: retail-order piece of vector_normalization_geometry.c; vector_normalization_geometry.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(sqrt, fabs)

/*
 * PlaneFromPoints is byte-identical within Windows at
 * 0x00434530/0x3004c690/0x400046a0/0x200196e0.  Linux retains the same edge,
 * cross-product, zero-test, and distance behavior at engine 0x0806a964 and
 * game RVA 0x0003e7b8.  Windows inlines the same CrossProduct graph that Linux
 * calls; the shared x87 backend supplies PC=53 or PC=64.  On the false path
 * every original leaves plane[3] untouched.  NaN normalization follows the
 * true path.
 */
int32_t PlaneFromPoints(vec4_t plane, const vec3_t point0,
                        const vec3_t point1, const vec3_t point2)
{
    vec3_t edge0;
    vec3_t edge1;

    edge0[0] = point1[0] - point0[0];
    edge0[1] = point1[1] - point0[1];
    edge0[2] = point1[2] - point0[2];
    edge1[0] = point2[0] - point0[0];
    edge1[1] = point2[1] - point0[1];
    edge1[2] = point2[2] - point0[2];
    CrossProduct(edge1, edge0, plane);
    if (VectorNormalize(plane) == 0.0f) {
        return 0;
    }
    plane[3] = ((point0[0] * plane[0]) +
                (point0[1] * plane[1])) +
               (point0[2] * plane[2]);
    return 1;
}

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
void ProjectPointOnPlane(vec3_t output, const vec3_t point,
                         const vec3_t normal)
{
    float lengthSquared;
    float pointScale;
    vec3_t scaledNormal;

    lengthSquared = normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2];
    {
        const float inverseLengthSquared = 1.0f / lengthSquared;

        pointScale = _DotProduct(point, normal) * inverseLengthSquared;

        scaledNormal[0] = inverseLengthSquared * normal[0];
        scaledNormal[1] = inverseLengthSquared * normal[1];
        scaledNormal[2] = inverseLengthSquared * normal[2];
        output[0] = point[0] - scaledNormal[0] * pointScale;
        output[1] = point[1] - scaledNormal[1] * pointScale;
        output[2] = point[2] - scaledNormal[2] * pointScale;
    }
}
