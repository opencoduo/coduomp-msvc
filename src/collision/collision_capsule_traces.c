#ifndef COLLISION_CAPSULE_TRACES_C_DECLS
#define COLLISION_CAPSULE_TRACES_C_DECLS
#include "collision_capsule_traces.h"

#include "collision_brush_traces.h"
#include "collision_geometry.h"
#include "collision_queries.h"
#include "math/q_math.h"

#include <math.h>
#include <stdint.h>
#include "collision_map_load.h"

#define VectorSet(v, x, y, z) ((v)[0] = (x), (v)[1] = (y), (v)[2] = (z))
#define Square(x) ((x) * (x))
#define SURFACE_CLIP_EPSILON 0.125f
#define RADIUS_EPSILON 1.0f
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#endif /* COLLISION_CAPSULE_TRACES_C_DECLS */

#if !defined(COLLISION_CAPSULE_TRACES_C_PIECE) || COLLISION_CAPSULE_TRACES_C_PIECE == 1
/*
 * Complete temporary-capsule collision subsystem. The authoritative entry
 * points are:
 *
 *   CoDUOMP.exe  0x004262f0..0x0042657c, 0x00426580..0x004266ee,
 *                0x00427300..0x00427bca, 0x00429140..0x0042981d
 *   coduo_lnxded 0x0805848f..0x080589fd, 0x080599e6..0x0805a58e,
 *                0x0805bf30..0x0805c909
 *
 * The platform bodies retain their proven x87 operation graphs and spill
 * points. Linux's exported symbols provide the canonical operation names;
 * the former Windows-only Probe/TempBox reconstruction names described these
 * same functions and were normalized before extraction.
 */
/* Source: CoDUOMP.exe 0x004262f0..0x0042657c.
 * Name: same-family Linux symbol CM_TestCapsuleInCapsule. The helper
 * checks the two capsule cap centers against the temporary box's upper and
 * lower rounded ends, then checks the intervening cylinder band. */
void CM_TestCapsuleInCapsule(traceWork_t *tw)
{
    int i;
    vec3_t top, bottom;
    vec3_t p1, p2, tmp;
    vec3_t offset, symetricSize[2];
    float radius, halfwidth, halfheight, offs, r;
    float zOffset, cylinderHalfHeight;

    VectorAdd(tw->start, tw->sphere.offset, top);
    VectorSubtract(tw->start, tw->sphere.offset, bottom);
    for (i = 0; i < 3; i++) {
        offset[i] = (cm.box_model.mins[i] + cm.box_model.maxs[i]) * 0.5f;
        symetricSize[0][i] = cm.box_model.mins[i] - offset[i];
        symetricSize[1][i] = cm.box_model.maxs[i] - offset[i];
    }
    halfwidth = symetricSize[1][0];
    halfheight = symetricSize[1][2];
    radius = (halfwidth > halfheight) ? halfheight : halfwidth;
    offs = halfheight - radius;

    r = Square(tw->sphere.radius + radius);
    /* check if any of the spheres overlap */
    VectorCopy(offset, p1);
    p1[2] += offs;
    VectorSubtract(p1, top, tmp);
    if (tmp[2] * tmp[2] + tmp[1] * tmp[1] + tmp[0] * tmp[0] < r) {
        tw->trace.startsolid = tw->trace.allsolid = qtrue;
        tw->trace.fraction = 0;
    }
    VectorSubtract(p1, bottom, tmp);
    if (tmp[2] * tmp[2] + tmp[1] * tmp[1] + tmp[0] * tmp[0] < r) {
        tw->trace.startsolid = tw->trace.allsolid = qtrue;
        tw->trace.fraction = 0;
    }
    VectorCopy(offset, p2);
    p2[2] -= offs;
    VectorSubtract(p2, top, tmp);
    if (tmp[2] * tmp[2] + tmp[1] * tmp[1] + tmp[0] * tmp[0] < r) {
        tw->trace.startsolid = tw->trace.allsolid = qtrue;
        tw->trace.fraction = 0;
    }
    VectorSubtract(p2, bottom, tmp);
    if (tmp[2] * tmp[2] + tmp[1] * tmp[1] + tmp[0] * tmp[0] < r) {
        tw->trace.startsolid = tw->trace.allsolid = qtrue;
        tw->trace.fraction = 0;
    }

    /* if between cylinder up and lower bounds */
    zOffset = tw->start[2] - offset[2];
    cylinderHalfHeight = offs + tw->sphere.halfheight - tw->sphere.radius;
    if (zOffset <= cylinderHalfHeight && zOffset >= -cylinderHalfHeight) {
        /* 2d coordinates: if the cylinders overlap */
        tmp[0] = top[0] - offset[0];
        tmp[1] = top[1] - offset[1];
        if (tmp[1] * tmp[1] + tmp[0] * tmp[0] < r) {
            tw->trace.fraction = 0;
            tw->trace.startsolid = tw->trace.allsolid = qtrue;
        }
    }
}

/* Source: CoDUOMP.exe 0x00426580..0x004266ee.
 * Name: same-family Linux symbol CM_TestBoundingBoxInCapsule. The
 * temporary model is treated as a capsule: the trace endpoints are recentered
 * on it, its x/z extents provide the capsule radius and half-height, and the
 * moving bounding box is installed as the brush tested for containment. */
void CM_TestBoundingBoxInCapsule(traceWork_t *tw)
{
    vec3_t offset, size[2];
    int i;

    /* offset for capsule center */
    for (i = 0; i < 3; i++) {
        offset[i] = (cm.box_model.maxs[i] + cm.box_model.mins[i]) * 0.5f;
        size[0][i] = cm.box_model.mins[i] - offset[i];
        size[1][i] = cm.box_model.maxs[i] - offset[i];
        tw->start[i] -= offset[i];
        tw->end[i] -= offset[i];
    }

    /* replace the bounding box with the capsule */
    tw->sphere.use = qtrue;
    tw->sphere.radius = (size[1][0] > size[1][2]) ? size[1][2] : size[1][0];
    tw->sphere.halfheight = size[1][2];
    VectorSet(tw->sphere.offset, 0, 0, size[1][2] - tw->sphere.radius);

    /* replace the capsule with the bounding box */
    CM_TempBoxModel(tw->mins, tw->maxs, cm.box_brush->contents, qfalse);
    CM_TestBoxInBrush(tw, cm.box_brush);
}
#endif

#if !defined(COLLISION_CAPSULE_TRACES_C_PIECE) || COLLISION_CAPSULE_TRACES_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00427300..0x004274d3.
 * Name: same-family Linux symbol CM_TraceSphereThroughSphere. Returns qfalse
 * when the probe installs a blocking result and qtrue when the swept capsule
 * misses the sphere or cannot improve the current fraction. */
qboolean CM_TraceSphereThroughSphere(
    traceWork_t *tw,
    const vec3_t start, const vec3_t end,
    const vec3_t origin, float radius)
{
    vec3_t delta;
    vec3_t dir;
    vec3_t endDelta;
    float radiusSquared;
    float c;
    float b;
    float a;
    float d;
    float epsilon;
    float fraction;
    float enterFraction;

    VectorSubtract(start, origin, delta);
    radius += tw->sphere.radius;
    radiusSquared = radius * radius;
    c = delta[2] * delta[2] + delta[1] * delta[1] + delta[0] * delta[0] - radiusSquared;
    if (c <= 0.0f) {
        tw->trace.fraction = 0.0f;
        tw->trace.startsolid = qtrue;
        VectorNormalize2(delta, tw->trace.normal);
        tw->trace.contents = cm.box_brush->contents;
        VectorSubtract(end, origin, endDelta);
        if (endDelta[2] * endDelta[2] + endDelta[1] * endDelta[1] + endDelta[0] * endDelta[0] <= radiusSquared)
            tw->trace.allsolid = qtrue;
        return qfalse;
    }

    b = delta[2] * tw->delta[2] + delta[1] * tw->delta[1] + delta[0] * tw->delta[0];
    if (b >= 0.0f)
        return qtrue;

    a = tw->deltaLengthSquared;
    d = b * b - a * c;
    if (d < 0.0f)
        return qtrue;

    epsilon = (float)(VectorNormalize2(delta, dir) * SURFACE_CLIP_EPSILON) / b;
    fraction = (-b - sqrt(d)) / a;
    enterFraction = fraction + epsilon;
    if (enterFraction < tw->trace.fraction) {
        tw->trace.fraction = enterFraction > 0.0f ? enterFraction : 0.0f;
        VectorCopy(dir, tw->trace.normal);
        tw->trace.contents = cm.box_brush->contents;
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004274e0..0x0042773e.
 * Name: same-family Linux symbol CM_TraceCylinderThroughCylinder. The horizontal
 * quadratic finds the swept cylinder hit; the result is accepted only when
 * its z coordinate lies within the combined capsule/cylinder half-height. */
qboolean CM_TraceCylinderThroughCylinder(
    traceWork_t *tw,
    const vec3_t origin,
    float halfheight,
    float radius)
{
    vec3_t delta;
    vec3_t dir;
    float dz;
    float c;
    float h;
    float b;
    float a;
    float d;
    float epsilon;
    float fraction;
    float z;

    delta[0] = tw->start[0] - origin[0];
    delta[1] = tw->start[1] - origin[1];
    dz = tw->start[2] - origin[2];
    radius += tw->sphere.radius;
    c = delta[1] * delta[1] + delta[0] * delta[0] - radius * radius;
    if (c <= 0.0f) {
        h = tw->sphere.halfheight - tw->sphere.radius + halfheight;
        if (dz > h || dz < -h)
            return qtrue;
        tw->trace.fraction = 0.0f;
        tw->trace.startsolid = qtrue;
        delta[2] = 0.0f;
        VectorNormalize2(delta, tw->trace.normal);
        tw->trace.contents = cm.box_brush->contents;
        z = tw->end[2] - origin[2];
        if (z <= h && z >= -h)
            tw->trace.allsolid = qtrue;
        return qfalse;
    }

    b = delta[1] * tw->delta[1] + delta[0] * tw->delta[0];
    if (b >= 0.0f)
        return qtrue;

    a = tw->delta[0] * tw->delta[0] + tw->delta[1] * tw->delta[1];
    d = b * b - a * c;
    if (d < 0.0f)
        return qtrue;

    delta[2] = 0.0f;
    epsilon = (float)(VectorNormalize2(delta, dir) * SURFACE_CLIP_EPSILON) / b;
    fraction = (-b - sqrt(d)) / a + epsilon;
    if (fraction < tw->trace.fraction) {
        h = tw->sphere.halfheight - tw->sphere.radius + halfheight;
        z = (fraction - epsilon) * tw->delta[2] + tw->start[2] - origin[2];
        if (z > h || z < -h)
            return qtrue;
        tw->trace.fraction = fraction > 0.0f ? fraction : 0.0f;
        VectorCopy(dir, tw->trace.normal);
        tw->trace.contents = cm.box_brush->contents;
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00427740..0x00427a49.
 * Name: same-family Linux symbol CM_TraceCapsuleThroughCapsule. The temporary
 * model is decomposed into two cap spheres and a cylinder; vertical ordering
 * selects the first cap probe and avoids redundant tests. */
void CM_TraceCapsuleThroughCapsule(traceWork_t *tw)
{
    vec3_t offset;
    vec3_t symetricSize[2];
    vec3_t top;
    vec3_t bottom;
    vec3_t starttop;
    vec3_t startbottom;
    vec3_t endtop;
    vec3_t endbottom;
    float radius;
    float halfheight;
    int i;

    /* test trace bounds vs. capsule bounds */
    if (tw->bounds[0][0] > cm.box_model.maxs[0] + RADIUS_EPSILON
        || tw->bounds[0][1] > cm.box_model.maxs[1] + RADIUS_EPSILON
        || tw->bounds[0][2] > cm.box_model.maxs[2] + RADIUS_EPSILON
        || tw->bounds[1][0] < cm.box_model.mins[0] - RADIUS_EPSILON
        || tw->bounds[1][1] < cm.box_model.mins[1] - RADIUS_EPSILON
        || tw->bounds[1][2] < cm.box_model.mins[2] - RADIUS_EPSILON) {
        return;
    }

    /* top origin and bottom origin of each sphere at start and end of trace */
    VectorAdd(tw->start, tw->sphere.offset, starttop);
    VectorSubtract(tw->start, tw->sphere.offset, startbottom);
    VectorAdd(tw->end, tw->sphere.offset, endtop);
    VectorSubtract(tw->end, tw->sphere.offset, endbottom);

    /* calculate top and bottom of the capsule spheres to collide with */
    for (i = 0; i < 3; i++) {
        offset[i] = (cm.box_model.mins[i] + cm.box_model.maxs[i]) * 0.5f;
        symetricSize[0][i] = cm.box_model.mins[i] - offset[i];
        symetricSize[1][i] = cm.box_model.maxs[i] - offset[i];
    }
    radius = (symetricSize[1][0] > symetricSize[1][2]) ? symetricSize[1][2] : symetricSize[1][0];
    halfheight = symetricSize[1][2] - radius;
    top[0] = offset[0];
    top[1] = offset[1];
    top[2] = offset[2] + halfheight;
    bottom[0] = offset[0];
    bottom[1] = offset[1];
    bottom[2] = offset[2] - halfheight;

    if (startbottom[2] > top[2]) {
        if (!CM_TraceSphereThroughSphere(tw, startbottom, endbottom, top, radius))
            return;
        if (tw->delta[2] >= 0.0f)
            return;
    } else if (starttop[2] < bottom[2]) {
        if (!CM_TraceSphereThroughSphere(tw, starttop, endtop, bottom, radius))
            return;
        if (tw->delta[2] <= 0.0f)
            return;
    }

    if (!CM_TraceCylinderThroughCylinder(tw, offset, halfheight, radius))
        return;

    if (endbottom[2] > top[2]) {
        if (startbottom[2] <= top[2])
            CM_TraceSphereThroughSphere(tw, startbottom, endbottom, top, radius);
    } else if (endtop[2] < bottom[2] && starttop[2] >= bottom[2]) {
        CM_TraceSphereThroughSphere(tw, starttop, endtop, bottom, radius);
    }
}

/* Source: CoDUOMP.exe 0x00427a50..0x00427bca.
 * Name: same-family Linux symbol CM_TraceBoundingBoxThroughCapsule. Recenter
 * the temporary capsule, express it in the trace sphere/extents fields, then
 * trace the moving box as the temporary convex brush. */
void CM_TraceBoundingBoxThroughCapsule(
    traceWork_t *traceWork)
{
    vec3_t offset, size[2];
    int i;

    /* offset for capsule center */
    for (i = 0; i < 3; i++) {
        offset[i] = (cm.box_model.maxs[i] + cm.box_model.mins[i]) * 0.5f;
        size[0][i] = cm.box_model.mins[i] - offset[i];
        size[1][i] = cm.box_model.maxs[i] - offset[i];
        traceWork->start[i] -= offset[i];
        traceWork->end[i] -= offset[i];
    }

    /* replace the bounding box with the capsule */
    traceWork->sphere.use = qtrue;
    traceWork->sphere.radius = (size[1][0] > size[1][2]) ? size[1][2] : size[1][0];
    traceWork->sphere.halfheight = size[1][2];
    traceWork->sphere.offset[0] = 0.0f;
    traceWork->sphere.offset[1] = 0.0f;
    traceWork->sphere.offset[2] = size[1][2] - traceWork->sphere.radius;
    traceWork->sphereExtents[0] = traceWork->sphere.radius;
    traceWork->sphereExtents[1] = traceWork->sphere.radius;
    traceWork->sphereExtents[2] = traceWork->sphere.halfheight;

    /* replace the capsule with the bounding box */
    CM_TempBoxModel(traceWork->mins, traceWork->maxs, cm.box_brush->contents, qfalse);
    CM_TraceThroughBrush(traceWork, cm.box_brush);
}
#endif

#if !defined(COLLISION_CAPSULE_TRACES_C_PIECE) || COLLISION_CAPSULE_TRACES_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00429140..0x0042924d.
 * Name: exact same-module Mac symbol CM_SightTraceSphereThroughSphere.
 * Returns qfalse when the swept sphere starts intersecting or reaches the
 * expanded sphere before the trace's current fraction; this sight-only test
 * deliberately does not write a collision result. */
qboolean CM_SightTraceSphereThroughSphere(
    const traceWork_t *tw,
    const vec3_t start, const vec3_t end,
    const vec3_t origin, float radius)
{
    vec3_t delta;
    vec3_t dir;
    float c;
    float b;
    float a;
    float d;
    float epsilon;
    float fraction;
    (void)end;

    VectorSubtract(start, origin, delta);
    radius += tw->sphere.radius;
    c = delta[2] * delta[2] + delta[1] * delta[1] + delta[0] * delta[0] - radius * radius;
    if (c <= 0.0f)
        return qfalse;

    b = delta[2] * tw->delta[2] + delta[1] * tw->delta[1] + delta[0] * tw->delta[0];
    if (b >= 0.0f)
        return qtrue;

    a = tw->deltaLengthSquared;
    d = b * b - a * c;
    if (d < 0.0f)
        return qtrue;

    epsilon = b * SURFACE_CLIP_EPSILON / VectorNormalize2(delta, dir);
    fraction = (-b - sqrt(d)) / a;
    if (fraction + epsilon < tw->trace.fraction)
        return qfalse;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00429250..0x004293c5.
 * Name: exact same-module Mac symbol CM_SightTraceCylinderThroughCylinder.
 * The radial quadratic uses the trace's full deltaLengthSquared, as the
 * original does, and accepts a hit only when its z coordinate lies within
 * the combined capsule/cylinder half-height. */
qboolean CM_SightTraceCylinderThroughCylinder(
    const traceWork_t *tw,
    const vec3_t origin,
    float halfheight,
    float radius)
{
    vec3_t delta;
    vec3_t dir;
    float dz;
    float c;
    float h;
    float b;
    float a;
    float d;
    float epsilon;
    float fraction;
    float z;

    delta[0] = tw->start[0] - origin[0];
    delta[1] = tw->start[1] - origin[1];
    dz = tw->start[2] - origin[2];
    radius += tw->sphere.radius;
    c = delta[1] * delta[1] + delta[0] * delta[0] - radius * radius;
    if (c <= 0.0f) {
        h = tw->sphere.halfheight - tw->sphere.radius + halfheight;
        if (dz > h || dz < -h)
            return qtrue;
        return qfalse;
    }

    b = delta[1] * tw->delta[1] + delta[0] * tw->delta[0];
    if (b >= 0.0f)
        return qtrue;

    a = tw->deltaLengthSquared;
    d = b * b - a * c;
    if (d < 0.0f)
        return qtrue;

    delta[2] = 0.0f;
    epsilon = b * SURFACE_CLIP_EPSILON / VectorNormalize2(delta, dir);
    fraction = (-b - sqrt(d)) / a + epsilon;
    if (fraction < tw->trace.fraction) {
        h = tw->sphere.halfheight - tw->sphere.radius + halfheight;
        z = (fraction - epsilon) * tw->delta[2] + tw->start[2] - origin[2];
        if (z > h || z < -h)
            return qtrue;
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004293d0..0x00429699.
 * Name: exact same-module Mac symbol CM_SightTraceCapsuleThroughCapsule.
 * The stationary capsule is derived from the global temporary collision
 * model. A blocking cap or cylinder test returns the temporary-model hit
 * sentinel -1; a clear sweep returns zero. */
int32_t CM_SightTraceCapsuleThroughCapsule(
    const traceWork_t *tw)
{
    vec3_t offset;
    vec3_t symetricSize[2];
    vec3_t top;
    vec3_t bottom;
    vec3_t starttop;
    vec3_t startbottom;
    vec3_t endtop;
    vec3_t endbottom;
    float radius;
    float halfheight;
    int i;

    /* test trace bounds vs. capsule bounds */
    if (tw->bounds[0][0] > cm.box_model.maxs[0] + RADIUS_EPSILON
        || tw->bounds[0][1] > cm.box_model.maxs[1] + RADIUS_EPSILON
        || tw->bounds[0][2] > cm.box_model.maxs[2] + RADIUS_EPSILON
        || tw->bounds[1][0] < cm.box_model.mins[0] - RADIUS_EPSILON
        || tw->bounds[1][1] < cm.box_model.mins[1] - RADIUS_EPSILON
        || tw->bounds[1][2] < cm.box_model.mins[2] - RADIUS_EPSILON) {
        return 0;
    }

    /* top origin and bottom origin of each sphere at start and end of trace */
    VectorAdd(tw->start, tw->sphere.offset, starttop);
    VectorSubtract(tw->start, tw->sphere.offset, startbottom);
    VectorAdd(tw->end, tw->sphere.offset, endtop);
    VectorSubtract(tw->end, tw->sphere.offset, endbottom);

    /* calculate top and bottom of the capsule spheres to collide with */
    for (i = 0; i < 3; i++) {
        offset[i] = (cm.box_model.mins[i] + cm.box_model.maxs[i]) * 0.5f;
        symetricSize[0][i] = cm.box_model.mins[i] - offset[i];
        symetricSize[1][i] = cm.box_model.maxs[i] - offset[i];
    }
    radius = (symetricSize[1][0] > symetricSize[1][2]) ? symetricSize[1][2] : symetricSize[1][0];
    halfheight = symetricSize[1][2] - radius;
    top[0] = offset[0];
    top[1] = offset[1];
    top[2] = offset[2] + halfheight;
    bottom[0] = offset[0];
    bottom[1] = offset[1];
    bottom[2] = offset[2] - halfheight;

    if (startbottom[2] > top[2]) {
        if (!CM_SightTraceSphereThroughSphere(tw, startbottom, endbottom, top, radius))
            return -1;
        if (tw->delta[2] >= 0.0f)
            return 0;
    } else if (starttop[2] < bottom[2]) {
        if (!CM_SightTraceSphereThroughSphere(tw, starttop, endtop, bottom, radius))
            return -1;
        if (tw->delta[2] <= 0.0f)
            return 0;
    }

    if (!CM_SightTraceCylinderThroughCylinder(tw, offset, halfheight, radius))
        return -1;

    if (endbottom[2] > top[2]) {
        if (startbottom[2] <= top[2] && !CM_SightTraceSphereThroughSphere(tw, startbottom, endbottom, top, radius))
            return -1;
    } else if (endtop[2] < bottom[2] && starttop[2] >= bottom[2]
               && !CM_SightTraceSphereThroughSphere(tw, starttop, endtop, bottom, radius)) {
        return -1;
    }

    return 0;
}

/* Source: CoDUOMP.exe 0x004296a0..0x0042981a.
 * Name: exact same-module Mac symbol
 * CM_SightTraceBoundingBoxThroughCapsule. Recenter the trace around the
 * temporary capsule, install its sphere description, rebuild the moving
 * temporary box, and delegate to the ordinary brush sight clipper. */
int32_t CM_SightTraceBoundingBoxThroughCapsule(
    traceWork_t *traceWork)
{
    vec3_t offset, size[2];
    int i;

    /* offset for capsule center */
    for (i = 0; i < 3; i++) {
        offset[i] = (cm.box_model.maxs[i] + cm.box_model.mins[i]) * 0.5f;
        size[0][i] = cm.box_model.mins[i] - offset[i];
        size[1][i] = cm.box_model.maxs[i] - offset[i];
        traceWork->start[i] -= offset[i];
        traceWork->end[i] -= offset[i];
    }

    /* replace the bounding box with the capsule */
    traceWork->sphere.use = qtrue;
    traceWork->sphere.radius = (size[1][0] > size[1][2]) ? size[1][2] : size[1][0];
    traceWork->sphere.halfheight = size[1][2];
    traceWork->sphere.offset[0] = 0.0f;
    traceWork->sphere.offset[1] = 0.0f;
    traceWork->sphere.offset[2] = size[1][2] - traceWork->sphere.radius;
    traceWork->sphereExtents[0] = traceWork->sphere.radius;
    traceWork->sphereExtents[1] = traceWork->sphere.radius;
    traceWork->sphereExtents[2] = traceWork->sphere.halfheight;

    /* replace the capsule with the bounding box */
    CM_TempBoxModel(traceWork->mins, traceWork->maxs, cm.box_brush->contents, qfalse);
    return CM_SightTraceThroughBrush(traceWork, cm.box_brush);
}
#endif
