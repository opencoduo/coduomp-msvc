#ifndef COLLISION_STATIC_MODEL_TRACE_C_DECLS
#define COLLISION_STATIC_MODEL_TRACE_C_DECLS
#include "compat/coduo_compiler.h"
#include "collision_static_model_trace.h"

#include "collision_trace_bounds.h"
#include "math/q_math.h"
#include "animation/xmodel.h"

#include <stdint.h>
#include <string.h>
#include "math/vector_macros.h"

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#include "collision_map_load.h"
#endif /* COLLISION_STATIC_MODEL_TRACE_C_DECLS */

#if !defined(COLLISION_STATIC_MODEL_TRACE_C_PIECE) || COLLISION_STATIC_MODEL_TRACE_C_PIECE == 1
/*
 * Complete static-model trace subsystem shared by the Windows client/listen
 * server and Linux dedicated server:
 *
 *   CM_TraceStaticModel
 *       CoDUOMP.exe   0x004237a0..0x00423990
 *       coduo_lnxded  0x08053d9b..0x08053fa1
 *   CM_PointTraceStaticModels_r / CM_PointTraceStaticModels
 *       CoDUOMP.exe   0x0042ae40..0x0042b0ce
 *       coduo_lnxded  0x0805e4fd..0x0805e8e4
 *   CM_SightTraceStaticModels_r / CM_SightTraceStaticModels
 *       CoDUOMP.exe   0x0042b930..0x0042bb97
 *       coduo_lnxded  0x0805f5ce..0x0805f985
 *
 * The ownership, masks, traversal order, broad-phase tests, model calls, and
 * result contract agree.  Whole platform bodies retain genuine compiler/x87
 * differences: Windows keeps recursive split values live at PC=53 and inlines
 * model transforms with its observed product order; Linux stores recursive
 * distances/fractions as binary32 at PC=64 and calls the common matrix helpers.
 */

void CM_TraceStaticModel(worldSectorAreaLink_t *areaLink,
                         trace_t *trace, const vec3_t start,
                         const vec3_t end, int32_t contentsMask)
{
    trace_t localTrace;
    vec3_t localStart;
    vec3_t localEnd;
    vec3_t delta;
    DObjSkelMat *basePose;

    /* Retail copies only the incoming fraction (0x004237b6); the callee
     * fills the remaining fields it reports. */
    localTrace.fraction = trace->fraction;

    basePose = (DObjSkelMat *)CODUO_ALLOCA(XModelNumBones(areaLink->model) * sizeof(DObjSkelMat));
    XModelGetBasePose(areaLink->model, basePose);

    _VectorSubtract(start, areaLink->origin, delta);
    MatrixTransformVector(delta, areaLink->inverseAxis, localStart);
    _VectorSubtract(end, areaLink->origin, delta);
    MatrixTransformVector(delta, areaLink->inverseAxis, localEnd);

    if (XModelTraceLine(areaLink->model, &localTrace, basePose, localStart, localEnd, contentsMask) < 0)
        return;

    localTrace.entityNum = ENTITYNUM_WORLD;
    _VectorSubtract(end, start, delta);
    localTrace.endpos[0] = delta[0] * localTrace.fraction + start[0];
    localTrace.endpos[1] = delta[1] * localTrace.fraction + start[1];
    localTrace.endpos[2] = delta[2] * localTrace.fraction + start[2];

    VectorRotate(localTrace.normal, areaLink->inverseAxis, delta);
    VectorNormalize(delta);
    VectorCopy(delta, localTrace.normal);
    *trace = localTrace;
}
#endif

#if !defined(COLLISION_STATIC_MODEL_TRACE_C_PIECE) || COLLISION_STATIC_MODEL_TRACE_C_PIECE == 2
void CM_PointTraceStaticModels_r(cmPointTraceStaticModelsWork_t *work,
                                 worldSector_t *sector,
                                 float startFraction, float endFraction,
                                 const vec3_t start, const vec3_t end)
{
    float t1, t2;
    float frac;
    float midFraction;
    vec3_t mid;
    int32_t side;
    worldSectorAreaLink_t *areaLink;

    if (work->trace.fraction <= startFraction)
        return;
    if (!(work->contentsMask & sector->staticModelContentsMask))
        return;

    t1 = start[sector->axis] - sector->dist;
    t2 = end[sector->axis] - sector->dist;
    if (t1 >= 0 && t2 >= 0) {
        CM_PointTraceStaticModels_r(work, sector->children[0], startFraction, endFraction, start, end);
    } else if (t1 <= 0 && t2 <= 0) {
        CM_PointTraceStaticModels_r(work, sector->children[1], startFraction, endFraction, start, end);
    } else {
        frac = t1 / (t1 - t2);
        midFraction = startFraction + (endFraction - startFraction) * frac;
        mid[0] = start[0] + frac * (end[0] - start[0]);
        mid[1] = start[1] + frac * (end[1] - start[1]);
        mid[2] = start[2] + frac * (end[2] - start[2]);
        side = t1 < 0;
        CM_PointTraceStaticModels_r(work, sector->children[side], startFraction, midFraction, start, mid);
        CM_PointTraceStaticModels_r(work, sector->children[1 - side], midFraction, endFraction, mid, end);
    }

    for (areaLink = sector->staticModelLinkHead;
         areaLink != NULL; areaLink = areaLink->nextInWorldSector) {
        if ((XModelGetContents(areaLink->model) & work->contentsMask) == 0 ||
            CM_TraceLineSkipsBox(work->start, work->end,
                                 areaLink->linkMins, areaLink->linkMaxs,
                                 work->trace.fraction) != qfalse) {
            continue;
        }
        CM_TraceStaticModel(areaLink, &work->trace, work->start, work->end,
                            work->contentsMask);
    }
}

void CM_PointTraceStaticModels(trace_t *trace, const vec3_t start,
                               const vec3_t end, int32_t contentsMask)
{
    cmPointTraceStaticModelsWork_t work;
    vec3_t delta;

    memset(&work.trace, 0, sizeof(work.trace));
    work.trace.fraction = trace->fraction;
    work.contentsMask = contentsMask;
    VectorCopy(start, work.start);
    VectorCopy(end, work.end);

    CM_PointTraceStaticModels_r(&work, &cm.worldSectorRoot, 0, work.trace.fraction, work.start, work.end);
    if (work.trace.fraction < trace->fraction) {
        delta[0] = end[0] - start[0];
        delta[1] = end[1] - start[1];
        delta[2] = end[2] - start[2];
        work.trace.endpos[0] = start[0] + delta[0] * work.trace.fraction;
        work.trace.endpos[1] = start[1] + delta[1] * work.trace.fraction;
        work.trace.endpos[2] = start[2] + delta[2] * work.trace.fraction;
        *trace = work.trace;
    }
}
#endif

#if !defined(COLLISION_STATIC_MODEL_TRACE_C_PIECE) || COLLISION_STATIC_MODEL_TRACE_C_PIECE == 3
qboolean CM_SightTraceStaticModels_r(
    cmSightTraceStaticModelsWork_t *work, worldSector_t *sector,
    float startFraction, float endFraction,
    const vec3_t start, const vec3_t end)
{
    float t1, t2;
    float frac;
    float midFraction;
    vec3_t mid;
    int32_t side;
    trace_t trace;
    worldSectorAreaLink_t *areaLink;

    if (!(work->contentsMask & sector->sightTraceStaticModelContentsMask))
        return qtrue;

    t1 = start[sector->axis] - sector->dist;
    t2 = end[sector->axis] - sector->dist;
    if (t1 >= 0 && t2 >= 0) {
        if (!CM_SightTraceStaticModels_r(work, sector->children[0], startFraction, endFraction, start, end))
            return qfalse;
    } else if (t1 <= 0 && t2 <= 0) {
        if (!CM_SightTraceStaticModels_r(work, sector->children[1], startFraction, endFraction, start, end))
            return qfalse;
    } else {
        frac = t1 / (t1 - t2);
        midFraction = startFraction + (endFraction - startFraction) * frac;
        mid[0] = start[0] + frac * (end[0] - start[0]);
        mid[1] = start[1] + frac * (end[1] - start[1]);
        mid[2] = start[2] + frac * (end[2] - start[2]);
        side = t1 < 0;
        if (!CM_SightTraceStaticModels_r(work, sector->children[side], startFraction, midFraction, start, mid))
            return qfalse;
        if (!CM_SightTraceStaticModels_r(work, sector->children[1 - side], midFraction, endFraction, mid, end))
            return qfalse;
    }

    trace.fraction = 1.0f;
    for (areaLink = sector->staticModelLinkHead;
         areaLink != NULL; areaLink = areaLink->nextInWorldSector) {
        if (areaLink->sightTraceEligible == qfalse ||
            (XModelGetContents(areaLink->model) & work->contentsMask) == 0 ||
            CM_TraceLineSkipsBox(work->start, work->end,
                                 areaLink->linkMins, areaLink->linkMaxs,
                                 1.0f) != qfalse) {
            continue;
        }
        CM_TraceStaticModel(areaLink, &trace, work->start, work->end,
                            work->contentsMask);
        if (
            trace.fraction != 1.0f
        ) {
            return qfalse;
        }
    }
    return qtrue;
}

qboolean CM_SightTraceStaticModels(const vec3_t start, const vec3_t end,
                                   int32_t contentsMask)
{
    cmSightTraceStaticModelsWork_t work;
    work.contentsMask = contentsMask;
    memcpy(work.start, start, sizeof(work.start));
    memcpy(work.end, end, sizeof(work.end));
    /* Retail normalizes the recursive result (NEG/SBB/NEG at 0x0042bb8e). */
    return CM_SightTraceStaticModels_r(&work, &cm.worldSectorRoot, 0.0f, 1.0f, work.start, work.end) != qfalse;
}
#endif
