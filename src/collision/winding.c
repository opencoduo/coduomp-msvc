#ifndef WINDING_C_DECLS
#define WINDING_C_DECLS
#include "reference_client_crt.h"
#include "winding.h"

#include "math/q_math.h"
#include "qcommon/q_memory.h"

#include <math.h>
#pragma intrinsic(sqrt)
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "math/vector_macros.h"

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))


void Com_Error(errorParm_t code, const char *format, ...);
#endif /* WINDING_C_DECLS */

/*
 * Complete collision-winding subsystem.  The authoritative bodies occupy
 * CoDUOMP.exe 0x004217a0..0x004230d6 and coduo_lnxded
 * 0x08051408..0x08053668.  The supporting Mac client exports the same
 * canonical names.  Whole-function platform bodies are retained where the
 * instruction streams use different x87 operation graphs or spill points.
 */

/* Quake 3 polylib.c's counters: the cm_polylib unit's common group (0x0494ddac, 0x0494ddb0).
 * c_winding_allocs/c_winding_points (keys 480, 700) are retail's unreferenced 0x0494ddb4/0x0494ddb8: Quake 3's
 * AllocWinding counts into them, this one does not. */
int32_t c_active_windings;
int32_t c_peak_windings;
int32_t c_winding_allocs;
int32_t c_winding_points;

/* CoDUOMP.exe 0x004217a0; coduo_lnxded 0x08051408. */
void PrintWinding(const winding_t *winding)
{
    int32_t pointIndex;
    for (pointIndex = 0;
         pointIndex < winding->numpoints;
         ++pointIndex) {
        printf("(%5.1f, %5.1f, %5.1f)\n",
               (double)winding->p[pointIndex][0],
               (double)winding->p[pointIndex][1],
               (double)winding->p[pointIndex][2]);
    }
}

/* CoDUOMP.exe 0x004217e0; coduo_lnxded 0x08051484. */
winding_t *AllocWinding(int32_t pointCapacity)
{
    size_t byteCount;
    c_active_windings++;
    if (c_active_windings > c_peak_windings) {
        c_peak_windings = c_active_windings;
    }

    byteCount =
        sizeof(winding_t) +
        (size_t)pointCapacity * sizeof(((winding_t *)0)->p[0]);

    /* Windows inlines the malloc/null-check/zero-fill body of
     * Z_MallocInternal here (compare 0x004217fd..0x00421826 with
     * 0x00435530..0x00435553).  Linux calls that same zero-filling allocator
     * at 0x080514bf.  The former explicit Com_Memset therefore modeled the
     * Windows allocator's inlined clear a second time. */
    return Z_MallocInternal(byteCount);
}

/* CoDUOMP.exe 0x00421830; coduo_lnxded 0x080514cc. */
void FreeWinding(winding_t *winding)
{
    if (winding->numpoints == CM_WINDING_FREED_SENTINEL) {
        Com_Error(ERR_FATAL,
                  "\x15" "FreeWinding: freed a freed winding");
    }

    winding->numpoints = CM_WINDING_FREED_SENTINEL;
    c_active_windings--;
    Z_FreeInternal(winding);
}

/* CoDUOMP.exe 0x00421870; coduo_lnxded 0x0805150d. */
void RemoveColinearPoints(winding_t *w)
{
    int32_t i, j, k;
    vec3_t v1, v2;
    int32_t nump;
    vec3_t p[CM_WINDING_MAX_POINTS];

    nump = 0;
    for (i = 0; i < w->numpoints; i++) {
        j = (i + 1) % w->numpoints;
        k = (i + w->numpoints - 1) % w->numpoints;
        VectorSubtract(w->p[j], w->p[i], v1);
        VectorSubtract(w->p[i], w->p[k], v2);
        VectorNormalize2(v1, v1);
        VectorNormalize2(v2, v2);
        if (v2[0] * v1[0] + (v2[1] * v1[1] + v2[2] * v1[2]) < CM_WINDING_COLINEAR_DOT_EPSILON) {
            VectorCopy(w->p[i], p[nump]);
            nump++;
        }
    }

    if (nump == w->numpoints)
        return;

    w->numpoints = nump;
    Com_Memcpy(w->p, p, nump * sizeof(p[0]));
}

/* CoDUOMP.exe 0x004219c0; coduo_lnxded 0x080517a4. */
void WindingPlane(const winding_t *w, vec3_t normal, float *dist)
{
    vec3_t v1, v2;

    VectorSubtract(w->p[1], w->p[0], v1);
    VectorSubtract(w->p[2], w->p[0], v2);
    CrossProduct(v2, v1, normal);
    VectorNormalize2(normal, normal);
    *dist = DotProduct(w->p[0], normal);
}

/* CoDUOMP.exe 0x00421a70; coduo_lnxded 0x08051863. */
float WindingArea(const winding_t *w)
{
    int32_t i;
    vec3_t d1, d2, cross;
    float total;

    total = 0;
    for (i = 2; i < w->numpoints; i++) {
        VectorSubtract(w->p[i - 1], w->p[0], d1);
        VectorSubtract(w->p[i], w->p[0], d2);
        CrossProduct(d1, d2, cross);
        total += (float)sqrt((double)DotProduct(cross, cross)) * 0.5f;
    }
    return total;
}

/* CoDUOMP.exe 0x00421b60; coduo_lnxded 0x0805199e. */
void WindingBounds(const winding_t *winding, vec3_t mins, vec3_t maxs)
{
    int32_t pointIndex;

    mins[0] = mins[1] = mins[2] = CM_WINDING_WORLD_COORD_LIMIT;
    maxs[0] = maxs[1] = maxs[2] = -CM_WINDING_WORLD_COORD_LIMIT;

    for (pointIndex = 0;
         pointIndex < winding->numpoints;
         ++pointIndex) {
        int32_t axis;
        for (axis = 0;
             axis < CM_PATCH_VECTOR_AXIS_COUNT;
             ++axis) {
            const float coordinate = winding->p[pointIndex][axis];
            if (coordinate < mins[axis]) {
                mins[axis] = coordinate;
            }
            if (coordinate > maxs[axis]) {
                maxs[axis] = coordinate;
            }
        }
    }
}

/* CoDUOMP.exe 0x00421c00; coduo_lnxded 0x08051a91. */
void WindingCenter(const winding_t *winding, vec3_t center)
{
    int32_t i;
    float scale;

    center[0] = 0;
    center[1] = 0;
    center[2] = 0;
    for (i = 0; i < winding->numpoints; i++)
        VectorAdd(winding->p[i], center, center);

    scale = 1.0f / winding->numpoints;
    VectorScale(center, scale, center);
}

/* CoDUOMP.exe 0x00421c60; coduo_lnxded 0x08051b87. */
winding_t *BaseWindingForPlane(const vec3_t normal, float dist)
{
    int32_t i, x;
    float max, v;
    vec3_t org, vright, vup;
    winding_t *w;

    /* find the major axis */
    max = -CM_WINDING_WORLD_COORD_LIMIT;
    x = -1;
    for (i = 0; i < 3; i++) {
        v = (float)fabs(normal[i]);
        if (v > max) {
            x = i;
            max = v;
        }
    }
    if (x == -1)
        Com_Error(ERR_DROP, "\x15" "BaseWindingForPlane: no axis found");

    VectorCopy(vec3_origin, vup);
    switch (x) {
    case 0:
    case 1:
        vup[2] = 1;
        break;
    case 2:
        vup[0] = 1;
        break;
    }

    v = DotProduct(vup, normal);
    VectorMA(vup, -v, normal, vup);
    VectorNormalize2(vup, vup);

    VectorScale(normal, dist, org);

    CrossProduct(vup, normal, vright);

    VectorScale(vup, CM_WINDING_WORLD_COORD_LIMIT, vup);
    VectorScale(vright, CM_WINDING_WORLD_COORD_LIMIT, vright);

    /* project a really big axis aligned box onto the plane */
    w = AllocWinding(4);

    VectorSubtract(org, vright, w->p[0]);
    VectorAdd(w->p[0], vup, w->p[0]);

    VectorAdd(org, vright, w->p[1]);
    VectorAdd(w->p[1], vup, w->p[1]);

    VectorAdd(org, vright, w->p[2]);
    VectorSubtract(w->p[2], vup, w->p[2]);

    VectorSubtract(org, vright, w->p[3]);
    VectorSubtract(w->p[3], vup, w->p[3]);

    w->numpoints = 4;

    return w;
}

/* CoDUOMP.exe 0x00421f50; coduo_lnxded 0x08051ebb. */
winding_t *CopyWinding(const winding_t *winding)
{
    size_t byteCount;
    winding_t *copy;

    copy = AllocWinding(winding->numpoints);
    byteCount = sizeof(winding_t) + (size_t)winding->numpoints * sizeof(winding->p[0]);
    Com_Memcpy(copy, winding, byteCount);
    return copy;
}

/* CoDUOMP.exe 0x00421f80. */
winding_t *ReverseWinding(const winding_t *w)
{
    int32_t i;
    winding_t *c;

    c = AllocWinding(w->numpoints);
    for (i = 0; i < w->numpoints; i++)
        VectorCopy(w->p[w->numpoints - 1 - i], c->p[i]);
    c->numpoints = w->numpoints;
    return c;
}

/* CoDUOMP.exe 0x00421fd0; coduo_lnxded 0x08052183. Quake 3's static dot
 * (original 0x008e49b0) is a region-1 static of the cm_polylib unit. */
void ClipWindingEpsilon(const winding_t *in, const vec3_t normal, float dist, float epsilon, winding_t **front,
                        winding_t **back)
{
    static float dot;
    float dists[CM_WINDING_MAX_POINTS + CM_WINDING_SPLIT_EXTRA_POINTS];
    int32_t sides[CM_WINDING_MAX_POINTS + CM_WINDING_SPLIT_EXTRA_POINTS];
    int32_t counts[3];
    int32_t i, j;
    const float *p1, *p2;
    vec3_t mid;
    winding_t *f, *b;
    int32_t maxpts;

    counts[0] = counts[1] = counts[2] = 0;

    /* determine sides for each point */
    for (i = 0; i < in->numpoints; i++) {
        dot = DotProduct(in->p[i], normal);
        dot -= dist;
        dists[i] = dot;
        if (dot > epsilon)
            sides[i] = CM_WINDING_SIDE_FRONT;
        else if (dot < -epsilon)
            sides[i] = CM_WINDING_SIDE_BACK;
        else
            sides[i] = CM_WINDING_SIDE_ON;
        counts[sides[i]]++;
    }
    sides[i] = sides[0];
    dists[i] = dists[0];

    *front = *back = NULL;

    if (!counts[0]) {
        *back = CopyWinding(in);
        return;
    }
    if (!counts[1]) {
        *front = CopyWinding(in);
        return;
    }

    maxpts = in->numpoints + CM_WINDING_SPLIT_EXTRA_POINTS; /* cant use counts[0]+2 because of fp grouping errors */

    *front = f = AllocWinding(maxpts);
    *back = b = AllocWinding(maxpts);

    for (i = 0; i < in->numpoints; i++) {
        p1 = in->p[i];

        if (sides[i] == CM_WINDING_SIDE_ON) {
            VectorCopy(p1, f->p[f->numpoints]);
            f->numpoints++;
            VectorCopy(p1, b->p[b->numpoints]);
            b->numpoints++;
            continue;
        }

        if (sides[i] == CM_WINDING_SIDE_FRONT) {
            VectorCopy(p1, f->p[f->numpoints]);
            f->numpoints++;
        }
        if (sides[i] == CM_WINDING_SIDE_BACK) {
            VectorCopy(p1, b->p[b->numpoints]);
            b->numpoints++;
        }

        if (sides[i + 1] == CM_WINDING_SIDE_ON || sides[i + 1] == sides[i])
            continue;

        /* generate a split point */
        p2 = in->p[(i + 1) % in->numpoints];

        dot = dists[i] / (dists[i] - dists[i + 1]);
        for (j = 0; j < 3; j++) {
            /* avoid round off error when possible */
            if (normal[j] == 1)
                mid[j] = dist;
            else if (normal[j] == -1)
                mid[j] = -dist;
            else
                mid[j] = p1[j] + dot * (p2[j] - p1[j]);
        }

        VectorCopy(mid, f->p[f->numpoints]);
        f->numpoints++;
        VectorCopy(mid, b->p[b->numpoints]);
        b->numpoints++;
    }

    if (f->numpoints > maxpts || b->numpoints > maxpts)
        Com_Error(ERR_DROP, "\x15" "ClipWinding: points exceeded estimate");
    if (f->numpoints > CM_WINDING_MAX_POINTS || b->numpoints > CM_WINDING_MAX_POINTS)
        Com_Error(ERR_DROP, "\x15" "ClipWinding: MAX_POINTS_ON_WINDING");
}

/* CoDUOMP.exe 0x00422450; coduo_lnxded 0x0805275d. Quake 3's static dot
 * (original 0x008e49b4) is a region-1 static of the cm_polylib unit. */
void ChopWindingInPlace(winding_t **inout, const vec3_t normal, float dist, float epsilon)
{
    static float dot;
    winding_t *in;
    float dists[CM_WINDING_MAX_POINTS + CM_WINDING_SPLIT_EXTRA_POINTS];
    int32_t sides[CM_WINDING_MAX_POINTS + CM_WINDING_SPLIT_EXTRA_POINTS];
    int32_t counts[3];
    int32_t i, j;
    const float *p1, *p2;
    vec3_t mid;
    winding_t *f;
    int32_t maxpts;

    in = *inout;
    counts[0] = counts[1] = counts[2] = 0;

    /* determine sides for each point */
    for (i = 0; i < in->numpoints; i++) {
        /* Quake 3 / coduo_lnxded 0x080527c5 form: retail sums z, x, y with
         * the y term normal-first (0x004224a4). */
        dot = DotProduct(in->p[i], normal);
        dot -= dist;
        dists[i] = dot;
        if (dot > epsilon)
            sides[i] = CM_WINDING_SIDE_FRONT;
        else if (dot < -epsilon)
            sides[i] = CM_WINDING_SIDE_BACK;
        else
            sides[i] = CM_WINDING_SIDE_ON;
        counts[sides[i]]++;
    }
    sides[i] = sides[0];
    dists[i] = dists[0];

    if (!counts[0]) {
        FreeWinding(in);
        *inout = NULL;
        return;
    }
    if (!counts[1])
        return; /* inout stays the same */

    maxpts = in->numpoints + CM_WINDING_SPLIT_EXTRA_POINTS; /* cant use counts[0]+2 because of fp grouping errors */

    f = AllocWinding(maxpts);

    for (i = 0; i < in->numpoints; i++) {
        p1 = in->p[i];

        if (sides[i] == CM_WINDING_SIDE_ON) {
            VectorCopy(p1, f->p[f->numpoints]);
            f->numpoints++;
            continue;
        }

        if (sides[i] == CM_WINDING_SIDE_FRONT) {
            VectorCopy(p1, f->p[f->numpoints]);
            f->numpoints++;
        }

        if (sides[i + 1] == CM_WINDING_SIDE_ON || sides[i + 1] == sides[i])
            continue;

        /* generate a split point */
        p2 = in->p[(i + 1) % in->numpoints];

        dot = dists[i] / (dists[i] - dists[i + 1]);
        for (j = 0; j < 3; j++) {
            /* avoid round off error when possible */
            if (normal[j] == 1)
                mid[j] = dist;
            else if (normal[j] == -1)
                mid[j] = -dist;
            else
                mid[j] = p1[j] + dot * (p2[j] - p1[j]);
        }

        VectorCopy(mid, f->p[f->numpoints]);
        f->numpoints++;
    }

    if (f->numpoints > maxpts)
        Com_Error(ERR_DROP, "\x15" "ClipWinding: points exceeded estimate");
    if (f->numpoints > CM_WINDING_MAX_POINTS)
        Com_Error(ERR_DROP, "\x15" "ClipWinding: MAX_POINTS_ON_WINDING");

    FreeWinding(in);
    *inout = f;
}

/* CoDUOMP.exe 0x004227b0; coduo_lnxded 0x08052cfd. */
winding_t *ChopWinding(winding_t *winding,
                       const vec3_t normal, float distance)
{
    winding_t *front;
    winding_t *back;
    ClipWindingEpsilon(winding, normal, distance,
                       CM_WINDING_CLIP_EPSILON, &front, &back);
    FreeWinding(winding);
    if (back != NULL) {
        FreeWinding(back);
    }
    return front;
}

/* CoDUOMP.exe 0x00422850; coduo_lnxded 0x08052d5b. */
void CheckWinding(const winding_t *w)
{
    int32_t i, j;
    const float *p1, *p2;
    float d, edgedist;
    vec3_t dir, edgenormal, facenormal;
    float area;
    float facedist;

    if (w->numpoints < 3)
        Com_Error(ERR_DROP, "\x15" "CheckWinding: %i points", w->numpoints);

    area = WindingArea(w);
    if (area < 1)
        Com_Error(ERR_DROP, "\x15" "CheckWinding: %f area", area);

    WindingPlane(w, facenormal, &facedist);

    for (i = 0; i < w->numpoints; i++) {
        p1 = w->p[i];

        for (j = 0; j < 3; j++) {
            if (p1[j] > CM_WINDING_WORLD_COORD_LIMIT || p1[j] < -CM_WINDING_WORLD_COORD_LIMIT)
                Com_Error(ERR_DROP, "\x15" "CheckFace: BUGUS_RANGE: %f", p1[j]);
        }

        j = i + 1 == w->numpoints ? 0 : i + 1;

        /* check the point is on the face plane */
        /* Written without the DotProduct macro's parentheses: retail
         * 0x00422920 reassociates the subtraction into the x, z, y sum. */
        d = p1[0] * facenormal[0] + p1[1] * facenormal[1] + p1[2] * facenormal[2] - facedist;
        if (d < -CM_WINDING_CLIP_EPSILON || d > CM_WINDING_CLIP_EPSILON)
            Com_Error(ERR_DROP, "\x15" "CheckWinding: point off plane");

        /* check the edge isnt degenerate */
        p2 = w->p[j];
        VectorSubtract(p2, p1, dir);

        if (_VectorLength(dir) < CM_WINDING_CLIP_EPSILON)
            Com_Error(ERR_DROP, "\x15" "CheckWinding: degenerate edge");

        CrossProduct(facenormal, dir, edgenormal);
        VectorNormalize2(edgenormal, edgenormal);
        /* Unparenthesized as above (retail 0x00422a44 sums x, z, y; the
         * inner DotProduct then sums z, x, y at 0x00422a86). */
        edgedist = p1[0] * edgenormal[0] + p1[1] * edgenormal[1] + p1[2] * edgenormal[2];
        edgedist += CM_WINDING_CLIP_EPSILON;

        /* all other points must be on front side */
        for (j = 0; j < w->numpoints; j++) {
            if (j == i)
                continue;
            d = DotProduct(w->p[j], edgenormal);
            if (d > edgedist)
                Com_Error(ERR_DROP, "\x15" "CheckWinding: non-convex");
        }
    }
}

/* CoDUOMP.exe 0x00422af0; coduo_lnxded 0x08053092. */
int32_t WindingOnPlaneSide(const winding_t *w, const vec3_t normal, float dist)
{
    qboolean front, back;
    int32_t i;
    float d;

    front = qfalse;
    back = qfalse;
    for (i = 0; i < w->numpoints; i++) {
        d = DotProduct(w->p[i], normal) - dist;
        if (d < -CM_WINDING_CLIP_EPSILON) {
            if (front)
                return CM_WINDING_SIDE_CROSS;
            back = qtrue;
            continue;
        }
        if (d > CM_WINDING_CLIP_EPSILON) {
            if (back)
                return CM_WINDING_SIDE_CROSS;
            front = qtrue;
            continue;
        }
    }

    if (back)
        return CM_WINDING_SIDE_BACK;
    if (front)
        return CM_WINDING_SIDE_FRONT;
    return CM_WINDING_SIDE_ON;
}

/* CoDUOMP.exe 0x00422b90; coduo_lnxded 0x080531a5. */
void AddWindingToConvexHull(const winding_t *w, winding_t **hull, const vec3_t normal)
{
    int32_t i, j, k;
    const float *p, *copy;
    vec3_t dir;
    float d;
    int32_t numHullPoints, numNew;
    vec3_t hullPoints[CM_WINDING_MERGE_POINT_LIMIT];
    vec3_t newHullPoints[CM_WINDING_MERGE_POINT_LIMIT];
    vec3_t hullDirs[CM_WINDING_MERGE_POINT_LIMIT];
    qboolean hullSide[CM_WINDING_MERGE_POINT_LIMIT];
    qboolean outside;
    winding_t *merged;

    if (!*hull) {
        *hull = CopyWinding(w);
        return;
    }

    numHullPoints = (*hull)->numpoints;
    Com_Memcpy(hullPoints, (*hull)->p, numHullPoints * sizeof(vec3_t));

    for (i = 0; i < w->numpoints; i++) {
        p = w->p[i];

        /* calculate hull side vectors */
        for (j = 0; j < numHullPoints; j++) {
            k = (j + 1) % numHullPoints;

            VectorSubtract(hullPoints[k], hullPoints[j], dir);
            VectorNormalize2(dir, dir);
            CrossProduct(normal, dir, hullDirs[j]);
        }

        outside = qfalse;
        for (j = 0; j < numHullPoints; j++) {
            VectorSubtract(p, hullPoints[j], dir);
            d = DotProduct(dir, hullDirs[j]);
            if (d >= CM_WINDING_CLIP_EPSILON)
                outside = qtrue;
            if (d >= -CM_WINDING_CLIP_EPSILON)
                hullSide[j] = qtrue;
            else
                hullSide[j] = qfalse;
        }

        /* if the point is effectively inside, do nothing */
        if (!outside)
            continue;

        /* find the back side to front side transition */
        for (j = 0; j < numHullPoints; j++) {
            if (!hullSide[j % numHullPoints] && hullSide[(j + 1) % numHullPoints])
                break;
        }
        if (j == numHullPoints)
            continue;

        /* insert the point here */
        VectorCopy(p, newHullPoints[0]);
        numNew = 1;

        /* copy over all points that aren't double fronts */
        j = (j + 1) % numHullPoints;
        for (k = 0; k < numHullPoints; k++) {
            if (hullSide[(j + k) % numHullPoints] && hullSide[(j + k + 1) % numHullPoints])
                continue;
            copy = hullPoints[(j + k + 1) % numHullPoints];
            VectorCopy(copy, newHullPoints[numNew]);
            numNew++;
        }

        numHullPoints = numNew;
        Com_Memcpy(hullPoints, newHullPoints, numHullPoints * sizeof(vec3_t));
    }

    FreeWinding(*hull);
    merged = AllocWinding(numHullPoints);
    merged->numpoints = numHullPoints;
    *hull = merged;
    Com_Memcpy(merged->p, hullPoints, numHullPoints * sizeof(vec3_t));
}
