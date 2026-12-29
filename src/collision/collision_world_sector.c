#ifndef COLLISION_WORLD_SECTOR_C_DECLS
#define COLLISION_WORLD_SECTOR_C_DECLS
#include "collision_world_sector.h"

#include "collision_queries.h"
#include "server/engine/server_game_data.h"
#include "animation/xmodel.h"

#include <stddef.h>
#include "collision_map_load.h"

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])

enum {
    CM_WORLD_SECTOR_MIN_SPLIT_SIZE = 512,
    CM_BIG_STATIC_MODEL_MIN_HORIZONTAL_EXTENT = 32,
    CM_BIG_STATIC_MODEL_MIN_VERTICAL_EXTENT = 64
};

void Com_DPrintf(const char *format, ...);
#endif /* COLLISION_WORLD_SECTOR_C_DECLS */

#if !defined(COLLISION_WORLD_SECTOR_C_PIECE) || COLLISION_WORLD_SECTOR_C_PIECE == 1
/*
 * Complete world-sector allocation, static-model linking, and area-query
 * cluster shared by the Windows client/listen server and Linux dedicated
 * server.  The authoritative bodies are:
 *
 *   CoDUOMP.exe    0x0042a500..0x0042a748,
 *                  0x0042a750..0x0042a924,
 *                  0x0042a930..0x0042aa9a,
 *                  0x0042aaa0..0x0042ad2c
 *   coduo_lnxded   0x0805d808..0x0805db32,
 *                  0x0805db34..0x0805e020,
 *                  0x0805e02b..0x0805e386
 *
 * Pointer-bearing links have the same i386 layouts and use ordinary native
 * pointers in the maintained 64-bit source.  The three narrow behavior choices
 * below retain the only result-affecting platform differences in this cluster.
 */

worldSector_t *CM_AllocWorldSector(const vec2_t mins, const vec2_t maxs)
{
    worldSector_t *sector;
    float size[2];
    int32_t axis;

    sector = cm.freeWorldSectors;
    if (!sector)
        return NULL;

    size[0] = maxs[0] - mins[0];
    size[1] = maxs[1] - mins[1];
    axis = size[0] <= size[1];
    if (size[axis] <= CM_WORLD_SECTOR_MIN_SPLIT_SIZE)
        return NULL;

    cm.freeWorldSectors = sector->parent;
    sector->axis = axis;
    sector->dist = (mins[axis] + maxs[axis]) * 0.5f;
    sector->children[0] = &cm.nullWorldSector;
    sector->children[1] = &cm.nullWorldSector;
    return sector;
}

void CM_ClearWorld(void)
{
    int32_t sectorIndex;
    int32_t h;
    vec3_t size;

    h = CM_InlineModel(CM_WORLD_MODEL);
    CM_ModelBounds(h, cm.worldMins, cm.worldMaxs);

    /* Retail compares the scaled pool offset unsigned (JB at 0x0042a5f4). */
    cm.freeWorldSectors = &cm.worldSectors[0];
    for (sectorIndex = 0; sectorIndex < sizeof(cm.worldSectors) / sizeof(cm.worldSectors[0]) - 1; sectorIndex++)
        cm.worldSectors[sectorIndex].parent = &cm.worldSectors[sectorIndex + 1];
    cm.worldSectors[SERVER_WORLD_SECTOR_POOL_COUNT - 1].parent = NULL;

    /* Retail 0x0042a61a..0x0042a623 tests size[0] <= size[1] (JP to the
     * axis-0 store), so unordered extents select axis 0. */
    VectorSubtract(cm.worldMaxs, cm.worldMins, size);
    if (size[0] <= size[1])
        cm.worldSectorRoot.axis = 1;
    else
        cm.worldSectorRoot.axis = 0;
    cm.worldSectorRoot.dist =
        (cm.worldMins[cm.worldSectorRoot.axis] + cm.worldMaxs[cm.worldSectorRoot.axis]) * 0.5f;
    cm.worldSectorRoot.children[0] = &cm.nullWorldSector;
    cm.worldSectorRoot.children[1] = &cm.nullWorldSector;
}

/* CoDUOMP.exe 0x0042a660; coduo_lnxded 0x0805d9df. */
void CM_UnlinkEntity(svEntity_t *serverEntity)
{
    worldSector_t *sector = serverEntity->worldSector;

    if (sector == NULL) {
        return;
    }

    serverEntity->worldSector = NULL;
    if (sector->entityLinkHead == serverEntity) {
        sector->entityLinkHead = serverEntity->nextInWorldSector;
    } else {
        svEntity_t *previous = sector->entityLinkHead;
        while (previous->nextInWorldSector != serverEntity) {
            previous = previous->nextInWorldSector;
        }
        previous->nextInWorldSector = serverEntity->nextInWorldSector;
    }

    while (sector->entityLinkHead == NULL &&
           sector->staticModelLinkHead == NULL &&
           sector->children[0] == &cm.nullWorldSector &&
           sector->children[1] == &cm.nullWorldSector) {
        worldSector_t *const parent = sector->parent;

        sector->entityContentsMask = 0;
        if (parent == NULL) {
            break;
        }

        sector->parent = cm.freeWorldSectors;
        cm.freeWorldSectors = sector;

        if (parent->children[0] == sector) {
            parent->children[0] = &cm.nullWorldSector;
        } else {
            parent->children[1] = &cm.nullWorldSector;
        }
        sector = parent;
    }

    for (; sector != NULL; sector = sector->parent) {
        int32_t contentsMask =
            sector->children[0]->entityContentsMask |
            sector->children[1]->entityContentsMask;
        svEntity_t *scan;

        for (scan = sector->entityLinkHead;
             scan != NULL;
             scan = scan->nextInWorldSector) {
            contentsMask |= SV_GEntityForSvEntity(scan)->contents;
        }

        sector->entityContentsMask = contentsMask;
    }
}

void CM_SortNode(worldSector_t *sector, const vec2_t sectorMins, const vec2_t sectorMaxs)
{
    const int32_t axis = sector->axis;
    const float distance = sector->dist;
    svEntity_t *previousEntity = NULL;
    svEntity_t *entity = sector->entityLinkHead;
    worldSectorAreaLink_t *previousArea;
    worldSectorAreaLink_t *area;

    while (entity != NULL) {
        worldSector_t *child;
        svEntity_t *next;

        if (entity->linkMins[axis] > distance) {
            child = sector->children[0];
            if (child == &cm.nullWorldSector) {
                child = CM_AllocWorldSector(sectorMins, sectorMaxs);
                if (child == NULL) {
                    return;
                }
                sector->children[0] = child;
                child->parent = sector;
            }
        } else if (entity->linkMaxs[axis] < distance) {
            child = sector->children[1];
            if (child == &cm.nullWorldSector) {
                child = CM_AllocWorldSector(sectorMins, sectorMaxs);
                if (child == NULL) {
                    return;
                }
                sector->children[1] = child;
                child->parent = sector;
            }
        } else {
            previousEntity = entity;
            entity = entity->nextInWorldSector;
            continue;
        }

        next = entity->nextInWorldSector;
        entity->worldSector = child;
        entity->nextInWorldSector = child->entityLinkHead;
        child->entityLinkHead = entity;
        child->entityContentsMask |=
            SV_GEntityForSvEntity(entity)->contents;

        if (previousEntity == NULL) {
            sector->entityLinkHead = next;
        } else {
            previousEntity->nextInWorldSector = next;
        }
        entity = next;
    }

    previousArea = NULL;
    area = sector->staticModelLinkHead;

    while (area != NULL) {
        worldSector_t *child;
        worldSectorAreaLink_t *next;

        if (area->linkMins[axis] > distance) {
            child = sector->children[0];
            if (child == &cm.nullWorldSector) {
                child = CM_AllocWorldSector(sectorMins, sectorMaxs);
                if (child == NULL) {
                    return;
                }
                sector->children[0] = child;
                child->parent = sector;
            }
        } else if (area->linkMaxs[axis] < distance) {
            child = sector->children[1];
            if (child == &cm.nullWorldSector) {
                child = CM_AllocWorldSector(sectorMins, sectorMaxs);
                if (child == NULL) {
                    return;
                }
                sector->children[1] = child;
                child->parent = sector;
            }
        } else {
            previousArea = area;
            area = area->nextInWorldSector;
            continue;
        }

        next = area->nextInWorldSector;
        area->nextInWorldSector = child->staticModelLinkHead;
        child->staticModelLinkHead = area;

        child->staticModelContentsMask |= XModelGetContents(area->model);
        if (area->sightTraceEligible)
            child->sightTraceStaticModelContentsMask |= XModelGetContents(area->model);

        if (previousArea == NULL) {
            sector->staticModelLinkHead = next;
        } else {
            previousArea->nextInWorldSector = next;
        }
        area = next;
    }
}

/* CoDUOMP.exe 0x0042a930; coduo_lnxded 0x0805de1a. */
void CM_LinkEntity(svEntity_t *serverEntity, const vec2_t mins, const vec2_t maxs)
{
    const int32_t contentsMask =
        SV_GEntityForSvEntity(serverEntity)->contents;
    vec2_t sectorMins;
    vec2_t sectorMaxs;
    worldSector_t *sector;
    int32_t axis;
    float distance;

    for (;;) {
        sectorMins[0] = cm.worldMins[0];
        sectorMins[1] = cm.worldMins[1];
        sectorMaxs[0] = cm.worldMaxs[0];
        sectorMaxs[1] = cm.worldMaxs[1];
        sector = &cm.worldSectorRoot;

        for (;;) {
            sector->entityContentsMask |= contentsMask;
            axis = sector->axis;
            distance = sector->dist;

            if (mins[axis] > distance) {
                sectorMins[axis] = distance;
                if (sector->children[0] == &cm.nullWorldSector)
                    break;
                sector = sector->children[0];
            } else if (distance > maxs[axis]) {
                sectorMaxs[axis] = distance;
                if (sector->children[1] == &cm.nullWorldSector)
                    break;
                sector = sector->children[1];
            } else {
                /* Both x87 originals send unordered comparisons here. */
                if (sector == serverEntity->worldSector && !(~contentsMask & serverEntity->contentsMask)) {
                    serverEntity->contentsMask = contentsMask;
                    serverEntity->linkMins[0] = mins[0];
                    serverEntity->linkMins[1] = mins[1];
                    serverEntity->linkMaxs[0] = maxs[0];
                    serverEntity->linkMaxs[1] = maxs[1];
                    return;
                }
                break;
            }
        }

        if (!serverEntity->worldSector)
            break;
        if (sector == serverEntity->worldSector && !(~contentsMask & serverEntity->contentsMask))
            goto update;
        CM_UnlinkEntity(serverEntity);
    }

    serverEntity->worldSector = sector;
    serverEntity->nextInWorldSector = sector->entityLinkHead;
    sector->entityLinkHead = serverEntity;

update:
    serverEntity->contentsMask = contentsMask;
    serverEntity->linkMins[0] = mins[0];
    serverEntity->linkMins[1] = mins[1];
    serverEntity->linkMaxs[0] = maxs[0];
    serverEntity->linkMaxs[1] = maxs[1];
    CM_SortNode(sector, sectorMins, sectorMaxs);
}

void CM_LinkStaticModel(worldSectorAreaLink_t *areaLink)
{
    int32_t contentsMask;
    vec2_t sectorMins;
    vec2_t sectorMaxs;
    worldSector_t *sector;
    areaLink->sightTraceEligible =
        CM_IsBigStaticModel(areaLink->linkMins, areaLink->linkMaxs);
    contentsMask = XModelGetContents(areaLink->model);
    sectorMins[0] = cm.worldMins[0];
    sectorMins[1] = cm.worldMins[1];
    sectorMaxs[0] = cm.worldMaxs[0];
    sectorMaxs[1] = cm.worldMaxs[1];
    sector = &cm.worldSectorRoot;

    for (;;) {
        int32_t axis;
        float distance;

        sector->staticModelContentsMask |= contentsMask;
        if (areaLink->sightTraceEligible != qfalse) {
            sector->sightTraceStaticModelContentsMask |= contentsMask;
        }

        axis = sector->axis;
        distance = sector->dist;

        if (areaLink->linkMins[axis] > distance) {
            sectorMins[axis] = distance;
            if (sector->children[0] == &cm.nullWorldSector) {
                break;
            }
            sector = sector->children[0];
            continue;
        }

        if (!(distance > areaLink->linkMaxs[axis])) {
            break;
        }

        sectorMaxs[axis] = distance;
        if (sector->children[1] == &cm.nullWorldSector) {
            break;
        }
        sector = sector->children[1];
    }

    areaLink->nextInWorldSector = sector->staticModelLinkHead;
    sector->staticModelLinkHead = areaLink;
    CM_SortNode(sector, sectorMins, sectorMaxs);
}

void CM_AreaEntities_r(worldSector_t *sector, cmAreaEntitiesWork_t *work)
{
    svEntity_t *serverEntity;
    if ((work->contentsMask & sector->entityContentsMask) == 0) {
        return;
    }

    for (serverEntity = sector->entityLinkHead;
         serverEntity != NULL;
         serverEntity = serverEntity->nextInWorldSector) {
        const sharedEntity_t *const entity =
            SV_GEntityForSvEntity(serverEntity);

        if ((work->contentsMask & entity->contents) == 0) {
            continue;
        }

        /* Both originals reject only ordered separation.  NaN bounds remain
         * eligible, matching the x87 unordered branch paths. */
        if (entity->absMin[0] > work->maxs[0] ||
            entity->absMax[0] < work->mins[0] ||
            entity->absMin[1] > work->maxs[1] ||
            entity->absMax[1] < work->mins[1] ||
            entity->absMin[2] > work->maxs[2] ||
            entity->absMax[2] < work->mins[2]) {
            continue;
        }

        if (work->count == work->maxCount) {
            Com_DPrintf("CM_AreaEntities: MAXCOUNT\n");
            return;
        }

        work->entityList[work->count] =
            (int32_t)(serverEntity - sv.svEntities);
        ++work->count;
    }

    /* recurse down both sides */
    if (work->maxs[sector->axis] > sector->dist)
        CM_AreaEntities_r(sector->children[0], work);
    if (work->mins[sector->axis] < sector->dist)
        CM_AreaEntities_r(sector->children[1], work);
}

int32_t CM_AreaEntities(const vec3_t mins, const vec3_t maxs,
                        int32_t *entityList, int32_t maxEntityCount,
                        int32_t contentsMask)
{
    cmAreaEntitiesWork_t work;

    work.mins = mins;
    work.maxs = maxs;
    work.entityList = entityList;
    work.count = 0;
    work.maxCount = maxEntityCount;
    work.contentsMask = contentsMask;

    CM_AreaEntities_r(&cm.worldSectorRoot, &work);
    return work.count;
}
#endif

#if !defined(COLLISION_WORLD_SECTOR_C_PIECE) || COLLISION_WORLD_SECTOR_C_PIECE == 2
qboolean CM_IsBigStaticModel(const vec3_t mins, const vec3_t maxs)
{
    /* CoDUOMP.exe 0x004c57b0 and the inlined copy at 0x0042aaa0 test Z,
     * Y, then X.  Unordered extents follow the large-model path. */
    if (maxs[2] - mins[2] < CM_BIG_STATIC_MODEL_MIN_VERTICAL_EXTENT)
        return qfalse;
    if (maxs[1] - mins[1] < CM_BIG_STATIC_MODEL_MIN_HORIZONTAL_EXTENT)
        return qfalse;
    if (maxs[0] - mins[0] < CM_BIG_STATIC_MODEL_MIN_HORIZONTAL_EXTENT)
        return qfalse;
    return qtrue;
}
#endif
