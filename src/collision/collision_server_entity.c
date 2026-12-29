#ifndef COLLISION_SERVER_ENTITY_C_DECLS
#define COLLISION_SERVER_ENTITY_C_DECLS
#include "collision_server_entity.h"

#include "collision_box_trace.h"
#include "collision_leaf_queries.h"
#include "collision_queries.h"
#include "collision_world_sector.h"
#include "animation/dobj.h"
#include "math/q_math.h"
#include "math/vector_macros.h"
#include "server/engine/server_game_data.h"

enum {
    SV_WORLD_LINK_LEAF_COUNT = 128,
    SV_WORLD_SOLID_COMPONENT_MIN = 1,
    SV_WORLD_SOLID_COMPONENT_MAX = 255,
    SV_WORLD_SOLID_ZDOWN_SHIFT = 8,
    SV_WORLD_SOLID_ZUP_SHIFT = 16
};

#define sv_snapVectorEpsilon 0.0000010000001f
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])

void Com_DPrintf(const char *format, ...);
#endif /* COLLISION_SERVER_ENTITY_C_DECLS */

#if !defined(COLLISION_SERVER_ENTITY_C_PIECE) || COLLISION_SERVER_ENTITY_C_PIECE == 1
/*
 * Complete server-entity world-registration cluster shared by the Windows
 * client/listen server and Linux dedicated server.  The authoritative bodies
 * are CoDUOMP.exe 0x00466f50..0x00467549 and coduo_lnxded
 * 0x08099ca0..0x0809a58d.  Their state changes, bounds, leaf/cluster walks,
 * DObj selection, and world-sector calls agree.  The snap spill and integer
 * conversion result-width differences are retained at their exact sites.
 */

/*
 * CoDUOMP.exe 0x0045c860..0x0045c904 and coduo_lnxded
 * 0x0808e247..0x0808e2e8 perform the same model lookup, six bound stores,
 * bmodel/content assignments, and final relink.  Windows inlines the model
 * accessors; Linux calls them, which does not change their contract.
 */
void SV_SetBrushModel(sharedEntity_t *entity)
{
    const int32_t model = CM_InlineModel(entity->entityState.index);
    vec3_t mins;
    vec3_t maxs;

    CM_ModelBounds(model, mins, maxs);
    VectorCopy(mins, entity->mins);
    VectorCopy(maxs, entity->maxs);
    entity->bmodel = qtrue;
    entity->contents = -1;
    SV_LinkEntity(entity);
}
#endif

#if !defined(COLLISION_SERVER_ENTITY_C_PIECE) || COLLISION_SERVER_ENTITY_C_PIECE == 2
/*
 * CoDUOMP.exe 0x0045cc30..0x0045cc82 and coduo_lnxded
 * 0x0808e6dc..0x0808e758 both trace the requested box from vec3_origin to
 * itself against the entity model with all contents enabled, then return the
 * transformed trace's byte-sized startsolid result.
 */
qboolean SV_EntityContact(const vec3_t mins, const vec3_t maxs,
                          const sharedEntity_t *entity, qboolean capsule)
{
    trace_t trace;
    const int32_t clipHandle = SV_ClipHandleForEntity(entity);

    CM_TransformedBoxTraceExternal(
        &trace, vec3_origin, vec3_origin, mins, maxs, clipHandle, -1,
        entity->currentOrigin, entity->currentAngles, capsule);
    return trace.startsolid;
}
#endif

#if !defined(COLLISION_SERVER_ENTITY_C_PIECE) || COLLISION_SERVER_ENTITY_C_PIECE == 3
int32_t SV_ClipHandleForEntity(const sharedEntity_t *entity)
{
    if (entity->bmodel != qfalse) {
        return CM_InlineModel(entity->entityState.index);
    }

    if (entity->svFlags & SVF_CAPSULE) {
        return CM_TempBoxModel(entity->mins, entity->maxs, entity->contents, qtrue);
    }
    return CM_TempBoxModel(entity->mins, entity->maxs, entity->contents, qfalse);
}

void SV_UnlinkEntity(sharedEntity_t *entity)
{
    svEntity_t *const serverEntity = SV_SvEntityForGentity(entity);

    entity->linked = qfalse;
    CM_UnlinkEntity(serverEntity);
}

void SnapAngles(vec3_t vector)
{
    int32_t i;
    float rounded;
    float delta;

    /* Retail 0x00467021 keeps the rounded value and the difference on the
     * x87 stack and compares the square with a binary32 epsilon. */
    for (i = 0; i < 3; i++) {
        rounded = (float)FastRound(vector[i]);
        delta = rounded - vector[i];
        if (delta * delta < sv_snapVectorEpsilon) {
            vector[i] = rounded;
        }
    }
}

/* Source: CoDUOMP.exe 0x00467050..0x00467548 (Quake 3 shape: plain float to
 * int conversions for the solid encoding, separate epsilon expansions). */
void SV_LinkEntity(sharedEntity_t *entity)
{
    int32_t leafs[SV_WORLD_LINK_LEAF_COUNT];
    int32_t cluster;
    int32_t numLeafs;
    int32_t i, j, k;
    int32_t area;
    int32_t lastLeaf;
    float *origin;
    float *angles;
    svEntity_t *serverEntity;
    DObj *dobj;
    vec3_t mins;
    vec3_t maxs;

    serverEntity = SV_SvEntityForGentity(entity);

    if (entity->bmodel) {
        entity->entityState.solid = SOLID_BMODEL;
    } else if (entity->contents & (CONTENTS_SOLID | CONTENTS_BODY)) {
        /* assume that x/y are equal and symetric (coduo_lnxded 0x08099e70:
         * each clamp is a separate test) */
        i = entity->maxs[0];
        if (i < SV_WORLD_SOLID_COMPONENT_MIN)
            i = SV_WORLD_SOLID_COMPONENT_MIN;
        if (i > SV_WORLD_SOLID_COMPONENT_MAX)
            i = SV_WORLD_SOLID_COMPONENT_MAX;
        /* z is not symetric */
        j = 1.0f - entity->mins[2];
        if (j < SV_WORLD_SOLID_COMPONENT_MIN)
            j = SV_WORLD_SOLID_COMPONENT_MIN;
        if (j > SV_WORLD_SOLID_COMPONENT_MAX)
            j = SV_WORLD_SOLID_COMPONENT_MAX;
        /* and z maxs can be negative... */
        k = entity->maxs[2] + 32.0f;
        if (k < SV_WORLD_SOLID_COMPONENT_MIN)
            k = SV_WORLD_SOLID_COMPONENT_MIN;
        if (k > SV_WORLD_SOLID_COMPONENT_MAX)
            k = SV_WORLD_SOLID_COMPONENT_MAX;
        entity->entityState.solid = (k << SV_WORLD_SOLID_ZUP_SHIFT) | (j << SV_WORLD_SOLID_ZDOWN_SHIFT) | i;
    } else {
        entity->entityState.solid = 0;
    }

    SnapAngles(entity->currentAngles);

    /* get the position (coduo_lnxded 0x08099f6f assigns angles, then origin) */
    angles = entity->currentAngles;
    origin = entity->currentOrigin;

    if (entity->bmodel && (angles[0] || angles[1] || angles[2])) {
        /* expand for rotation (coduo_lnxded 0x0809a001: block-scoped max and i) */
        float max;
        int32_t i;

        max = RadiusFromBounds(entity->mins, entity->maxs);
        for (i = 0; i < 3; i++) {
            entity->absMin[i] = origin[i] - max;
            entity->absMax[i] = origin[i] + max;
        }
    } else {
        VectorAdd(origin, entity->mins, entity->absMin);
        VectorAdd(origin, entity->maxs, entity->absMax);
    }

    /* because movement is clipped an epsilon away from an actual edge,
     * we must fully check even when bounding boxes don't quite touch */
    entity->absMin[0] -= 1.0f;
    entity->absMin[1] -= 1.0f;
    entity->absMin[2] -= 1.0f;
    entity->absMax[0] += 1.0f;
    entity->absMax[1] += 1.0f;
    entity->absMax[2] += 1.0f;

    serverEntity->numClusters = 0;
    serverEntity->lastCluster = 0;
    serverEntity->areaNum = -1;
    serverEntity->areaNum2 = -1;

    numLeafs = CM_BoxLeafnums(entity->absMin, entity->absMax, leafs, SV_WORLD_LINK_LEAF_COUNT, &lastLeaf);
    if (!numLeafs) {
        CM_UnlinkEntity(serverEntity);
        return;
    }

    /* set areas, even from clusters that don't fit in the entity array */
    for (i = 0; i < numLeafs; i++) {
        area = CM_LeafArea(leafs[i]);
        if (area != -1) {
            /* doors may legally straggle two areas,
             * but nothing should ever need more than that */
            if (serverEntity->areaNum != -1 && serverEntity->areaNum != area) {
                if (serverEntity->areaNum2 != -1 && serverEntity->areaNum2 != area && sv.state == SS_LOADING) {
                    Com_DPrintf("Object %i touching 3 areas at %f %f %f\n", entity->entityState.number,
                                entity->absMin[0], entity->absMin[1], entity->absMin[2]);
                }
                serverEntity->areaNum2 = area;
            } else {
                serverEntity->areaNum = area;
            }
        }
    }

    /* store as many explicit clusters as we can */
    serverEntity->numClusters = 0;
    for (i = 0; i < numLeafs; i++) {
        cluster = CM_LeafCluster(leafs[i]);
        if (cluster != -1) {
            serverEntity->clusterNums[serverEntity->numClusters] = cluster;
            serverEntity->numClusters++;
            if (serverEntity->numClusters == MAX_ENT_CLUSTERS) {
                break;
            }
        }
    }

    /* store off a last cluster if we need to */
    if (i != numLeafs) {
        serverEntity->lastCluster = CM_LeafCluster(lastLeaf);
    }

    entity->linked = qtrue;

    if (!entity->contents) {
        CM_UnlinkEntity(serverEntity);
        return;
    }

    dobj = Com_GetServerDObj(entity->entityState.number);
    if (dobj && (entity->svFlags & SVF_DOBJ_BOUNDS_MASK)) {
        if (entity->svFlags & SVF_DOBJ_USE_DEFAULT_BOUNDS) {
            mins[0] = origin[0] + sv_defaultEntityClipMins[0];
            mins[1] = origin[1] + sv_defaultEntityClipMins[1];
            maxs[0] = origin[0] + sv_defaultEntityClipMaxs[0];
            maxs[1] = origin[1] + sv_defaultEntityClipMaxs[1];
        } else {
            DObjGetBounds(dobj, mins, maxs);
            mins[0] += origin[0];
            mins[1] += origin[1];
            maxs[0] += origin[0];
            maxs[1] += origin[1];
        }
        CM_LinkEntity(serverEntity, mins, maxs);
        return;
    }

    CM_LinkEntity(serverEntity, entity->absMin, entity->absMax);
}
#endif
