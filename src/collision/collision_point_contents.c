#include "collision_point_contents.h"

#include "qcommon/collision_map_types.h"
#include "collision_queries.h"
#include "math/q_math.h"
#include "math/vector_macros.h"

#include <stdint.h>
#include "collision_map_load.h"



/*
 * Complete shared point-contents subsystem:
 *
 *   CoDUOMP.exe   CM_PointContents            0x00425970
 *                 CM_TransformedPointContents 0x00425a60
 *   coduo_lnxded  CM_PointContents            0x080575a9
 *                 CM_TransformedPointContents 0x0805772b
 *
 * Both targets select the same leaves, brushes, planes, and contents bits.
 * The Windows expressions retain the genuine x87 order difference:
 * Windows evaluates three-lane dot products as (Z+Y)+X, while Linux evaluates
 * them as (X+Y)+Z.  Every transformed coordinate is stored to binary32 before
 * CM_PointContents consumes it.
 */

int32_t CM_PointContents(const vec3_t p, int32_t model)
{
    int32_t i, k;
    const collisionLeaf_t *leaf;
    const collisionBrush_t *b;
    const collisionBrushSide_t *side;
    int32_t contents;

    if (model) {
        leaf = &CM_ClipHandleToModel(model)->leaf;
    } else {
        leaf = &cm.leafs[CM_PointLeafnum_r(p, 0)];
    }

    contents = 0;
    for (k = 0; k < leaf->numLeafBrushes; k++) {
        b = &cm.brushes[cm.leafbrushes[leaf->firstLeafBrush + k]];

        /* see if the point is in the brush bounds; retail 0x4259b4 jumps
         * straight to the next brush from both rejection tests */
        for (i = 0; i < 3; i++) {
            if (p[i] < b->mins[i] || p[i] > b->maxs[i])
                goto nextBrush;
        }

        /* see if the point is in the brush */
        side = b->nonAxialSides;
        for (i = b->nonAxialSideCount; i; i--, side++) {
            if (side->plane->normal[2] * p[2] + side->plane->normal[1] * p[1] + side->plane->normal[0] * p[0]
                > side->plane->dist)
                goto nextBrush;
        }

        contents |= b->contents;
nextBrush:
        ;
    }

    return contents;
}

int32_t CM_TransformedPointContents(const vec3_t p, int32_t model, const vec3_t origin, const vec3_t angles)
{
    vec3_t p_l;
    vec3_t temp;
    vec3_t forward, right, up;

    /* subtract origin offset */
    p_l[0] = p[0] - origin[0];
    p_l[1] = p[1] - origin[1];
    p_l[2] = p[2] - origin[2];

    /* rotate start and end into the models frame of reference */
    if (model != CM_TEMP_BOX_MODEL_HANDLE && (angles[0] || angles[1] || angles[2])) {
        AngleVectors(angles, forward, right, up);

        VectorCopy(p_l, temp);
        p_l[0] = temp[0] * forward[0] + temp[1] * forward[1] + temp[2] * forward[2];
        p_l[1] = -(temp[0] * right[0] + temp[1] * right[1] + temp[2] * right[2]);
        p_l[2] = temp[0] * up[0] + temp[1] * up[1] + temp[2] * up[2];
    }

    return CM_PointContents(p_l, model);
}
