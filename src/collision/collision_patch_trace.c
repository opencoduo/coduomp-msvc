#include "collision_patch_trace.h"

#include "qcommon/qcommon_runtime_types.h"

#include <math.h>
#include <string.h>

extern cvar_t *cm_playerCurveClip;

#define SURFACE_CLIP_EPSILON 0.125f
#define CM_PATCH_NO_INTERSECTION 99999

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorNegate(a, b) ((b)[0] = -(a)[0], (b)[1] = -(a)[1], (b)[2] = -(a)[2])

/*
 * Complete curved-patch position, trace, and sight cluster:
 *
 *   CoDUOMP.exe  0x00420390..0x0042179b
 *   coduo_lnxded 0x0804f85b..0x08051405
 *
 * Function ordering differs between the two binaries, but the six operation
 * contracts agree. Platform bodies retain their proven x87 graphs and spills.
 */

/* Source: CoDUOMP.exe 0x00420390..0x00420709.
 * Role name: point-trace specialization called by
 * CM_TraceThroughPatchCollide. It precomputes every patch-plane crossing,
 * then accepts a surface crossing only when all oriented facet borders
 * contain the same point on the segment. */
void CM_TracePointThroughPatchCollide(traceWork_t *tw, const patchCollide_t *pc)
{
    qboolean frontFacing[CM_PATCH_PLANE_LIMIT];
    float intersection[CM_PATCH_PLANE_LIMIT];
    float intersect;
    const patchPlane_t *planes;
    const facet_t *facet;
    int i, j, k;
    float offset;
    float d1, d2;

    if (!cm_playerCurveClip->integer || !tw->isPoint) {
        return;
    }

    // determine the trace's relationship to all planes
    planes = pc->planes;
    for (i = 0; i < pc->numPlanes; i++, planes++) {
        offset = tw->offsets[planes->signbits][2] * planes->plane[2] + tw->offsets[planes->signbits][0] * planes->plane[0] +
                 tw->offsets[planes->signbits][1] * planes->plane[1];
        d1 = (planes->plane[2] * tw->start[2] + (planes->plane[0] * tw->start[0] + planes->plane[1] * tw->start[1])) -
             planes->plane[3] + offset;
        d2 = tw->end[2] * planes->plane[2] + planes->plane[0] * tw->end[0] + planes->plane[1] * tw->end[1] -
             planes->plane[3] + offset;
        if (d1 <= 0) {
            frontFacing[i] = qfalse;
        } else {
            frontFacing[i] = qtrue;
        }
        if (d1 == d2) {
            intersection[i] = CM_PATCH_NO_INTERSECTION;
        } else {
            intersection[i] = d1 / (d1 - d2);
            if (intersection[i] <= 0) {
                intersection[i] = CM_PATCH_NO_INTERSECTION;
            }
        }
    }

    // see if any of the surface planes are intersected
    facet = pc->facets;
    for (i = 0; i < pc->numFacets; i++, facet++) {
        if (!frontFacing[facet->surfacePlane]) {
            continue;
        }
        intersect = intersection[facet->surfacePlane];
        if (intersect < 0) {
            continue; // surface is behind the starting point
        }
        if (intersect > tw->trace.fraction) {
            continue; // already hit something closer
        }
        for (j = 0; j < facet->numBorders; j++) {
            k = facet->borderPlanes[j];
            if (frontFacing[k] ^ facet->borderInward[j]) {
                if (intersection[k] > intersect) {
                    break;
                }
            } else {
                if (intersection[k] < intersect) {
                    break;
                }
            }
        }
        if (j == facet->numBorders) {
            // we hit this facet
            planes = &pc->planes[facet->surfacePlane];

            // calculate intersection with a slight pushoff
            offset = tw->offsets[planes->signbits][2] * planes->plane[2] + tw->offsets[planes->signbits][0] * planes->plane[0] +
                     tw->offsets[planes->signbits][1] * planes->plane[1];
            d1 = tw->start[1] * planes->plane[1] + tw->start[2] * planes->plane[2] + planes->plane[0] * tw->start[0] -
                 planes->plane[3] + offset;
            d2 = tw->end[0] * planes->plane[0] + tw->end[1] * planes->plane[1] + tw->end[2] * planes->plane[2] -
                 planes->plane[3] + offset;
            tw->trace.fraction = (d1 - SURFACE_CLIP_EPSILON) / (d1 - d2);
            if (tw->trace.fraction < 0) {
                tw->trace.fraction = 0;
            }
            VectorCopy(planes->plane, tw->trace.normal);
        }
    }
}

/* Source: CoDUOMP.exe 0x00420710..0x00420a62.
 * Role name: point-sight specialization called by
 * CM_SightTraceThroughPatchCollide. Its cached plane/facet test mirrors the
 * point trace, but it reports obstruction without modifying trace output. */
qboolean CM_SightTracePointThroughPatchCollide(const traceWork_t *tw, const patchCollide_t *pc)
{
    qboolean frontFacing[CM_PATCH_PLANE_LIMIT];
    float intersection[CM_PATCH_PLANE_LIMIT];
    float intersect;
    const patchPlane_t *planes;
    const facet_t *facet;
    int i, j, k;
    float offset;
    float d1, d2;

    if (!cm_playerCurveClip->integer || !tw->isPoint) {
        return qtrue;
    }

    // determine the trace's relationship to all planes
    planes = pc->planes;
    for (i = 0; i < pc->numPlanes; i++, planes++) {
        offset = tw->offsets[planes->signbits][2] * planes->plane[2] + tw->offsets[planes->signbits][0] * planes->plane[0] +
                 tw->offsets[planes->signbits][1] * planes->plane[1];
        d1 = (planes->plane[2] * tw->start[2] + (planes->plane[0] * tw->start[0] + planes->plane[1] * tw->start[1])) -
             planes->plane[3] + offset;
        d2 = tw->end[2] * planes->plane[2] + planes->plane[0] * tw->end[0] + planes->plane[1] * tw->end[1] -
             planes->plane[3] + offset;
        if (d1 <= 0) {
            frontFacing[i] = qfalse;
        } else {
            frontFacing[i] = qtrue;
        }
        if (d1 == d2) {
            intersection[i] = CM_PATCH_NO_INTERSECTION;
        } else {
            intersection[i] = d1 / (d1 - d2);
            if (intersection[i] <= 0) {
                intersection[i] = CM_PATCH_NO_INTERSECTION;
            }
        }
    }

    // see if any of the surface planes are intersected
    facet = pc->facets;
    for (i = 0; i < pc->numFacets; i++, facet++) {
        if (!frontFacing[facet->surfacePlane]) {
            continue;
        }
        intersect = intersection[facet->surfacePlane];
        if (intersect < 0) {
            continue; // surface is behind the starting point
        }
        for (j = 0; j < facet->numBorders; j++) {
            k = facet->borderPlanes[j];
            if (frontFacing[k] ^ facet->borderInward[j]) {
                if (intersection[k] > intersect) {
                    break;
                }
            } else {
                if (intersection[k] < intersect) {
                    break;
                }
            }
        }
        if (j == facet->numBorders) {
            planes = &pc->planes[facet->surfacePlane];

            // calculate intersection with a slight pushoff
            offset = tw->offsets[planes->signbits][2] * planes->plane[2] + tw->offsets[planes->signbits][0] * planes->plane[0] +
                     tw->offsets[planes->signbits][1] * planes->plane[1];
            d1 = tw->start[1] * planes->plane[1] + tw->start[2] * planes->plane[2] + planes->plane[0] * tw->start[0] -
                 planes->plane[3] + offset;
            d2 = tw->end[0] * planes->plane[0] + tw->end[1] * planes->plane[1] + tw->end[2] * planes->plane[2] -
                 planes->plane[3] + offset;
            if (d1 - d2 > 0) {
                if ((d1 - SURFACE_CLIP_EPSILON) / (d1 - d2) < 1) {
                    return qfalse;
                }
            }
        }
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00420a70..0x00420b9b.
 * Name: exact same-module Mac symbol CM_CheckFacetPlane. The routine clips
 * one segment against a facet plane, tightening its entering or leaving
 * fraction with the original 0.125-unit surface epsilon. */
qboolean CM_CheckFacetPlane(
    const vec4_t plane, const vec3_t start,
    const vec3_t end, float *enterFraction,
    float *leaveFraction, qboolean *hit)
{
    float startDistance;
    float endDistance;
    float fraction;

    *hit = qfalse;

    startDistance = (float)(
        ((long double)plane[2] * start[2] +
         (long double)plane[1] * start[1]) +
        (long double)plane[0] * start[0] -
        plane[3]);
    endDistance = (float)(
        ((long double)plane[2] * end[2] +
         (long double)plane[1] * end[1]) +
        (long double)plane[0] * end[0] -
        plane[3]);

    if (startDistance > 0.0f &&
        (endDistance >= SURFACE_CLIP_EPSILON ||
         endDistance >= startDistance)) {
        return qfalse;
    }

    if (startDistance <= 0.0f &&
        endDistance <= 0.0f) {
        return qtrue;
    }

    if (startDistance > endDistance) {
        fraction = (startDistance - SURFACE_CLIP_EPSILON) / (startDistance - endDistance);
        if (fraction < 0)
            fraction = 0;
        if (fraction > *enterFraction) {
            *enterFraction = fraction;
            *hit = qtrue;
        }
    } else {
        fraction = (startDistance + SURFACE_CLIP_EPSILON) / (startDistance - endDistance);
        if (fraction > 1)
            fraction = 1;
        if (fraction < *leaveFraction)
            *leaveFraction = fraction;
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x00420ba0..0x00421088.
 * Name: exact same-module Mac symbol CM_TraceThroughPatchCollide. Each
 * non-point facet is clipped as an expanded convex volume. The final border
 * is its back plane, so entering through that plane is not a visible surface
 * collision. */
void CM_TraceThroughPatchCollide(traceWork_t *tw, const patchCollide_t *pc)
{
    int i, j;
    float offset, enterFrac, leaveFrac, t;
    const patchPlane_t *planes;
    const facet_t *facet;
    float plane[4];
    vec3_t bestplane;
    vec3_t startp, endp;
    int hitnum;
    qboolean hit;

    if (tw->isPoint) {
        CM_TracePointThroughPatchCollide(tw, pc);
        return;
    }

    facet = pc->facets;
    for (i = 0; i < pc->numFacets; i++, facet++) {
        enterFrac = -1.0;
        leaveFrac = tw->trace.fraction;
        hitnum = -1;
        //
        planes = &pc->planes[facet->surfacePlane];
        VectorCopy(planes->plane, plane);
        plane[3] = planes->plane[3];
        if (tw->sphere.use) {
            // adjust the plane distance apropriately for radius
            plane[3] += tw->sphere.radius;

            // find the closest point on the capsule to the plane
            t = DotProduct(plane, tw->sphere.offset);
            if (t > 0.0f) {
                VectorSubtract(tw->start, tw->sphere.offset, startp);
                VectorSubtract(tw->end, tw->sphere.offset, endp);
            } else {
                VectorAdd(tw->start, tw->sphere.offset, startp);
                VectorAdd(tw->end, tw->sphere.offset, endp);
            }
        } else {
            offset = DotProduct(tw->offsets[planes->signbits], plane);
            plane[3] -= offset;
            VectorCopy(tw->start, startp);
            VectorCopy(tw->end, endp);
        }

        if (!CM_CheckFacetPlane(plane, startp, endp, &enterFrac, &leaveFrac, &hit)) {
            continue;
        }
        if (hit) {
            VectorCopy(plane, bestplane);
        }

        for (j = 0; j < facet->numBorders; j++) {
            planes = &pc->planes[facet->borderPlanes[j]];
            if (facet->borderInward[j]) {
                VectorNegate(planes->plane, plane);
                plane[3] = -planes->plane[3];
            } else {
                VectorCopy(planes->plane, plane);
                plane[3] = planes->plane[3];
            }
            if (tw->sphere.use) {
                // adjust the plane distance apropriately for radius
                plane[3] += tw->sphere.radius;

                // find the closest point on the capsule to the plane
                t = DotProduct(plane, tw->sphere.offset);
                if (t > 0.0f) {
                    VectorSubtract(tw->start, tw->sphere.offset, startp);
                    VectorSubtract(tw->end, tw->sphere.offset, endp);
                } else {
                    VectorAdd(tw->start, tw->sphere.offset, startp);
                    VectorAdd(tw->end, tw->sphere.offset, endp);
                }
            } else {
                // NOTE: this works even though the plane might be flipped because the bbox is centered
                offset = DotProduct(tw->offsets[planes->signbits], plane);
                plane[3] += (float)fabs(offset);
                VectorCopy(tw->start, startp);
                VectorCopy(tw->end, endp);
            }

            if (!CM_CheckFacetPlane(plane, startp, endp, &enterFrac, &leaveFrac, &hit)) {
                break;
            }
            if (hit) {
                hitnum = j;
                VectorCopy(plane, bestplane);
            }
        }
        if (j < facet->numBorders) {
            continue;
        }
        // never clip against the back side
        if (hitnum == facet->numBorders - 1) {
            continue;
        }

        if (enterFrac < leaveFrac && enterFrac >= 0) {
            if (enterFrac < tw->trace.fraction) {
                tw->trace.fraction = enterFrac;
                VectorCopy(bestplane, tw->trace.normal);
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x00421090..0x00421509.
 * Name: exact same-module Mac symbol CM_SightTraceThroughPatchCollide. This
 * uses the same expanded facet clipping as the full trace, but returns as
 * soon as an accepted front/side crossing obstructs the segment. */
qboolean CM_SightTraceThroughPatchCollide(const traceWork_t *tw, const patchCollide_t *pc)
{
    int i, j;
    float offset, enterFrac, leaveFrac, t;
    const patchPlane_t *planes;
    const facet_t *facet;
    float plane[4];
    vec3_t startp, endp;
    int hitnum;
    qboolean hit;

    if (tw->isPoint) {
        return CM_SightTracePointThroughPatchCollide(tw, pc);
    }

    facet = pc->facets;
    for (i = 0; i < pc->numFacets; i++, facet++) {
        enterFrac = -1.0;
        leaveFrac = 1.0;
        hitnum = -1;
        //
        planes = &pc->planes[facet->surfacePlane];
        VectorCopy(planes->plane, plane);
        plane[3] = planes->plane[3];
        if (tw->sphere.use) {
            // adjust the plane distance apropriately for radius
            plane[3] += tw->sphere.radius;

            // find the closest point on the capsule to the plane
            t = DotProduct(plane, tw->sphere.offset);
            if (t > 0.0f) {
                VectorSubtract(tw->start, tw->sphere.offset, startp);
                VectorSubtract(tw->end, tw->sphere.offset, endp);
            } else {
                VectorAdd(tw->start, tw->sphere.offset, startp);
                VectorAdd(tw->end, tw->sphere.offset, endp);
            }
        } else {
            offset = DotProduct(tw->offsets[planes->signbits], plane);
            plane[3] -= offset;
            VectorCopy(tw->start, startp);
            VectorCopy(tw->end, endp);
        }

        if (!CM_CheckFacetPlane(plane, startp, endp, &enterFrac, &leaveFrac, &hit)) {
            continue;
        }

        for (j = 0; j < facet->numBorders; j++) {
            planes = &pc->planes[facet->borderPlanes[j]];
            if (facet->borderInward[j]) {
                VectorNegate(planes->plane, plane);
                plane[3] = -planes->plane[3];
            } else {
                VectorCopy(planes->plane, plane);
                plane[3] = planes->plane[3];
            }
            if (tw->sphere.use) {
                // adjust the plane distance apropriately for radius
                plane[3] += tw->sphere.radius;

                // find the closest point on the capsule to the plane
                t = DotProduct(plane, tw->sphere.offset);
                if (t > 0.0f) {
                    VectorSubtract(tw->start, tw->sphere.offset, startp);
                    VectorSubtract(tw->end, tw->sphere.offset, endp);
                } else {
                    VectorAdd(tw->start, tw->sphere.offset, startp);
                    VectorAdd(tw->end, tw->sphere.offset, endp);
                }
            } else {
                // NOTE: this works even though the plane might be flipped because the bbox is centered
                offset = DotProduct(tw->offsets[planes->signbits], plane);
                plane[3] += (float)fabs(offset);
                VectorCopy(tw->start, startp);
                VectorCopy(tw->end, endp);
            }

            if (!CM_CheckFacetPlane(plane, startp, endp, &enterFrac, &leaveFrac, &hit)) {
                break;
            }
            if (hit) {
                hitnum = j;
            }
        }
        if (j < facet->numBorders) {
            continue;
        }
        // never clip against the back side
        if (hitnum == facet->numBorders - 1) {
            continue;
        }

        if (enterFrac < leaveFrac && enterFrac >= 0) {
            return qfalse;
        }
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00421510..0x0042179b.
 * Name: exact same-module Mac symbol CM_PositionTestInPatchCollide. A point
 * trace has no volume to test. Box and capsule traces expand every facet
 * plane by their support point, then accept the first facet whose surface
 * and inward-facing border planes all contain the trace start. */
qboolean CM_PositionTestInPatchCollide(traceWork_t *tw, const patchCollide_t *pc)
{
    int i, j;
    float offset, t;
    const patchPlane_t *planes;
    const facet_t *facet;
    float plane[4];
    vec3_t startp;

    if (tw->isPoint) {
        return qfalse;
    }

    facet = pc->facets;
    for (i = 0; i < pc->numFacets; i++, facet++) {
        planes = &pc->planes[facet->surfacePlane];
        VectorCopy(planes->plane, plane);
        plane[3] = planes->plane[3];
        if (tw->sphere.use) {
            /* adjust the plane distance apropriately for radius */
            plane[3] += tw->sphere.radius;

            /* find the closest point on the capsule to the plane */
            t = plane[0] * tw->sphere.offset[0] + plane[2] * tw->sphere.offset[2] + plane[1] * tw->sphere.offset[1];
            if (t > 0) {
                VectorSubtract(tw->start, tw->sphere.offset, startp);
            } else {
                VectorAdd(tw->start, tw->sphere.offset, startp);
            }
        } else {
            offset = plane[2] * tw->offsets[planes->signbits][2] + plane[1] * tw->offsets[planes->signbits][1] +
                     plane[0] * tw->offsets[planes->signbits][0];
            plane[3] -= offset;
            VectorCopy(tw->start, startp);
        }

        if (plane[2] * startp[2] + plane[1] * startp[1] + plane[0] * startp[0] - plane[3] > 0.0f) {
            continue;
        }

        for (j = 0; j < facet->numBorders; j++) {
            planes = &pc->planes[facet->borderPlanes[j]];
            if (facet->borderInward[j]) {
                VectorNegate(planes->plane, plane);
                plane[3] = -planes->plane[3];
            } else {
                VectorCopy(planes->plane, plane);
                plane[3] = planes->plane[3];
            }
            if (tw->sphere.use) {
                /* adjust the plane distance apropriately for radius */
                plane[3] += tw->sphere.radius;

                /* find the closest point on the capsule to the plane */
                t = plane[0] * tw->sphere.offset[0] + plane[2] * tw->sphere.offset[2] + plane[1] * tw->sphere.offset[1];
                if (t > 0.0f) {
                    VectorSubtract(tw->start, tw->sphere.offset, startp);
                } else {
                    VectorAdd(tw->start, tw->sphere.offset, startp);
                }
            } else {
                /* this works even though the plane might be flipped because the bbox is centered */
                offset = plane[2] * tw->offsets[planes->signbits][2] + plane[1] * tw->offsets[planes->signbits][1] +
                         plane[0] * tw->offsets[planes->signbits][0];
                plane[3] += fabs(offset);
                VectorCopy(tw->start, startp);
            }

            if (plane[2] * startp[2] + plane[1] * startp[1] + plane[0] * startp[0] - plane[3] > 0.0f) {
                break;
            }
        }
        if (j < facet->numBorders) {
            continue;
        }
        /* inside this patch facet */
        return qtrue;
    }
    return qfalse;
}
