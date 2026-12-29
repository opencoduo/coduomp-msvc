#include "collision_terrain_trace.h"


/*
 * Capsule-cap position test against triangle soup:
 *
 *   CoDUOMP.exe  0x00425120..0x0042550f
 *   coduo_lnxded 0x08056773..0x08056f56
 *
 * The complete authoritative bodies retain their original operation graphs.
 */
/* Source: CoDUOMP.exe 0x00425120..0x0042550f.
 * Name: exact same-module Mac symbol
 * CM_PositionTestSphereWithTerrainCollide. The selected capsule cap is tested
 * against each triangle face; projections outside the face are reduced to
 * the implicated edge or vertex before the radius test. Local order, the
 * two cap divisions, the zeroed-then-accumulated mask and the re-indexed
 * vertex follow coduo_lnxded; MSVC 7.1 turns the divisions into one shared
 * reciprocal multiply (0x004251f9), which is the retail arithmetic. */
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

qboolean CM_PositionTestSphereWithTerrainCollide(traceWork_t *tw, const collisionTriangleSoup_t *tc)
{
    int i;
    int j;
    float d;
    vec3_t p;
    float s;
    float t;
    int mask;
    vec3_t delta;
    float dist;
    const collisionSoupEdge_t *edge;
    float negRadius;
    float radius;
    float z;
    float d2;
    float span;
    float halfHeight;
    float sCap;
    float tCap;

    halfHeight = tw->sphere.halfheight - tw->sphere.radius;
    if (tc->negativeZOnly) {
        span = -2 * halfHeight;
        tw->start[2] += halfHeight;
        tw->end[2] += halfHeight;
    } else {
        span = 2 * halfHeight;
        tw->start[2] -= halfHeight;
        tw->end[2] -= halfHeight;
    }

    radius = tw->sphere.radius;
    negRadius = -radius;

    for (i = 0; i < tc->triangleCount; i++) {
        d = DotProduct(tw->start, tc->triangles[i].plane.components.normal) - tc->triangles[i].plane.components.distance;
        if (d >= radius) {
            continue;
        }

        if (d <= negRadius) {
            d2 = span * tc->triangles[i].plane.components.normal[2] + d;
            if (d2 <= negRadius) {
                continue;
            }

            z = (negRadius - d) / tc->triangles[i].plane.components.normal[2];
            sCap = DotProduct(tw->start, tc->triangles[i].svec) - tc->triangles[i].svec[3];
            tCap = DotProduct(tw->start, tc->triangles[i].tvec) - tc->triangles[i].tvec[3];

            s = z * tc->triangles[i].svec[2] + sCap;
            if (s >= 0) {
                t = z * tc->triangles[i].tvec[2] + tCap;
                if (t >= 0 && s + t <= 1) {
                    return qtrue;
                }
            }

            if (d2 < radius) {
                z = span;
            } else {
                z = (radius - d) / tc->triangles[i].plane.components.normal[2];
            }

            s = z * tc->triangles[i].svec[2] + sCap;
            if (s < 0) {
                continue;
            }
            t = z * tc->triangles[i].tvec[2] + tCap;
            if (t < 0) {
                continue;
            }
            if (s + t > 1) {
                continue;
            }
            return qtrue;
        }

        mask = 0;
        VectorMA(tw->start, -d, tc->triangles[i].plane.components.normal, p);
        s = DotProduct(p, tc->triangles[i].svec) - tc->triangles[i].svec[3];
        t = DotProduct(p, tc->triangles[i].tvec) - tc->triangles[i].tvec[3];
        mask |= s + t > 1;
        mask |= (s < 0) << 1;
        mask |= (t < 0) << 2;
        if (!mask) {
            return qtrue;
        }

        for (j = 0; j < 3; j++) {
            if (mask & (1 << j)) {
                edge = tc->triangles[i].oppositeEdges[j];
                if (!edge) {
                    continue;
                }
                VectorSubtract(tw->start, edge->origin, delta);
                dist = DotProduct(delta, edge->unitDirection);
                if (dist >= 0 && dist <= edge->length) {
                    VectorMA(delta, -dist, edge->unitDirection, delta);
                    if (DotProduct(delta, delta) < tw->sphere.radius * tw->sphere.radius) {
                        return qtrue;
                    }
                }
            } else {
                if (!tc->triangles[i].vertices[j]) {
                    continue;
                }
                VectorSubtract(tw->start, tc->triangles[i].vertices[j]->position, delta);
                if (DotProduct(delta, delta) < tw->sphere.radius * tw->sphere.radius) {
                    return qtrue;
                }
            }
        }
    }

    return qfalse;
}
