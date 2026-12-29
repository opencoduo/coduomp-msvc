#ifndef COLLISION_SERVER_TRACE_CALLBACKS_C_DECLS
#define COLLISION_SERVER_TRACE_CALLBACKS_C_DECLS
#include "collision_server_trace.h"

#include "collision_box_trace.h"
#include "collision_point_contents.h"
#include "collision_server_entity.h"
#include "collision_trace_bounds.h"
#include "collision_world_sector.h"
#include "animation/dobj.h"
#include "qcommon/game_module_abi_types.h"
#include "math/q_math.h"
#include "server/engine/server_game_data.h"
#include "qcommon/vm_runtime.h"

#include <stddef.h>
#include <stdint.h>

extern vm_t *sv_gameVM;

#ifndef SV_SIGHT_TRACE_ENTITY_HIT
#define SV_SIGHT_TRACE_ENTITY_HIT (-1)
#endif
#endif /* COLLISION_SERVER_TRACE_CALLBACKS_C_DECLS */

#if !defined(COLLISION_SERVER_TRACE_CALLBACKS_C_PIECE) || COLLISION_SERVER_TRACE_CALLBACKS_C_PIECE == 1
/*
 * Complete per-entity server collision callback bank shared by the Windows
 * client/listen server and Linux dedicated server:
 *
 *   CoDUOMP.exe   0x00467550..0x00467c1d
 *   coduo_lnxded  0x0809a594..0x0809afc8
 *
 * The callbacks make the same contents, ownership, collision-model, solid
 * byte, and result-replacement decisions.  The stripped Linux recovery's
 * former helper names and MatrixInverseTransformVector43 spelling were not
 * separate contracts: the canonical Mac symbol is
 * MatrixTransposeTransformVector43, whose shared implementation already
 * retains each platform's proven x87 operation graph.
 */

void SV_ClipMoveToEntity(cmClipMoveWork_t *work,
                         svEntity_t *serverEntity)
{
    const int32_t entityNum = (int32_t)(serverEntity - sv.svEntities);
    sharedEntity_t *const gentity = SV_GentityNum(entityNum);
    int32_t clipHandle;
    const float *angles;
    trace_t trace;

    if ((gentity->contents & work->contentsMask) == 0) {
        return;
    }
    if (work->passEntityNum != ENTITYNUM_NONE &&
        (entityNum == work->passEntityNum ||
         gentity->ownerNum == work->passEntityNum ||
         gentity->ownerNum == work->passOwnerNum)) {
        return;
    }

    clipHandle = SV_ClipHandleForEntity(gentity);
    angles =
        gentity->bmodel != qfalse ? gentity->currentAngles : vec3_origin;
    trace.fraction = work->bestTrace.fraction;

    CM_TransformedBoxTrace(
        &trace, work->start, work->end, work->mins, work->maxs,
        clipHandle, work->contentsMask,
        gentity->currentOrigin, angles, work->capsule);

    /* The x87 unordered case follows the replacement path. */
    if (trace.fraction >= work->bestTrace.fraction) {
        work->bestTrace.allsolid |= trace.allsolid;
        work->bestTrace.startsolid |= trace.startsolid;
        return;
    }

    trace.allsolid |= work->bestTrace.allsolid;
    trace.startsolid |= work->bestTrace.startsolid;
    trace.entityNum = (uint16_t)gentity->entityState.number;
    work->bestTrace = trace;
}

void SV_PointTraceToEntity(cmPointTraceWork_t *work,
                           svEntity_t *serverEntity)
{
    const int32_t entityNum = (int32_t)(serverEntity - sv.svEntities);
    sharedEntity_t *const gentity = SV_GentityNum(entityNum);
    trace_t trace;
    DObj *dobj;

    if ((gentity->contents & work->contentsMask) == 0) {
        return;
    }
    if (work->passEntityNum != ENTITYNUM_NONE &&
        (entityNum == work->passEntityNum ||
         gentity->ownerNum == work->passEntityNum ||
         gentity->ownerNum == work->passOwnerNum)) {
        return;
    }

    /* The array index selects the game record; its entity number supplies
     * the DObj lookup, pose request, and reported hit identity. */
    dobj = work->useDObj != qfalse ? Com_GetServerDObj(gentity->entityState.number) : NULL;

    if (dobj != NULL &&
        (gentity->svFlags & SVF_DOBJ_BOUNDS_MASK) != 0U) {
        vec3_t dobjMins;
        vec3_t dobjMaxs;
        /* Keep the bounds translation across pose calculation; read the
         * rotation after the game callback. */
        matrix43_t entityMatrix;
        vec3_t localStart;
        vec3_t localEnd;
        dobj_trace_result_t dobjTrace;

        if ((gentity->svFlags & SVF_DOBJ_USE_MODEL_BOUNDS) != 0U) {
            if (DObjHasContents(dobj, work->contentsMask) == qfalse) {
                return;
            }
            entityMatrix.origin[0] = gentity->currentOrigin[0];
            entityMatrix.origin[1] = gentity->currentOrigin[1];
            entityMatrix.origin[2] = gentity->currentOrigin[2];
            DObjGetBounds(dobj, dobjMins, dobjMaxs);
            dobjMins[0] = dobjMins[0] + entityMatrix.origin[0];
            dobjMins[1] = dobjMins[1] + entityMatrix.origin[1];
            dobjMins[2] = dobjMins[2] + entityMatrix.origin[2];
            dobjMaxs[0] = dobjMaxs[0] + entityMatrix.origin[0];
            dobjMaxs[1] = dobjMaxs[1] + entityMatrix.origin[1];
            dobjMaxs[2] = dobjMaxs[2] + entityMatrix.origin[2];
        } else {
            entityMatrix.origin[0] = gentity->currentOrigin[0];
            entityMatrix.origin[1] = gentity->currentOrigin[1];
            entityMatrix.origin[2] = gentity->currentOrigin[2];
            dobjMins[0] = sv_defaultEntityClipMins[0] + entityMatrix.origin[0];
            dobjMins[1] = sv_defaultEntityClipMins[1] + entityMatrix.origin[1];
            dobjMins[2] = sv_defaultEntityClipMins[2] + entityMatrix.origin[2];
            dobjMaxs[0] = sv_defaultEntityClipMaxs[0] + entityMatrix.origin[0];
            dobjMaxs[1] = sv_defaultEntityClipMaxs[1] + entityMatrix.origin[1];
            dobjMaxs[2] = sv_defaultEntityClipMaxs[2] + entityMatrix.origin[2];
        }

        if (CM_TraceLineSkipsBox(work->start, work->end,
                                 dobjMins, dobjMaxs,
                                 work->bestTrace.fraction) != qfalse) {
            return;
        }

        VM_Call(sv_gameVM, GAME_DOBJ_CALC_POSE, gentity->entityState.number);

        AnglesToAxis(gentity->currentAngles, entityMatrix.axis);

        MatrixTransposeTransformVector43(work->start, &entityMatrix,
                                         localStart);
        MatrixTransposeTransformVector43(work->end, &entityMatrix,
                                         localEnd);

        dobjTrace.fraction = work->bestTrace.fraction;
        if ((gentity->svFlags & SVF_DOBJ_USE_MODEL_BOUNDS) != 0U) {
            DObjGeomTraceline(dobj, localStart, localEnd,
                                work->contentsMask, &dobjTrace);
        } else {
            DObjTraceline(dobj, localStart, localEnd,
                           work->dobjTracePartState, &dobjTrace);
        }

        /* The x87 unordered case follows the replacement path. */
        if (dobjTrace.fraction >= work->bestTrace.fraction) {
            work->bestTrace.allsolid |= dobjTrace.allsolid;
            work->bestTrace.startsolid |= dobjTrace.startsolid;
            return;
        }

        trace.fraction = dobjTrace.fraction;
        trace.startsolid = dobjTrace.startsolid;
        trace.surfaceFlags = dobjTrace.surfaceFlags;
        trace.partName = dobjTrace.hitPartNameHandle;
        trace.partGroup = dobjTrace.hitPartStateIndex;
        /* Retail leaves trace.allsolid unwritten on this path and ORs the
         * stack residue below (0x004679c4). */
        MatrixTransformVector(dobjTrace.normal, entityMatrix.axis, trace.normal);
        trace.endpos[0] = (work->end[0] - work->start[0]) * trace.fraction + work->start[0];
        trace.endpos[1] = (work->end[1] - work->start[1]) * trace.fraction + work->start[1];
        trace.endpos[2] = (work->end[2] - work->start[2]) * trace.fraction + work->start[2];
    } else {
        const int32_t clipHandle = SV_ClipHandleForEntity(gentity);
        const float *const angles =
            gentity->bmodel != qfalse
                ? gentity->currentAngles
                : vec3_origin;

        trace.fraction = work->bestTrace.fraction;
        CM_TransformedBoxTrace(
            &trace, work->start, work->end, vec3_origin, vec3_origin,
            clipHandle, work->contentsMask,
            gentity->currentOrigin, angles, qfalse);

        /* The x87 unordered case follows the replacement path. */
        if (trace.fraction >= work->bestTrace.fraction) {
            work->bestTrace.allsolid |= trace.allsolid;
            work->bestTrace.startsolid |= trace.startsolid;
            return;
        }
    }

    /* On the closer-DObj path trace.allsolid is unwritten stack residue
     * (CoDUOMP.exe 0x004679c4, coduo_lnxded 0x0809ac1b..0x0809ac25); on the
     * box path it is the CM_TransformedBoxTrace result. */
    trace.allsolid |= work->bestTrace.allsolid;
    trace.startsolid |= work->bestTrace.startsolid;
    trace.entityNum = (uint16_t)gentity->entityState.number;
    trace.contents = gentity->contents;
    trace.material = NULL;
    work->bestTrace = trace;
}

int32_t SV_ClipSightTraceToEntity(cmClipSightTraceWork_t *work,
                                  svEntity_t *serverEntity)
{
    const int32_t entityNum = (int32_t)(serverEntity - sv.svEntities);
    sharedEntity_t *const gentity = SV_GentityNum(entityNum);
    int32_t clipHandle;
    const float *angles;
    int32_t hit;

    if ((gentity->contents & work->contentsMask) == 0) {
        return 0;
    }
    if (work->passEntityNum != ENTITYNUM_NONE &&
        (entityNum == work->passEntityNum ||
         gentity->ownerNum == work->passEntityNum ||
         gentity->ownerNum == work->passEntityOwnerNum)) {
        return 0;
    }
    if (work->passOwnerNum != ENTITYNUM_NONE &&
        (entityNum == work->passOwnerNum ||
         gentity->ownerNum == work->passOwnerNum ||
         gentity->ownerNum == work->passOwnerOwnerNum)) {
        return 0;
    }

    clipHandle = SV_ClipHandleForEntity(gentity);
    angles =
        gentity->bmodel != qfalse ? gentity->currentAngles : vec3_origin;
    hit = CM_TransformedBoxSightTrace(
        0, work->start, work->end, work->mins, work->maxs,
        clipHandle, work->contentsMask,
        gentity->currentOrigin, angles, work->capsule);
    if (hit)
        return SV_SIGHT_TRACE_ENTITY_HIT;
    return 0;
}

int32_t SV_PointSightTraceToEntity(cmPointSightTraceWork_t *work,
                                   svEntity_t *serverEntity)
{
    const int32_t entityNum = (int32_t)(serverEntity - sv.svEntities);
    sharedEntity_t *const gentity = SV_GentityNum(entityNum);
    int32_t clipHandle;
    const float *angles;
    int32_t hit;

    if ((gentity->contents & work->contentsMask) == 0) {
        return 0;
    }
    if (work->passEntityNum != ENTITYNUM_NONE &&
        (entityNum == work->passEntityNum ||
         gentity->ownerNum == work->passEntityNum ||
         gentity->ownerNum == work->passEntityOwnerNum)) {
        return 0;
    }
    if (work->passOwnerNum != ENTITYNUM_NONE &&
        (entityNum == work->passOwnerNum ||
         gentity->ownerNum == work->passOwnerNum ||
         gentity->ownerNum == work->passOwnerOwnerNum)) {
        return 0;
    }

    clipHandle = SV_ClipHandleForEntity(gentity);
    angles =
        gentity->bmodel != qfalse ? gentity->currentAngles : vec3_origin;
    hit = CM_TransformedBoxSightTrace(
        0, work->start, work->end, vec3_origin, vec3_origin,
        clipHandle, work->contentsMask,
        gentity->currentOrigin, angles, qfalse);
    if (hit)
        return SV_SIGHT_TRACE_ENTITY_HIT;
    return 0;
}
#endif

#if !defined(COLLISION_SERVER_TRACE_CALLBACKS_C_PIECE) || COLLISION_SERVER_TRACE_CALLBACKS_C_PIECE == 2
int32_t SV_PointContents(const vec3_t point, int32_t passEntityNum,
                         int32_t contentMask)
{
    int32_t touch[MAX_GENTITIES];
    sharedEntity_t *hit;
    int32_t i, num;
    int32_t contents, c2;
    int32_t clipHandle;

    /* get base contents from world */
    contents = CM_PointContents(point, 0);

    /* or in contents from all the other entities */
    num = CM_AreaEntities(point, point, touch, MAX_GENTITIES, contentMask);

    for (i = 0; i < num; i++) {
        if (touch[i] == passEntityNum) {
            continue;
        }
        hit = SV_GentityNum(touch[i]);
        /* might intersect, so do an exact clip */
        clipHandle = SV_ClipHandleForEntity(hit);
        c2 = CM_TransformedPointContents(point, clipHandle, hit->currentOrigin, hit->currentAngles);
        contents |= c2;
    }

    return contents & contentMask;
}
#endif
