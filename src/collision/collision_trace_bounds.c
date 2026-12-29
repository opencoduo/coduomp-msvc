#ifndef COLLISION_TRACE_BOUNDS_C_DECLS
#define COLLISION_TRACE_BOUNDS_C_DECLS
#include "collision_trace_bounds.h"


#include <stdint.h>


/*
 * Complete collision broad-phase bounds-rejection cluster:
 *
 *   CoDUOMP.exe  CM_TraceWorkIntersectsBounds 0x00426820..0x004269ea
 *                CM_TraceLineSkipsBox         0x0042ad30..0x0042ae33
 *   coduo_lnxded CM_TraceWorkIntersectsBounds 0x08058b85..0x08058e2e
 *                CM_TraceLineSkipsBox         0x0805e387..0x0805e4fc
 *
 * The predicates and stored results agree.  The original Windows compiler
 * retains selected separating-axis and interval values in x87 registers,
 * while the Linux compiler spills those values to binary32.  Whole-function
 * behavior bodies preserve those proven realization boundaries without
 * splitting ownership of the subsystem.
 */

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#endif /* COLLISION_TRACE_BOUNDS_C_DECLS */

#if !defined(COLLISION_TRACE_BOUNDS_C_PIECE) || COLLISION_TRACE_BOUNDS_C_PIECE == 1
qboolean CM_TraceWorkIntersectsBounds(const traceWork_t *tw, const vec3_t mins, const vec3_t maxs)
{
    vec3_t size;
    vec3_t center;
    vec3_t delta;
    vec3_t v;
    float cross;
    float proj;

    if (tw->bounds[0][0] > maxs[0] || tw->bounds[1][0] < mins[0]
        || tw->bounds[0][1] > maxs[1] || tw->bounds[1][1] < mins[1]
        || tw->bounds[0][2] > maxs[2] || tw->bounds[1][2] < mins[2]) {
        return qfalse;
    }

    if (!tw->isPoint) {
        return qtrue;
    }

    VectorSubtract(maxs, mins, size);
    VectorAdd(mins, maxs, center);
    VectorAdd(tw->end, tw->start, v);
    VectorSubtract(v, center, delta);
    VectorSubtract(tw->bounds[1], tw->bounds[0], v);

    cross = delta[2] * tw->delta[1] - delta[1] * tw->delta[2];
    proj = v[1] * size[2] + v[2] * size[1];
    if (cross * cross > proj * proj) {
        return qfalse;
    }

    cross = delta[0] * tw->delta[2] - delta[2] * tw->delta[0];
    proj = v[0] * size[2] + v[2] * size[0];
    if (cross * cross > proj * proj) {
        return qfalse;
    }

    cross = delta[1] * tw->delta[0] - delta[0] * tw->delta[1];
    proj = v[0] * size[1] + v[1] * size[0];
    if (cross * cross > proj * proj) {
        return qfalse;
    }

    return qtrue;
}
#endif

#if !defined(COLLISION_TRACE_BOUNDS_C_PIECE) || COLLISION_TRACE_BOUNDS_C_PIECE == 2
qboolean CM_TraceLineSkipsBox(const vec3_t start, const vec3_t end,
                              const vec3_t mins, const vec3_t maxs,
                              float fraction)
{
    float leaveFraction;
    float enterFraction;
    float sideScale;
    const float *bounds;
    int32_t axis;
    float startOffset;
    float endOffset;
    float offsetDelta;

    enterFraction = 0;
    leaveFraction = fraction;
    sideScale = -1.0f;
    bounds = mins;

    for (;;) {
        for (axis = 0; axis < 3; ++axis) {
            startOffset = (start[axis] - bounds[axis]) * sideScale;
            endOffset = (end[axis] - bounds[axis]) * sideScale;

            if (startOffset > 0) {
                if (endOffset > 0)
                    return qtrue;
                offsetDelta = startOffset - endOffset;
                if (enterFraction * offsetDelta < startOffset) {
                    enterFraction = startOffset / offsetDelta;
                    if (enterFraction >= leaveFraction)
                        return qtrue;
                }
            } else if (endOffset > 0) {
                offsetDelta = startOffset - endOffset;
                if (leaveFraction * offsetDelta < startOffset) {
                    leaveFraction = startOffset / offsetDelta;
                    if (enterFraction >= leaveFraction)
                        return qtrue;
                }
            }
        }

        if (sideScale == 1.0f)
            return qfalse;
        sideScale = 1.0f;
        bounds = maxs;
    }
}
#endif
