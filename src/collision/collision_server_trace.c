#include "collision_server_trace.h"

#include "collision_box_trace.h"
#include "collision_entity_traversal.h"
#include "collision_server_entity.h"
#include "collision_static_model_trace.h"
#include "math/q_math.h"
#include "server/engine/server_game_data.h"

#include <string.h>

#ifndef SV_SIGHT_TRACE_ENTITY_HIT
#define SV_SIGHT_TRACE_ENTITY_HIT (-1)
#endif
enum {
    SV_TRACE_OWNER_NONE = -1
};

/*
 * Complete public server trace-query cluster shared by the Windows
 * client/listen server and Linux dedicated server:
 *
 *   CoDUOMP.exe   0x00467c20..0x0046857c
 *   coduo_lnxded  0x0809afc9..0x0809bc1e
 *
 * World/static-model ordering, owner suppression, point/swept selection,
 * linked-entity traversal, and result construction agree.  The swept-work
 * setup blocks retain their proven platform spill patterns.  That is a
 * floating-point realization difference inside one original subsystem, not
 * separate client and dedicated-server ownership.
 */

/* Quake 3 vector macros; the Linux build (coduo_lnxded 0x0809b272) shows
 * each statement of the swept setup literally. */
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

void SV_Trace(trace_t *results, const vec3_t start,
              const vec3_t mins, const vec3_t maxs, const vec3_t end,
              int32_t passEntityNum, int32_t contentMask,
              qboolean capsule, qboolean useDObj,
              const uint8_t *dobjTracePartState, qboolean locational)
{
    vec3_t offset;
    trace_t trace;

    if (!mins) {
        mins = vec3_origin;
    }
    if (!maxs) {
        maxs = vec3_origin;
    }

    memset(&trace, 0, sizeof(trace));
    trace.fraction = 1.0f;
    CM_BoxTrace(&trace, start, end, mins, maxs, 0, contentMask, capsule);
    trace.entityNum = trace.fraction != 1.0f ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
    if (trace.fraction == 0) {
        *results = trace;
        return;
    }

    if (locational) {
        CM_PointTraceStaticModels(&trace, start, end, contentMask);
        if (trace.fraction == 0) {
            *results = trace;
            return;
        }
    }

    if (maxs[0] - mins[0] + maxs[1] - mins[1] + maxs[2] - mins[2] == 0) {
        cmPointTraceWork_t clip;

        clip.bestTrace = trace;
        clip.contentsMask = contentMask;
        VectorCopy(start, clip.start);
        VectorCopy(end, clip.end);
        clip.passEntityNum = passEntityNum;
        clip.useDObj = useDObj;
        clip.dobjTracePartState = dobjTracePartState;
        if (passEntityNum != ENTITYNUM_NONE) {
            clip.passOwnerNum = SV_GentityNum(passEntityNum)->ownerNum;
            if (clip.passOwnerNum == ENTITYNUM_NONE) {
                clip.passOwnerNum = SV_TRACE_OWNER_NONE;
            }
        } else {
            clip.passOwnerNum = SV_TRACE_OWNER_NONE;
        }

        CM_PointTraceToEntities(&clip);
        *results = clip.bestTrace;
    } else {
        cmClipMoveWork_t clip;

        clip.bestTrace = trace;
        clip.contentsMask = contentMask;
        clip.passEntityNum = passEntityNum;
        clip.capsule = capsule;
        if (passEntityNum != ENTITYNUM_NONE) {
            clip.passOwnerNum = SV_GentityNum(passEntityNum)->ownerNum;
            if (clip.passOwnerNum == ENTITYNUM_NONE) {
                clip.passOwnerNum = SV_TRACE_OWNER_NONE;
            }
        } else {
            clip.passOwnerNum = SV_TRACE_OWNER_NONE;
        }

        VectorSubtract(maxs, mins, clip.expandedHalfSize);
        VectorScale(clip.expandedHalfSize, 0.5f, clip.expandedHalfSize);
        VectorCopy(clip.expandedHalfSize, clip.maxs);
        VectorScale(clip.expandedHalfSize, -1.0f, clip.mins);
        clip.expandedHalfSize[0] += 1.0f;
        clip.expandedHalfSize[1] += 1.0f;
        clip.expandedHalfSize[2] += 1.0f;

        VectorAdd(maxs, mins, offset);
        VectorScale(offset, 0.5f, offset);
        VectorAdd(start, offset, clip.start);
        VectorAdd(end, offset, clip.end);

        CM_ClipMoveToEntities(&clip);

        if (clip.bestTrace.fraction < trace.fraction) {
            VectorSubtract(end, start, offset);
            VectorMA(start, clip.bestTrace.fraction, offset, clip.bestTrace.endpos);
        }
        *results = clip.bestTrace;
    }
}

void SV_SightTrace(int32_t *hitNum, const vec3_t start,
                   const vec3_t mins, const vec3_t maxs, const vec3_t end,
                   int32_t passEntityNum, int32_t passOwnerNum,
                   int32_t contentMask, qboolean capsule)
{
    vec3_t offset;

    if (!mins) {
        mins = vec3_origin;
    }
    if (!maxs) {
        maxs = vec3_origin;
    }

    *hitNum = CM_BoxSightTrace(*hitNum, start, end, mins, maxs, 0, contentMask, capsule);
    if (*hitNum) {
        return;
    }

    if (maxs[0] - mins[0] + maxs[1] - mins[1] + maxs[2] - mins[2] == 0) {
        cmPointSightTraceWork_t clip;

        clip.contentsMask = contentMask;
        VectorCopy(start, clip.start);
        VectorCopy(end, clip.end);
        clip.passEntityNum = passEntityNum;
        clip.passOwnerNum = passOwnerNum;
        if (passEntityNum != ENTITYNUM_NONE) {
            clip.passEntityOwnerNum = SV_GentityNum(passEntityNum)->ownerNum;
            if (clip.passEntityOwnerNum == ENTITYNUM_NONE) {
                clip.passEntityOwnerNum = SV_TRACE_OWNER_NONE;
            }
        } else {
            clip.passEntityOwnerNum = SV_TRACE_OWNER_NONE;
        }
        if (passOwnerNum != ENTITYNUM_NONE) {
            clip.passOwnerOwnerNum = SV_GentityNum(passOwnerNum)->ownerNum;
            if (clip.passOwnerOwnerNum == ENTITYNUM_NONE) {
                clip.passOwnerOwnerNum = SV_TRACE_OWNER_NONE;
            }
        } else {
            clip.passOwnerOwnerNum = SV_TRACE_OWNER_NONE;
        }

        *hitNum = CM_PointSightTraceToEntities(&clip);
    } else {
        cmClipSightTraceWork_t clip;

        clip.contentsMask = contentMask;
        clip.passEntityNum = passEntityNum;
        clip.passOwnerNum = passOwnerNum;
        clip.capsule = capsule;
        if (passEntityNum != ENTITYNUM_NONE) {
            clip.passEntityOwnerNum = SV_GentityNum(passEntityNum)->ownerNum;
            if (clip.passEntityOwnerNum == ENTITYNUM_NONE) {
                clip.passEntityOwnerNum = SV_TRACE_OWNER_NONE;
            }
        } else {
            clip.passEntityOwnerNum = SV_TRACE_OWNER_NONE;
        }
        if (passOwnerNum != ENTITYNUM_NONE) {
            clip.passOwnerOwnerNum = SV_GentityNum(passOwnerNum)->ownerNum;
            if (clip.passOwnerOwnerNum == ENTITYNUM_NONE) {
                clip.passOwnerOwnerNum = SV_TRACE_OWNER_NONE;
            }
        } else {
            clip.passOwnerOwnerNum = SV_TRACE_OWNER_NONE;
        }

        VectorSubtract(maxs, mins, clip.expandedHalfSize);
        VectorScale(clip.expandedHalfSize, 0.5f, clip.expandedHalfSize);
        VectorCopy(clip.expandedHalfSize, clip.maxs);
        VectorScale(clip.expandedHalfSize, -1.0f, clip.mins);
        clip.expandedHalfSize[0] += 1.0f;
        clip.expandedHalfSize[1] += 1.0f;
        clip.expandedHalfSize[2] += 1.0f;

        VectorAdd(maxs, mins, offset);
        VectorScale(offset, 0.5f, offset);
        VectorAdd(start, offset, clip.start);
        VectorAdd(end, offset, clip.end);

        *hitNum = CM_ClipSightTraceToEntities(&clip);
    }
}

int32_t SV_SightTraceToEntity(
    const vec3_t start, const vec3_t mins,
    const vec3_t maxs, const vec3_t end,
    int32_t entityNum, int32_t contentMask,
    qboolean capsule)
{
    sharedEntity_t *gentity;
    vec3_t traceAbsMin;
    vec3_t traceAbsMax;
    int32_t axis;
    int32_t clipHandle;
    const float *origin;
    const float *angles;
    int32_t hit;

    gentity = SV_GentityNum(entityNum);
    if ((gentity->contents & contentMask) == 0) {
        return 0;
    }

    for (axis = 0; axis < 3; ++axis) {
        /* Retail 0x0046833f: fld end; fcomp start; test 0x41 -- only an
         * ordered end > start takes this arm. */
        if (end[axis] > start[axis]) {
            traceAbsMin[axis] = start[axis] + mins[axis] - 1.0f;
            traceAbsMax[axis] = end[axis] + maxs[axis] + 1.0f;
        } else {
            traceAbsMin[axis] = end[axis] + mins[axis] - 1.0f;
            traceAbsMax[axis] = start[axis] + maxs[axis] + 1.0f;
        }
    }

    /* Retail 0x004683fc tests the entity mins against the trace maxs first. */
    if (gentity->absMin[0] > traceAbsMax[0] ||
        gentity->absMin[1] > traceAbsMax[1] ||
        gentity->absMin[2] > traceAbsMax[2] ||
        gentity->absMax[0] < traceAbsMin[0] ||
        gentity->absMax[1] < traceAbsMin[1] ||
        gentity->absMax[2] < traceAbsMin[2]) {
        return 0;
    }

    clipHandle = SV_ClipHandleForEntity(gentity);
    origin = gentity->currentOrigin;
    angles = gentity->currentAngles;
    if (!gentity->bmodel) {
        angles = vec3_origin;
    }
    hit = CM_TransformedBoxSightTrace(0, start, end, mins, maxs, clipHandle, contentMask, origin, angles, capsule);
    return hit != 0 ? SV_SIGHT_TRACE_ENTITY_HIT : 0;
}
