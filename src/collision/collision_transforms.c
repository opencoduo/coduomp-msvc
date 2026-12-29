#include "collision_geometry.h"

#include "math/q_math.h"

#include <stdint.h>

#include "math/vector_macros.h"

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])


/*
 * Complete collision-local rotation helper cluster:
 *
 *   RotatePoint          CoDUOMP.exe 0x00425d70, coduo_lnxded 0x08057b18
 *   TransposeMatrix      CoDUOMP.exe 0x00425dc0, coduo_lnxded 0x08057bbf
 *   CreateRotationMatrix CoDUOMP.exe 0x00425df0, coduo_lnxded 0x08057c2a
 *
 * CreateRotationMatrix and TransposeMatrix have common source behavior.
 * RotatePoint retains the genuine per-platform x87 graph below.
 */

void RotatePoint(vec3_t point, vec3_t matrix[3])
{
    vec3_t tvec;

    VectorCopy(point, tvec);
    point[0] = DotProduct(matrix[0], tvec);
    point[1] = DotProduct(matrix[1], tvec);
    point[2] = DotProduct(matrix[2], tvec);
}

void TransposeMatrix(vec3_t matrix[3], vec3_t transpose[3])
{
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            transpose[i][j] = matrix[j][i];
        }
    }
}

void CreateRotationMatrix(const vec3_t angles, vec3_t matrix[3])
{
    AngleVectors(angles, matrix[0], matrix[1], matrix[2]);
    VectorInverse(matrix[1]);
}
