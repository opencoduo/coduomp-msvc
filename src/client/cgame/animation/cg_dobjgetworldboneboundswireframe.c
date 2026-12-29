// Source: uo_cgame_mp_x86.dll 0x30020190..0x30020538
//
// This is the recovered parent of the former 0x300201b2 mid-function fragment.
// It first builds the 24 local bone-box edge endpoints, then rotates every point
// through the entity's negate-right axis and adds the entity origin.

#include "client/cgame/client_recovered.h"
#include "math/vector_macros.h"

/* 0x3001ffd0 (functions/recovered_math_transform_leaves.c); LTCG inlines it. */
void TransformPoint(const vec3_t in, const DObjSkelMat *m, vec3_t out);

qboolean CG_DObjGetWorldBoneBoundsWireframe(DObj *obj, centity_t *cent, const char *tagName, vec3_t points[24])
{
    vec3_t out;
    DObjSkelMat mat;
    int i;

    if (!CG_DObjGetBoneBoundsWireframe(obj, tagName, points))
        return qfalse;

    AngleVectors(cent->lerpAngles, mat.axis[0], mat.axis[1], mat.axis[2]);
    mat.axis[1][0] = -mat.axis[1][0];
    mat.axis[1][1] = -mat.axis[1][1];
    mat.axis[1][2] = -mat.axis[1][2];
    VectorCopy(cent->lerpOrigin, mat.origin);

    for (i = 0; i < 24; i++) {
        TransformPoint(points[i], &mat, out);
        VectorCopy(out, points[i]);
    }
    return qtrue;
}
