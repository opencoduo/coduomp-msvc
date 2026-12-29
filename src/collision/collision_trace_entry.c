#ifndef COLLISION_TRACE_ENTRY_C_DECLS
#define COLLISION_TRACE_ENTRY_C_DECLS
#include "collision_trace_entry.h"

#include "collision_brush_traces.h"
#include "collision_capsule_traces.h"
#include "collision_leaf_traces.h"
#include "collision_patch_dispatch.h"
#include "collision_patch_trace.h"
#include "collision_queries.h"
#include "collision_terrain_dispatch.h"
#include "collision_trace_bounds.h"
#include "collision_tree_traces.h"
#include "math/q_math.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "collision_map_load.h"


void *Com_Memset(void *destination, int value, size_t count);
float CM_TraceFloatAbs(float value);

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#endif /* COLLISION_TRACE_ENTRY_C_DECLS */

#if !defined(COLLISION_TRACE_ENTRY_C_PIECE) || COLLISION_TRACE_ENTRY_C_PIECE == 1
/*
 * Complete collision trace entrypoint pair:
 *
 *   CoDUOMP.exe  CM_Trace      0x00427ed0..0x00428569
 *                CM_SightTrace 0x00429b20..0x0042a175
 *   coduo_lnxded CM_Trace      0x0805a9d5..0x0805b144
 *                CM_SightTrace 0x0805cd62..0x0805d458
 *
 * The same dispatch and result contracts are preserved. Platform bodies keep
 * their proven x87 expression graphs, spills, and cached-hit realization.
 */
/* Source: CoDUOMP.exe 0x00427ed0..0x00428569.
 * Name: exact same-module Mac symbol CM_Trace. Build the centered moving
 * trace record, derive its corner offsets and swept bounds, dispatch either
 * the stationary or moving collision path, and copy the final trace out. */
void CM_Trace(trace_t *trace,
              const vec3_t start, const vec3_t end,
              const vec3_t mins, const vec3_t maxs,
              int32_t modelHandle, int32_t contentMask,
              qboolean capsule,
              const cmTraceSphereRecord_t *sphere)
{
    const collisionModel_t *cmod;
    traceWork_t tw;
    vec3_t offset;
    float maxOffset;
    int32_t i;

    cmod = CM_ClipHandleToModel(modelHandle);

    cm.checkcount++; // for multi-check avoidance

    // fill in a default trace
    Com_Memset(&tw, 0, sizeof(tw));
    tw.trace.fraction = trace->fraction;

    // allow NULL to be passed in for 0,0,0
    if (!mins) {
        mins = vec3_origin;
    }
    if (!maxs) {
        maxs = vec3_origin;
    }

    // set basic parms
    tw.contents = contentMask;

    // adjust so that mins and maxs are always symetric, which
    // avoids some complications with plane expanding of rotated
    // bmodels
    for (i = 0; i < 3; i++) {
        offset[i] = (mins[i] + maxs[i]) * 0.5f;
        tw.mins[i] = mins[i] - offset[i];
        tw.maxs[i] = maxs[i] - offset[i];
        tw.start[i] = start[i] + offset[i];
        tw.end[i] = end[i] + offset[i];
        tw.delta[i] = tw.end[i] - tw.start[i];
    }
    tw.deltaLengthSquared = DotProduct(tw.delta, tw.delta);

    // if a sphere is already specified
    if (sphere) {
        *(cmTraceSphereRecord_t *)&tw.sphere = *sphere;
    } else {
        tw.sphere.use = capsule;
        tw.sphere.radius = (tw.maxs[0] > tw.maxs[2]) ? tw.maxs[2] : tw.maxs[0];
        tw.sphere.halfheight = tw.maxs[2];
        tw.sphere.offset[0] = 0;
        tw.sphere.offset[1] = 0;
        tw.sphere.offset[2] = tw.maxs[2] - tw.sphere.radius;
    }

    tw.maxsSum = maxOffset = tw.maxs[0] + tw.maxs[1] + tw.maxs[2];

    // tw.offsets[signbits] = vector to apropriate corner from origin
    tw.offsets[0][0] = tw.mins[0];
    tw.offsets[0][1] = tw.mins[1];
    tw.offsets[0][2] = tw.mins[2];

    tw.offsets[1][0] = tw.maxs[0];
    tw.offsets[1][1] = tw.mins[1];
    tw.offsets[1][2] = tw.mins[2];

    tw.offsets[2][0] = tw.mins[0];
    tw.offsets[2][1] = tw.maxs[1];
    tw.offsets[2][2] = tw.mins[2];

    tw.offsets[3][0] = tw.maxs[0];
    tw.offsets[3][1] = tw.maxs[1];
    tw.offsets[3][2] = tw.mins[2];

    tw.offsets[4][0] = tw.mins[0];
    tw.offsets[4][1] = tw.mins[1];
    tw.offsets[4][2] = tw.maxs[2];

    tw.offsets[5][0] = tw.maxs[0];
    tw.offsets[5][1] = tw.mins[1];
    tw.offsets[5][2] = tw.maxs[2];

    tw.offsets[6][0] = tw.mins[0];
    tw.offsets[6][1] = tw.maxs[1];
    tw.offsets[6][2] = tw.maxs[2];

    tw.offsets[7][0] = tw.maxs[0];
    tw.offsets[7][1] = tw.maxs[1];
    tw.offsets[7][2] = tw.maxs[2];

    //
    // calculate bounds
    //
    if (tw.sphere.use) {
        for (i = 0; i < 3; i++) {
            if (tw.start[i] < tw.end[i]) {
                tw.bounds[0][i] = tw.start[i] - (float)fabs(tw.sphere.offset[i]) - tw.sphere.radius;
                tw.bounds[1][i] = tw.end[i] + (float)fabs(tw.sphere.offset[i]) + tw.sphere.radius;
            } else {
                tw.bounds[0][i] = tw.end[i] - (float)fabs(tw.sphere.offset[i]) - tw.sphere.radius;
                tw.bounds[1][i] = tw.start[i] + (float)fabs(tw.sphere.offset[i]) + tw.sphere.radius;
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (tw.start[i] < tw.end[i]) {
                tw.bounds[0][i] = tw.start[i] + tw.mins[i];
                tw.bounds[1][i] = tw.end[i] + tw.maxs[i];
            } else {
                tw.bounds[0][i] = tw.end[i] + tw.mins[i];
                tw.bounds[1][i] = tw.start[i] + tw.maxs[i];
            }
        }
    }

    //
    // check for position test special case
    //
    if (start[0] == end[0] && start[1] == end[1] && start[2] == end[2]) {
        if (modelHandle) {
            if (modelHandle == CM_TEMP_CAPSULE_MODEL_HANDLE) {
                if (cm.box_brush->contents & contentMask) {
                    if (tw.sphere.use) {
                        CM_TestCapsuleInCapsule(&tw);
                    } else {
                        CM_TestBoundingBoxInCapsule(&tw);
                    }
                }
            } else {
                CM_TestInLeaf(&tw, &cmod->leaf);
            }
        } else {
            CM_PositionTest(&tw);
        }
    } else {
        //
        // check for point special case
        //
        tw.isPoint = maxOffset == 0;

        if (tw.sphere.use) {
            for (i = 0; i < 3; i++) {
                tw.sphereExtents[i] = Q_fabs(tw.sphere.offset[i]) + tw.sphere.radius;
            }
        }

        //
        // general sweeping through world
        //
        if (modelHandle) {
            if (modelHandle == CM_TEMP_CAPSULE_MODEL_HANDLE) {
                if (cm.box_brush->contents & contentMask) {
                    if (tw.sphere.use) {
                        CM_TraceCapsuleThroughCapsule(&tw);
                    } else {
                        CM_TraceBoundingBoxThroughCapsule(&tw);
                    }
                }
            } else {
                CM_TraceThroughLeaf(&tw, &cmod->leaf);
            }
        } else {
            CM_TraceThroughTree(&tw, 0, 0, tw.trace.fraction, tw.start, tw.end);
        }
    }

    // generate endpos from the original, unmodified start/end
    for (i = 0; i < 3; i++) {
        tw.trace.endpos[i] = start[i] + tw.delta[i] * tw.trace.fraction;
    }

    *trace = tw.trace;
}

void CM_BoxTrace(trace_t *trace, const vec3_t start, const vec3_t end,
                 const vec3_t mins, const vec3_t maxs,
                 int32_t modelHandle, int32_t contentMask,
                 qboolean capsule)
{
    trace->fraction = 1.0f;
    CM_Trace(trace, start, end, mins, maxs,
             modelHandle, contentMask, capsule, NULL);
}
#endif

#if !defined(COLLISION_TRACE_ENTRY_C_PIECE) || COLLISION_TRACE_ENTRY_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00429b20..0x0042a175.
 * Name: exact same-module Mac symbol CM_SightTrace. Build the centered
 * sight-work record like CM_Trace, optionally recheck a prior encoded hit,
 * and dispatch world, inline-model, or temporary-capsule collision. */
int32_t CM_SightTrace(int32_t oldHitNum,
                      const vec3_t start, const vec3_t end,
                      const vec3_t mins, const vec3_t maxs,
                      int32_t modelHandle, int32_t contentMask,
                      qboolean capsule,
                      const cmTraceSphereRecord_t *sphere)
{
    const collisionModel_t *cmod;
    traceWork_t tw;
    vec3_t offset;
    float maxOffset;
    int32_t i;
    int32_t hitNum;
    int32_t hit;
    collisionTerrainPatch_t *patch;

    cmod = CM_ClipHandleToModel(modelHandle);

    cm.checkcount++; // for multi-check avoidance

    // fill in a default trace
    Com_Memset(&tw, 0, sizeof(tw));
    tw.trace.fraction = 1.0f;

    // allow NULL to be passed in for 0,0,0
    if (!mins) {
        mins = vec3_origin;
    }
    if (!maxs) {
        maxs = vec3_origin;
    }

    // set basic parms
    tw.contents = contentMask;

    // adjust so that mins and maxs are always symetric
    for (i = 0; i < 3; i++) {
        offset[i] = (mins[i] + maxs[i]) * 0.5f;
        tw.mins[i] = mins[i] - offset[i];
        tw.maxs[i] = maxs[i] - offset[i];
        tw.start[i] = start[i] + offset[i];
        tw.end[i] = end[i] + offset[i];
        tw.delta[i] = tw.end[i] - tw.start[i];
    }
    tw.deltaLengthSquared = DotProduct(tw.delta, tw.delta);

    // if a sphere is already specified
    if (sphere) {
        *(cmTraceSphereRecord_t *)&tw.sphere = *sphere;
    } else {
        tw.sphere.use = capsule;
        tw.sphere.radius = (tw.maxs[0] > tw.maxs[2]) ? tw.maxs[2] : tw.maxs[0];
        tw.sphere.halfheight = tw.maxs[2];
        tw.sphere.offset[0] = 0;
        tw.sphere.offset[1] = 0;
        tw.sphere.offset[2] = tw.maxs[2] - tw.sphere.radius;
    }

    tw.maxsSum = maxOffset = tw.maxs[0] + tw.maxs[1] + tw.maxs[2];

    // tw.offsets[signbits] = vector to apropriate corner from origin
    tw.offsets[0][0] = tw.mins[0];
    tw.offsets[0][1] = tw.mins[1];
    tw.offsets[0][2] = tw.mins[2];

    tw.offsets[1][0] = tw.maxs[0];
    tw.offsets[1][1] = tw.mins[1];
    tw.offsets[1][2] = tw.mins[2];

    tw.offsets[2][0] = tw.mins[0];
    tw.offsets[2][1] = tw.maxs[1];
    tw.offsets[2][2] = tw.mins[2];

    tw.offsets[3][0] = tw.maxs[0];
    tw.offsets[3][1] = tw.maxs[1];
    tw.offsets[3][2] = tw.mins[2];

    tw.offsets[4][0] = tw.mins[0];
    tw.offsets[4][1] = tw.mins[1];
    tw.offsets[4][2] = tw.maxs[2];

    tw.offsets[5][0] = tw.maxs[0];
    tw.offsets[5][1] = tw.mins[1];
    tw.offsets[5][2] = tw.maxs[2];

    tw.offsets[6][0] = tw.mins[0];
    tw.offsets[6][1] = tw.maxs[1];
    tw.offsets[6][2] = tw.maxs[2];

    tw.offsets[7][0] = tw.maxs[0];
    tw.offsets[7][1] = tw.maxs[1];
    tw.offsets[7][2] = tw.maxs[2];

    //
    // calculate bounds
    //
    if (tw.sphere.use) {
        for (i = 0; i < 3; i++) {
            if (tw.start[i] < tw.end[i]) {
                tw.bounds[0][i] = tw.start[i] - (float)fabs(tw.sphere.offset[i]) - tw.sphere.radius;
                tw.bounds[1][i] = tw.end[i] + (float)fabs(tw.sphere.offset[i]) + tw.sphere.radius;
            } else {
                tw.bounds[0][i] = tw.end[i] - (float)fabs(tw.sphere.offset[i]) - tw.sphere.radius;
                tw.bounds[1][i] = tw.start[i] + (float)fabs(tw.sphere.offset[i]) + tw.sphere.radius;
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (tw.start[i] < tw.end[i]) {
                tw.bounds[0][i] = tw.start[i] + tw.mins[i];
                tw.bounds[1][i] = tw.end[i] + tw.maxs[i];
            } else {
                tw.bounds[0][i] = tw.end[i] + tw.mins[i];
                tw.bounds[1][i] = tw.start[i] + tw.maxs[i];
            }
        }
    }

    //
    // check for point special case
    //
    tw.isPoint = maxOffset == 0;

    if (tw.sphere.use) {
        for (i = 0; i < 3; i++) {
            tw.sphereExtents[i] = Q_fabs(tw.sphere.offset[i]) + tw.sphere.radius;
        }
    }

    if (modelHandle) {
        if (modelHandle == CM_TEMP_CAPSULE_MODEL_HANDLE) {
            if (cm.box_brush->contents & contentMask) {
                if (tw.sphere.use) {
                    return CM_SightTraceCapsuleThroughCapsule(&tw);
                }
                return CM_SightTraceBoundingBoxThroughCapsule(&tw);
            }
            return 0;
        }
        return CM_SightTraceThroughLeaf(&tw, &cmod->leaf);
    }

    hit = 0;
    if (oldHitNum > 0) {
        hitNum = oldHitNum - 1;
        if (hitNum < cm.numBrushes) {
            hit = CM_SightTraceThroughBrush(&tw, &cm.brushes[hitNum]);
        } else {
            hitNum -= cm.numBrushes;
            if (hitNum < cm.numTerrainPatches) {
                patch = &cm.terrainPatches[hitNum];
                if (!CM_TraceWorkIntersectsBounds(&tw, patch->bounds[0], patch->bounds[1])) {
                    return 1;
                }
                if (patch->curveCollide) {
                    hit = CM_SightTraceThroughPatchCollide(&tw, patch->curveCollide);
                } else {
                    hit = CM_SightTraceThroughTerrainCollide(&tw, patch->terrainCollide);
                }
            }
        }
    }
    if (hit) {
        return hit;
    }

    return CM_SightTraceThroughTree(&tw, 0, 0, 1.0f, tw.start, tw.end);
}

int32_t CM_BoxSightTrace(int32_t previousHit,
                         const vec3_t start, const vec3_t end,
                         const vec3_t mins, const vec3_t maxs,
                         int32_t modelHandle, int32_t contentMask,
                         qboolean capsule)
{
    return CM_SightTrace(previousHit, start, end, mins, maxs,
                         modelHandle, contentMask, capsule, NULL);
}
#endif
