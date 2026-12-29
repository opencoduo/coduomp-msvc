#ifndef COLLISION_BOX_TRACE_C_DECLS
#define COLLISION_BOX_TRACE_C_DECLS
#include "collision_box_trace.h"

#include "collision_geometry.h"
#include "collision_queries.h"
#include "collision_trace_entry.h"
#include "qcommon/collision_trace_work_types.h"

#include <stddef.h>
#include <stdint.h>

#include "math/q_math.h"
#include "math/vector_macros.h"

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#endif /* COLLISION_BOX_TRACE_C_DECLS */

#if !defined(COLLISION_BOX_TRACE_C_PIECE) || COLLISION_BOX_TRACE_C_PIECE == 1
/*
 * Complete public box-trace entry cluster:
 *
 *   CoDUOMP.exe  CM_BoxTrace                    0x00428570
 *                CM_TransformedBoxTrace         0x004285a0
 *                CM_TransformedBoxTraceExternal 0x00428a60
 *                CM_BoxSightTrace               0x0042a180
 *                CM_TransformedBoxSightTrace    0x0042a1b0
 *   coduo_lnxded CM_BoxTrace                    0x0805b145
 *                CM_TransformedBoxTrace         0x0805b19a
 *                CM_TransformedBoxTraceExternal 0x0805b5b0
 *                CM_BoxSightTrace               0x0805d459
 *                CM_TransformedBoxSightTrace    0x0805d4ad
 *
 * Both targets recenter and store every input lane as binary32, transform the
 * same sphere/capsule record, invoke CM_Trace, and reconstruct the world-space
 * endpoint with the same unspilled multiply/add chain.  Their numeric behavior
 * agrees.  Narrow behavior gates below retain only the original Windows FCOMP
 * versus Linux FUCOMPP distinction for x87 exception state.
 */

void CM_TransformedBoxTrace(trace_t *results, const vec3_t start, const vec3_t end,
                            const vec3_t mins, const vec3_t maxs,
                            int32_t model, int32_t brushmask,
                            const vec3_t origin, const vec3_t angles, qboolean capsule)
{
    trace_t trace;
    vec3_t start_l, end_l;
    qboolean rotated;
    vec3_t offset;
    vec3_t symetricSize[2];
    vec3_t matrix[3], transpose[3];
    int i;
    float halfwidth;
    float halfheight;
    float t;
    cmTraceSphereRecord_t sphere;

    if (!mins) {
        mins = vec3_origin;
    }
    if (!maxs) {
        maxs = vec3_origin;
    }

    // adjust so that mins and maxs are always symetric, which
    // avoids some complications with plane expanding of rotated
    // bmodels
    for (i = 0; i < 3; i++) {
        offset[i] = (mins[i] + maxs[i]) * 0.5f;
        symetricSize[0][i] = mins[i] - offset[i];
        symetricSize[1][i] = maxs[i] - offset[i];
        start_l[i] = start[i] + offset[i];
        end_l[i] = end[i] + offset[i];
    }

    // subtract origin offset
    VectorSubtract(start_l, origin, start_l);
    VectorSubtract(end_l, origin, end_l);

    // rotate start and end into the models frame of reference
    if (model != CM_TEMP_BOX_MODEL_HANDLE && (angles[0] || angles[1] || angles[2])) {
        rotated = qtrue;
    } else {
        rotated = qfalse;
    }

    halfwidth = symetricSize[1][0];
    halfheight = symetricSize[1][2];

    sphere.sphere.use = capsule;
    sphere.sphere.radius = (halfwidth > halfheight) ? halfheight : halfwidth;
    sphere.sphere.halfheight = halfheight;
    t = halfheight - sphere.sphere.radius;

    if (rotated) {
        // rotation on trace line (start-end) instead of rotating the bmodel
        CreateRotationMatrix(angles, matrix);
        RotatePoint(start_l, matrix);
        RotatePoint(end_l, matrix);
        // rotated sphere offset for capsule
        sphere.sphere.offset[0] = matrix[0][2] * t;
        sphere.sphere.offset[1] = -matrix[1][2] * t;
        sphere.sphere.offset[2] = matrix[2][2] * t;
    } else {
        VectorSet(sphere.sphere.offset, 0, 0, t);
    }

    // sweep the box through the model
    trace.fraction = results->fraction;
    CM_Trace(&trace, start_l, end_l, symetricSize[0], symetricSize[1], model, brushmask, capsule, &sphere);

    // if the bmodel was rotated and there was a collision
    if (rotated && trace.fraction < results->fraction) {
        // rotation of bmodel collision plane
        TransposeMatrix(matrix, transpose);
        RotatePoint(trace.normal, transpose);
    }

    // re-calculate the end position of the trace because the trace.endpos
    // calculated by CM_Trace could be rotated and have an offset
    trace.endpos[0] = (end[0] - start[0]) * trace.fraction + start[0];
    trace.endpos[1] = (end[1] - start[1]) * trace.fraction + start[1];
    trace.endpos[2] = (end[2] - start[2]) * trace.fraction + start[2];

    *results = trace;
}

void CM_TransformedBoxTraceExternal(trace_t *trace,
                                    const vec3_t start, const vec3_t end,
                                    const vec3_t mins, const vec3_t maxs,
                                    int32_t modelHandle, int32_t contentMask,
                                    const vec3_t origin, const vec3_t angles,
                                    qboolean capsule)
{
    trace->fraction = 1.0f;
    CM_TransformedBoxTrace(trace, start, end, mins, maxs,
                           modelHandle, contentMask,
                           origin, angles, capsule);
}
#endif

#if !defined(COLLISION_BOX_TRACE_C_PIECE) || COLLISION_BOX_TRACE_C_PIECE == 2
int32_t CM_TransformedBoxSightTrace(int32_t hitNum, const vec3_t start, const vec3_t end,
                                    const vec3_t mins, const vec3_t maxs,
                                    int32_t model, int32_t brushmask,
                                    const vec3_t origin, const vec3_t angles, qboolean capsule)
{
    vec3_t start_l, end_l;
    qboolean rotated;
    vec3_t offset;
    vec3_t symetricSize[2];
    vec3_t matrix[3];
    int i;
    float halfwidth;
    float halfheight;
    float t;
    cmTraceSphereRecord_t sphere;

    if (!mins) {
        mins = vec3_origin;
    }
    if (!maxs) {
        maxs = vec3_origin;
    }

    // adjust so that mins and maxs are always symetric
    for (i = 0; i < 3; i++) {
        offset[i] = (mins[i] + maxs[i]) * 0.5f;
        symetricSize[0][i] = mins[i] - offset[i];
        symetricSize[1][i] = maxs[i] - offset[i];
        start_l[i] = start[i] + offset[i];
        end_l[i] = end[i] + offset[i];
    }

    // subtract origin offset
    VectorSubtract(start_l, origin, start_l);
    VectorSubtract(end_l, origin, end_l);

    // rotate start and end into the models frame of reference
    if (model != CM_TEMP_BOX_MODEL_HANDLE && (angles[0] || angles[1] || angles[2])) {
        rotated = qtrue;
    } else {
        rotated = qfalse;
    }

    halfwidth = symetricSize[1][0];
    halfheight = symetricSize[1][2];

    sphere.sphere.use = capsule;
    sphere.sphere.radius = (halfwidth > halfheight) ? halfheight : halfwidth;
    sphere.sphere.halfheight = halfheight;
    t = halfheight - sphere.sphere.radius;

    if (rotated) {
        CreateRotationMatrix(angles, matrix);
        RotatePoint(start_l, matrix);
        RotatePoint(end_l, matrix);
        // rotated sphere offset for capsule
        sphere.sphere.offset[0] = matrix[0][2] * t;
        sphere.sphere.offset[1] = -matrix[1][2] * t;
        sphere.sphere.offset[2] = matrix[2][2] * t;
    } else {
        VectorSet(sphere.sphere.offset, 0, 0, t);
    }

    // sweep the box through the model
    return CM_SightTrace(hitNum, start_l, end_l, symetricSize[0], symetricSize[1], model, brushmask, capsule,
                         &sphere);
}
#endif
