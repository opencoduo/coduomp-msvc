#include "backend.h"

#include "math/q_math.h"
#include "math/vector_macros.h"

#include <string.h>

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])

/* Bounds pull-back along the projection and the triangle facing gate. */
#define R_MARK_BACK_RADIUS_SCALE (-20.0f)
#define R_MARK_FACING_EPSILON 0.5f

typedef enum renderer_mark_plane_side_e {
    R_MARK_SIDE_FRONT = 0,
    R_MARK_SIDE_BACK = 1,
    R_MARK_SIDE_ON = 2,
    R_MARK_SIDE_COUNT = 3
} renderer_mark_plane_side_t;

enum renderer_box_plane_side_e {
    R_BOX_SIDE_FRONT = 1,
    R_BOX_SIDE_BACK = 2
};

enum renderer_mark_limits_e {
    R_MARK_MAX_WORLD_SURFACES = 4096,
    R_MARK_EXTRA_CLIP_PLANES = 2,
    R_MARK_SHADER_USAGE = 9
};

/* Original 0x0389c578..0x0389c587. RE_MarkFragments installs the negative
 * projection direction while gathering world surfaces, then leaves the plane
 * facing along the projection direction after the traversal. tr_marks's only region-1 object, a file static. */
static plane_t rendererMarkProjectionPlane;

/* Source: CoDUOMP.exe 0x005161c0..0x0051641b.
 * Same-module Mac R_ChopPolyBehindPlane independently proves the seven-argument
 * source signature and 20-byte vertex stride. Windows instructions prove the
 * 62-point guard, three-way epsilon classification, whole-polygon fast path,
 * cyclic edge walk, and interpolation of all five floats. */
void R_ChopPolyBehindPlane(
    int32_t inPointCount, const renderer_mark_clip_vertex_t *inPoints,
    int32_t *outPointCount, renderer_mark_clip_vertex_t *outPoints,
    const vec3_t planeNormal, float planeDistance, float epsilon)
{
    float dists[R_MARK_CLIP_MAX_VERTICES + 4];
    int32_t sides[R_MARK_CLIP_MAX_VERTICES + 4];
    int32_t counts[R_MARK_SIDE_COUNT];
    float dot;
    int32_t i;
    const renderer_mark_clip_vertex_t *p1;
    const renderer_mark_clip_vertex_t *p2;
    renderer_mark_clip_vertex_t *clip;
    float d;

    /* don't clip if it might overflow */
    if (inPointCount >= R_MARK_CLIP_MAX_VERTICES - 2) {
        *outPointCount = 0;
        return;
    }

    counts[R_MARK_SIDE_FRONT] = counts[R_MARK_SIDE_BACK] =
        counts[R_MARK_SIDE_ON] = 0;

    /* determine sides for each point */
    for (i = 0; i < inPointCount; i++) {
        dot = inPoints[i].xyz[0] * planeNormal[0] +
              inPoints[i].xyz[1] * planeNormal[1] +
              inPoints[i].xyz[2] * planeNormal[2];
        dot -= planeDistance;
        dists[i] = dot;
        if (dot > epsilon)
            sides[i] = R_MARK_SIDE_FRONT;
        else if (dot < -epsilon)
            sides[i] = R_MARK_SIDE_BACK;
        else
            sides[i] = R_MARK_SIDE_ON;
        counts[sides[i]]++;
    }
    sides[i] = sides[0];
    dists[i] = dists[0];

    *outPointCount = 0;

    if (!counts[R_MARK_SIDE_FRONT])
        return;
    if (!counts[R_MARK_SIDE_BACK]) {
        *outPointCount = inPointCount;
        memcpy(outPoints, inPoints, inPointCount * sizeof(*outPoints));
        return;
    }

    for (i = 0; i < inPointCount; i++) {
        p1 = &inPoints[i];
        clip = &outPoints[*outPointCount];

        if (sides[i] == R_MARK_SIDE_ON) {
            clip->xyz[0] = p1->xyz[0];
            clip->xyz[1] = p1->xyz[1];
            clip->xyz[2] = p1->xyz[2];
            clip->lightmapCoords[0] = p1->lightmapCoords[0];
            clip->lightmapCoords[1] = p1->lightmapCoords[1];
            (*outPointCount)++;
            continue;
        }

        if (sides[i] == R_MARK_SIDE_FRONT) {
            clip->xyz[0] = p1->xyz[0];
            clip->xyz[1] = p1->xyz[1];
            clip->xyz[2] = p1->xyz[2];
            clip->lightmapCoords[0] = p1->lightmapCoords[0];
            clip->lightmapCoords[1] = p1->lightmapCoords[1];
            (*outPointCount)++;
            clip = &outPoints[*outPointCount];
        }

        if (sides[i + 1] == R_MARK_SIDE_ON || sides[i + 1] == sides[i])
            continue;

        /* generate a split point */
        p2 = &inPoints[(i + 1) % inPointCount];

        d = dists[i] - dists[i + 1];
        if (d == 0)
            dot = 0;
        else
            dot = dists[i] / d;

        /* clip xyz and the lightmap coordinates */
        clip->xyz[0] = (p2->xyz[0] - p1->xyz[0]) * dot + p1->xyz[0];
        clip->xyz[1] = (p2->xyz[1] - p1->xyz[1]) * dot + p1->xyz[1];
        clip->xyz[2] = (p2->xyz[2] - p1->xyz[2]) * dot + p1->xyz[2];
        clip->lightmapCoords[0] = (p2->lightmapCoords[0] - p1->lightmapCoords[0]) * dot + p1->lightmapCoords[0];
        clip->lightmapCoords[1] = (p2->lightmapCoords[1] - p1->lightmapCoords[1]) * dot + p1->lightmapCoords[1];

        (*outPointCount)++;
    }
}

/* Source: CoDUOMP.exe 0x00516420..0x0051659a.
 * Mac R_AABBTreeSurfaces_r independently confirms the six-argument source
 * signature. Windows instructions prove all bounds tests, the 40-byte child
 * stride, terminal 12-byte surface stride, shader mark exclusion, and output
 * capacity behavior. */
void R_AABBTreeSurfaces_r(
    const renderer_aabb_tree_t *tree, const vec3_t mins, const vec3_t maxs,
    msurface_t **surfaceBuffer, int32_t maxSurfaces,
    int32_t *surfaceCount)
{
    int32_t index;

    if (tree->bounds[1][0] < mins[0] || tree->bounds[0][0] > maxs[0] ||
        tree->bounds[1][1] < mins[1] || tree->bounds[0][1] > maxs[1] ||
        tree->bounds[1][2] < mins[2] || tree->bounds[0][2] > maxs[2]) {
        return;
    }

    if (tree->childCount != 0) {
        for (index = 0; index < tree->childCount; ++index) {
            R_AABBTreeSurfaces_r(&tree->children[index], mins, maxs,
                                 surfaceBuffer, maxSurfaces, surfaceCount);
        }
        return;
    }

    for (index = 0; index < tree->surfaceCount; ++index) {
        const renderer_lit_surface_t *surface;

        if (*surfaceCount >= maxSurfaces)
            break;

        if ((tree->surfaces[index].shader->surfaceParmFlags &
             SHADER_MARKS_DISABLED) != 0)
            continue;

        surface = (const renderer_lit_surface_t *)tree->surfaces[index].data;
        if (surface->bounds[1][0] < mins[0] ||
            surface->bounds[0][0] > maxs[0] ||
            surface->bounds[1][1] < mins[1] ||
            surface->bounds[0][1] > maxs[1] ||
            surface->bounds[1][2] < mins[2] ||
            surface->bounds[0][2] > maxs[2]) {
            continue;
        }

        surfaceBuffer[*surfaceCount] = &tree->surfaces[index];
        ++*surfaceCount;
    }
}

/* Source: CoDUOMP.exe 0x005165a0..0x0051676c.
 * The Windows body proves the per-view cell stamp, cull-group list,
 * duplicate suppression, surface bounds filtering, and final root-tree walk;
 * the Mac R_CellSurfaces implementation independently agrees. */
void R_CellSurfaces(
    renderer_world_cell_t *cell, const vec3_t mins, const vec3_t maxs,
    msurface_t **surfaceBuffer, int32_t maxSurfaces,
    int32_t *surfaceCount)
{
    int32_t groupIndex;

    if (cell->markViewCount == tr.viewCount)
        return;

    cell->markViewCount = tr.viewCount;
    for (groupIndex = 0; groupIndex < cell->cullGroupCount; ++groupIndex) {
        const renderer_cull_group_t *group = cell->cullGroups[groupIndex];
        int32_t surfaceIndex;

        if (group->bounds[1][0] < mins[0] || group->bounds[0][0] > maxs[0] ||
            group->bounds[1][1] < mins[1] || group->bounds[0][1] > maxs[1] ||
            group->bounds[1][2] < mins[2] || group->bounds[0][2] > maxs[2]) {
            continue;
        }

        for (surfaceIndex = 0; surfaceIndex < group->surfaceCount;
             ++surfaceIndex) {
            msurface_t *worldSurface;
            const renderer_lit_surface_t *surface;
            int32_t existingIndex;

            if (*surfaceCount >= maxSurfaces)
                break;

            if ((group->surfaces[surfaceIndex].shader->surfaceParmFlags &
                 SHADER_MARKS_DISABLED) != 0)
                continue;

            worldSurface = &group->surfaces[surfaceIndex];
            surface = (const renderer_lit_surface_t *)worldSurface->data;
            if (surface->bounds[1][0] < mins[0] ||
                surface->bounds[0][0] > maxs[0] ||
                surface->bounds[1][1] < mins[1] ||
                surface->bounds[0][1] > maxs[1] ||
                surface->bounds[1][2] < mins[2] ||
                surface->bounds[0][2] > maxs[2]) {
                continue;
            }

            for (existingIndex = 0; existingIndex < *surfaceCount;
                 ++existingIndex) {
                if (surfaceBuffer[existingIndex] == worldSurface)
                    break;
            }
            if (existingIndex == *surfaceCount) {
                surfaceBuffer[*surfaceCount] = worldSurface;
                ++*surfaceCount;
            }
        }
    }

    R_AABBTreeSurfaces_r(cell->aabbTree, mins, maxs, surfaceBuffer,
                         maxSurfaces, surfaceCount);
}

/* Source: CoDUOMP.exe 0x00516770..0x00516801.
 * The Windows body proves the cellIndex -2/-1 sentinels, BoxOnPlaneSide branch
 * meanings, recursive/tail traversal, 64-byte cell stride, and world ownership;
 * Mac R_BoxSurfaces_r independently proves the six source arguments. */
void R_BoxSurfaces_r(
    const mnode_t *node, const vec3_t mins, const vec3_t maxs,
    msurface_t **surfaceBuffer, int32_t maxSurfaces,
    int32_t *surfaceCount)
{
    while (node->cellIndex == R_WORLD_NODE_INTERNAL) {
        const int32_t side =
            BoxOnPlaneSide(mins, maxs, node->data.node.plane);

        if (side == R_BOX_SIDE_FRONT) {
            node = node->data.node.children[0];
            continue;
        }
        if (side == R_BOX_SIDE_BACK) {
            node = node->data.node.children[1];
            continue;
        }

        R_BoxSurfaces_r(node->data.node.children[0], mins, maxs,
                        surfaceBuffer, maxSurfaces, surfaceCount);
        node = node->data.node.children[1];
    }

    if (node->cellIndex != R_WORLD_NODE_NO_CELL) {
        R_CellSurfaces(&tr.world->cells[node->cellIndex], mins, maxs,
                       surfaceBuffer, maxSurfaces, surfaceCount);
    }
}

/* Source: CoDUOMP.exe 0x00516810..0x005168cd.
 * Mac R_AddMarkFragment proves the eight source arguments. The Windows body
 * proves the alternating 64-vertex clip buffers, 0.5 epsilon, capacity check,
 * fragment count write, and 20-byte-to-32-byte output copy. */
qboolean R_AddMarkFragment(
    int32_t pointCount,
    renderer_mark_clip_vertex_t
        clipPoints[R_MARK_CLIP_BUFFER_COUNT][R_MARK_CLIP_MAX_VERTICES],
    int32_t clipPlaneCount, const vec3_t *clipPlaneNormals,
    const float *clipPlaneDistances, int32_t maxPoints,
    polyVert_t *pointBuffer, markFragment_t *fragment)
{
    int32_t activeBuffer = 0;
    int32_t planeIndex;
    int32_t pointIndex;

    for (planeIndex = 0; planeIndex < clipPlaneCount; ++planeIndex) {
        R_ChopPolyBehindPlane(
            pointCount, clipPoints[activeBuffer], &pointCount,
            clipPoints[activeBuffer == 0 ? 1 : 0],
            clipPlaneNormals[planeIndex], clipPlaneDistances[planeIndex],
            0.5f);
        activeBuffer ^= 1;
        if (pointCount == 0)
            return qfalse;
    }

    if (pointCount > maxPoints)
        return qfalse;

    fragment->numPoints = pointCount;
    for (pointIndex = 0; pointIndex < pointCount; ++pointIndex) {
        const renderer_mark_clip_vertex_t *clipPoint =
            &clipPoints[activeBuffer][pointIndex];
        polyVert_t *point = &pointBuffer[pointIndex];

        point->xyz[0] = clipPoint->xyz[0];
        point->xyz[1] = clipPoint->xyz[1];
        point->xyz[2] = clipPoint->xyz[2];
        point->lightmapCoords[0] = clipPoint->lightmapCoords[0];
        point->lightmapCoords[1] = clipPoint->lightmapCoords[1];
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x005168d0..0x005171e2.
 * The same-module Mac RE_MarkFragments independently proves the ten-argument
 * public renderer ABI and high-level call graph. Windows instructions remain
 * authoritative for the 64-source-point clamp, -20-radius search bounds,
 * 4096-surface candidate limit, clipping-plane construction, triangle facing
 * gate, lightmap-coordinate interpolation, shader variant selection, and both
 * output-capacity exits. The Mac body calls ClearBounds, AddPointToBounds,
 * CrossProduct, VectorNormalize and VectorInverse, which Windows inlines; its
 * far/near planes subtract radius * 1.0 (TOC constant). The facing test skips
 * unordered dots (0x00517015 JNE after TEST AH,0x41). */
int32_t RE_MarkFragments(int32_t numPoints, const vec3_t *points,
                         const vec3_t projectionOrigin,
                         const axis_t projectionAxis,
                         float projectionRadius, int32_t maxPoints,
                         polyVert_t *pointBuffer, int32_t maxFragments,
                         markFragment_t *fragmentBuffer,
                         int32_t shaderHandle)
{
    int32_t numsurfaces;
    int32_t numPlanes;
    int32_t i;
    int32_t j;
    int32_t k;
    msurface_t *surfaces[R_MARK_MAX_WORLD_SURFACES];
    vec3_t mins;
    vec3_t maxs;
    int32_t returnedFragments;
    int32_t returnedPoints;
    vec3_t normals[R_MARK_CLIP_MAX_VERTICES + R_MARK_EXTRA_CLIP_PLANES];
    float dists[R_MARK_CLIP_MAX_VERTICES + R_MARK_EXTRA_CLIP_PLANES];
    renderer_mark_clip_vertex_t
        clipPoints[R_MARK_CLIP_BUFFER_COUNT][R_MARK_CLIP_MAX_VERTICES];
    vec3_t normal;
    vec3_t v1;
    vec3_t v2;
    shader_t *requestedShader;

    ++tr.viewCount;
    rendererMarkProjectionPlane.components.normal[0] = -projectionAxis[0][0];
    rendererMarkProjectionPlane.components.normal[1] = -projectionAxis[0][1];
    rendererMarkProjectionPlane.components.normal[2] = -projectionAxis[0][2];
    rendererMarkProjectionPlane.components.distance = 0.0f;

    /* find all the surfaces that are to be considered */
    ClearBounds(mins, maxs);
    /* The radius-extended points go through v1; a separate temp vector
     * costs 16 rows in the fragment tail. */
    for (i = 0; i < numPoints; i++) {
        AddPointToBounds(points[i], mins, maxs);
        VectorMA(points[i], projectionRadius, projectionAxis[0], v1);
        AddPointToBounds(v1, mins, maxs);
        /* make sure we get all the leafs (also the one(s) in front of the
         * hit surface) */
        VectorMA(points[i], projectionRadius * R_MARK_BACK_RADIUS_SCALE, projectionAxis[0], v1);
        AddPointToBounds(v1, mins, maxs);
    }

    if (numPoints > R_MARK_CLIP_MAX_VERTICES)
        numPoints = R_MARK_CLIP_MAX_VERTICES;
    /* create the bounding planes for the to be projected polygon */
    for (i = 0; i < numPoints; i++) {
        VectorSubtract(points[(i + 1) % numPoints], points[i], v1);
        CrossProduct(v1, projectionAxis[0], normals[i]);
        VectorNormalize(normals[i]);
        /* The (float)(... * 1.0f) conversion is one extra IL node (no
         * instruction): with the depthScale copy below it gives retail's
         * planes-loop counter decrement in memory (0x00516c6a) and the
         * surface-loop entry; without it 60 rows. The inner
         * (float) cast on the sum is one more node (no instruction) that
         * shifts every later temporary by one: it gives retail's near-plane
         * lane order y, z, x (0x00516ca4..0x00516cf2), the far-plane order
         * x, y, z with the point loaded for y (0x00516d23..0x00516d3f), and
         * the planes-loop roles (0x00516c42..0x00516c47). */
        dists[i] = (float)((float)(((normals[i][1] * points[i][1] + points[i][2] * normals[i][2]) + normals[i][0] * points[i][0])) * 1.0f);
    }
    /* add near and far clipping planes for projection */
    {
        /* 0x00516cbd..0x00516ccb: retail subtracts an integer copy of the
         * radius held in the numsurfaces slot from both planes. A scale
         * variable of 1.0 is folded only after c2 has made the common
         * radius * scale product a CSE temporary, which leaves exactly that
         * copy (Mac 0x7df2c multiplies radius by a 1.0 TOC constant once for
         * both planes); a literal 1.0 folds in c1 and leaves no copy. */
        float depthScale = 1.0f;

        VectorCopy(projectionAxis[0], normals[numPoints]);
        dists[numPoints] = DotProduct(normals[numPoints], points[0]) - projectionRadius * depthScale;
        VectorCopy(projectionAxis[0], normals[numPoints + 1]);
        VectorInverse(normals[numPoints + 1]);
        dists[numPoints + 1] = DotProduct(normals[numPoints + 1], points[0]) - projectionRadius * depthScale;
    }
    numPlanes = numPoints + R_MARK_EXTRA_CLIP_PLANES;

    numsurfaces = 0;
    R_BoxSurfaces_r(tr.world->nodes, mins, maxs, surfaces,
                    R_MARK_MAX_WORLD_SURFACES, &numsurfaces);

    /* 0x00516d87..0x00516d95: both counters are cleared while the plane
     * normal is negated. Written before the negation they are stored ahead of
     * normal[1] as retail; written after it, the returnedFragments store
     * trails the shader handle compare. */
    returnedPoints = 0;
    returnedFragments = 0;

    rendererMarkProjectionPlane.components.normal[0] = -rendererMarkProjectionPlane.components.normal[0];
    rendererMarkProjectionPlane.components.normal[1] = -rendererMarkProjectionPlane.components.normal[1];
    rendererMarkProjectionPlane.components.normal[2] = -rendererMarkProjectionPlane.components.normal[2];

    requestedShader = R_GetShaderByHandle(shaderHandle);

    for (i = 0; i < numsurfaces; i++) {
        renderer_world_mesh_surface_t *surface =
            (renderer_world_mesh_surface_t *)surfaces[i]->data;
        const vec3_t *xyz;
        const vec2_t *lightmapCoords;
        shader_t *fragmentShader;
        int32_t fragmentShaderIndex;
        markFragment_t *fragment;

        if (surface->surfaceType < R_SURFACE_INDEXED_POSITION_FIRST)
            continue;

        /* 0x00516e3b: both arrays are rebased by the surface's first index. */
        xyz = surface->positions - surface->indices[0];
        lightmapCoords = surface->lightmapCoords - surface->indices[0];

        if (requestedShader != tr.defaultShader &&
            surfaces[i]->shader->lightmapIndex >= 0) {
            fragmentShader = R_FindShader(
                requestedShader->name, surfaces[i]->shader->lightmapIndex,
                qtrue, R_MARK_SHADER_USAGE);
        } else {
            fragmentShader = requestedShader;
        }
        fragmentShaderIndex = fragmentShader->index;

        /* 0x00516e9f..0x00516eb0: the fragment pointer is formed from
         * returnedFragments inside the loop, so c2 strength-reduces it in the
         * preheader past the indexCount guard; a pointer set before the loop
         * is computed ahead of the guard. */
        for (j = 0; j < surface->indexCount; j += 3) {
            fragment = &fragmentBuffer[returnedFragments];
            VectorCopy(xyz[surface->indices[j]], clipPoints[0][0].xyz);
            VectorCopy(xyz[surface->indices[j + 1]], clipPoints[0][1].xyz);
            VectorCopy(xyz[surface->indices[j + 2]], clipPoints[0][2].xyz);

            VectorSubtract(clipPoints[0][0].xyz, clipPoints[0][1].xyz, v1);
            VectorSubtract(clipPoints[0][2].xyz, clipPoints[0][1].xyz, v2);
            CrossProduct(v1, v2, normal);
            VectorNormalize(normal);
            if (!(DotProduct(normal, projectionAxis[0]) > R_MARK_FACING_EPSILON))
                continue;

            clipPoints[0][0].lightmapCoords[0] = lightmapCoords[surface->indices[j]][0];
            clipPoints[0][0].lightmapCoords[1] = lightmapCoords[surface->indices[j]][1];
            clipPoints[0][1].lightmapCoords[0] = lightmapCoords[surface->indices[j + 1]][0];
            clipPoints[0][1].lightmapCoords[1] = lightmapCoords[surface->indices[j + 1]][1];
            clipPoints[0][2].lightmapCoords[0] = lightmapCoords[surface->indices[j + 2]][0];
            clipPoints[0][2].lightmapCoords[1] = lightmapCoords[surface->indices[j + 2]][1];

            if (R_AddMarkFragment(
                    3, clipPoints, numPlanes, normals, dists,
                    maxPoints - returnedPoints,
                    &pointBuffer[returnedPoints], fragment) == qfalse) {
                continue;
            }

            /* 0x005170e2..0x0051715a: the point cursor gives retail's k loop
             * and tail. The parenthesised products are rank nodes (no
             * instruction) that give retail's lane orders st[0] z, y, x and
             * st[1] x, z, y. */
            {
                polyVert_t *point = &pointBuffer[returnedPoints];

                for (k = 0; k < fragment->numPoints; k++, point++) {
                    vec3_t delta;

                    VectorSubtract(point->xyz, projectionOrigin, delta);
                    point->st[0] = 0.5f + (0.5f / projectionRadius) * (((float)(delta[2] * projectionAxis[1][2])) + (delta[1] * projectionAxis[1][1]) + delta[0] * projectionAxis[1][0]);
                    point->st[1] = 0.5f + (0.5f / projectionRadius) * (((float)(delta[0] * projectionAxis[2][0])) + (delta[2] * projectionAxis[2][2]) + delta[1] * projectionAxis[2][1]);
                }
            }

            fragment->shaderHandle = fragmentShaderIndex;
            fragment->firstPoint = returnedPoints;
            returnedPoints += fragment->numPoints;
            ++returnedFragments;

            if (returnedFragments == maxFragments ||
                returnedPoints > maxPoints - 3) {
                return returnedFragments;
            }
        }
    }

    return returnedFragments;
}
