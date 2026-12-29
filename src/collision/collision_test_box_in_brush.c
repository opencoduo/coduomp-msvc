#include "collision_brush_traces.h"

#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])


/*
 * Complete position-versus-brush primitive:
 *
 *   CoDUOMP.exe  0x00426000..0x004261bb
 *   coduo_lnxded 0x08057fe3..0x080582c7
 *
 * Bounds, plane selection, side traversal, and result stores agree.  Windows
 * retains its non-axial plane expressions in x87 registers; Linux stores the
 * intermediate plane distance, offset, test point, and final distance as
 * binary32.  The complete platform bodies preserve those proven spill points.
 */

void CM_TestBoxInBrush(
    traceWork_t *tw,
    const collisionBrush_t *brush)
{
    const collisionBrushSide_t *side;
    int32_t sideCount;
    const cplane_t *plane;
    float dist;
    float t;
    float d1;
    vec3_t startp;

    if (tw->bounds[0][0] > brush->maxs[0]
        || tw->bounds[0][1] > brush->maxs[1]
        || tw->bounds[0][2] > brush->maxs[2]
        || tw->bounds[1][0] < brush->mins[0]
        || tw->bounds[1][1] < brush->mins[1]
        || tw->bounds[1][2] < brush->mins[2]) {
        return;
    }

    sideCount = brush->nonAxialSideCount;
    side = brush->nonAxialSides;

    if (tw->sphere.use) {
        while (sideCount) {
            plane = side->plane;

            // adjust the plane distance apropriately for radius
            dist = plane->dist + tw->sphere.radius;
            // find the closest point on the capsule to the plane
            t = DotProduct(plane->normal, tw->sphere.offset);
            if (t > 0) {
                VectorSubtract(tw->start, tw->sphere.offset, startp);
            } else {
                VectorAdd(tw->start, tw->sphere.offset, startp);
            }
            d1 = (startp[0] * plane->normal[0] + startp[2] * plane->normal[2]) + startp[1] * plane->normal[1] - dist;
            // if completely in front of face, no intersection
            if (d1 > 0) {
                return;
            }

            sideCount--;
            side++;
        }
    } else {
        while (sideCount) {
            plane = side->plane;

            // adjust the plane distance apropriately for mins/maxs
            dist = plane->dist - ((tw->offsets[plane->signbits][2] * plane->normal[2] +
                                   tw->offsets[plane->signbits][0] * plane->normal[0]) +
                                  tw->offsets[plane->signbits][1] * plane->normal[1]);
            d1 = (tw->start[1] * plane->normal[1] + tw->start[0] * plane->normal[0]) +
                 tw->start[2] * plane->normal[2] - dist;
            // if completely in front of face, no intersection
            if (d1 > 0) {
                return;
            }

            sideCount--;
            side++;
        }
    }

    // inside this brush
    tw->trace.allsolid = qtrue;
    tw->trace.startsolid = qtrue;
    tw->trace.fraction = 0;
    tw->trace.contents = brush->contents;
}
