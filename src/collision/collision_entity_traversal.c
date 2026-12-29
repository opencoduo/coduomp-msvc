#include "collision_entity_traversal.h"

#include "collision_server_trace.h"
#include "collision_map_load.h"

/*
 * Complete dynamic-entity world-sector traversal cluster shared by the
 * Windows client/listen server and Linux dedicated server.  The exact original
 * names come from the Mac engine symbols; the stripped Linux recovery's
 * SV_TraceEntities, SV_SweptSightTraceEntities, SV_SightTraceEntities, and
 * SV_PointSightTraceEntities names described the same four CM-owned walks.
 *
 * Linux authoritative bodies:
 *   CM_ClipMoveToEntities_r          0x0805e8e5..0x0805ec44
 *   CM_ClipMoveToEntities            0x0805ec45..0x0805ec85
 *   CM_ClipSightTraceToEntities_r    0x0805ec86..0x0805f044
 *   CM_ClipSightTraceToEntities      0x0805f045..0x0805f086
 *   CM_PointTraceToEntities_r        0x0805f087..0x0805f2bd
 *   CM_PointTraceToEntities          0x0805f2be..0x0805f2fb
 *   CM_PointSightTraceToEntities_r   0x0805f2fc..0x0805f58b
 *   CM_PointSightTraceToEntities     0x0805f58c..0x0805f5cd
 *
 * Both platforms agree on masks, child selection, traversal order, linked
 * entity order, early exits, and callback contracts.  Separate whole-platform
 * bodies retain the observed x87 spill points: the optimized Windows bodies
 * keep selected split values live at PC=53, while Linux stores the corresponding
 * intermediates as binary32 under its PC=64 process policy.
 */

/* Source: CoDUOMP.exe 0x0042b0d0..0x0042b32e.
 * Name: exact same-module Mac symbol CM_ClipMoveToEntities_r. The swept
 * bounds expand each sector plane by expandedHalfSize before recursion;
 * linked dynamic entities in every visited sector are then clipped. */
void CM_ClipMoveToEntities_r(
    cmClipMoveWork_t *work,
    worldSector_t *sector,
    float startFraction, float endFraction,
    const vec3_t start, const vec3_t end)
{
    float t1, t2, offset;
    float frac, frac2;
    float idist;
    float fractionSpan;
    vec3_t mid;
    int32_t side;
    svEntity_t *serverEntity;

    /* Equality stops the walk, while an unordered comparison continues. */
    if (work->bestTrace.fraction <= startFraction) {
        return;
    }
    if (!(work->contentsMask & sector->entityContentsMask)) {
        return;
    }

    t1 = start[sector->axis] - sector->dist;
    t2 = end[sector->axis] - sector->dist;
    offset = work->expandedHalfSize[sector->axis];

    if (t1 >= offset && t2 >= offset) {
        CM_ClipMoveToEntities_r(work, sector->children[0], startFraction, endFraction, start, end);
    } else if (t1 <= -offset && t2 <= -offset) {
        CM_ClipMoveToEntities_r(work, sector->children[1], startFraction, endFraction, start, end);
    } else {
        if (t1 < t2) {
            idist = 1.0f / (t1 - t2);
            side = 1;
            frac2 = (t1 + offset) * idist;
            frac = (t1 - offset) * idist;
        } else if (t1 > t2) {
            idist = 1.0f / (t1 - t2);
            side = 0;
            frac2 = (t1 - offset) * idist;
            frac = (t1 + offset) * idist;
        } else {
            side = 0;
            frac = 1;
            frac2 = 0;
        }

        if (frac > 1) {
            frac = 1;
        }

        mid[0] = start[0] + (end[0] - start[0]) * frac;
        mid[1] = start[1] + (end[1] - start[1]) * frac;
        mid[2] = start[2] + (end[2] - start[2]) * frac;

        fractionSpan = endFraction - startFraction;
        CM_ClipMoveToEntities_r(work, sector->children[side], startFraction, startFraction + fractionSpan * frac,
                                start, mid);

        if (frac2 < 0) {
            frac2 = 0;
        }

        mid[0] = start[0] + (end[0] - start[0]) * frac2;
        mid[1] = start[1] + (end[1] - start[1]) * frac2;
        mid[2] = start[2] + (end[2] - start[2]) * frac2;

        CM_ClipMoveToEntities_r(work, sector->children[1 - side], startFraction + fractionSpan * frac2, endFraction,
                                mid, end);
    }

    for (serverEntity = sector->entityLinkHead; serverEntity; serverEntity = serverEntity->nextInWorldSector) {
        SV_ClipMoveToEntity(work, serverEntity);
    }
}

/* Source: CoDUOMP.exe 0x0042b330..0x0042b34c.
 * Name: exact same-module Mac symbol CM_ClipMoveToEntities. The recursive
 * end-fraction bound is the current best world-trace fraction, not 1.0. */
void CM_ClipMoveToEntities(cmClipMoveWork_t *work)
{
    CM_ClipMoveToEntities_r(
        work, &cm.worldSectorRoot,
        0.0f, work->bestTrace.fraction,
        work->start, work->end);
}

/* Source: CoDUOMP.exe 0x0042b350..0x0042b5b5.
 * Name: exact same-module Mac symbol CM_ClipSightTraceToEntities_r. This is
 * the swept sight-query counterpart of CM_ClipMoveToEntities_r and returns
 * immediately when either a child sector or linked entity reports a hit. */
int32_t CM_ClipSightTraceToEntities_r(
    cmClipSightTraceWork_t *work,
    worldSector_t *sector,
    float startFraction, float endFraction,
    const vec3_t start, const vec3_t end)
{
    float t1, t2, offset;
    float frac, frac2;
    float idist;
    float fractionSpan;
    vec3_t mid;
    int32_t side;
    int32_t hit;
    svEntity_t *serverEntity;

    if (!(work->contentsMask & sector->entityContentsMask)) {
        return 0;
    }

    t1 = start[sector->axis] - sector->dist;
    t2 = end[sector->axis] - sector->dist;
    offset = work->expandedHalfSize[sector->axis];

    if (t1 >= offset && t2 >= offset) {
        hit = CM_ClipSightTraceToEntities_r(work, sector->children[0], startFraction, endFraction, start, end);
        if (hit) {
            return hit;
        }
    } else if (t1 <= -offset && t2 <= -offset) {
        hit = CM_ClipSightTraceToEntities_r(work, sector->children[1], startFraction, endFraction, start, end);
        if (hit) {
            return hit;
        }
    } else {
        if (t1 < t2) {
            idist = 1.0f / (t1 - t2);
            side = 1;
            frac2 = (t1 + offset) * idist;
            frac = (t1 - offset) * idist;
        } else if (t1 > t2) {
            idist = 1.0f / (t1 - t2);
            side = 0;
            frac2 = (t1 - offset) * idist;
            frac = (t1 + offset) * idist;
        } else {
            side = 0;
            frac = 1;
            frac2 = 0;
        }

        if (frac > 1) {
            frac = 1;
        }

        mid[0] = start[0] + (end[0] - start[0]) * frac;
        mid[1] = start[1] + (end[1] - start[1]) * frac;
        mid[2] = start[2] + (end[2] - start[2]) * frac;

        fractionSpan = endFraction - startFraction;
        hit = CM_ClipSightTraceToEntities_r(work, sector->children[side], startFraction,
                                            startFraction + fractionSpan * frac, start, mid);
        if (hit) {
            return hit;
        }

        if (frac2 < 0) {
            frac2 = 0;
        }

        mid[0] = start[0] + (end[0] - start[0]) * frac2;
        mid[1] = start[1] + (end[1] - start[1]) * frac2;
        mid[2] = start[2] + (end[2] - start[2]) * frac2;

        hit = CM_ClipSightTraceToEntities_r(work, sector->children[1 - side], startFraction + fractionSpan * frac2,
                                            endFraction, mid, end);
        if (hit) {
            return hit;
        }
    }

    for (serverEntity = sector->entityLinkHead; serverEntity; serverEntity = serverEntity->nextInWorldSector) {
        hit = SV_ClipSightTraceToEntity(work, serverEntity);
        if (hit) {
            return hit;
        }
    }

    return 0;
}

/* Source: CoDUOMP.exe 0x0042b5c0..0x0042b5dd.
 * Name: exact same-module Mac symbol CM_ClipSightTraceToEntities. */
int32_t CM_ClipSightTraceToEntities(cmClipSightTraceWork_t *work)
{
    return CM_ClipSightTraceToEntities_r(
        work, &cm.worldSectorRoot,
        0.0f, 1.0f, work->start, work->end);
}

/* Source: CoDUOMP.exe 0x0042b5e0..0x0042b767.
 * Name: exact same-module Mac symbol CM_PointTraceToEntities_r. Point traces
 * split directly on the sector plane and retain the best-fraction pruning
 * used by the swept move walker. */
void CM_PointTraceToEntities_r(
    cmPointTraceWork_t *work,
    worldSector_t *sector,
    float startFraction, float endFraction,
    const vec3_t start, const vec3_t end)
{
    float startDistance;
    float endDistance;
    svEntity_t *serverEntity;

    /* Equality stops the walk, while an unordered comparison continues. */
    if (work->bestTrace.fraction <= startFraction ||
        (work->contentsMask &
         sector->entityContentsMask) == 0) {
        return;
    }

    startDistance = start[sector->axis] - sector->dist;
    endDistance = end[sector->axis] - sector->dist;

    if (startDistance >= 0 &&
        endDistance >= 0) {
        CM_PointTraceToEntities_r(
            work, sector->children[0],
            startFraction, endFraction,
            start, end);
    } else if (startDistance <= 0 &&
               endDistance <= 0) {
        CM_PointTraceToEntities_r(
            work, sector->children[1],
            startFraction, endFraction,
            start, end);
    } else {
        float splitFraction;
        float middleFraction;
        vec3_t middle;
        int32_t side;

        splitFraction = startDistance / (startDistance - endDistance);
        middleFraction = startFraction + (endFraction - startFraction) * splitFraction;
        middle[0] = start[0] + (end[0] - start[0]) * splitFraction;
        middle[1] = start[1] + (end[1] - start[1]) * splitFraction;
        middle[2] = start[2] + (end[2] - start[2]) * splitFraction;
        side = startDistance < 0 ? 1 : 0;

        CM_PointTraceToEntities_r(
            work, sector->children[side],
            startFraction, middleFraction,
            start, middle);
        CM_PointTraceToEntities_r(
            work, sector->children[1 - side],
            middleFraction, endFraction,
            middle, end);
    }

    for (serverEntity =
             sector->entityLinkHead;
         serverEntity != NULL;
         serverEntity =
             serverEntity->nextInWorldSector) {
        SV_PointTraceToEntity(work, serverEntity);
    }
}

/* Source: CoDUOMP.exe 0x0042b770..0x0042b789.
 * Name: exact same-module Mac symbol CM_PointTraceToEntities. Like the swept
 * wrapper, the recursion bound is the current best trace fraction. */
void CM_PointTraceToEntities(cmPointTraceWork_t *work)
{
    CM_PointTraceToEntities_r(
        work, &cm.worldSectorRoot,
        0.0f, work->bestTrace.fraction,
        work->start, work->end);
}

/* Source: CoDUOMP.exe 0x0042b790..0x0042b902.
 * Name: exact same-module Mac symbol CM_PointSightTraceToEntities_r. The
 * first nonzero child or linked-entity result terminates the point sight
 * query. */
int32_t CM_PointSightTraceToEntities_r(
    cmPointSightTraceWork_t *work,
    worldSector_t *sector,
    float startFraction, float endFraction,
    const vec3_t start, const vec3_t end)
{
    float startDistance;
    float endDistance;
    int32_t hit;
    svEntity_t *serverEntity;

    if ((sector->entityContentsMask &
         work->contentsMask) == 0) {
        return 0;
    }

    startDistance = start[sector->axis] - sector->dist;
    endDistance = end[sector->axis] - sector->dist;

    if (startDistance >= 0 &&
        endDistance >= 0) {
        hit = CM_PointSightTraceToEntities_r(
            work, sector->children[0],
            startFraction, endFraction,
            start, end);
        if (hit != 0)
            return hit;
    } else if (startDistance <= 0 &&
               endDistance <= 0) {
        hit = CM_PointSightTraceToEntities_r(
            work, sector->children[1],
            startFraction, endFraction,
            start, end);
        if (hit != 0)
            return hit;
    } else {
        float splitFraction;
        float middleFraction;
        vec3_t middle;
        int32_t side;

        splitFraction = startDistance / (startDistance - endDistance);
        middleFraction = startFraction + (endFraction - startFraction) * splitFraction;
        middle[0] = start[0] + (end[0] - start[0]) * splitFraction;
        middle[1] = start[1] + (end[1] - start[1]) * splitFraction;
        middle[2] = start[2] + (end[2] - start[2]) * splitFraction;
        side = startDistance < 0 ? 1 : 0;

        hit = CM_PointSightTraceToEntities_r(
            work, sector->children[side],
            startFraction, middleFraction,
            start, middle);
        if (hit != 0)
            return hit;

        hit = CM_PointSightTraceToEntities_r(
            work, sector->children[1 - side],
            middleFraction, endFraction,
            middle, end);
        if (hit != 0)
            return hit;
    }

    for (serverEntity =
             sector->entityLinkHead;
         serverEntity != NULL;
         serverEntity =
             serverEntity->nextInWorldSector) {
        hit = SV_PointSightTraceToEntity(
            work, serverEntity);
        if (hit != 0)
            return hit;
    }

    return 0;
}

/* Source: CoDUOMP.exe 0x0042b910..0x0042b92a.
 * Name: exact same-module Mac symbol CM_PointSightTraceToEntities. */
int32_t CM_PointSightTraceToEntities(cmPointSightTraceWork_t *work)
{
    return CM_PointSightTraceToEntities_r(
        work, &cm.worldSectorRoot,
        0.0f, 1.0f, work->start, work->end);
}
