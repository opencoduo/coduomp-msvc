#include "collision_terrain_trace.h"

#include <math.h>
#include "collision_map_load.h"

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

#define SURFACE_CLIP_EPSILON 0.125f
#define CM_TERRAIN_FRACTION_EPSILON 0.00001f

/*
 * Swept sphere/capsule trace against triangle soup:
 *
 *   CoDUOMP.exe  0x00424930..0x00425117
 *   coduo_lnxded 0x080558dd..0x08056772
 *
 * Retail takes the trace work in EDX and preserves it for its callers.
 * Triangle-face crossings use the expanded radius; barycentric misses test
 * the unvisited opposite edges (outside bits) or vertices (inside bits).
 * An edge or vertex hit tests the previous trace fraction against the
 * epsilon, as retail does. Local order and reuse (delta, frac, offset, hit),
 * the divisions and the macro dot products follow coduo_lnxded; MSVC 7.1
 * forms one shared reciprocal for each repeated divisor, which is the retail
 * arithmetic.
 */
void CM_TraceSphereThroughTerrainCollide(traceWork_t *tw, const collisionTriangleSoup_t *tc)
{
    int i;
    int j;
    float negRadius;
    float radius;
    float d1;
    float d2;
    float frac;
    vec3_t hit;
    float s;
    float t;
    int mask;
    vec3_t offset;
    vec3_t local;
    float disc;
    float a;
    float b;
    float c;
    collisionSoupEdge_t *edge;
    float topDist;
    float capHeight;
    float delta;
    float sCap;
    float tCap;
    collisionSoupVertex_t *vertex;

    delta = tw->sphere.halfheight - tw->sphere.radius;
    if (tc->negativeZOnly) {
        capHeight = -2 * delta;
        tw->start[2] += delta;
        tw->end[2] += delta;
    } else {
        capHeight = 2 * delta;
        tw->start[2] -= delta;
        tw->end[2] -= delta;
    }

    radius = tw->sphere.radius + SURFACE_CLIP_EPSILON;
    negRadius = -radius;

    for (i = 0; i < tc->triangleCount; i++) {
        d2 = DotProduct(tw->end, tc->triangles[i].plane.components.normal) - tc->triangles[i].plane.components.distance;
        if (d2 >= radius) {
            continue;
        }
        d1 = DotProduct(tw->start, tc->triangles[i].plane.components.normal) - tc->triangles[i].plane.components.distance;
        delta = d1 - d2;
        if (delta <= 0) {
            continue;
        }

        if (d1 <= negRadius) {
            // the start is behind the face: test the capsule's other end
            topDist = capHeight * tc->triangles[i].plane.components.normal[2] + d1;
            if (topDist <= negRadius) {
                continue;
            }
            frac = (negRadius - d1) / tc->triangles[i].plane.components.normal[2];
            sCap = DotProduct(tw->start, tc->triangles[i].svec) - tc->triangles[i].svec[3];
            tCap = DotProduct(tw->start, tc->triangles[i].tvec) - tc->triangles[i].tvec[3];
            s = frac * tc->triangles[i].svec[2] + sCap;
            if (s >= 0) {
                t = frac * tc->triangles[i].tvec[2] + tCap;
                if (t >= 0 && s + t <= 1) {
                    VectorCopy(tc->triangles[i].plane.components.normal, tw->trace.normal);
                    tw->trace.fraction = 0;
                    tw->trace.startsolid = qtrue;
                    return;
                }
            }
            if (topDist < radius) {
                frac = capHeight;
            } else {
                frac = (radius - d1) / tc->triangles[i].plane.components.normal[2];
            }
            s = frac * tc->triangles[i].svec[2] + sCap;
            if (s < 0) {
                continue;
            }
            t = frac * tc->triangles[i].tvec[2] + tCap;
            if (t < 0) {
                continue;
            }
            if (s + t > 1) {
                continue;
            }
            VectorCopy(tc->triangles[i].plane.components.normal, tw->trace.normal);
            tw->trace.fraction = 0;
            tw->trace.startsolid = qtrue;
            return;
        }

        if (d1 < radius) {
            frac = 0;
            VectorCopy(tw->start, hit);
        } else {
            frac = (d1 - radius) / delta;
            if (frac > tw->trace.fraction) {
                continue;
            }
            VectorMA(tw->start, frac, tw->delta, hit);
        }

        s = DotProduct(hit, tc->triangles[i].svec) - tc->triangles[i].svec[3];
        t = DotProduct(hit, tc->triangles[i].tvec) - tc->triangles[i].tvec[3];
        mask = s + t > 1;
        mask |= (s < 0) << 1;
        mask |= (t < 0) << 2;

        if (!mask) {
            VectorCopy(tc->triangles[i].plane.components.normal, tw->trace.normal);
            if (frac <= CM_TERRAIN_FRACTION_EPSILON) {
                tw->trace.fraction = 0;
                tw->trace.startsolid = qtrue;
                return;
            }
            tw->trace.fraction = frac - CM_TERRAIN_FRACTION_EPSILON;
            continue;
        }

        for (j = 0; j < CM_TRIANGLE_VERTEX_COUNT; j++) {
            if (mask & (1 << j)) {
                edge = tc->triangles[i].oppositeEdges[j];
                if (!edge) {
                    continue;
                }
                if (edge->checkcount == cm.checkcount) {
                    continue;
                }
                edge->checkcount = cm.checkcount;

                VectorSubtract(tw->start, edge->origin, offset);
                local[0] = DotProduct(offset, edge->radialAxes[0]);
                local[1] = DotProduct(offset, edge->radialAxes[1]);
                local[2] = DotProduct(offset, edge->unitDirection);
                c = local[0] * local[0] + local[1] * local[1] - radius * radius;
                if (c <= 0) {
                    // already inside the edge cylinder
                    if (local[2] < 0) {
                        continue;
                    }
                    if (local[2] > edge->length) {
                        continue;
                    }
                    VectorCopy(tc->triangles[i].plane.components.normal, tw->trace.normal);
                    tw->trace.fraction = 0;
                    tw->trace.startsolid = qtrue;
                    return;
                }

                offset[0] = DotProduct(tw->delta, edge->radialAxes[0]);
                offset[1] = DotProduct(tw->delta, edge->radialAxes[1]);
                b = offset[0] * local[0] + offset[1] * local[1];
                if (b >= 0) {
                    continue;
                }
                a = offset[0] * offset[0] + offset[1] * offset[1];
                disc = b * b - a * c;
                if (disc <= 0) {
                    continue;
                }
                frac = (-sqrt(disc) - b) / a;
                if (frac < tw->trace.fraction) {
                    offset[2] = DotProduct(tw->delta, edge->unitDirection);
                    hit[2] = frac * offset[2] + local[2];
                    if (hit[2] < 0) {
                        continue;
                    }
                    if (hit[2] > edge->length) {
                        continue;
                    }
                    hit[0] = (frac * offset[0] + local[0]) / radius;
                    hit[1] = (frac * offset[1] + local[1]) / radius;
                    VectorScale(edge->radialAxes[0], hit[0], tw->trace.normal);
                    VectorMA(tw->trace.normal, hit[1], edge->radialAxes[1], tw->trace.normal);
                    if (tw->trace.fraction <= CM_TERRAIN_FRACTION_EPSILON) {
                        tw->trace.fraction = 0;
                        tw->trace.startsolid = qtrue;
                        return;
                    }
                    tw->trace.fraction = frac - CM_TERRAIN_FRACTION_EPSILON;
                }
            } else {
                vertex = tc->triangles[i].vertices[j];
                if (!vertex) {
                    continue;
                }
                if (vertex->checkcount == cm.checkcount) {
                    continue;
                }
                vertex->checkcount = cm.checkcount;

                VectorSubtract(tw->start, vertex->position, offset);
                c = DotProduct(offset, offset) - radius * radius;
                if (c <= 0) {
                    // already inside the vertex sphere
                    VectorCopy(tc->triangles[i].plane.components.normal, tw->trace.normal);
                    tw->trace.fraction = 0;
                    tw->trace.startsolid = qtrue;
                    return;
                }

                b = DotProduct(tw->delta, offset);
                if (b >= 0) {
                    continue;
                }
                a = tw->deltaLengthSquared;
                disc = b * b - a * c;
                if (disc < 0) {
                    continue;
                }
                frac = (-sqrt(disc) - b) / a;
                if (frac < tw->trace.fraction) {
                    VectorMA(offset, frac, tw->delta, tw->trace.normal);
                    VectorScale(tw->trace.normal, 1 / radius, tw->trace.normal);
                    if (tw->trace.fraction <= CM_TERRAIN_FRACTION_EPSILON) {
                        tw->trace.fraction = 0;
                        tw->trace.startsolid = qtrue;
                        return;
                    }
                    tw->trace.fraction = frac - CM_TERRAIN_FRACTION_EPSILON;
                }
            }
        }
    }
}
