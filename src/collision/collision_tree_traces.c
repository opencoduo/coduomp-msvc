#ifndef COLLISION_TREE_TRACES_C_DECLS
#define COLLISION_TREE_TRACES_C_DECLS
#include "collision_tree_traces.h"

#include "collision_leaf_queries.h"
#include "collision_leaf_traces.h"

#include <stdint.h>
#include "collision_map_load.h"

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])

/* Source: CoDUOMP.exe 0x00427bd0..0x00427eca.
 * Name: same-family Linux symbol CM_TraceThroughTree. Recursively split a
 * moving trace at BSP planes, preserving the original y+z+x non-axial dot
 * product order and the two independently clamped child fractions. */
#define SURFACE_CLIP_EPSILON 0.125f
#endif /* COLLISION_TREE_TRACES_C_DECLS */

#if !defined(COLLISION_TREE_TRACES_C_PIECE) || COLLISION_TREE_TRACES_C_PIECE == 1
/*
 * Complete BSP trace-traversal cluster:
 *
 *   CoDUOMP.exe  CM_PositionTest          0x004266f0..0x00426814
 *                CM_TraceThroughTree      0x00427bd0..0x00427eca
 *                CM_SightTraceThroughTree 0x00429820..0x00429b12
 *   coduo_lnxded CM_PositionTest          0x080589fe..0x08058b84
 *                CM_TraceThroughTree      0x0805a58f..0x0805a9d4
 *                CM_SightTraceThroughTree 0x0805c90a..0x0805cd61
 *
 * Both builds traverse the same nodes and leaves in the same order. Their
 * bodies retain the platform-specific x87 operation graphs and spill points.
 */
/* Source: CoDUOMP.exe 0x004266f0..0x00426814.
 * Name: same-family Linux symbol CM_PositionTest. Stationary traces
 * enumerate the BSP leaves touched by the start-position bounds, expanded by
 * one unit, then test each leaf until one proves the trace wholly solid. */
void CM_PositionTest(
    traceWork_t *traceWork)
{
    enum {
        CM_TEST_TRACE_MAX_LEAVES = 1024
    };

    cmLeafQueryWork_t leafWork;
    int32_t leafList[CM_TEST_TRACE_MAX_LEAVES];
    int32_t axis;
    int32_t leafIndex;

    /* identify the leafs we are touching */
    VectorAdd(traceWork->start, traceWork->mins, leafWork.mins);
    VectorAdd(traceWork->start, traceWork->maxs, leafWork.maxs);

    for (axis = 0; axis < 3; ++axis) {
        leafWork.mins[axis] -= 1;
        leafWork.maxs[axis] += 1;
    }

    leafWork.count = 0;
    leafWork.maxCount = CM_TEST_TRACE_MAX_LEAVES;
    leafWork.items = leafList;
    leafWork.storeLeafs = CM_StoreLeafs;
    leafWork.lastLeaf = 0;
    leafWork.overflowed = qfalse;

    cm.checkcount++;
    CM_BoxLeafnums_r(&leafWork, 0);
    cm.checkcount++;

    for (leafIndex = 0;
         leafIndex < leafWork.count;
         ++leafIndex) {
        CM_TestInLeaf(
            traceWork,
            &cm.leafs[leafList[leafIndex]]);
        if (traceWork->trace.allsolid != qfalse)
            return;
    }
}
#endif

#if !defined(COLLISION_TREE_TRACES_C_PIECE) || COLLISION_TREE_TRACES_C_PIECE == 2
void CM_TraceThroughTree(traceWork_t *tw, int num, float p1f, float p2f, const vec3_t p1, const vec3_t p2)
{
    const collisionNode_t *node;
    const cplane_t *plane;
    float t1, t2, offset;
    float frac, frac2;
    float idist;
    vec3_t mid;
    int side;
    float midf;

    if (tw->trace.fraction <= p1f) {
        return; // already hit something nearer
    }

    // if < 0, we are in a leaf node
    if (num < 0) {
        CM_TraceThroughLeaf(tw, &cm.leafs[-1 - num]);
        return;
    }

    //
    // find the point distances to the seperating plane
    // and the offset for the size of the box
    //
    node = cm.nodes + num;
    plane = node->plane;

    // adjust the plane distance apropriately for mins/maxs
    if (plane->type < 3) {
        t1 = p1[plane->type] - plane->dist;
        t2 = p2[plane->type] - plane->dist;
        offset = tw->maxs[plane->type];
    } else {
        t1 = DotProduct(plane->normal, p1) - plane->dist;
        t2 = DotProduct(plane->normal, p2) - plane->dist;
        if (tw->isPoint) {
            offset = 0;
        } else {
            // this is silly
            offset = 2048;
        }
    }

    // see which sides we need to consider
    if (t1 >= offset + 1 && t2 >= offset + 1) {
        CM_TraceThroughTree(tw, node->children[0], p1f, p2f, p1, p2);
        return;
    }
    if (t1 < -offset - 1 && t2 < -offset - 1) {
        CM_TraceThroughTree(tw, node->children[1], p1f, p2f, p1, p2);
        return;
    }

    // put the crosspoint SURFACE_CLIP_EPSILON pixels on the near side
    if (t1 < t2) {
        idist = 1.0f / (t1 - t2);
        side = 1;
        frac2 = (t1 + offset + SURFACE_CLIP_EPSILON) * idist;
        frac = (t1 - offset + SURFACE_CLIP_EPSILON) * idist;
    } else if (t1 > t2) {
        idist = 1.0f / (t1 - t2);
        side = 0;
        frac2 = (t1 - offset - SURFACE_CLIP_EPSILON) * idist;
        frac = (t1 + offset + SURFACE_CLIP_EPSILON) * idist;
    } else {
        side = 0;
        frac = 1;
        frac2 = 0;
    }

    // move up to the node
    if (frac < 0) {
        frac = 0;
    }
    if (frac > 1) {
        frac = 1;
    }

    midf = p1f + (p2f - p1f) * frac;

    mid[0] = p1[0] + frac * (p2[0] - p1[0]);
    mid[1] = p1[1] + frac * (p2[1] - p1[1]);
    mid[2] = p1[2] + frac * (p2[2] - p1[2]);

    CM_TraceThroughTree(tw, node->children[side], p1f, midf, p1, mid);

    // go past the node
    if (frac2 < 0) {
        frac2 = 0;
    }
    if (frac2 > 1) {
        frac2 = 1;
    }

    midf = p1f + (p2f - p1f) * frac2;

    mid[0] = p1[0] + frac2 * (p2[0] - p1[0]);
    mid[1] = p1[1] + frac2 * (p2[1] - p1[1]);
    mid[2] = p1[2] + frac2 * (p2[2] - p1[2]);

    CM_TraceThroughTree(tw, node->children[side ^ 1], midf, p2f, mid, p2);
}
#endif

#if !defined(COLLISION_TREE_TRACES_C_PIECE) || COLLISION_TREE_TRACES_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00429820..0x00429b12. Name: same-family Linux symbol
 * CM_SightTraceThroughTree. The sight variant has no fraction early-out and
 * returns the first nonzero leaf result. */
int CM_SightTraceThroughTree(const traceWork_t *tw, int num, float p1f, float p2f, const vec3_t p1, const vec3_t p2)
{
    const collisionNode_t *node;
    const cplane_t *plane;
    float t1, t2, offset;
    float frac, frac2;
    float idist;
    vec3_t mid;
    int side;
    float midf;
    int hit;

    // if < 0, we are in a leaf node
    if (num < 0) {
        /* The leaf result goes through hit as in coduo_lnxded 0x0805c936;
         * that store is what gives retail's t2 x-term load order
         * (normal first at 0x004298ad). */
        hit = CM_SightTraceThroughLeaf(tw, &cm.leafs[-1 - num]);
        return hit;
    }

    //
    // find the point distances to the seperating plane
    // and the offset for the size of the box
    //
    node = cm.nodes + num;
    plane = node->plane;

    // adjust the plane distance apropriately for mins/maxs
    if (plane->type < 3) {
        t1 = p1[plane->type] - plane->dist;
        t2 = p2[plane->type] - plane->dist;
        offset = tw->maxs[plane->type];
    } else {
        t1 = DotProduct(plane->normal, p1) - plane->dist;
        t2 = DotProduct(plane->normal, p2) - plane->dist;
        if (tw->isPoint) {
            offset = 0;
        } else {
            // this is silly
            offset = 2048;
        }
    }

    // see which sides we need to consider
    if (t1 >= offset + 1 && t2 >= offset + 1) {
        return CM_SightTraceThroughTree(tw, node->children[0], p1f, p2f, p1, p2);
    }
    if (t1 < -offset - 1 && t2 < -offset - 1) {
        return CM_SightTraceThroughTree(tw, node->children[1], p1f, p2f, p1, p2);
    }

    // put the crosspoint SURFACE_CLIP_EPSILON pixels on the near side
    if (t1 < t2) {
        idist = 1.0f / (t1 - t2);
        side = 1;
        frac2 = (t1 + offset + SURFACE_CLIP_EPSILON) * idist;
        frac = (t1 - offset + SURFACE_CLIP_EPSILON) * idist;
    } else if (t1 > t2) {
        idist = 1.0f / (t1 - t2);
        side = 0;
        frac2 = (t1 - offset - SURFACE_CLIP_EPSILON) * idist;
        frac = (t1 + offset + SURFACE_CLIP_EPSILON) * idist;
    } else {
        side = 0;
        frac = 1;
        frac2 = 0;
    }

    // move up to the node
    if (frac < 0) {
        frac = 0;
    }
    if (frac > 1) {
        frac = 1;
    }

    midf = p1f + (p2f - p1f) * frac;

    mid[0] = p1[0] + frac * (p2[0] - p1[0]);
    mid[1] = p1[1] + frac * (p2[1] - p1[1]);
    mid[2] = p1[2] + frac * (p2[2] - p1[2]);

    hit = CM_SightTraceThroughTree(tw, node->children[side], p1f, midf, p1, mid);
    if (hit) {
        return hit;
    }

    // go past the node
    if (frac2 < 0) {
        frac2 = 0;
    }
    if (frac2 > 1) {
        frac2 = 1;
    }

    midf = p1f + (p2f - p1f) * frac2;

    mid[0] = p1[0] + frac2 * (p2[0] - p1[0]);
    mid[1] = p1[1] + frac2 * (p2[1] - p1[1]);
    mid[2] = p1[2] + frac2 * (p2[2] - p1[2]);

    return CM_SightTraceThroughTree(tw, node->children[side ^ 1], midf, p2f, mid, p2);
}
#endif
