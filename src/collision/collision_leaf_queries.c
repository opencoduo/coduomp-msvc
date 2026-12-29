#include "collision_leaf_queries.h"

#include "math/q_math.h"
#include "collision_map_load.h"
#include "math/vector_macros.h"


/*
 * Complete callback-driven BSP leaf/brush traversal subsystem.  The Windows
 * client/listen-server bodies occupy CoDUOMP.exe 0x00425710..0x00425969; the
 * Linux dedicated-server bodies occupy coduo_lnxded
 * 0x08057259..0x080575a8.  The retained source differences were scheduling
 * and local-spill artifacts, not behavioral differences.
 */

void CM_StoreLeafs(cmLeafQueryWork_t *work, int32_t nodeNum)
{
    int32_t leafNum;

    leafNum = -1 - nodeNum;

    /* store the lastLeaf even if the list is overflowed */
    if (cm.leafs[leafNum].cluster != -1)
        work->lastLeaf = leafNum;

    if (work->count >= work->maxCount) {
        work->overflowed = qtrue;
        return;
    }
    ((int32_t *)work->items)[work->count++] = leafNum;
}

void CM_StoreLeafBrushes(cmLeafQueryWork_t *work, int32_t nodeNum)
{
    int32_t brushnum;
    collisionLeaf_t *leaf;
    collisionBrush_t *b;
    int32_t k;
    int32_t i;

    leaf = &cm.leafs[-1 - nodeNum];

    for (k = 0; k < leaf->numLeafBrushes; k++) {
        brushnum = cm.leafbrushes[leaf->firstLeafBrush + k];
        b = &cm.brushes[brushnum];
        if (b->checkcount == cm.checkcount)
            continue; /* already checked this brush in another leaf */
        b->checkcount = cm.checkcount;
        for (i = 0; i < 3; i++) {
            if (b->mins[i] >= work->maxs[i] || b->maxs[i] <= work->mins[i])
                break;
        }
        if (i != 3)
            continue;
        if (work->count >= work->maxCount) {
            work->overflowed = qtrue;
            return;
        }
        ((collisionBrush_t **)work->items)[work->count++] = b;
    }
}

void CM_BoxLeafnums_r(cmLeafQueryWork_t *work, int32_t nodeNum)
{
    const cplane_t *plane;
    collisionNode_t *node;
    int32_t side;

    while (1) {
        if (nodeNum < 0) {
            work->storeLeafs(work, nodeNum);
            return;
        }

        node = &cm.nodes[nodeNum];
        plane = node->plane;
        side = BoxOnPlaneSide(work->mins, work->maxs, plane);
        if (side == BOX_ON_PLANE_SIDE_FRONT) {
            nodeNum = node->children[0];
        } else if (side == BOX_ON_PLANE_SIDE_BACK) {
            nodeNum = node->children[1];
        } else {
            /* go down both */
            CM_BoxLeafnums_r(work, node->children[0]);
            nodeNum = node->children[1];
        }
    }
}

int32_t CM_BoxLeafnums(const vec3_t mins, const vec3_t maxs,
                       int32_t *leafList, int32_t leafListSize,
                       int32_t *lastLeaf)
{
    cmLeafQueryWork_t work;

    cm.checkcount++;

    VectorCopy(mins, work.mins);
    VectorCopy(maxs, work.maxs);
    work.count = 0;
    work.maxCount = leafListSize;
    work.items = leafList;
    work.storeLeafs = CM_StoreLeafs;
    work.lastLeaf = 0;
    work.overflowed = qfalse;

    CM_BoxLeafnums_r(&work, 0);

    *lastLeaf = work.lastLeaf;
    return work.count;
}

int32_t CM_BoxBrushes(const vec3_t mins, const vec3_t maxs,
                      collisionBrush_t **brushes, int32_t maxCount)
{
    cmLeafQueryWork_t work;

    cm.checkcount++;

    VectorCopy(mins, work.mins);
    VectorCopy(maxs, work.maxs);
    work.count = 0;
    work.maxCount = maxCount;
    work.items = brushes;
    work.storeLeafs = CM_StoreLeafBrushes;
    work.lastLeaf = 0;
    work.overflowed = qfalse;

    CM_BoxLeafnums_r(&work, 0);

    return work.count;
}
