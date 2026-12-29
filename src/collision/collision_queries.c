#ifndef COLLISION_QUERIES_C_DECLS
#define COLLISION_QUERIES_C_DECLS
#include "collision_queries.h"

#include "qcommon/q_shared_types.h"

#include <stddef.h>
#include <stdint.h>
#include "collision_map_load.h"
#include "math/vector_macros.h"


void Com_Error(errorParm_t code, const char *format, ...);
#endif /* COLLISION_QUERIES_C_DECLS */

#if !defined(COLLISION_QUERIES_C_PIECE) || COLLISION_QUERIES_C_PIECE == 1
/*
 * Collision-model and public query core shared by the Windows client/listen
 * server and Linux dedicated server.  The retained model-handle blocks are
 * CoDUOMP.exe 0x0041d7e0..0x0041da7e and coduo_lnxded
 * 0x0804bc58..0x0804c018.  The short metadata accessors agree directly after
 * relocation and ABI scheduling are removed.  Supporting Mac symbols provide
 * the canonical CM_ClipHandleToModel, CM_InlineModel, CM_NumInlineModels,
 * CM_EntityString, CM_LeafCluster, CM_LeafArea, CM_InitBoxHull,
 * CM_TempBoxModel, CM_TempBoxModelContents, CM_ModelBounds, and
 * CM_SignbitsForNormal names.
 */

const collisionModel_t *CM_ClipHandleToModel(int32_t handle)
{
    if (handle < 0) {
        Com_Error(ERR_DROP,
                  "\x15" "CM_ClipHandleToModel: bad handle %i", handle);
    }

    if (handle < cm.numSubModels) {
        return &cm.cmodels[handle];
    }

    if (handle == CM_TEMP_BOX_MODEL_HANDLE ||
        handle == CM_TEMP_CAPSULE_MODEL_HANDLE) {
        return &cm.box_model;
    }

    if (handle < CM_MAX_CLIP_HANDLE) {
        Com_Error(ERR_DROP,
                  "\x15"
                  "CM_ClipHandleToModel: bad handle %i < %i < %i",
                  cm.numSubModels, handle, CM_MAX_CLIP_HANDLE);
    }

    Com_Error(ERR_DROP,
              "\x15" "CM_ClipHandleToModel: bad handle %i",
              handle + CM_MAX_CLIP_HANDLE);
    return NULL;
}

int32_t CM_InlineModel(int32_t modelNum)
{
    if (modelNum < 0 || modelNum >= cm.numSubModels) {
        Com_Error(ERR_DROP, "\x15" "CM_InlineModel: bad number");
    }
    return modelNum;
}

int32_t CM_NumClusters(void)
{
    return cm.numClusters;
}

int32_t CM_NumInlineModels(void)
{
    return cm.numSubModels;
}

char *CM_EntityString(void)
{
    return cm.entityString;
}

int32_t CM_LeafCluster(int32_t leafNum)
{
    return cm.leafs[leafNum].cluster;
}

int32_t CM_LeafArea(int32_t leafNum)
{
    return cm.leafs[leafNum].area;
}

void CM_InitBoxHull(void)
{
    cm.box_brush = &cm.brushes[cm.numBrushes];
    cm.box_brush->nonAxialSideCount = 0;
    cm.box_brush->nonAxialSides = NULL;
    cm.box_brush->contents = -1;
    cm.box_brush->axialMaterialIndices[0] = -1;
    cm.box_brush->axialMaterialIndices[1] = -1;
    cm.box_brush->axialMaterialIndices[2] = -1;
    cm.box_brush->axialMaterialIndices[3] = -1;
    cm.box_brush->axialMaterialIndices[4] = -1;
    cm.box_brush->axialMaterialIndices[5] = -1;

    cm.box_model.leaf.numLeafBrushes = 1;
    cm.box_model.leaf.firstLeafBrush = cm.numLeafBrushes;
    cm.leafbrushes[cm.numLeafBrushes] = cm.numBrushes;
}

int32_t CM_TempBoxModel(const vec3_t mins, const vec3_t maxs,
                        int32_t contents, qboolean capsule)
{
    VectorCopy(mins, cm.box_model.mins);
    VectorCopy(maxs, cm.box_model.maxs);
    VectorCopy(mins, cm.box_brush->mins);
    VectorCopy(maxs, cm.box_brush->maxs);
    cm.box_brush->contents = contents;
    return capsule != qfalse
               ? CM_TEMP_CAPSULE_MODEL_HANDLE
               : CM_TEMP_BOX_MODEL_HANDLE;
}

int32_t CM_TempBoxModelContents(void)
{
    return cm.box_brush->contents;
}

void CM_ModelBounds(int32_t modelHandle, vec3_t mins, vec3_t maxs)
{
    const collisionModel_t *cmod;

    cmod = CM_ClipHandleToModel(modelHandle);
    VectorCopy(cmod->mins, mins);
    VectorCopy(cmod->maxs, maxs);
}
#endif

#if !defined(COLLISION_QUERIES_C_PIECE) || COLLISION_QUERIES_C_PIECE == 2
uint32_t CM_SignbitsForNormal(const vec3_t normal)
{
    uint32_t signbits = 0;
    int32_t axis;
    for (axis = 0; axis < 3; ++axis) {
        if (normal[axis] < 0.0f) {
            signbits |= UINT32_C(1) << axis;
        }
    }
    return signbits;
}
#endif

#if !defined(COLLISION_QUERIES_C_PIECE) || COLLISION_QUERIES_C_PIECE == 3
/*
 * CoDUOMP.exe 0x004256a0 compares the live x87 subtract/dot result.  The Linux
 * body at 0x08057184 stores that value to binary32 at 0x080571d0/0x08057205
 * and reloads it before the branch.  Keep this genuine result-affecting split
 * at the whole-function boundary.
 */
int32_t CM_PointLeafnum_r(const vec3_t point, int32_t nodeNum)
{
    const collisionNode_t *node;
    const cplane_t *plane;
    float distance;

    while (nodeNum >= 0) {
        node = &cm.nodes[nodeNum];
        plane = node->plane;
        if (plane->type < 3)
            distance = point[plane->type] - plane->dist;
        else
            distance = (plane->normal[2] * point[2] + plane->normal[1] * point[1]) + plane->normal[0] * point[0] -
                       plane->dist;
        if (distance < 0)
            nodeNum = node->children[1];
        else
            nodeNum = node->children[0];
    }
    return -1 - nodeNum;
}

int32_t CM_PointLeafnum(const vec3_t point)
{
    return CM_PointLeafnum_r(point, 0);
}
#endif

#if !defined(COLLISION_QUERIES_C_PIECE) || COLLISION_QUERIES_C_PIECE == 4
const uint8_t *CM_ClusterPVS(int32_t cluster)
{
    /* CoDUOMP.exe 0x00425b60; coduo_lnxded 0x0805784e.  Invalid clusters and
     * an absent visibility lump both select row zero's base. */
    if (cluster < 0 || cluster >= cm.numClusters ||
        cm.vised == qfalse) {
        return cm.visibility;
    }
    return cm.visibility + cluster * cm.clusterBytes;
}
#endif

#if !defined(COLLISION_QUERIES_C_PIECE) || COLLISION_QUERIES_C_PIECE == 5
cplane_t *CM_PlaneForIndex(int32_t planeIndex)
{
    /* CoDUOMP.exe 0x0042bba0; coduo_lnxded 0x0805f986. */
    return &cm.planes[planeIndex];
}
#endif
