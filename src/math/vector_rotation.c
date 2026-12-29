#include "q_math.h"


#include <stdint.h>
#include <string.h>


/*
 * VectorRotate is byte-identical within the four Windows targets at
 * CoDUOMP.exe 0x004318e0, cgame 0x30049a40, UI 0x40001a10, and game
 * 0x20016a90.  Its first row is accumulated Y,Z,X while the other rows use
 * X,Y,Z.  The Linux engine body at 0x08066b4e and game body at RVA 0x0003a62a
 * use X,Y,Z for every row.  Each dot remains in x87 precision until its final
 * binary32 store.
 */
void VectorRotate(const vec3_t input, const axis_t matrix, vec3_t output)
{
    output[0] = input[0] * matrix[0][0] + input[1] * matrix[0][1] + input[2] * matrix[0][2];
    output[1] = input[0] * matrix[1][0] + input[1] * matrix[1][1] + input[2] * matrix[1][2];
    output[2] = input[0] * matrix[2][0] + input[1] * matrix[2][1] + input[2] * matrix[2][2];
}

/*
 * RotatePointAroundVector is shared by every image.  The four Windows bodies
 * are instruction-identical apart from relocated calls and constants at
 * 0x00431930/0x30049a90/0x40001a60/0x20016ae0.  Linux coduo_lnxded
 * 0x08066bf8 and game RVA 0x0003a6d4 retain the same basis, transpose, two
 * matrix products, and final row transform.
 *
 * Windows forms radians from binary32 pi and 180 constants and uses its
 * characteristic final-row product orders. Linux uses binary64 pi and 180
 * and an X,Y,Z row loop in the game body. This reference reconstructs the
 * Windows body with ordinary float C; the maintained product preserves the
 * distinct Linux arithmetic separately.
 */
void RotatePointAroundVector(vec3_t output, const vec3_t direction,
                             const vec3_t point, float degrees)
{
    axis_t basis;
    axis_t inverse;
    axis_t zRotation;
    axis_t temporary;
    axis_t rotation;
    int row;
    vec3_t right;
    vec3_t up;
    vec3_t forward;
    float radians;

    forward[0] = direction[0];
    forward[1] = direction[1];
    forward[2] = direction[2];
    PerpendicularVector(right, direction);
    CrossProduct(right, forward, up);

    basis[0][0] = right[0];
    basis[1][0] = right[1];
    basis[2][0] = right[2];
    basis[0][1] = up[0];
    basis[1][1] = up[1];
    basis[2][1] = up[2];
    basis[0][2] = forward[0];
    basis[1][2] = forward[1];
    basis[2][2] = forward[2];

    memcpy(inverse, basis, sizeof(inverse));
    inverse[0][1] = basis[1][0];
    inverse[0][2] = basis[2][0];
    inverse[1][0] = basis[0][1];
    inverse[1][2] = basis[2][1];
    inverse[2][0] = basis[0][2];
    inverse[2][1] = basis[1][2];

    memset(zRotation, 0, sizeof(zRotation));
    zRotation[0][0] = zRotation[1][1] = zRotation[2][2] = 1.0f;
    radians = (float)((degrees * 3.1415927410125732f) / 180.0f);
    BG_SinCos(radians, &zRotation[0][1], &zRotation[0][0]);
    zRotation[1][0] = -zRotation[0][1];
    zRotation[1][1] = zRotation[0][0];

    MatrixMultiply(basis, zRotation, temporary);
    MatrixMultiply(temporary, inverse, rotation);

    output[0] = rotation[0][1] * point[1] + rotation[0][2] * point[2] + rotation[0][0] * point[0];
    for (row = 1; row < 3; ++row) {
        const float *axis = rotation[row];
        output[row] = axis[2] * point[2] + (axis[0] * point[0] + axis[1] * point[1]);
    }
}

/*
 * RotateAroundDirection has the same data dependencies in all six images.
 * Windows is byte-identical at 0x00431b50/0x30049cb0/0x40001c80/0x20016d00;
 * Linux agrees at coduo_lnxded 0x08066e65 and game RVA 0x0003a94f.  An
 * unordered yaw follows the rotation path in every body.
 */
void RotateAroundDirection(axis_t axis, float yaw)
{
    PerpendicularVector(axis[1], axis[0]);
    if (yaw != 0.0f) {
        vec3_t right;

        right[0] = axis[1][0];
        right[1] = axis[1][1];
        right[2] = axis[1][2];
        RotatePointAroundVector(axis[1], axis[0], right, yaw);
    }
    CrossProduct(axis[0], axis[1], axis[2]);
}
