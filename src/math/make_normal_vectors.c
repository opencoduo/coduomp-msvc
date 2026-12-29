/* MakeNormalVectors: retail-order piece of vector_normalization_geometry.c; vector_normalization_geometry.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(sqrt, fabs)

/*
 * The four Windows MakeNormalVectors bodies are byte-identical at
 * 0x00431be0/0x30049d40/0x40001d10/0x20016d90.  Windows folds the dot in
 * x,z,y order under PC=53 and negates the seed through x87.  Linux folds in
 * x,y,z order under PC=64 and toggles the seed sign bit as an integer at
 * coduo_lnxded 0x08066ef7 and game RVA 0x0003a9f5.  Both then perform three
 * independently stored Gram-Schmidt updates, normalize right, and compute
 * CrossProduct(right, forward, up).
 */
void MakeNormalVectors(const vec3_t forward, vec3_t right, vec3_t up)
{
    float dot;

    right[1] = -forward[0];
    right[2] = forward[1];
    right[0] = forward[2];
    dot = _DotProduct(right, forward);
    _VectorMA(right, -dot, forward, right);
    (void)VectorNormalize(right);
    CrossProduct(right, forward, up);
}
