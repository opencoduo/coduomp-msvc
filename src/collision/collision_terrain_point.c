#include "collision_terrain_trace.h"

#include "math/vector_macros.h"

#define SURFACE_CLIP_EPSILON 0.125f

/*
 * Point-through-triangle-soup trace:
 *
 *   CoDUOMP.exe  0x004247c0..0x0042492e
 *   coduo_lnxded 0x08055595..0x080558dc
 *
 * The complete authoritative bodies retain their original operation graphs.
 */
/* Exact original single-precision terrain-triangle tolerances:
 * 0x005b9b8c = 0xba83126f and 0x005b9cbc = 0x3f8020c5. */
#define CM_TERRAIN_TRIANGLE_COORDINATE_MIN (-0.0010000000474974513f)
#define CM_TERRAIN_TRIANGLE_COORDINATE_MAX 1.0010000467300415f

/* Source: CoDUOMP.exe 0x004247c0..0x0042492e.
 * Name: exact same-module Mac symbol CM_TracePointThroughTerrainCollide.
 * A crossing of a triangle plane becomes a hit only when both stored
 * barycentric coordinates and their sum remain within the original
 * 0.001-unit edge tolerance. */
void CM_TracePointThroughTerrainCollide(
    traceWork_t *tw,
    const collisionTriangleSoup_t *tc)
{
    int i;
    const collisionSoupTriangle_t *tri;
    float d1, d2;
    float f;
    float frac;
    vec3_t hit;
    float s, t;
    const float *normal;

    for (i = 0; i < tc->triangleCount; i++) {
        tri = &tc->triangles[i];

        normal = tri->plane.components.normal;
        d2 = tw->end[2] * normal[2] + (tw->end[0] * normal[0] + tw->end[1] * normal[1]) - tri->plane.components.distance;
        if (d2 >= 0)
            continue;

        d1 = tw->start[2] * tri->plane.components.normal[2] + tw->start[1] * tri->plane.components.normal[1] +
             tw->start[0] * tri->plane.components.normal[0] - tri->plane.components.distance;
        if (d1 <= 0)
            continue;

        f = (d1 - SURFACE_CLIP_EPSILON) / (d1 - d2);
        if (f >= tw->trace.fraction)
            continue;

        frac = d1 / (d1 - d2);
        hit[0] = tw->start[0] + frac * tw->delta[0];
        hit[1] = tw->start[1] + frac * tw->delta[1];
        hit[2] = tw->start[2] + frac * tw->delta[2];

        s = hit[2] * tri->svec[2] + hit[1] * tri->svec[1] + hit[0] * tri->svec[0] - tri->svec[3];
        if (s < CM_TERRAIN_TRIANGLE_COORDINATE_MIN || s > CM_TERRAIN_TRIANGLE_COORDINATE_MAX)
            continue;

        t = hit[2] * tri->tvec[2] + hit[1] * tri->tvec[1] + hit[0] * tri->tvec[0] - tri->tvec[3];
        if (t < CM_TERRAIN_TRIANGLE_COORDINATE_MIN || s + t > CM_TERRAIN_TRIANGLE_COORDINATE_MAX)
            continue;

        tw->trace.fraction = f;
        VectorCopy(tri->plane.components.normal, tw->trace.normal);
    }
}
