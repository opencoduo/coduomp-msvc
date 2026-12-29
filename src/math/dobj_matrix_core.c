#ifndef DOBJ_MATRIX_CORE_C_DECLS
#define DOBJ_MATRIX_CORE_C_DECLS
#include "q_math.h"

#include <float.h>
#endif /* DOBJ_MATRIX_CORE_C_DECLS */

#if !defined(DOBJ_MATRIX_CORE_C_PIECE) || DOBJ_MATRIX_CORE_C_PIECE == 1
/*
 * Common DObj quaternion/matrix core: CoDUOMP.exe 0x004938c0, 0x00493b70,
 * 0x00493bd0, 0x00493c60, 0x004951a0 and 0x004951f0 (coduo_lnxded
 * 0x080c7d82, 0x080c7f9a, 0x080c8056, 0x080c818e, 0x080c723e, 0x080c72ea).
 */

/* Source: CoDUOMP.exe 0x004938c0. */
/* The three quaternion helpers are declared inline: DObjCalcSkel, their only
 * caller, keeps the calls but is generated without their register-kill
 * information (retail passes the quaternion in EAX afresh at every call,
 * 0x004944be/0x004944d0), which an LTCG inline candidate that is finally not
 * inlined produces. */
inline void DObjQuatToMatrix43(const vec4_t quat, DObjSkelMat *mat)
{
    float xx;
    float yy;
    float zz;
    float lenSq;
    float scale;
    float xs;
    float ys;
    float xy;
    float xz;
    float xw;
    float yz;
    float yw;
    float zw;

    xx = quat[0] * quat[0];
    yy = quat[1] * quat[1];
    zz = quat[2] * quat[2];
    lenSq = xx + yy + zz + quat[3] * quat[3];
    if (lenSq != 0.0f) {
        scale = 2.0f / lenSq;
        xx *= scale;
        yy *= scale;
        zz *= scale;
        xs = quat[0] * scale;
        xy = xs * quat[1];
        xz = xs * quat[2];
        xw = xs * quat[3];
        ys = quat[1] * scale;
        yz = ys * quat[2];
        yw = ys * quat[3];
        zw = quat[3] * quat[2] * scale;

        mat->axis[0][0] = 1.0f - (yy + zz);
        mat->axis[0][1] = xy + zw;
        mat->axis[0][2] = xz - yw;
        mat->axis[1][0] = xy - zw;
        mat->axis[1][1] = 1.0f - (xx + zz);
        mat->axis[1][2] = yz + xw;
        mat->axis[2][0] = xz + yw;
        mat->axis[2][1] = yz - xw;
        mat->axis[2][2] = 1.0f - (xx + yy);
        mat->axis[0][3] = 0.0f;
        mat->axis[1][3] = 0.0f;
        mat->axis[2][3] = 0.0f;
    } else {
        mat->axis[0][0] = 1.0f;
        mat->axis[0][1] = 0.0f;
        mat->axis[0][2] = 0.0f;
        mat->axis[1][0] = 0.0f;
        mat->axis[1][1] = 1.0f;
        mat->axis[1][2] = 0.0f;
        mat->axis[2][0] = 0.0f;
        mat->axis[2][1] = 0.0f;
        mat->axis[2][2] = 1.0f;
        mat->axis[0][3] = 0.0f;
        mat->axis[1][3] = 0.0f;
        mat->axis[2][3] = 0.0f;
    }
}
#endif

#if !defined(DOBJ_MATRIX_CORE_C_PIECE) || DOBJ_MATRIX_CORE_C_PIECE == 2
void DObjMatrixTransformVector43InPlace(vec3_t point, const DObjSkelMat *mat)
{
    float x;
    float y;

    /* Retail 0x493b70 computes x, y, z and stores z first, then x and y:
     * point[2] is written directly once the last read of point is done. */
    x = point[0] * mat->axis[0][0] + point[1] * mat->axis[1][0] + point[2] * mat->axis[2][0] + mat->origin[0];
    y = point[0] * mat->axis[0][1] + point[1] * mat->axis[1][1] + point[2] * mat->axis[2][1] + mat->origin[1];
    point[2] = point[0] * mat->axis[0][2] + point[1] * mat->axis[1][2] + point[2] * mat->axis[2][2] + mat->origin[2];
    point[0] = x;
    point[1] = y;
}

inline void DObjQuatMultiplyIntoFirst(vec4_t quat, const vec4_t rhs)
{
    vec3_t temp;

    /* Retail 0x493bd0 writes w directly once the last read of quat is
     * done, then stores x, y, z. */
    temp[0] = quat[3] * rhs[0] + rhs[1] * quat[2] + rhs[3] * quat[0] - rhs[2] * quat[1];
    temp[1] = rhs[3] * quat[1] - rhs[0] * quat[2] + quat[3] * rhs[1] + rhs[2] * quat[0];
    temp[2] = rhs[3] * quat[2] + quat[1] * rhs[0] - rhs[1] * quat[0] + quat[3] * rhs[2];
    quat[3] = rhs[3] * quat[3] - quat[0] * rhs[0] - quat[1] * rhs[1] - rhs[2] * quat[2];
    quat[0] = temp[0];
    quat[1] = temp[1];
    quat[2] = temp[2];
}

inline void DObjQuatMultiplyIntoSecond(const vec4_t lhs, vec4_t quat)
{
    vec3_t temp;

    /* Retail 0x493c60: as DObjQuatMultiplyIntoFirst, w is stored first. */
    temp[0] = lhs[3] * quat[0] + quat[1] * lhs[2] + quat[3] * lhs[0] - quat[2] * lhs[1];
    temp[1] = quat[3] * lhs[1] - quat[0] * lhs[2] + lhs[3] * quat[1] + quat[2] * lhs[0];
    temp[2] = quat[3] * lhs[2] + lhs[1] * quat[0] - quat[1] * lhs[0] + lhs[3] * quat[2];
    quat[3] = quat[3] * lhs[3] - lhs[0] * quat[0] - lhs[1] * quat[1] - quat[2] * lhs[2];
    quat[0] = temp[0];
    quat[1] = temp[1];
    quat[2] = temp[2];
}
#endif

#if !defined(DOBJ_MATRIX_CORE_C_PIECE) || DOBJ_MATRIX_CORE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x004951a0, the retained copy of the inlined DObj
 * transform; the Mac DObj unit names it LocalMatrixTransformVector43
 * (DObjSkelMat overload). */
void DObjMatrixTransformVector43(const vec3_t point, const DObjSkelMat *mat, vec3_t out)
{
    out[0] = point[0] * mat->axis[0][0] + point[1] * mat->axis[1][0] + point[2] * mat->axis[2][0] + mat->origin[0];
    out[1] = point[0] * mat->axis[0][1] + point[1] * mat->axis[1][1] + point[2] * mat->axis[2][1] + mat->origin[1];
    out[2] = point[0] * mat->axis[0][2] + point[1] * mat->axis[1][2] + point[2] * mat->axis[2][2] + mat->origin[2];
}

/* Source: CoDUOMP.exe 0x004951f0; Mac LocalInvMatrixTransformVector43.
 * coduo_lnxded 0x080c72ea keeps the translated point in one ascending
 * three-float frame array (ebp-0x18/-0x14/-0x10). */
void DObjMatrixInverseTransformVector43(const vec3_t point, const DObjSkelMat *mat, vec3_t out)
{
    vec3_t temp;

    temp[0] = point[0] - mat->origin[0];
    temp[1] = point[1] - mat->origin[1];
    temp[2] = point[2] - mat->origin[2];
    out[0] = temp[0] * mat->axis[0][0] + temp[1] * mat->axis[0][1] + temp[2] * mat->axis[0][2];
    out[1] = temp[0] * mat->axis[1][0] + temp[1] * mat->axis[1][1] + temp[2] * mat->axis[1][2];
    out[2] = temp[0] * mat->axis[2][0] + temp[1] * mat->axis[2][1] + temp[2] * mat->axis[2][2];
}
#endif
