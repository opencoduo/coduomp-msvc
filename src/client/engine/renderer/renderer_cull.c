#include "backend.h"

#include "gl_state.h"
#include "renderer_cvars.h"

/* Source: CoDUOMP.exe 0x004e3300..0x004e390e.
 * Provisional name: the Windows body performs the established id-renderer
 * R_CullLocalBox operation. LTCG unrolled all eight local bounds corners and
 * their orientation transforms before the four-plane classification. */
cull_result_t R_CullLocalBox(const vec3_t bounds[2])
{
    int32_t i;
    int32_t j;
    vec3_t transformed[8];
    float dists[8];
    vec3_t v;
    const renderer_frustum_plane_t *frust;
    int32_t anyBack;
    int32_t front;
    int32_t back;

    /* Quake III R_CullLocalBox: retail's 0x8c frame is exactly
     * transformed[8], dists[8] and v. */
    if (r_nocull->integer != 0)
        return CULL_CLIP;

    /* transform into world space */
    for (i = 0; i < 8; i++) {
        v[0] = bounds[i & 1][0];
        v[1] = bounds[(i >> 1) & 1][1];
        v[2] = bounds[(i >> 2) & 1][2];

        transformed[i][0] = tr.orientation.origin[0];
        transformed[i][1] = tr.orientation.origin[1];
        transformed[i][2] = tr.orientation.origin[2];
        transformed[i][0] = transformed[i][0] + tr.orientation.axis[0][0] * v[0];
        transformed[i][1] = transformed[i][1] + tr.orientation.axis[0][1] * v[0];
        transformed[i][2] = transformed[i][2] + tr.orientation.axis[0][2] * v[0];
        transformed[i][0] = transformed[i][0] + tr.orientation.axis[1][0] * v[1];
        transformed[i][1] = transformed[i][1] + tr.orientation.axis[1][1] * v[1];
        transformed[i][2] = transformed[i][2] + tr.orientation.axis[1][2] * v[1];
        transformed[i][0] = transformed[i][0] + tr.orientation.axis[2][0] * v[2];
        transformed[i][1] = transformed[i][1] + tr.orientation.axis[2][1] * v[2];
        transformed[i][2] = transformed[i][2] + tr.orientation.axis[2][2] * v[2];
    }

    /* check against frustum planes */
    anyBack = 0;
    for (i = 0; i < R_FRUSTUM_PLANE_COUNT; i++) {
        frust = &tr.viewParms.frustum[i];

        front = back = 0;
        for (j = 0; j < 8; j++) {
            /* The corner pointer and the grouped y+z pair give retail's
             * z, y, x product order and operand order (0x004e38a0). */
            const float *corner = transformed[j];

            dists[j] = corner[0] * frust->normal[0] +
                       (corner[1] * frust->normal[1] +
                        corner[2] * frust->normal[2]);
            if (dists[j] > frust->distance) {
                front = 1;
                if (back)
                    break; /* a point is in front */
            } else {
                back = 1;
            }
        }
        if (!front)
            return CULL_OUT; /* all points were behind one of the planes */
        anyBack |= back;
    }

    if (!anyBack)
        return CULL_IN; /* completely inside frustum */

    return CULL_CLIP; /* partially clipped */
}

/* Source: CoDUOMP.exe 0x004e3910..0x004e392b.
 * Provisional name: role and call pair prove the conventional renderer helper
 * R_CullLocalPointAndRadius. */
cull_result_t R_CullLocalPointAndRadius(const vec3_t point, float radius)
{
    vec3_t worldPoint;

    R_LocalPointToWorld(point, worldPoint);
    return R_CullPointAndRadius(worldPoint, radius);
}

/* Source: CoDUOMP.exe 0x004e3930..0x004e39a8.
 * Name and source-level argument roles: same-module Mac symbol
 * R_CullPointAndRadius. The Windows body tests the four front-end frustum
 * planes and returns the original in/clip/out classification. */
cull_result_t R_CullPointAndRadius(const vec3_t point, float radius)
{
    int32_t planeIndex;
    float dist;
    const renderer_frustum_plane_t *frust;
    qboolean mightBeClipped = qfalse;

    if (r_nocull->integer != 0)
        return CULL_CLIP;

    for (planeIndex = 0; planeIndex < R_FRUSTUM_PLANE_COUNT; ++planeIndex) {
        frust = &tr.viewParms.frustum[planeIndex];
        dist = point[0] * frust->normal[0] + point[1] * frust->normal[1] +
               point[2] * frust->normal[2] - frust->distance;
        if (dist < -radius)
            return CULL_OUT;
        else if (dist <= radius)
            mightBeClipped = qtrue;
    }

    if (mightBeClipped)
        return CULL_CLIP;
    return CULL_IN;
}

/* Source: CoDUOMP.exe 0x004e39b0..0x004e3a13.
 * Name: same-module Mac symbol R_LocalNormalToWorld. */
void R_LocalNormalToWorld(const vec3_t local, vec3_t world)
{
    world[0] = local[0] * tr.orientation.axis[0][0] +
               local[1] * tr.orientation.axis[1][0] +
               local[2] * tr.orientation.axis[2][0];
    world[1] = local[0] * tr.orientation.axis[0][1] +
               local[1] * tr.orientation.axis[1][1] +
               local[2] * tr.orientation.axis[2][1];
    world[2] = local[0] * tr.orientation.axis[0][2] +
               local[1] * tr.orientation.axis[1][2] +
               local[2] * tr.orientation.axis[2][2];
}

/* Source: CoDUOMP.exe 0x004e3a20..0x004e3a95.
 * Provisional name: the body is R_LocalNormalToWorld plus the orientation
 * origin, and the caller at 0x004e3910 uses it to cull a local point. */
void R_LocalPointToWorld(const vec3_t local, vec3_t world)
{
    world[0] = local[0] * tr.orientation.axis[0][0] +
               local[1] * tr.orientation.axis[1][0] +
               local[2] * tr.orientation.axis[2][0] + tr.orientation.origin[0];
    world[1] = local[0] * tr.orientation.axis[0][1] +
               local[1] * tr.orientation.axis[1][1] +
               local[2] * tr.orientation.axis[2][1] + tr.orientation.origin[1];
    world[2] = local[0] * tr.orientation.axis[0][2] +
               local[1] * tr.orientation.axis[1][2] +
               local[2] * tr.orientation.axis[2][2] + tr.orientation.origin[2];
}
