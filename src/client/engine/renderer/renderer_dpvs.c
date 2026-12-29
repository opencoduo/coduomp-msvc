#ifndef RENDERER_DPVS_C_DECLS
#define RENDERER_DPVS_C_DECLS
#include "backend.h"

#include "math/q_math.h"
#include "../animation/dobj.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])

/* Function-local DPVS constants are retail __real@ literals. */
#define R_DPVS_NEAR_PLANE_OFFSET 0.10000000149011612f /* 0x3dcccccd */
#define R_DPVS_PLANE_EPSILON 0.0010000000474974513f /* 0x3a83126f */
#define R_DPVS_CORONA_BOUNDS_SCALE 1.7320507764816284f /* 0x3fddb3d7, nominally sqrt(3) */
#define R_DPVS_CORONA_VIEW_OFFSET 16.0f /* 0x41800000 */
#define R_DPVS_NEAR_PORTAL_DISTANCE 1.0f /* 0x3f800000 */
#define R_DPVS_BOUNDS_INITIAL_EXTENT 262144.0f
#define R_DPVS_PROJECTION_MINIMUM 1.0f
#define R_DPVS_PROJECTION_MAXIMUM (-1.0f)
 /* original 0x0058fc48 */

/* Shared renderer debug colors (renderer_debug.c). */
extern const vec4_t colorRed;
extern const vec4_t colorGreen;
extern const vec4_t colorYellow;
extern const vec4_t colorLtGrey;
extern const vec4_t colorOrange;

enum {
    R_DPVS_SIDE_X_OPPOSITE_SUM =
        R_DPVS_SIDE_X_NEGATIVE_OFFSET + R_DPVS_SIDE_X_POSITIVE_OFFSET,
    R_DPVS_SIDE_Y_OPPOSITE_SUM =
        R_DPVS_SIDE_Y_NEGATIVE_OFFSET + R_DPVS_SIDE_Y_POSITIVE_OFFSET,
    R_DPVS_SIDE_Z_OPPOSITE_SUM =
        R_DPVS_SIDE_Z_NEGATIVE_OFFSET + R_DPVS_SIDE_Z_POSITIVE_OFFSET
};
enum renderer_dpvs_occluder_limits_e {
    R_DPVS_MAX_ACTIVE_OCCLUDERS = 1024,
    R_DPVS_MAX_ACTIVE_OCCLUDER_PLANES = 6144,
    R_DPVS_MAX_CELL_ENTITY_LINKS = 4096,
    R_SHOW_CULL_MODE_BOUNDS = 1,
    R_SHOW_CULL_MODE_CELL_LINKS = 2
};
/* Source: CoDUOMP.exe 0x00511390..0x005114ba.
 * Name and three-argument source signature: exact same-module Mac static
 * symbol R_BModelWorldBounds. Each of the brush model's eight local AABB
 * corners is transformed by the renderer entity axis and origin, then merged
 * into the world-space result. */
/* 0x005113d0..0x005114a1: every corner, origin copy and VectorMA result is
 * stored and reloaded as binary32 (float-consistent code generation). */
#define R_HUGE_MODEL_EXTENT 1536.0f /* 0x44c00000 */
enum renderer_model_filter_side_e {
    R_MODEL_FILTER_SIDE_FRONT = 1,
    R_MODEL_FILTER_SIDE_BACK = 2,
    R_MODEL_FILTER_SIDE_CROSS = 3,
    R_MODEL_FILTER_AXIAL_PLANE_COUNT = 3
};
#endif /* RENDERER_DPVS_C_DECLS */

#if !defined(RENDERER_DPVS_C_PIECE) || RENDERER_DPVS_C_PIECE == 1
/* Original read-only debug color used only here (external so the comparator
 * can name it). The other debug colors are entries of the shared id
 * colour table in the q_shared unit: the cull-group colour
 * is colorLtYellow (0x0058fbf8), the bevel colours colorLtCyan (0x0058fc38)
 * and colorMdCyan (0x0058fc48), and R_FilterModelsIntoCells (0x00511bc9) and
 * R_AddStaticModelSurfaces (0x0051a041) address colorCyan (0x0058fc28). */
const vec4_t portalDebugColor =
    {0.0f, 1.0f, 1.0f, 0.25f}; /* original 0x00591380 */
/* Two-triangle edge index pairs: CoDUOMP.exe .rdata 0x00591390..0x005913bf,
 * directly after portalDebugColor and before libjpeg's tables. No retail code
 * addresses it. Name and owning unit (tr_dpvs or a later renderer unit without
 * other const objects, through gl_gamma) not recovered. */
const int32_t rendererTriangleEdgeVertexPairs[6][2] = {
    {0, 1}, {1, 2}, {2, 0}, {3, 4}, {4, 5}, {5, 3}
};
extern const vec4_t colorLtYellow;
extern const vec4_t colorLtCyan;
extern const vec4_t colorMdCyan;
/* The renderer's DPVS working state is one object at CoDUOMP.exe
 * 0x0388c838..0x0388c963. Its frustum planes are passed by address
 * (0x00512786), so stores through plane, link and occluder pointers force
 * retail to reload the occluder array and store the link count before the
 * link (R_CullBoxDPVS 0x0050ec58, R_AddModelToCell 0x0051150b). tr_dpvs's only region-1 object, a file
 * static. */
static renderer_dpvs_glob_t dpvsGlob;
qboolean rendererDpvsInitialSetup = qtrue;

/* Source: CoDUOMP.exe 0x0050eae0..0x0050eb13, recovered from an executable
 * gap bounded by INT3 alignment banks.
 * Name and ordinary (bounds, plane) signature: exact same-module Mac symbol
 * R_BoxBehindPlane. The plane's three side offsets select the bounds corner
 * farthest along its normal; the box is wholly behind the plane only when that
 * corner's signed distance is negative. */
qboolean R_BoxBehindPlane(const vec3_t bounds[2],
                          const renderer_dpvs_plane_t *plane)
{
    /* The plane's side offsets are byte offsets into bounds (retail
     * 0x0050eae0 adds them to the bounds base without a range check). */
    const uint8_t *corner = (const uint8_t *)bounds;

    return *(const float *)(corner + plane->sideOffsets[2]) * plane->normal[2] +
                   *(const float *)(corner + plane->sideOffsets[1]) * plane->normal[1] +
                   *(const float *)(corner + plane->sideOffsets[0]) * plane->normal[0] <
               plane->distance;
}

/* Source: CoDUOMP.exe 0x0050eb20..0x0050eb5f, recovered from an executable
 * gap bounded by INT3 alignment banks.
 * The Mac compiler did not retain a separately named copy of this helper, so
 * R_BoxInFrontOfPlane is an evidence-based role name. It selects the bounds
 * corner nearest along the plane normal and returns true only when that whole
 * box corner is strictly in front. The z+y+x grouping preserves the Windows
 * x87 operation order; an unordered comparison returns false. */
qboolean R_BoxInFrontOfPlane(const vec3_t bounds[2],
                             const renderer_dpvs_plane_t *plane)
{
    /* The opposite corner of each side offset (retail 0x0050eb20 subtracts the
     * offset from the axis's max-coordinate pair end). */
    const uint8_t *corner = (const uint8_t *)bounds;

    return *(const float *)(corner + R_DPVS_SIDE_Z_OPPOSITE_SUM - plane->sideOffsets[2]) * plane->normal[2] +
                   *(const float *)(corner + R_DPVS_SIDE_Y_OPPOSITE_SUM - plane->sideOffsets[1]) * plane->normal[1] +
                   *(const float *)(corner + R_DPVS_SIDE_X_OPPOSITE_SUM - plane->sideOffsets[0]) * plane->normal[0] >
               plane->distance;
}

/* Source: CoDUOMP.exe 0x0050eb60..0x0050ecb9, recovered from an executable
 * gap bounded by INT3 alignment banks.
 * Name, signature, and state roles: exact same-module Mac symbol
 * R_CullBoxDPVS. Windows uses loops where the Mac compiler additionally
 * specializes common four/five-plane and nine-occluder cases; both implement
 * the same ordered plane, active near/far plane, and occluder tests. */
/* 0x0050eb60 has no direct caller in retail: every use is inlined. */
__forceinline qboolean R_CullBoxDPVS(const vec3_t bounds[2],
                                const renderer_dpvs_plane_t *planes,
                                int32_t planeCount, int32_t planeIndex)
{
    int32_t occluderIndex;

    if (planeIndex < dpvsGlob.cullPlaneLimit) {
        int32_t index;

        dpvsGlob.cullPlaneLimit = INT32_MAX;
        for (index = 0; index < planeCount; ++index) {
            /* Side offsets are byte offsets into bounds, as in
             * R_BoxBehindPlane; this inlined test sums X, Y, then Z. */
            if (*(const float *)((const uint8_t *)bounds + planes[index].sideOffsets[0]) * planes[index].normal[0] +
                    *(const float *)((const uint8_t *)bounds + planes[index].sideOffsets[1]) * planes[index].normal[1] +
                    *(const float *)((const uint8_t *)bounds + planes[index].sideOffsets[2]) * planes[index].normal[2] <
                planes[index].distance)
                return qtrue;
        }
    }

    if (R_BoxBehindPlane(bounds, dpvsGlob.activeNearPlane))
        return qtrue;
    if (dpvsGlob.activeFarPlane != NULL &&
        R_BoxBehindPlane(bounds, dpvsGlob.activeFarPlane)) {
        return qtrue;
    }

    for (occluderIndex = 0;
         occluderIndex < dpvsGlob.occluderCount; ++occluderIndex) {
        int32_t activePlaneIndex;

        if (planeIndex >= dpvsGlob.occluders[occluderIndex]->cullPlaneLimit)
            continue;

        dpvsGlob.occluders[occluderIndex]->cullPlaneLimit = INT32_MAX;
        /* 0x0050ec65..0x0050ec9f: the first plane that does not hold the
         * box in the occluded half-space rejects this occluder. The count
         * is tested at the loop top and the back edge is a plain jump, so
         * the loop is not rotated (or unrolled). */
        for (activePlaneIndex = 0; ; ++activePlaneIndex) {
            if (activePlaneIndex >= dpvsGlob.occluders[occluderIndex]->activePlaneCount)
                return qtrue;
            if (!R_BoxBehindPlane(
                    bounds,
                    &dpvsGlob.occluders[occluderIndex]->activePlanes[activePlaneIndex]))
                break;
        }
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x0050ecc0..0x0050edc7, recovered from an executable
 * gap bounded by INT3 alignment banks.
 * No separately named copy survives in the Mac symbol bank;
 * R_CullBoxDPVSStrict is a role name distinguishing this complementary
 * classifier from R_CullBoxDPVS. The ordinary classifier rejects a box wholly
 * behind any clipping plane. This strict form additionally rejects a box that
 * is not wholly in front of every supplied plane, and records the earliest
 * plane position at which that stronger result remains reusable. 0x0050ecc0
 * has no direct caller in retail: its use is inlined. */
__forceinline qboolean R_CullBoxDPVSStrict(const vec3_t bounds[2],
                                      const renderer_dpvs_plane_t *planes,
                                      int32_t planeCount, int32_t planeIndex)
{
    int32_t occluderIndex;

    /* Both loops inline R_BoxInFrontOfPlane (0x0050ece0, 0x0050ed57). */
    if (planeIndex < dpvsGlob.cullPlaneLimit) {
        int32_t index;

        for (index = 0; index < planeCount; ++index) {
            if (!R_BoxInFrontOfPlane(bounds, &planes[index]))
                return qtrue;
        }
        dpvsGlob.cullPlaneLimit = planeIndex + 1;
    }

    for (occluderIndex = 0;
         occluderIndex < dpvsGlob.occluderCount; ++occluderIndex) {
        renderer_occluder_t *occluder =
            dpvsGlob.occluders[occluderIndex];
        int32_t activePlaneIndex;

        if (planeIndex >= occluder->cullPlaneLimit)
            continue;

        /* 0x0050ed52: count tested at the loop top, plain back jump. */
        for (activePlaneIndex = 0; ; ++activePlaneIndex) {
            if (activePlaneIndex >= occluder->activePlaneCount)
                return qtrue;
            if (R_BoxInFrontOfPlane(bounds, &occluder->activePlanes[activePlaneIndex])) {
                occluder->cullPlaneLimit = planeIndex + 1;
                break;
            }
        }
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x0050edd0..0x0050ee11. An unreferenced body
 * byte-identical to R_SetPlaneSidesDPVS (0x0050ee20): the DPVS plane in EAX
 * takes the portal epsilon and its three side offsets. No direct code/data
 * xrefs and no second Mac name, so its source identity remains unresolved. */
void FUN_0050edd0(renderer_dpvs_plane_t *plane)
{
    plane->distance -= R_DPVS_PLANE_EPSILON;
    plane->sideOffsets[0] = *(int *)&plane->normal[0] > 0
        ? R_DPVS_SIDE_X_POSITIVE_OFFSET : R_DPVS_SIDE_X_NEGATIVE_OFFSET;
    plane->sideOffsets[1] = *(int *)&plane->normal[1] > 0
        ? R_DPVS_SIDE_Y_POSITIVE_OFFSET : R_DPVS_SIDE_Y_NEGATIVE_OFFSET;
    plane->sideOffsets[2] = *(int *)&plane->normal[2] > 0
        ? R_DPVS_SIDE_Z_POSITIVE_OFFSET : R_DPVS_SIDE_Z_NEGATIVE_OFFSET;
}
#endif

#if !defined(RENDERER_DPVS_C_PIECE) || RENDERER_DPVS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0050ee70..0x0050eec4.
 * Name and no-argument float-return signature: exact same-module Mac symbol
 * RE_GetFarPlaneDist. An explicit r_zfar value wins. With the default zero,
 * the current linear world fog contributes its end distance when valid. The
 * renderer's explicit cull distance is then a lower bound. Ordered C
 * comparisons preserve the Windows behavior for NaNs: a NaN r_zfar bypasses
 * both substitutions, while a NaN lower bound does not replace a number. */
float RE_GetFarPlaneDist(void)
{
    float farPlaneDistance = r_zfar->value;

    if (farPlaneDistance == 0.0f &&
        glfogNum > 0 &&
        glfogsettings[R_FOG_WORLD_VIEW].registered != qfalse &&
        glfogsettings[R_FOG_WORLD_VIEW].mode == GL_LINEAR) {
        farPlaneDistance = glfogsettings[R_FOG_WORLD_VIEW].end;
    }

    if (farPlaneDistance < dpvsGlob.cullDistance)
        farPlaneDistance = dpvsGlob.cullDistance;

    return farPlaneDistance;
}
#endif

#if !defined(RENDERER_DPVS_C_PIECE) || RENDERER_DPVS_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0050efd0..0x0050efe0; no caller (R_PortalClipPlanes
 * inlines it). Name: same-module Mac symbol R_AllocClipPlanes. LTCG C: the
 * plane count arrives in EAX. */
renderer_dpvs_plane_t *R_AllocClipPlanes(int32_t planeCount)
{
    return ri.Hunk_AllocateTempMemory(planeCount * sizeof(renderer_dpvs_plane_t));
}

/* Source: CoDUOMP.exe 0x0050eff0..0x0050eff8; no caller
 * (R_RecursivePortalWalk inlines it). Name: same-module Mac symbol
 * R_FreeClipPlanes. LTCG C: the plane array arrives in EAX. */
void R_FreeClipPlanes(renderer_dpvs_plane_t *planes)
{
    ri.Hunk_FreeTempMemory(planes);
}

/* Source: CoDUOMP.exe 0x0050f000..0x0050f1bc.
 * Evidence: the direct
 * call from R_SetupDPVS at 0x005121c3.
 * The Mac compiler folds this work into its named R_SetupDPVS body, so
 * R_SetupDPVSFrustumPlanes is a role-derived helper name. Each view-frustum
 * plane is copied into the DPVS form and receives the same exact 0x3a83126f
 * (nominally 0.001) distance bias and corner-selection bytes as every portal
 * and occluder plane. R_SetPlaneSidesDPVS applies that bias, so the caller
 * must copy the unmodified view-plane distance first. */
void R_SetupDPVSFrustumPlanes(void)
{
    int32_t planeIndex;

    for (planeIndex = 0;
         planeIndex < R_FRUSTUM_PLANE_COUNT;
         ++planeIndex) {
        renderer_dpvs_plane_t *dpvsPlane =
            &dpvsGlob.frustumPlanes[planeIndex];
        const renderer_frustum_plane_t *viewPlane =
            &tr.viewParms.frustum[planeIndex];

        dpvsPlane->normal[0] = viewPlane->normal[0];
        dpvsPlane->normal[1] = viewPlane->normal[1];
        dpvsPlane->normal[2] = viewPlane->normal[2];
        dpvsPlane->distance = viewPlane->distance;
        R_SetPlaneSidesDPVS(dpvsPlane);
    }
}

/* Source: CoDUOMP.exe 0x0050f1c0..0x0050f2bb.
 * Evidence: the tail
 * transfer from R_SetupDPVS at 0x00512389.
 * The Mac compiler folds this work into R_SetupDPVS, so
 * R_SetupDPVSProjectionMatrices is a role-derived helper name. Windows forms
 * world.modelMatrix * projectionMatrix, inverts it, then retains both
 * matrices for portal clipping. */
void R_SetupDPVSProjectionMatrices(void)
{
    float combined[16];
    int32_t column;
    int32_t row;

    /* 0x0050f1c5..0x0050f210: the row loop stays rolled, walking the flat
     * world matrix four floats at a time. Reading both matrices through tr
     * gives retail's w3,w0,w1,w2 product order; the compiler orders the
     * terms itself, so the source keeps the plain Q3 order. */
    for (column = 0; column < 4; ++column) {
        for (row = 0; row < 16; row += 4) {
            combined[row + column] =
                tr.viewParms.world.modelMatrix[row + 0] * tr.viewParms.projectionMatrix[0 + column] +
                tr.viewParms.world.modelMatrix[row + 1] * tr.viewParms.projectionMatrix[4 + column] +
                tr.viewParms.world.modelMatrix[row + 2] * tr.viewParms.projectionMatrix[8 + column] +
                tr.viewParms.world.modelMatrix[row + 3] * tr.viewParms.projectionMatrix[12 + column];
        }
    }

    MatrixInverse44(combined, dpvsGlob.inverseWorldViewProjectionMatrix.m);
    /*
     * 0x0050f21f..0x0050f2b3 copies temporary offsets
     * 0x00,0x10,0x20,0x30 to the first destination row, then
     * 0x04,0x14,0x24,0x34 to the second, and so on, as sixteen straight-line
     * stores.  They transpose the row-major temporary; a linear memcpy
     * changes the matrix consumed by R_PortalClipPlanesInternal.
     */
    dpvsGlob.worldViewProjectionMatrix._11 = combined[0];
    dpvsGlob.worldViewProjectionMatrix._12 = combined[4];
    dpvsGlob.worldViewProjectionMatrix._13 = combined[8];
    dpvsGlob.worldViewProjectionMatrix._14 = combined[12];
    dpvsGlob.worldViewProjectionMatrix._21 = combined[1];
    dpvsGlob.worldViewProjectionMatrix._22 = combined[5];
    dpvsGlob.worldViewProjectionMatrix._23 = combined[9];
    dpvsGlob.worldViewProjectionMatrix._24 = combined[13];
    dpvsGlob.worldViewProjectionMatrix._31 = combined[2];
    dpvsGlob.worldViewProjectionMatrix._32 = combined[6];
    dpvsGlob.worldViewProjectionMatrix._33 = combined[10];
    dpvsGlob.worldViewProjectionMatrix._34 = combined[14];
    dpvsGlob.worldViewProjectionMatrix._41 = combined[3];
    dpvsGlob.worldViewProjectionMatrix._42 = combined[7];
    dpvsGlob.worldViewProjectionMatrix._43 = combined[11];
    dpvsGlob.worldViewProjectionMatrix._44 = combined[15];
}

/* Source: CoDUOMP.exe 0x0050f2c0..0x00510376.
 * Name, arguments, and four-phase source structure: exact same-module Mac
 * symbol R_PortalClipPlanesInternal. Portal vertices first become normalized
 * view-origin rays and adjacent-ray normals. When r_portalbevels is positive,
 * their projected screen rectangle supplies up to four additional bevel
 * planes, rejected when any portal edge normal exceeds the configured dot
 * threshold. Every surviving normal becomes a biased plane through the view
 * origin in one temporary allocation returned to the caller. Parameter order
 * from Mac (callee r3 = count out, r4 = count, r5 = vertices; caller
 * R_PortalClipPlanes +0x19c); the image is identical for
 * either order. */
renderer_dpvs_plane_t *R_PortalClipPlanesInternal(
    int32_t *planeCount, int32_t vertexCount, vec3_t *vertices)
{
    enum {
        R_PORTAL_MAX_PLANE_VERTICES = 1024,
        R_PORTAL_BEVEL_COUNT = 4
    };
    vec3_t bevelCorners[R_PORTAL_BEVEL_COUNT + 1];
    vec3_t relativeVertices[R_PORTAL_MAX_PLANE_VERTICES + 1];
    vec3_t edgeNormals[R_PORTAL_MAX_PLANE_VERTICES];
    renderer_dpvs_plane_t *outputPlanes;
    int32_t vertexIndex;
    int32_t component;
    int32_t edgeIndex;
    int32_t bevelIndex;
    int32_t outputPlaneCount;
    float scale;

    if (r_portalbevels->value > 0.0f) {
        outputPlanes = R_AllocClipPlanes(vertexCount + R_PORTAL_BEVEL_COUNT);
        {
            /* Initialized bounds in an inner block after the allocation
             * the initializers number the scalarized
             * mins/maxs elements so the corner loop's entry loads take
             * retail's maxs[1]-then-mins[1] order (0x0050f851), while the
             * stores stay after the call as one 1.0 pair and one -1.0 pair
             * (0x0050f302..0x0050f320). */
            float mins[2] = { R_DPVS_PROJECTION_MINIMUM, R_DPVS_PROJECTION_MINIMUM };
            float maxs[2] = { R_DPVS_PROJECTION_MAXIMUM, R_DPVS_PROJECTION_MAXIMUM };

            /* 0x0050f340..0x0050f725 projects groups of four as x+z+y,
             * z+y+x, z+y+x, and y+x+z. The same lane order is used for clip W
             * and the projected X/Y numerators. */
            /* 0x0050f750..0x0050f847 projects each scalar-tail vertex as
             * z+x+y for clip W and both projected numerators. */
            for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
                /* 0x0050f364..0x0050f387: the clip W sum and its reciprocal are
                 * separate frame entries (the reciprocal overwrites W's home). */
                float clipW;

                clipW = (float)(vertices[vertexIndex][0] * dpvsGlob.worldViewProjectionMatrix._41 + vertices[vertexIndex][1] * dpvsGlob.worldViewProjectionMatrix._42 + vertices[vertexIndex][2] * dpvsGlob.worldViewProjectionMatrix._43 + dpvsGlob.worldViewProjectionMatrix._44);

                if (!(clipW > 0.0f)) {
                    float projectedX;
                    float projectedY;

                    /* Parenthesised quotient (code-identical,
                     * one value-numbering node). */
                    scale = (1.0f / clipW);
                    projectedX = (vertices[vertexIndex][0] * dpvsGlob.worldViewProjectionMatrix._11 + vertices[vertexIndex][1] * dpvsGlob.worldViewProjectionMatrix._12 + vertices[vertexIndex][2] * dpvsGlob.worldViewProjectionMatrix._13 + dpvsGlob.worldViewProjectionMatrix._14) * scale;
                    projectedY = (vertices[vertexIndex][0] * dpvsGlob.worldViewProjectionMatrix._21 + vertices[vertexIndex][1] * dpvsGlob.worldViewProjectionMatrix._22 + vertices[vertexIndex][2] * dpvsGlob.worldViewProjectionMatrix._23 + dpvsGlob.worldViewProjectionMatrix._24) * scale;
                    if (mins[0] > projectedX)
                        mins[0] = projectedX;
                    if (maxs[0] < projectedX)
                        maxs[0] = projectedX;
                    if (mins[1] > projectedY)
                        mins[1] = projectedY;
                    if (maxs[1] < projectedY)
                        maxs[1] = projectedY;
                }
            }

            /* The corner loop reuses the vertex counter:
             * one fewer counter symbol renumbers the final loop's copies to
             * retail's operand order (code-identical elsewhere). */
            for (vertexIndex = 0;
                 vertexIndex < R_PORTAL_BEVEL_COUNT;
                 ++vertexIndex) {
                float projected[2];
                float homogeneous[4];

                projected[0] = vertexIndex < 2 ? mins[0] : maxs[0];
                projected[1] = vertexIndex == 1 || vertexIndex == 2
                    ? mins[1] : maxs[1];
                for (component = 0; component < 4; ++component) {
                    /* Plain row-vector product with z = 0: the
                     * former `(float)` cast and regrouping parentheses were c1
                     * nodes only; without them the relative-vertex tail store
                     * (0x0050fb68) takes retail's operand order. */
                    homogeneous[component] = projected[0] * dpvsGlob.inverseWorldViewProjectionMatrix.m[0][component] + projected[1] * dpvsGlob.inverseWorldViewProjectionMatrix.m[1][component] + dpvsGlob.inverseWorldViewProjectionMatrix.m[3][component];
                }
                scale = (float)(1.0f / homogeneous[3]);
                bevelCorners[vertexIndex][0] = homogeneous[0] * scale;
                bevelCorners[vertexIndex][1] = homogeneous[1] * scale;
                bevelCorners[vertexIndex][2] = homogeneous[2] * scale;
            }
            memcpy(bevelCorners[R_PORTAL_BEVEL_COUNT], bevelCorners[0],
                   sizeof(vec3_t));
        }
    } else {
        outputPlanes = R_AllocClipPlanes(vertexCount);
    }

    /* 0x0050f988: the output count is cleared with the vertex index, before
     * the relative-vertex loop, and keeps its frame home until the bevel
     * tests spill it around R_AddDebugLine (0x0050fe2e). */
    outputPlaneCount = 0;
    for (vertexIndex = 0;
         vertexIndex < vertexCount;
         ++vertexIndex) {
        VectorSubtract(vertices[vertexIndex], dpvsGlob.viewOrigin, relativeVertices[vertexIndex]);
    }
    /* The closing vertex is consumed only by a nonempty edge loop.
     * 0x0050fb6e..0x0050fb97: element copies through the scaled index.
     * Counters: the closing copy runs on component, the
     * bevel test and the final loop on edgeIndex (code-identical before the
     * final loop). With the final loop's parenthesised DotProduct uses they
     * number its copies and remainder lanes as retail. */
    for (component = 0; component < 3; ++component)  /* rolled element copy */
        relativeVertices[vertexIndex][component] = relativeVertices[0][component];

    for (edgeIndex = 0;
         edgeIndex < vertexCount;
         ++edgeIndex) {
        const vec3_t *current = &relativeVertices[edgeIndex];
        const vec3_t *next = &relativeVertices[edgeIndex + 1];
        CrossProduct(*next, *current, edgeNormals[edgeIndex]);
        VectorNormalizeFast(edgeNormals[edgeIndex]);
    }

    /* 0x0050fc3c reloads the cvar after vertex-normal construction. */
    if (r_portalbevels->value > 0.0f) {
        /* The relative bevel corners reuse the dead relativeVertices storage
         * (retail stores them at the same frame slot, 0x0050fc48..). */
        /* Straight-line corner subtractions, as Mac (12 fsubs, no loop); / 197. VectorSubtract: a
         * (float) cast on lane 1 reordered its load against retail 0x0050fca2. */
        VectorSubtract(bevelCorners[0], dpvsGlob.viewOrigin, relativeVertices[0]);
        VectorSubtract(bevelCorners[1], dpvsGlob.viewOrigin, relativeVertices[1]);
        VectorSubtract(bevelCorners[2], dpvsGlob.viewOrigin, relativeVertices[2]);
        VectorSubtract(bevelCorners[3], dpvsGlob.viewOrigin, relativeVertices[3]);
        /* 0x0050fc79..0x0050fccb: each first-corner element is copied
         * as soon as it is stored. */
        relativeVertices[R_PORTAL_BEVEL_COUNT][0] = relativeVertices[0][0];
        relativeVertices[R_PORTAL_BEVEL_COUNT][1] = relativeVertices[0][1];
        relativeVertices[R_PORTAL_BEVEL_COUNT][2] = relativeVertices[0][2];

        for (bevelIndex = 0;
             bevelIndex < R_PORTAL_BEVEL_COUNT;
             ++bevelIndex) {
            const vec3_t *current = &relativeVertices[bevelIndex];
            const vec3_t *next = &relativeVertices[bevelIndex + 1];
            qboolean rejected;

            /* 0x0050fd80..0x0050fea5: the output plane is addressed
             * through one induction pointer (EBP) that survives the debug
             * call; there is no separate plane local. */
            CrossProduct(*next, *current, outputPlanes[outputPlaneCount].normal);
            VectorNormalizeFast(outputPlanes[outputPlaneCount].normal);

            rejected = qfalse;
            for (edgeIndex = 0;
                 edgeIndex < vertexCount;
                 ++edgeIndex) {
                if (edgeNormals[edgeIndex][0] * outputPlanes[outputPlaneCount].normal[0] + edgeNormals[edgeIndex][1] * outputPlanes[outputPlaneCount].normal[1] + edgeNormals[edgeIndex][2] * outputPlanes[outputPlaneCount].normal[2] > r_portalbevels->value) {
                    rejected = qtrue;
                    break;
                }
            }

            if (rejected) {
                if ((r_showportals->integer & 2) != 0) {
                    R_AddDebugLine(bevelCorners[bevelIndex],
                                   bevelCorners[bevelIndex + 1],
                                   colorMdCyan);
                }
                continue;
            }

            if (r_showportals->integer != 0) {
                R_AddDebugLine(bevelCorners[bevelIndex],
                               bevelCorners[bevelIndex + 1],
                               colorLtCyan);
            }

            outputPlanes[outputPlaneCount].distance = (float)(
                (dpvsGlob.viewOrigin[2] * outputPlanes[outputPlaneCount].normal[2] +
                 dpvsGlob.viewOrigin[1] * outputPlanes[outputPlaneCount].normal[1]) +
                dpvsGlob.viewOrigin[0] * outputPlanes[outputPlaneCount].normal[0]);
            R_SetPlaneSidesDPVS(&outputPlanes[outputPlaneCount]);
            ++outputPlaneCount;
        }
    }

    for (edgeIndex = 0; edgeIndex < vertexCount; ++edgeIndex) {
        /* 0x0050fef4..0x0050ff20: the squared length reads the edge normal
         * directly (MSVC copies each lane into its own stack homes); ordered
         * equality with zero skips, unordered falls through and is kept
         * (Mac `fcmpu 0.0; beq`). The macro's parenthesised sum is the c1
         * node the earlier `!(... != 0.0f)` spelling supplied with its NOT
         * (code-identical). */
        if ((DotProduct(edgeNormals[edgeIndex], edgeNormals[edgeIndex])) == 0.0f)
            continue;

        /* 0x0050ff26..0x0050ffa5: the output plane is the induction
         * pointer itself (ECX); the count advances after the sides. */
        outputPlanes[outputPlaneCount].normal[0] = edgeNormals[edgeIndex][0];
        outputPlanes[outputPlaneCount].normal[1] = edgeNormals[edgeIndex][1];
        outputPlanes[outputPlaneCount].normal[2] = edgeNormals[edgeIndex][2];
        /* Parenthesised DotProduct uses in the test and the distance: one c1 node each; with the counters above they number
         * the remainder's squares and x distance lane as retail (0x00510243..,
         * 0x005102b5); the z distance product 0x005102a5 takes retail's
         * global-first order from the named matrix elements read above. */
        outputPlanes[outputPlaneCount].distance = (DotProduct(dpvsGlob.viewOrigin, outputPlanes[outputPlaneCount].normal));
        R_SetPlaneSidesDPVS(&outputPlanes[outputPlaneCount]);
        ++outputPlaneCount;
    }

    *planeCount = outputPlaneCount;
    return outputPlanes;
}

/* Source: CoDUOMP.exe 0x00510380..0x005103c0.
 * Name and source structure: exact same-module Mac symbol
 * R_CullOccluderByPlane. MSVC also inlines its two calls into
 * R_AddCellOccluders at 0x00510420..0x0051044a and
 * 0x00510460..0x0051048d. An occluder is culled only when every vertex lies on
 * or behind the supplied plane. The y+z+x grouping preserves the Windows x87
 * evaluation order; an unordered vertex comparison remains on the culled
 * path. */
qboolean R_CullOccluderByPlane(const renderer_occluder_t *occluder,
                               const renderer_dpvs_plane_t *plane)
{
    int32_t vertexIndex;

    for (vertexIndex = 0;
         vertexIndex < occluder->vertexCount;
         ++vertexIndex) {
        /* A vertex pointer local gives retail's operand order: the x
         * product loads the plane first (0x0051039e). */
        const float *vertex = occluder->vertices[vertexIndex];

        if (vertex[0] * plane->normal[0] + vertex[1] * plane->normal[1] +
                vertex[2] * plane->normal[2] >
            plane->distance)
            return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x005103d0..0x00510768.
 * Name and helper-level source structure: exact same-module Mac symbol
 * R_AddCellOccluders. The camera-facing authored planes are copied into the
 * per-walk active-plane buffer. Every edge separating opposite camera sides
 * contributes one normalized silhouette plane through the view origin. */
void R_AddCellOccluders(renderer_world_cell_t *cell,
                        const renderer_dpvs_plane_t *planes,
                        int32_t planeCount)
{
    int32_t occluderIndex;

    dpvsGlob.occluderCount = 0;
    dpvsGlob.activePlaneCount = 0;

    /* Consumed clip planes remain consumed across this cell's occluders:
     * retail advances the parameters themselves in their stack slots
     * (0x00510492..0x005104a4). */

    for (occluderIndex = 0;
         occluderIndex < cell->occluderCount;
         ++occluderIndex) {
        renderer_occluder_t *occluder = cell->occluders[occluderIndex];
        qboolean clipped;
        int32_t authoredPlaneIndex;
        int32_t edgeIndex;

        /* Block-scoped plane locals at both inlined R_CullOccluderByPlane
         * sites give retail's per-site lane order (site 1 y,z,x at
         * 0x00510420, site 2 z,y,x at 0x00510464) and the plane loop's
         * `[edx+esi+0x13]` base order. The named site-1 result (one more
         * caller symbol before the inlined body) gives site 1's
         * plane-first x product (`fld [ebp]; fmul [ecx]`, 0x0051042e)
         * without moving site 2. */
        {
            const renderer_dpvs_plane_t *nearPlane = dpvsGlob.activeNearPlane;
            qboolean culled = R_CullOccluderByPlane(occluder, nearPlane);

            if (culled)
                continue;
        }

        clipped = qfalse;
        while (planeCount != 0) {
            /* 0x00510455..0x005104a8: the second inlined plane test. */
            {
                const renderer_dpvs_plane_t *plane = planes;

                if (R_CullOccluderByPlane(occluder, plane)) {
                    clipped = qtrue;
                    break;
                }
            }
            --planeCount;
            ++planes;
        }
        if (clipped)
            continue;

        if (dpvsGlob.occluderCount == R_DPVS_MAX_ACTIVE_OCCLUDERS) {
            ri.Error(ERR_DROP,
                     "\x15Too many active occluder brushes");
        }
        dpvsGlob.occluders[dpvsGlob.occluderCount] = occluder;
        ++dpvsGlob.occluderCount;

        occluder->cullPlaneLimit = INT32_MAX;
        occluder->activePlaneCount = dpvsGlob.activePlaneCount;
        occluder->activePlanes =
            &dpvsGlob.activePlanes[dpvsGlob.activePlaneCount];

        /* 0x00510510..0x00510569: occluder->planes is reloaded after the
         * side-byte store and after the capacity error call. Retail sums
         * z, y, then x; MSVC commutes the first written pair. */
        for (authoredPlaneIndex = 0;
             authoredPlaneIndex < occluder->planeCount;
             ++authoredPlaneIndex) {
            occluder->planes[authoredPlaneIndex].cameraSide = R_DPVS_CAMERA_BEHIND_PLANE;

            /* The inlined /Op CrossProduct below puts the whole body in
             * consistent-float mode, so the plane tests compare unnamed
             * sums (0x00510516..0x0051053a). */
            /* The parenthesised z product (no association change) and the
             * one in the edge-plane distance below give site 2's x roles and
             * the inlined R_SetPlaneSidesDPVS schedule (0x005106ec..0x00510715). */
            if (dpvsGlob.viewOrigin[1] * occluder->planes[authoredPlaneIndex].normal[1] + (dpvsGlob.viewOrigin[2] * occluder->planes[authoredPlaneIndex].normal[2]) + dpvsGlob.viewOrigin[0] * occluder->planes[authoredPlaneIndex].normal[0] > occluder->planes[authoredPlaneIndex].distance) {
                occluder->planes[authoredPlaneIndex].cameraSide = R_DPVS_CAMERA_IN_FRONT_OF_PLANE;
                if (dpvsGlob.activePlaneCount ==
                    R_DPVS_MAX_ACTIVE_OCCLUDER_PLANES) {
                    ri.Error(ERR_DROP,
                             "\x15Too many active occluder faces");
                }
                dpvsGlob.activePlanes[dpvsGlob.activePlaneCount] =
                    occluder->planes[authoredPlaneIndex];
                ++dpvsGlob.activePlaneCount;
            }
        }

        for (edgeIndex = 0;
             edgeIndex < occluder->edgeCount;
             ++edgeIndex) {
            int32_t cameraSide;
            vec3_t edgeVectors[2];

            if (occluder->edges[edgeIndex].planes[0]->cameraSide == occluder->edges[edgeIndex].planes[1]->cameraSide)
                continue;

            /* 0x005105d6..0x00510685: both edge vectors are stored to the
             * frame and the inlined /Op CrossProduct reads them back. The
             * named front-side index keeps each vertex address a single-use
             * `side + edgeIndex*4` term (retail `lea ecx,[ecx+esi*4]`,
             * `lea eax,[eax+esi*4]` at 0x005105e0) instead of a shared
             * edgeIndex*4 temporary that crowds the constant 0 out of EBX. */
            cameraSide = occluder->edges[edgeIndex].planes[0]->cameraSide;
            {
                int32_t frontSide = cameraSide == R_DPVS_CAMERA_BEHIND_PLANE;

                VectorSubtract(*occluder->edges[edgeIndex].vertices[frontSide], dpvsGlob.viewOrigin, edgeVectors[0]);
                VectorSubtract(*occluder->edges[edgeIndex].vertices[cameraSide], dpvsGlob.viewOrigin, edgeVectors[1]);
            }

            /* 0x00510630..0x00510723 index the active plane afresh through
             * dpvsGlob at every statement; there is no capacity check. */
            CrossProduct(edgeVectors[1], edgeVectors[0], dpvsGlob.activePlanes[dpvsGlob.activePlaneCount].normal);
            VectorNormalizeFast(dpvsGlob.activePlanes[dpvsGlob.activePlaneCount].normal);
            dpvsGlob.activePlanes[dpvsGlob.activePlaneCount].distance =
                (dpvsGlob.viewOrigin[2] * dpvsGlob.activePlanes[dpvsGlob.activePlaneCount].normal[2]) +
                dpvsGlob.viewOrigin[1] * dpvsGlob.activePlanes[dpvsGlob.activePlaneCount].normal[1] +
                dpvsGlob.viewOrigin[0] * dpvsGlob.activePlanes[dpvsGlob.activePlaneCount].normal[0];
            R_SetPlaneSidesDPVS(&dpvsGlob.activePlanes[dpvsGlob.activePlaneCount]);
            ++dpvsGlob.activePlaneCount;
        }

        occluder->activePlaneCount =
            dpvsGlob.activePlaneCount - occluder->activePlaneCount;
    }
}

/* Source: CoDUOMP.exe 0x00510770..0x005107e1.
 * Name and no-argument signature: exact same-module Mac symbol
 * R_CellForCamera. The world BSP is descended from its root using the current
 * view origin; nonpositive and unordered plane distances select child 1. */
int32_t R_CellForCamera(void)
{
    mnode_t *node;

    if (tr.world == NULL)
        ri.Error(ERR_DROP, "\x15" "R_CellForCamera: bad model");

    node = tr.world->nodes;
    while (node->contents == R_WORLD_NODE_NO_CELL) {
        const cplane_t *plane = node->data.node.plane;

        /* DotProduct(origin, normal): MSVC emits z, y, x (0x005107a3). */
        node = dpvsGlob.viewOrigin[0] * plane->normal[0] +
                       dpvsGlob.viewOrigin[1] * plane->normal[1] +
                       dpvsGlob.viewOrigin[2] * plane->normal[2] -
                       plane->dist > 0.0f
            ? node->data.node.children[0]
            : node->data.node.children[1];
    }

    return node->cellIndex;
}

/* Source: CoDUOMP.exe 0x005107f0..0x00510846.
 * Name and signature: exact same-module Mac symbol
 * R_PortalBehindAnyPlane. A portal is rejected when any supplied plane has no
 * vertex strictly in front of it; unordered vertex distances are not front. */
qboolean R_PortalBehindAnyPlane(const renderer_portal_t *portal,
                                const renderer_dpvs_plane_t *planes,
                                int32_t planeCount)
{
    const vec3_t *vertex;
    int32_t vertexCount;

    for (; planeCount != 0; planeCount--, planes++) {
        vertex = portal->vertices;
        vertexCount = portal->vertexCount;
        /* 0x00510806 tests the remaining count at the loop top and jumps
         * back unconditionally (0x0051082c): the loop is not rotated. */
        for (;;) {
            if (vertexCount == 0)
                return qtrue;
            if ((*vertex)[0] * planes->normal[0] +
                (*vertex)[1] * planes->normal[1] +
                (*vertex)[2] * planes->normal[2] > planes->distance)
                break;
            vertexCount--;
            vertex++;
        }
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x00510850..0x005108ae.
 * Name and signature: exact same-module Mac symbol
 * R_PortalBehindAllPlanes. This stricter classifier succeeds only when every
 * portal vertex is non-front-facing or unordered for every supplied plane.
 * The PE uses decrement-to-zero loops for both signed inputs; uint32_t
 * counters preserve those exact nonzero and wrap semantics. */
qboolean R_PortalBehindAllPlanes(const renderer_portal_t *portal,
                                 const renderer_dpvs_plane_t *planes,
                                 int32_t planeCount)
{
    const vec3_t *vertex;
    int32_t vertexCount;

    for (; planeCount != 0; planeCount--, planes++) {
        vertex = portal->vertices;
        for (vertexCount = portal->vertexCount; vertexCount != 0;
             vertexCount--, vertex++) {
            if ((*vertex)[0] * planes->normal[0] +
                (*vertex)[1] * planes->normal[1] +
                (*vertex)[2] * planes->normal[2] > planes->distance)
                return qfalse;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x005108b0..0x00510a68.
 * Name and clipping roles: exact same-module Mac symbol R_ChopPortalWinding.
 * The original reserves 1024 output vertices and one repeated classification
 * slot. Distances strictly below -epsilon are clipped, distances strictly
 * above +epsilon are retained, and the intervening band (including unordered)
 * is coplanar; a coplanar vertex is retained and skips the intersection
 * emission entirely (0x005109bd). An edge intersection keeps its x87 fraction
 * live across all three component calculations. */
vec3_t *R_ChopPortalWinding(const renderer_dpvs_plane_t *plane,
                            vec3_t *inputVertices,
                            int32_t *vertexCount,
                            vec3_t *outputVertices)
{
    enum {
        R_PORTAL_CLIP_FRONT = 0,
        R_PORTAL_CLIP_BACK = 1,
        R_PORTAL_CLIP_ON = 2
    };
    int32_t sides[R_PORTAL_CLIP_VERTEX_CAPACITY + 1];
    float distances[R_PORTAL_CLIP_VERTEX_CAPACITY + 1];
    int32_t frontCount;
    int32_t backCount;
    int32_t vertexIndex;
    int32_t outputCount;
    float distance;

    /* 0x005108ca..0x0051093f: every vertex starts coplanar; the count is
     * re-read through the pointer each pass. Retail has no input-count or
     * output-capacity checks before the 1024th emitted vertex. */
    frontCount = 0;
    backCount = 0;
    for (vertexIndex = 0; vertexIndex < *vertexCount; vertexIndex++) {
        const float *vertex = inputVertices[vertexIndex];

        sides[vertexIndex] = R_PORTAL_CLIP_ON;
        /* 0x005108e0..0x005108fc: z, then x, then y; only the z term is
         * indexed afresh, which fixes retail's operand order. */
        distance = inputVertices[vertexIndex][2] * plane->normal[2] + vertex[0] * plane->normal[0] + vertex[1] * plane->normal[1] - plane->distance;
        distances[vertexIndex] = distance;
        if (distance < -R_DPVS_PLANE_EPSILON) {
            sides[vertexIndex] = R_PORTAL_CLIP_BACK;
            backCount++;
        } else if (distance > R_DPVS_PLANE_EPSILON) {
            sides[vertexIndex] = R_PORTAL_CLIP_FRONT;
            frontCount++;
        }
    }

    if (frontCount == 0) {
        *vertexCount = 0;
        return NULL;
    }
    if (backCount == 0)
        return inputVertices;

    sides[vertexIndex] = sides[0];
    distances[vertexIndex] = distances[0];

    outputCount = 0;
    for (vertexIndex = 0; vertexIndex < *vertexCount; vertexIndex++) {
        const float *first = inputVertices[vertexIndex];
        const float *second;
        float fraction;

        if (sides[vertexIndex] == R_PORTAL_CLIP_ON) {
            outputVertices[outputCount][0] = first[0];
            outputVertices[outputCount][1] = first[1];
            outputVertices[outputCount][2] = first[2];
            outputCount++;
            continue;
        }
        if (sides[vertexIndex] == R_PORTAL_CLIP_FRONT) {
            outputVertices[outputCount][0] = first[0];
            outputVertices[outputCount][1] = first[1];
            outputVertices[outputCount][2] = first[2];
            outputCount++;
        }
        if (sides[vertexIndex + 1] == R_PORTAL_CLIP_ON || sides[vertexIndex + 1] == sides[vertexIndex])
            continue;

        second = inputVertices[(vertexIndex + 1) % *vertexCount];
        fraction = distances[vertexIndex] / (distances[vertexIndex] - distances[vertexIndex + 1]);
        outputVertices[outputCount][0] = (second[0] - first[0]) * fraction + first[0];
        outputVertices[outputCount][1] = (second[1] - first[1]) * fraction + first[1];
        outputVertices[outputCount][2] = (second[2] - first[2]) * fraction + first[2];
        outputCount++;
        if (outputCount == R_PORTAL_CLIP_VERTEX_CAPACITY)
            break;
    }

    *vertexCount = outputCount;
    return outputVertices;
}

/* Source: CoDUOMP.exe 0x00510a70..0x00510be0.
 * Name and source-level roles: exact same-module Mac symbol
 * R_PortalClipPlanes. The 24 KiB local is two alternating 1024-vertex winding
 * buffers. Portals within one unit of the camera retain a temporary copy of
 * the incoming planes; more distant portals are clipped and converted into a
 * tighter plane set by R_PortalClipPlanesInternal. The near test consumes the
 * retained camera-plane distance, and the shortcut copy size wraps at the
 * original 32-bit multiply. */
renderer_dpvs_plane_t *R_PortalClipPlanes(
    const renderer_portal_t *portal,
    const renderer_dpvs_plane_t *portalPlane,
    const renderer_dpvs_plane_t *planes,
    int32_t planeCount,
    int32_t *outPlaneCount)
{
    vec3_t clipVertices[2][R_PORTAL_CLIP_VERTEX_CAPACITY];
    vec3_t *vertices;
    int32_t planeIndex;
    renderer_dpvs_plane_t *planeCopy;

    /* 0x00510a82..0x00510aa4: the winding variable starts as the portal's
     * own vertices (loaded after the count store); this gives retail's
     * portal in EBX and the planeCount move to ESI at the call. */
    *outPlaneCount = portal->vertexCount;
    vertices = portal->vertices;
    vertices = R_ChopPortalWinding(portalPlane, vertices, outPlaneCount, clipVertices[0]);
    if (*outPlaneCount == 0)
        return NULL;

    /*
     * 0x00510ad1..0x00510adf enters this shortcut only for an ordered
     * distance strictly below 1.0f.  Equality and unordered values continue
     * through portal clipping.
     */
    /* 0x00510ab3..0x00510ad4: the z,y,x dot product, then distance - dot
     * against a float 1.0f. */
    if (portal->plane.distance -
            (dpvsGlob.viewOrigin[0] * portal->plane.normal[0] +
             (dpvsGlob.viewOrigin[1] * portal->plane.normal[1] +
              dpvsGlob.viewOrigin[2] * portal->plane.normal[2])) <
        R_DPVS_NEAR_PORTAL_DISTANCE) {
        /* 0x00510ae1: the count is stored before the copy is allocated. */
        *outPlaneCount = planeCount;
        planeCopy = R_AllocClipPlanes(planeCount);
        memcpy(planeCopy, planes, planeCount * sizeof(*planes));
        return planeCopy;
    }

    /* 0x00510b21..0x00510b34: the output buffer is selected by indexing
     * with the equality result, not by a branch. */
    if (dpvsGlob.activeFarPlane != NULL) {
        vertices = R_ChopPortalWinding(dpvsGlob.activeFarPlane, vertices, outPlaneCount, clipVertices[vertices == clipVertices[0]]);
        if (*outPlaneCount == 0)
            return NULL;
    }

    for (planeIndex = 0; planeIndex < planeCount; ++planeIndex) {
        vertices = R_ChopPortalWinding(&planes[planeIndex], vertices, outPlaneCount, clipVertices[vertices == clipVertices[0]]);
        if (*outPlaneCount == 0)
            return NULL;
    }

    if (r_showportals->integer != 0) {
        R_AddDebugPolygon(portalDebugColor, *outPlaneCount,
                          (const vec3_t *)vertices);
    }

    return R_PortalClipPlanesInternal(outPlaneCount, *outPlaneCount, vertices);
}

/* Source: CoDUOMP.exe 0x00510bf0..0x00510d8d.
 * Name and source-level role: exact same-module Mac symbol
 * R_AddTrianglesSurface. The Windows compiler inlines R_CullBoxDPVS into this
 * body; retaining the proved helper call preserves the same ordered frustum,
 * near/far, and occluder classification. Bit 1 of r_showaabbtrees draws every
 * surviving surface bound in the original pooled green debug color. */
void R_AddTrianglesSurface(msurface_t *worldSurface,
                           uint32_t dlightBits,
                           const renderer_dpvs_plane_t *planes,
                           int32_t planeCount, int32_t planeIndex)
{
    renderer_lit_surface_t *surface;

    if (worldSurface->viewCount == tr.viewCount)
        return;

    surface = (renderer_lit_surface_t *)worldSurface->data;
    if (R_CullBoxDPVS(surface->bounds, planes,
                      planeCount, planeIndex)) {
        return;
    }

    if ((r_showaabbtrees->integer & 2) != 0) {
        R_AddDebugBox(surface->bounds[0], surface->bounds[1],
                      colorGreen);
    }
    R_AddWorldSurfaceNoCull(worldSurface, dlightBits);
}

/* Source: CoDUOMP.exe 0x00510d90..0x005110dd.
 * Name and five-argument recursive signature: exact same-module Mac symbol
 * R_AddAABBTreeSurfaces_r. MSVC inlines both DPVS box classifiers. A subtree
 * wholly accepted by the strict classifier submits its complete contiguous
 * surface span without descending. A clipped internal node recurses with the
 * next plane position; a clipped leaf retains per-surface culling. */
void R_AddAABBTreeSurfaces_r(renderer_aabb_tree_t *tree,
                             const renderer_dpvs_plane_t *planes,
                             int32_t planeCount, uint32_t dlightBits,
                             int32_t planeIndex)
{
    int32_t surfaceIndex;
    int32_t childIndex;

    if (R_CullBoxDPVS(tree->bounds, planes, planeCount, planeIndex))
        return;

    if (dlightBits != 0) {
        dlightBits = R_CullDlightsForBox(tree->bounds[0], tree->bounds[1],
                                         dlightBits);
    }

    /* 0x0051103a: the clipped (strict-rejected) case returns from inside
     * its block, so every early return and empty loop jumps to the
     * epilogue after the accepted-span loop, which retail lays out first. */
    if (R_CullBoxDPVSStrict(tree->bounds, planes,
                            planeCount, planeIndex) != qfalse) {
        if (tree->childCount != 0) {
            for (childIndex = 0;
                 childIndex < tree->childCount;
                 ++childIndex) {
                R_AddAABBTreeSurfaces_r(&tree->children[childIndex],
                                        planes, planeCount, dlightBits,
                                        planeIndex + 1);
            }
            return;
        }

        if (r_showaabbtrees->integer != 0) {
            R_AddDebugBox(tree->bounds[0], tree->bounds[1],
                          colorOrange);
        }
        for (surfaceIndex = 0;
             surfaceIndex < tree->surfaceCount;
             ++surfaceIndex) {
            R_AddTrianglesSurface(&tree->surfaces[surfaceIndex],
                                  dlightBits, planes, planeCount,
                                  planeIndex + 1);
        }
        return;
    }

    if (r_showaabbtrees->integer != 0) {
        R_AddDebugBox(tree->bounds[0], tree->bounds[1],
                      colorYellow);
    }
    for (surfaceIndex = 0;
         surfaceIndex < tree->surfaceCount;
         ++surfaceIndex) {
        if (tree->surfaces[surfaceIndex].viewCount != tr.viewCount)
            R_AddWorldSurfaceNoCull(&tree->surfaces[surfaceIndex], dlightBits);
    }
}

/* Source: CoDUOMP.exe 0x005110e0..0x0051127d.
 * Name and three-argument source signature: exact same-module Mac symbol
 * R_CullModels. MSVC inlines R_CullBoxDPVS for each linked entity; retaining
 * the recovered source helper preserves its ordered frustum, near/far, and
 * active-occluder tests while exposing the actual per-cell operation. An
 * entity already admitted by another visible cell is never tested again. */
void R_CullModels(renderer_world_cell_t *cell,
                  const renderer_dpvs_plane_t *planes,
                  int32_t planeCount)
{
    renderer_cell_entity_link_t *link;

    for (link = cell->entityLinks;
         link != NULL;
         link = link->next) {
        if (link->entity->cullState == CULL_IN)
            continue;

        if (R_CullBoxDPVS(link->bounds, planes, planeCount, 0) == qfalse)
            link->entity->cullState = CULL_IN;
    }
}

/* Source: CoDUOMP.exe 0x00511280..0x00511386.
 * Name and three-argument source signature: exact same-module Mac static
 * symbol R_XModelWorldBounds. The largest squared entity-axis length supplies
 * the uniform conservative scale applied to the first DObj model's authored
 * bounds. Ordered comparisons deliberately retain the earlier axis when a
 * candidate is unordered. */
static void R_XModelWorldBounds(const trRefEntity_t *entity,
                                vec3_t mins, vec3_t maxs)
{
    float axisLengthSquared[3];
    float maximumAxisLengthSquared;
    float boundsScale;
    vec3_t modelMins;
    vec3_t modelMaxs;
    int32_t axisIndex;

    /* 0x00511283: each axis loads z, y, x before squaring (x*x + y*y) + z*z,
     * the _VectorLength local shape. */
    for (axisIndex = 0; axisIndex < 3; ++axisIndex) {
        float z = entity->e.axis[axisIndex][2];
        float y = entity->e.axis[axisIndex][1];
        float x = entity->e.axis[axisIndex][0];

        axisLengthSquared[axisIndex] = x * x + y * y + z * z;
    }

    maximumAxisLengthSquared = axisLengthSquared[0];
    if (maximumAxisLengthSquared < axisLengthSquared[1])
        maximumAxisLengthSquared = axisLengthSquared[1];
    if (maximumAxisLengthSquared < axisLengthSquared[2])
        maximumAxisLengthSquared = axisLengthSquared[2];

    /* Mac R_XModelWorldBounds calls DObjGetBounds into two local vectors;
     * Windows inlines it (0x00511312..0x00511342). */
    boundsScale = sqrt(maximumAxisLengthSquared);
    DObjGetBounds(entity->e.dobj, modelMins, modelMaxs);

    mins[0] = modelMins[0] * boundsScale + entity->e.origin[0];
    mins[1] = modelMins[1] * boundsScale + entity->e.origin[1];
    mins[2] = modelMins[2] * boundsScale + entity->e.origin[2];
    maxs[0] = modelMaxs[0] * boundsScale + entity->e.origin[0];
    maxs[1] = modelMaxs[1] * boundsScale + entity->e.origin[1];
    maxs[2] = modelMaxs[2] * boundsScale + entity->e.origin[2];
}

#pragma optimize("p", on)
static void R_BModelWorldBounds(const trRefEntity_t *entity,
                                vec3_t mins, vec3_t maxs)
{
    /* 0x005113a7 MOV EAX,0x48800000 (+262144.0f) inits mins; 0x005113b6
     * MOV EAX,0xc8800000 (-262144.0f) inits maxs. A prior pass used 65536.0f
     * (0x47800000), a sentinel too small for a world that reaches +/-131072, so
     * a brush model lying entirely beyond +/-65536 fails to displace it and gets
     * inflated load-time cull bounds. */
    const bmodel_t *model =
        tr.models[entity->e.hModel]->bmodel;
    vec3_t v;
    vec3_t transformed;
    int32_t i;

    /* Chained ClearBounds stores, last element first (0x005113ae..0x005113c1). */
    mins[0] = mins[1] = mins[2] = R_DPVS_BOUNDS_INITIAL_EXTENT;
    maxs[0] = maxs[1] = maxs[2] = -R_DPVS_BOUNDS_INITIAL_EXTENT;

    /* Quake III corner transform: VectorCopy of the origin, then one
     * VectorMA per axis through the addressed point (0x005113d0..0x005114a1). */
    for (i = 0; i < 8; i++) {
        v[0] = model->bounds[i & 1][0];
        v[1] = model->bounds[(i >> 1) & 1][1];
        v[2] = model->bounds[(i >> 2) & 1][2];

        transformed[0] = entity->e.origin[0];
        transformed[1] = entity->e.origin[1];
        transformed[2] = entity->e.origin[2];
        transformed[0] = transformed[0] + v[0] * entity->e.axis[0][0];
        transformed[1] = transformed[1] + v[0] * entity->e.axis[0][1];
        transformed[2] = transformed[2] + v[0] * entity->e.axis[0][2];
        transformed[0] = transformed[0] + v[1] * entity->e.axis[1][0];
        transformed[1] = transformed[1] + v[1] * entity->e.axis[1][1];
        transformed[2] = transformed[2] + v[1] * entity->e.axis[1][2];
        transformed[0] = transformed[0] + v[2] * entity->e.axis[2][0];
        transformed[1] = transformed[1] + v[2] * entity->e.axis[2][1];
        transformed[2] = transformed[2] + v[2] * entity->e.axis[2][2];
        AddPointToBounds(transformed, mins, maxs);
    }
}

/* Source: CoDUOMP.exe 0x005114c0..0x00511550.
 * Name and source role: exact same-module Mac static symbol
 * R_AddModelToCell. This is the per-view entity linker, distinct from the
 * load-time static-model helper that had the same static source name in a
 * different translation unit. Repeated visits merge bounds into the existing
 * link; otherwise one record is prepended from the caller-owned scratch bank. */
#pragma optimize("", on)
static void R_AddModelToCell(renderer_world_cell_t *cell,
                             trRefEntity_t *entity,
                             const vec3_t mins, const vec3_t maxs)
{
    renderer_cell_entity_link_t *link;

    /* 0x005114c6: the overflow guard dominates the dedup search -- the DLL tests
     * the link count against the max (CMP ECX,0x1000; JNE 0x5114ea) BEFORE walking
     * cell->entityLinks, so a full table errors even when this (entity,cell) is
     * already linked. A prior pass ran the dedup loop first. The .rdata literal at
     * 0x5b77b0 begins with the color code "^1" (0x5e 0x31), not a \x15 control byte. */
    if (dpvsGlob.cellEntityLinkCount ==
        R_DPVS_MAX_CELL_ENTITY_LINKS) {
        /* 0x005114dc..0x005114de: push 1; call [ri+0] -- a developer print, not ri.Error. */
        ri.Printf(R_PRINT_DEVELOPER,
                  "^1Max xmodel refs (%i) exceeded\n",
                  dpvsGlob.cellEntityLinkCount);
        return;
    }

    for (link = cell->entityLinks;
         link != NULL;
         link = link->next) {
        if (link->entity == entity) {
            ExpandBounds(mins, maxs, link->bounds[0], link->bounds[1]);
            return;
        }
    }

    /* Mac order (cell, entity, mins, maxs); both images store the
     * incremented count before the entity (0x0051150b). */
    link = &dpvsGlob.cellEntityLinks[dpvsGlob.cellEntityLinkCount];
    dpvsGlob.cellEntityLinkCount++;
    link->entity = entity;
    link->bounds[0][0] = mins[0];
    link->bounds[0][1] = mins[1];
    link->bounds[0][2] = mins[2];
    link->bounds[1][0] = maxs[0];
    link->bounds[1][1] = maxs[1];
    link->bounds[1][2] = maxs[2];
    link->next = cell->entityLinks;
    cell->entityLinks = link;
}

/* Source: CoDUOMP.exe 0x00511560..0x005116ad.
 * Name, return value, and recursive structure: exact same-module Mac static
 * symbol R_FilterModelIntoCells_r. The return is the common terminal cell
 * index when every visited branch agrees; differing leaves collapse to the
 * internal-node sentinel. The no-cell sentinel therefore identifies a model
 * wholly outside authored cells, which the caller must leave unculled. */
static int32_t R_FilterModelIntoCells_r(
    const mnode_t *node, trRefEntity_t *entity,
    const vec3_t mins, const vec3_t maxs)
{
    int32_t side;
    int32_t frontCell;
    int32_t backCell;

    if (node->cellIndex != R_WORLD_NODE_INTERNAL) {
        if (node->cellIndex >= 0) {
            R_AddModelToCell(&tr.world->cells[node->cellIndex],
                             entity, mins, maxs);
        }
        return node->cellIndex;
    }

    /* Mac shape: one self-recursive body. MSVC turns the trailing self
     * call into retail's loop (0x00511580..0x0051159a); the later use of
     * side keeps the cross-block plane in EDX (0x005115d0). */
    side = BoxOnPlaneSide(mins, maxs, node->data.node.plane);
    if (side == R_MODEL_FILTER_SIDE_CROSS) {
        if (node->data.node.plane->type < R_MODEL_FILTER_AXIAL_PLANE_COUNT) {
            vec3_t frontMins;
            vec3_t backMaxs;

            frontMins[0] = mins[0];
            frontMins[1] = mins[1];
            frontMins[2] = mins[2];
            frontMins[node->data.node.plane->type] = node->data.node.plane->dist;
            backMaxs[0] = maxs[0];
            backMaxs[1] = maxs[1];
            backMaxs[2] = maxs[2];
            backMaxs[node->data.node.plane->type] = node->data.node.plane->dist;
            backCell = R_FilterModelIntoCells_r(node->data.node.children[R_MODEL_FILTER_SIDE_BACK - 1], entity, mins, backMaxs);
            frontCell = backCell;
            if (frontMins[node->data.node.plane->type] < maxs[node->data.node.plane->type])
                frontCell = R_FilterModelIntoCells_r(node->data.node.children[R_MODEL_FILTER_SIDE_FRONT - 1], entity, frontMins, maxs);
        } else {
            frontCell = R_FilterModelIntoCells_r(node->data.node.children[R_MODEL_FILTER_SIDE_FRONT - 1], entity, mins, maxs);
            backCell = R_FilterModelIntoCells_r(node->data.node.children[R_MODEL_FILTER_SIDE_BACK - 1], entity, mins, maxs);
        }
        return frontCell == backCell ? frontCell : R_WORLD_NODE_INTERNAL;
    }

    return R_FilterModelIntoCells_r(node->data.node.children[side - R_MODEL_FILTER_SIDE_FRONT], entity, mins, maxs);
}

/* Source: CoDUOMP.exe 0x005116b0..0x005116f4, plus two inlined copies in
 * R_FilterModelsIntoCells at
 * 0x0051194c..0x005119ab and 0x00511b84..0x00511bbd. A model is huge when at
 * least two world-bounds dimensions are strictly wider than 1536 units;
 * unordered extents do not count. The original caller applies it only to
 * XModels. Name: exact same-module Mac static symbol R_XModelIsHuge. */
static qboolean R_XModelIsHuge(const vec3_t mins, const vec3_t maxs)
{
    /* A model is huge when at least two axes exceed the extent. Retail
     * compares x and y before branching and tests z only when exactly one
     * of them passed (0x005116b0..0x005116f4). */
    if (maxs[0] - mins[0] > R_HUGE_MODEL_EXTENT) {
        if (maxs[1] - mins[1] > R_HUGE_MODEL_EXTENT ||
            maxs[2] - mins[2] > R_HUGE_MODEL_EXTENT)
            return qtrue;
    } else {
        if (maxs[1] - mins[1] > R_HUGE_MODEL_EXTENT &&
            maxs[2] - mins[2] > R_HUGE_MODEL_EXTENT)
            return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00511700..0x00511c09.
 * Name and two-argument source signature: exact same-module Mac symbol
 * R_FilterModelsIntoCells. Every cell receives a fresh transient entity-link
 * list. Enabled brush and XModel entities are first rejected against the
 * current DPVS planes, then either left globally visible when huge/outside or
 * linked through the world BSP for per-cell culling. */
void R_FilterModelsIntoCells(const renderer_dpvs_plane_t *planes,
                             int32_t planeCount)
{
    const qboolean filterBrushModels =
        r_cullBModels->integer != 0 && r_drawBModels->integer != 0;
    const qboolean filterXModels =
        r_cullXModels->integer != 0 && r_drawXModels->integer != 0;
    int32_t cellIndex;
    int32_t entityIndex;

    for (cellIndex = 0;
         cellIndex < tr.world->cellCount;
         ++cellIndex) {
        tr.world->cells[cellIndex].entityLinks = NULL;
    }
    dpvsGlob.cellEntityLinkCount = 0;

    for (entityIndex = 0;
         entityIndex < tr.refdef.num_entities;
         ++entityIndex) {
        vec3_t bounds[2];

        /* 0x005117a0..0x00511bdb: each model kind keeps its own cull and
         * BSP filter; only the XModel path tests for huge bounds. Every
         * access re-reads tr.refdef.entities (0x005117a0, 0x005117ac,
         * 0x005117d9). */
        tr.refdef.entities[entityIndex].cullState = CULL_IN;
        switch (tr.refdef.entities[entityIndex].e.reType) {
        case RT_MODEL:
            if (filterXModels == qfalse)
                break;
            tr.refdef.entities[entityIndex].cullState = CULL_OUT;
            R_XModelWorldBounds(&tr.refdef.entities[entityIndex], bounds[0], bounds[1]);
            if (R_CullBoxDPVS(bounds, planes, planeCount, 0))
                break;
            if (R_XModelIsHuge(bounds[0], bounds[1]) != qfalse)
                tr.refdef.entities[entityIndex].cullState = CULL_IN;
            else if (R_FilterModelIntoCells_r(tr.world->nodes, &tr.refdef.entities[entityIndex], bounds[0], bounds[1]) == R_WORLD_NODE_NO_CELL)
                tr.refdef.entities[entityIndex].cullState = CULL_IN;
            if (r_showCullXModels->integer == R_SHOW_CULL_MODE_BOUNDS)
                R_AddDebugBox(bounds[0], bounds[1], colorCyan);
            break;
        case RT_BRUSH_MODEL:
            if (filterBrushModels == qfalse)
                break;
            tr.refdef.entities[entityIndex].cullState = CULL_OUT;
            R_BModelWorldBounds(&tr.refdef.entities[entityIndex], bounds[0], bounds[1]);
            if (R_CullBoxDPVS(bounds, planes, planeCount, 0))
                break;
            if (R_FilterModelIntoCells_r(tr.world->nodes, &tr.refdef.entities[entityIndex], bounds[0], bounds[1]) == R_WORLD_NODE_NO_CELL)
                tr.refdef.entities[entityIndex].cullState = CULL_IN;
            if (r_showCullBModels->integer == R_SHOW_CULL_MODE_BOUNDS)
                R_AddDebugBox(bounds[0], bounds[1], colorCyan);
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x00511c10..0x00511caf.
 * Name and cell/AABB ownership: exact same-module Mac symbol
 * R_AddCellSurfaces. A cell root with children delegates each 40-byte child to
 * R_AddAABBTreeSurfaces_r; a leaf root submits its contiguous surface span
 * directly. Renderer entities are culled only when r_drawentities is enabled. */
void R_AddCellSurfaces(renderer_world_cell_t *cell,
                       const renderer_dpvs_plane_t *planes,
                       int32_t planeCount, uint32_t dlightBits)
{
    int32_t childIndex;
    int32_t surfaceIndex;

    /* 0x00511c49/0x00511c7e reload cell->aabbTree after every call. */
    dpvsGlob.cullPlaneLimit = INT32_MAX;
    if (cell->aabbTree->childCount != 0) {
        for (childIndex = 0;
             childIndex < cell->aabbTree->childCount;
             ++childIndex) {
            R_AddAABBTreeSurfaces_r(&cell->aabbTree->children[childIndex],
                                    planes, planeCount,
                                    dlightBits, 0);
        }
    } else {
        for (surfaceIndex = 0;
             surfaceIndex < cell->aabbTree->surfaceCount;
             ++surfaceIndex) {
            R_AddTrianglesSurface(&cell->aabbTree->surfaces[surfaceIndex],
                                  dlightBits, planes,
                                  planeCount, 0);
        }
    }

    if (r_drawentities->integer != 0)
        R_CullModels(cell, planes, planeCount);
}

/* Source: CoDUOMP.exe 0x00511cb0..0x00511e37.
 * The Mac compiler folds this work into R_AddCellCullGroups, so
 * R_AddCullGroupDPVS is a role-derived helper name. The Windows compiler
 * inlines R_CullBoxDPVS here; retaining the proved helper call preserves the
 * same ordered frustum, near/far, and active-occluder classification. */
void R_AddCullGroupDPVS(renderer_cull_group_t *group,
                        const renderer_dpvs_plane_t *planes,
                        int32_t planeCount, uint32_t dlightBits)
{
    uint32_t surfacesRemaining;
    msurface_t *surface;

    if (R_CullBoxDPVS(group->bounds, planes, planeCount, 0))
        return;

    if ((r_showportals->integer & 1) != 0)
        R_AddDebugBox(group->bounds[0], group->bounds[1],
                      colorLtYellow);

    group->viewCount = tr.viewCount;
    surface = group->surfaces;
    surfacesRemaining = (uint32_t)group->surfaceCount;
    while (surfacesRemaining != 0u) {
        R_AddWorldSurfaceNoCull(surface, dlightBits);
        ++surface;
        --surfacesRemaining;
    }
}

/* Source: CoDUOMP.exe 0x00511e40..0x00511fc3.
 * The Mac compiler folds this work into R_AddCellCullGroups, so
 * R_AddStaticModelDPVS is a role-derived helper name. The Windows compiler
 * likewise inlines the shared R_CullBoxDPVS classifier. The word at model
 * offset 0xb4 is proved here and in R_AddCellCullGroups to be a view-count
 * stamp, not dynamic-light state. */
void R_AddStaticModelDPVS(renderer_static_model_t *model,
                          const renderer_dpvs_plane_t *planes,
                          int32_t planeCount)
{
    /* 0x00511e40..0x00511f8d is the inlined R_CullBoxDPVS(model->bounds,
     * planes, planeCount, 0): X->Y->Z frustum loop, z+y+x near/far tests and
     * the unrotated occluder plane walk. */
    if (R_CullBoxDPVS(model->bounds, planes, planeCount, 0))
        return;

    if (r_showCullSModels->integer != 0)
        R_AddDebugBox(model->bounds[0], model->bounds[1],
                      colorLtGrey);

    model->viewCount = tr.viewCount;
    RE_AddRefEntityToScene(&model->entity, model);
}

/* Source: CoDUOMP.exe 0x00511fd0..0x00512057.
 * Name and source-level loops: exact same-module Mac symbol
 * R_AddCellCullGroups. Cull groups and static models are independently stamped
 * with tr.viewCount because either can be linked into more than one cell. */
void R_AddCellCullGroups(renderer_world_cell_t *cell,
                         const renderer_dpvs_plane_t *planes,
                         int32_t planeCount, uint32_t dlightBits)
{
    /* 0x00511fd1 snapshots the count and the DEC/JNZ loop treats every
     * nonzero target dword as a count, including its high-bit-set range. */
    uint32_t groupCount = (uint32_t)cell->cullGroupCount;
    renderer_cull_group_t **cullGroups = cell->cullGroups;
    renderer_cell_model_link_t *link;

    /* 0x00511fdc loads the group array once and walks it across the calls;
     * the pointer walk with a down-counted total gives retail's DEC/JNZ loop
     * and register ABI. */
    for (; groupCount != 0; --groupCount, ++cullGroups) {
        renderer_cull_group_t *group = *cullGroups;
        if (group->viewCount != tr.viewCount) {
            R_AddCullGroupDPVS(group, planes, planeCount, dlightBits);
        }
    }

    if (r_drawSModels->integer == 0)
        return;

    for (link = cell->modelLinks;
         link != NULL;
         link = link->next) {
        renderer_static_model_t *model = link->model;
        if (model->viewCount != tr.viewCount)
            R_AddStaticModelDPVS(model, planes, planeCount);
    }
}

/* Source: CoDUOMP.exe 0x00512060..0x00512193.
 * Name and recursive source structure: exact same-module Mac symbol
 * R_RecursivePortalWalk. Each cell installs its visible occluders and submits
 * its owned geometry before outgoing portals are considered. The per-portal
 * recursion flag prevents cycles, and every temporary plane set returned by
 * R_PortalClipPlanes is released after the child traversal. */
void R_RecursivePortalWalk(renderer_world_cell_t *cell,
                           const renderer_dpvs_plane_t *sourcePlane,
                           const renderer_dpvs_plane_t *planes,
                           int32_t planeCount,
                           uint32_t dlightBits)
{
    renderer_portal_t *portal;
    uint32_t portalsRemaining;

    R_AddCellOccluders(cell, planes, planeCount);
    R_AddCellSurfaces(cell, planes, planeCount, dlightBits);
    R_AddCellCullGroups(cell, planes, planeCount, dlightBits);

    portal = cell->portalReference.portals;
    for (portalsRemaining = (uint32_t)cell->portalCount;
         portalsRemaining != 0;
         --portalsRemaining, ++portal) {
        qboolean occluded;
        int32_t occluderIndex;
        int32_t clippedPlaneCount;
        renderer_dpvs_plane_t *clippedPlanes;

        if (portal->recursionActive != qfalse)
            continue;

        /* 0x005120bb..0x005120e2: the z,y,x dot product against the float
         * distance plus a float epsilon. */
        if (dpvsGlob.viewOrigin[0] * portal->plane.normal[0] +
                (dpvsGlob.viewOrigin[1] * portal->plane.normal[1] +
                 dpvsGlob.viewOrigin[2] * portal->plane.normal[2]) >
            portal->plane.distance + R_DPVS_PLANE_EPSILON) {
            continue;
        }

        if (R_PortalBehindAnyPlane(portal, planes, planeCount))
            continue;

        occluded = qfalse;
        for (occluderIndex = 0;
             occluderIndex < dpvsGlob.occluderCount;
             ++occluderIndex) {
            const renderer_occluder_t *occluder =
                dpvsGlob.occluders[occluderIndex];
            if (R_PortalBehindAllPlanes(
                    portal, occluder->activePlanes,
                    occluder->activePlaneCount)) {
                occluded = qtrue;
                break;
            }
        }
        if (occluded)
            continue;

        clippedPlanes =
            R_PortalClipPlanes(portal, sourcePlane, planes,
                               planeCount, &clippedPlaneCount);
        if (clippedPlaneCount == 0)
            continue;

        portal->recursionActive = qtrue;
        R_RecursivePortalWalk(portal->cell, &portal->plane,
                              clippedPlanes, clippedPlaneCount,
                              dlightBits);
        R_FreeClipPlanes(clippedPlanes);
        portal->recursionActive = qfalse;
    }
}

/* Source: CoDUOMP.exe 0x005121a0..0x0051238e.
 * Name and no-argument signature: exact same-module Mac symbol R_SetupDPVS.
 * The initialized rendererDpvsInitialSetup flag forces the first setup through
 * even when r_lockpvs is set; subsequent locked views retain the prior state.
 * The ordinary near plane is 0.1 units behind the view origin, while mirrored
 * views use their portal plane. A positive far-plane distance creates the
 * opposing plane; zero, negative, and unordered distances disable it. */
void R_SetupDPVS(void)
{
    float farPlaneDistance;
    int32_t i;

    if (rendererDpvsInitialSetup == qfalse && r_lockpvs->integer != 0)
        return;

    rendererDpvsInitialSetup = qfalse;
    R_SetupDPVSFrustumPlanes();

    /* 0x005121c8..0x00512288: copy the view origin and forward axis, take
     * the plane distance against tr's origin, then the inlined
     * R_SetPlaneSidesDPVS applies its side offsets and epsilon. The copy
     * loop makes the dot product reload the stored normal (0x0051220d); a
     * for loop instead lets LTCG inline RE_GetFarPlaneDist (retail calls it
     * at 0x0051229a). The separate offset statement gives retail's
     * subtraction schedule. */
    dpvsGlob.viewOrigin[0] = tr.viewParms.orientation.origin[0];
    dpvsGlob.viewOrigin[1] = tr.viewParms.orientation.origin[1];
    dpvsGlob.viewOrigin[2] = tr.viewParms.orientation.origin[2];
    i = 0;
    while (i < 3) {
        dpvsGlob.nearPlane.normal[i] = tr.viewParms.orientation.axis[0][i];
        i++;
    }
    dpvsGlob.nearPlane.distance =
        dpvsGlob.nearPlane.normal[0] * tr.viewParms.orientation.origin[0] +
        dpvsGlob.nearPlane.normal[1] * tr.viewParms.orientation.origin[1] +
        dpvsGlob.nearPlane.normal[2] * tr.viewParms.orientation.origin[2];
    dpvsGlob.nearPlane.distance -= R_DPVS_NEAR_PLANE_OFFSET;
    R_SetPlaneSidesDPVS(&dpvsGlob.nearPlane);

    dpvsGlob.activeNearPlane = tr.viewParms.isMirror != qfalse
        ? &tr.viewParms.portalPlane
        : &dpvsGlob.nearPlane;

    farPlaneDistance = RE_GetFarPlaneDist();
    if (farPlaneDistance > 0.0f) {
        dpvsGlob.activeFarPlane = &dpvsGlob.farPlane;
        dpvsGlob.farPlane.normal[0] = tr.viewParms.orientation.axis[0][0] * -1.0f;
        dpvsGlob.farPlane.normal[1] = tr.viewParms.orientation.axis[0][1] * -1.0f;
        dpvsGlob.farPlane.normal[2] = tr.viewParms.orientation.axis[0][2] * -1.0f;
        dpvsGlob.farPlane.distance =
            dpvsGlob.farPlane.normal[0] * tr.viewParms.orientation.origin[0] +
            dpvsGlob.farPlane.normal[1] * tr.viewParms.orientation.origin[1] +
            dpvsGlob.farPlane.normal[2] * tr.viewParms.orientation.origin[2] -
            farPlaneDistance;
        R_SetPlaneSidesDPVS(&dpvsGlob.farPlane);
    } else {
        dpvsGlob.activeFarPlane = NULL;
    }

    /* 0x00512373 loads the cvar pointer at 0x04899e18, which R_Register stores
     * from the r_portalbevels registration at 0x004c493c. 0x0051237c then
     * compares its value with 0.0f; the tail transfer to
     * R_SetupDPVSProjectionMatrices is reached only for an ordered positive
     * value. */
    if (r_portalbevels->value > 0.0f)
        R_SetupDPVSProjectionMatrices();
}

/* Source: CoDUOMP.exe 0x00512390..0x0051270b.
 * Name and two-argument source signature: exact same-module Mac symbol
 * R_AddCoronas. Each authored corona becomes a sprite shifted 16 units toward
 * the camera. Its conservative cube uses sqrt(3) times the sprite radius, and
 * the optional vertical fade is applied only after the complete DPVS box test.
 * The alpha conversion retains the original MSVC _ftol2 truncation behavior. */
void R_AddCoronas(const renderer_dpvs_plane_t *planes, int32_t planeCount)
{
    /* Each corona field is re-read through tr.world->coronas; retail keeps
     * tr.world in EBX and reloads it only after register reuse
     * (0x00512397, 0x0051262a). */
    refEntity_t entity;
    int32_t coronaIndex;

    memset(&entity, 0, sizeof(entity));
    entity.reType = RT_SPRITE;

    for (coronaIndex = 0;
         coronaIndex < tr.world->coronaCount;
         ++coronaIndex) {
        vec3_t viewDirection;
        vec3_t bounds[2];
        float boundsRadius;

        /* 0x005123f4..0x0051241b read tr.refdef.vieworg (tr +0x910), not
         * the view-parms orientation origin. */
        viewDirection[0] = tr.refdef.vieworg[0] -
                           tr.world->coronas[coronaIndex].origin[0];
        viewDirection[1] = tr.refdef.vieworg[1] -
                           tr.world->coronas[coronaIndex].origin[1];
        viewDirection[2] = tr.refdef.vieworg[2] -
                           tr.world->coronas[coronaIndex].origin[2];
        (void)VectorNormalize(viewDirection);

        /* 0x0051243d..0x00512446: a corona is drawn only while the view is
         * below its z cutoff (an unordered value is drawn). */
        if (viewDirection[2] >= tr.world->coronas[coronaIndex].zCutoff)
            continue;

        boundsRadius = tr.world->coronas[coronaIndex].scale * R_DPVS_CORONA_BOUNDS_SCALE;
        bounds[0][0] = tr.world->coronas[coronaIndex].origin[0] - boundsRadius;
        bounds[0][1] = tr.world->coronas[coronaIndex].origin[1] - boundsRadius;
        bounds[0][2] = tr.world->coronas[coronaIndex].origin[2] - boundsRadius;
        bounds[1][0] = boundsRadius + tr.world->coronas[coronaIndex].origin[0];
        bounds[1][1] = boundsRadius + tr.world->coronas[coronaIndex].origin[1];
        bounds[1][2] = boundsRadius + tr.world->coronas[coronaIndex].origin[2];

        if (R_CullBoxDPVS(bounds, planes, planeCount, 0))
            continue;

        entity.origin[0] = viewDirection[0] * R_DPVS_CORONA_VIEW_OFFSET + tr.world->coronas[coronaIndex].origin[0];
        entity.origin[1] = viewDirection[1] * R_DPVS_CORONA_VIEW_OFFSET + tr.world->coronas[coronaIndex].origin[1];
        entity.origin[2] = viewDirection[2] * R_DPVS_CORONA_VIEW_OFFSET + tr.world->coronas[coronaIndex].origin[2];
        entity.spriteShaderHandle = tr.world->coronas[coronaIndex].shader->index;
        entity.shaderRGBA[0] = tr.world->coronas[coronaIndex].color[0];
        entity.shaderRGBA[1] = tr.world->coronas[coronaIndex].color[1];
        entity.shaderRGBA[2] = tr.world->coronas[coronaIndex].color[2];
        /* 0x00512661..0x0051266b: the sprite's vertical radius (refEntity
         * +0x64, read by RB_SurfaceSprite) takes the same scale. */
        entity.radius2 = entity.radius = tr.world->coronas[coronaIndex].scale;

        /* 0x00512672..0x005126a7: a linear fade above the fade-out height;
         * full alpha at or below it and for unordered values. */
        if (viewDirection[2] > tr.world->coronas[coronaIndex].zFadeOut) {
            entity.shaderRGBA[3] = (uint8_t)(
                (tr.world->coronas[coronaIndex].zCutoff - viewDirection[2]) *
                tr.world->coronas[coronaIndex].color[3] /
                (tr.world->coronas[coronaIndex].zCutoff - tr.world->coronas[coronaIndex].zFadeOut));
        } else {
            entity.shaderRGBA[3] = tr.world->coronas[coronaIndex].color[3];
        }

        RE_AddRefEntityToScene(&entity, NULL);
    }
}

/* Source: CoDUOMP.exe 0x00512710..0x005127af.
 * Name and no-argument signature: exact same-module Mac symbol
 * R_AddSkySurfacesDPVS. Sky geometry is selected from the surfaces wholly
 * behind the current far plane. The active far plane is then disabled before
 * those surfaces are submitted, so their ordinary DPVS test cannot reject
 * them a second time for being beyond the world distance. */
void R_AddSkySurfacesDPVS(void)
{
    renderer_dpvs_plane_t *farPlane = dpvsGlob.activeFarPlane;
    int32_t surfaceIndex;

    if (farPlane == NULL)
        return;

    dpvsGlob.activeFarPlane = NULL;
    for (surfaceIndex = 0;
         surfaceIndex < tr.world->skySurfaceCount;
         ++surfaceIndex) {
        msurface_t *worldSurface =
            tr.world->skySurfaces[surfaceIndex];
        renderer_lit_surface_t *surface =
            (renderer_lit_surface_t *)worldSurface->data;

        if (worldSurface->viewCount != tr.viewCount &&
            R_BoxBehindPlane(surface->bounds, farPlane)) {
            R_AddTrianglesSurface(worldSurface, 0,
                                  dpvsGlob.frustumPlanes,
                                  R_FRUSTUM_PLANE_COUNT, 0);
        }
    }
}

/* Source: CoDUOMP.exe 0x005127b0..0x00512a71.
 * Name and top-level traversal structure: exact same-module Mac symbol
 * R_AddWorldSurfacesDPVS. The original i386 frame owns the three temporary
 * arrays below; native-width source builds deliberately let pointer-bearing
 * entries widen. Valid camera cells use portal recursion unless r_singlecell
 * requests only the current cell. A camera outside the BSP instead selects
 * the two proved r_outsideMapEnts traversal modes. */
void R_AddWorldSurfacesDPVS(void)
{
    renderer_occluder_t
        *activeOccluders[R_DPVS_MAX_ACTIVE_OCCLUDERS];
    renderer_cell_entity_link_t
        cellEntityLinks[R_DPVS_MAX_CELL_ENTITY_LINKS];
    renderer_dpvs_plane_t
        activeOccluderPlanes[R_DPVS_MAX_ACTIVE_OCCLUDER_PLANES];
    uint32_t dlightBits;
    int32_t cameraCellIndex;
    int32_t cellIndex;
    int32_t groupIndex;
    renderer_cell_entity_link_t *link;

    if (r_drawworld->integer == 0 ||
        (tr.refdef.rdflags & RDF_NOWORLDMODEL) != 0) {
        return;
    }

    /* 0x005127e7..0x00512819: retail leaves cellEntityLinkCount to
     * R_FilterModelsIntoCells (0x00511784). */
    dpvsGlob.occluders = activeOccluders;
    dpvsGlob.activePlanes = activeOccluderPlanes;
    dpvsGlob.cellEntityLinks = cellEntityLinks;
    dpvsGlob.occluderCount = 0;

    tr.currentEntityNumber = R_WORLD_ENTITY_NUMBER;
    tr.shiftedEntityNumber =
        (uint32_t)R_WORLD_ENTITY_NUMBER << R_SORT_ENTITY_SHIFT;

    /* 0x005127f1..0x00512833: an unmasked SHL EBP,CL; the i386 shift
     * count wraps at 32 dlights. */
    dlightBits = (1 << tr.refdef.num_dlights) - 1;

    R_SetupDPVS();
    R_FilterModelsIntoCells(dpvsGlob.frustumPlanes,
                            R_FRUSTUM_PLANE_COUNT);
    R_AddCoronas(dpvsGlob.frustumPlanes, R_FRUSTUM_PLANE_COUNT);

    cameraCellIndex = R_CellForCamera();
    if (cameraCellIndex >= 0) {
        renderer_world_cell_t *cell =
            &tr.world->cells[cameraCellIndex];
        if (r_singlecell->integer != 0) {
            dpvsGlob.activeFarPlane = NULL;
            R_AddCellSurfaces(cell, dpvsGlob.frustumPlanes,
                              R_FRUSTUM_PLANE_COUNT, dlightBits);
            R_AddCellCullGroups(cell, dpvsGlob.frustumPlanes,
                                R_FRUSTUM_PLANE_COUNT, dlightBits);
        } else {
            R_RecursivePortalWalk(cell, &dpvsGlob.nearPlane,
                                  dpvsGlob.frustumPlanes,
                                  R_FRUSTUM_PLANE_COUNT,
                                  dlightBits);
        }
    } else if (r_outsideMapEnts->integer != 0) {
        for (cellIndex = 0;
             cellIndex < tr.world->cellCount;
             ++cellIndex) {
            R_AddCellSurfaces(&tr.world->cells[cellIndex], dpvsGlob.frustumPlanes, R_FRUSTUM_PLANE_COUNT, dlightBits);
            R_AddCellCullGroups(&tr.world->cells[cellIndex], dpvsGlob.frustumPlanes, R_FRUSTUM_PLANE_COUNT, dlightBits);
        }
    } else {
        for (cellIndex = 0;
             cellIndex < tr.world->cellCount;
             ++cellIndex) {
            R_AddCellSurfaces(&tr.world->cells[cellIndex],
                              dpvsGlob.frustumPlanes,
                              R_FRUSTUM_PLANE_COUNT, dlightBits);
        }
        for (groupIndex = 0;
             groupIndex < tr.world->cullGroupCount;
             ++groupIndex) {
            R_AddCullGroupDPVS(&tr.world->cullGroups[groupIndex],
                               dpvsGlob.frustumPlanes,
                               R_FRUSTUM_PLANE_COUNT, dlightBits);
        }
    }

    R_AddSkySurfacesDPVS();

    if (r_showCullXModels->integer != R_SHOW_CULL_MODE_CELL_LINKS &&
        r_showCullBModels->integer != R_SHOW_CULL_MODE_CELL_LINKS) {
        return;
    }

    for (cellIndex = 0;
         cellIndex < tr.world->cellCount;
         ++cellIndex) {
        for (link =
                 tr.world->cells[cellIndex].entityLinks;
             link != NULL;
             link = link->next) {
            trRefEntity_t *entity = link->entity;
            if (entity->e.reType == RT_MODEL &&
                r_showCullXModels->integer !=
                    R_SHOW_CULL_MODE_CELL_LINKS) {
                continue;
            }
            if (entity->e.reType == RT_BRUSH_MODEL &&
                r_showCullBModels->integer !=
                    R_SHOW_CULL_MODE_CELL_LINKS) {
                continue;
            }

            R_AddDebugBox(
                link->bounds[0], link->bounds[1],
                entity->cullState == 0
                    ? colorGreen
                    : colorRed);
        }
    }
}

/* Source: CoDUOMP.exe 0x00512a80..0x00512aa5, recovered from an executable
 * gap bounded by INT3 alignment banks.
 * Name and float argument: exact renderer export-table target RE_SetCullDist.
 * The <= form is significant: it canonicalizes negative zero to the original
 * positive-zero constant, while an unordered NaN follows the store-input path
 * exactly as in the Windows x87 comparison. */
void RE_SetCullDist(float distance)
{
    if (distance <= 0.0f)
        distance = 0.0f;
    dpvsGlob.cullDistance = distance;
}
#endif
