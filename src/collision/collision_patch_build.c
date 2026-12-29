#include "collision_patch_build.h"
#include "collision_queries.h"

#include "math/q_math.h"
#include "math/vector_macros.h"
#include "qcommon/hunk.h"

#include <math.h>
#include <stddef.h>
#include <string.h>


/*
 * Complete curved-patch collision builder shared by the Windows client engine
 * and the Linux dedicated engine.  The retained function boundaries and
 * control flow agree across both binaries.  Whole-function behavior bodies are
 * used only where the original instruction streams differ in operation order
 * or binary32 spill points; storage duration and allocator differences stay at
 * the affected declarations and call sites.
 */

void Com_DPrintf(const char *format, ...);
void Com_Error(errorParm_t code, const char *format, ...);
#include "qcommon/q_memory.h"
void Com_Printf(const char *format, ...);

enum {
    CM_PATCH_BEVEL_AXIS_MIN = -1,
    CM_PATCH_BEVEL_AXIS_MAX = 1,
    CM_PATCH_EDGE_BOTTOM = 0,
    CM_PATCH_EDGE_RIGHT = 1,
    CM_PATCH_EDGE_TOP = 2,
    CM_PATCH_EDGE_LEFT = 3,
    CM_PATCH_EDGE_DIAGONAL_DESCENDING = 4,
    CM_PATCH_EDGE_DIAGONAL_ASCENDING = 5,
    CM_PATCH_BORDER_INWARD_LOWER_TRIANGLE = 0,
    CM_PATCH_BORDER_INWARD_UPPER_TRIANGLE = 1,
    CM_PATCH_BORDER_INWARD_QUAD = -1,
    CM_PATCH_HUNK_ALIGNMENT = 32,
    CM_PATCH_WORLD_COORD_LIMIT = 131072
};

/* The executable compares the normalized edge and point-plane distances to
 * double constants. ChopWindingInPlace receives the separately rounded float
 * 0.1f argument at both call sites. */
#define CM_PATCH_BEVEL_EDGE_LENGTH_MIN 0.5
#define CM_PATCH_BEVEL_PLANE_EPSILON 0.1
#define CM_PATCH_CHOP_EPSILON 0.10000000149011612f
#define CM_PATCH_GRID_POINT_EPSILON 0.1
#define CM_PATCH_PLANE_NORMAL_EPSILON 0.0001
#define CM_PATCH_PLANE_DISTANCE_EPSILON 0.02
#define CM_PATCH_POINT_PLANE_EPSILON 0.1

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define VectorNegate(a, b) ((b)[0] = -(a)[0], (b)[1] = -(a)[1], (b)[2] = -(a)[2])
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define Vector4Copy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2], (b)[3] = (a)[3])

/* Windows original storage: 0x008d09b0, preceded by numPlanes at
 * 0x008d09ac.  Both original builders populate one private 4096-plane work
 * bank per binary; the complete shared subsystem therefore owns that bank. Quake 3 cm_patch.c's statics
 * `numPlanes` and `planes`: retail's name-hashed static region keeps them in that order. */
static patchPlane_t planes[CM_PATCH_PLANE_LIMIT];
static int32_t numPlanes;
/* NOT_FROM_ORIGINAL_SOURCE: ordinal placeholders, never referenced/called and never emitted (no bytes, no symbol);
 * they exist only for c2 ordinal numbering of CM_LoadMap (window W2, cm_load statics..cmd: +24 with q_command.c's
 * cmd_cmd). Contents are arbitrary: the unused static datum costs 1 and each distinct new string
 * literal 2 (11 here), so +23. Literal length does not matter; a literal repeated within one module counts once.
 * Keep the "&&&N" literals unique across the image. */
static int32_t coduomp_cm_patch_ordinal_placeholder0;
static void coduomp_cm_patch_ordinal_placeholder(void)
{
    Com_Printf("&&&21");
    Com_Printf("&&&22");
    Com_Printf("&&&23");
    Com_Printf("&&&24");
    Com_Printf("&&&25");
    Com_Printf("&&&26");
    Com_Printf("&&&27");
    Com_Printf("&&&28");
    Com_Printf("&&&29");
    Com_Printf("&&&30");
    Com_Printf("&&&31");
}


/* Retail warns, without clamping, once a facet already holds more than
 * 4 + 6 + 16 borders (cmp 0x1a at 0x0041f11b and 0x0041f533). */
#define CM_MAX_FACET_BEVELS (4 + 6 + 16)

/* Source: CoDUOMP.exe 0x0041da80..0x0041db38.
 * Name: exact same-module Mac symbol CM_PlaneFromPoints. This collision-local
 * variant is instruction-identical to the engine's later PlaneFromPoints
 * body, but writes the plane into a plain vec4_t. Each edge and cross-product
 * component is rounded to float at its original stack/output store. */
qboolean CM_PlaneFromPoints(
    vec4_t plane, const vec3_t point0,
    const vec3_t point1, const vec3_t point2)
{
    vec3_t d1;
    vec3_t d2;

    d1[0] = point1[0] - point0[0];
    d1[1] = point1[1] - point0[1];
    d1[2] = point1[2] - point0[2];
    d2[0] = point2[0] - point0[0];
    d2[1] = point2[1] - point0[1];
    d2[2] = point2[2] - point0[2];

    CrossProduct(d2, d1, plane);

    if (VectorNormalize(plane) == 0) {
        return qfalse;
    }

    plane[3] = point0[0] * plane[0] + point0[1] * plane[1] + point0[2] * plane[2];
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0041db40..0x0041db97.
 * Name and signature: exact same-module Mac symbol CM_NeedsSubdivision.
 * MSVC also inlines this body into CM_SubdivideGridColumns. */
qboolean CM_NeedsSubdivision(
    const vec3_t point0, const vec3_t point1,
    const vec3_t point2, int32_t maxError)
{
    long double bend[3];
    long double lengthSquared;
    float dist;
    int32_t axis;

    for (axis = 0;
         axis < CM_PATCH_VECTOR_AXIS_COUNT;
         ++axis) {
        bend[axis] =
            ((long double)point0[axis] +
             (long double)point2[axis]) -
            2 * (long double)point1[axis];
    }

    lengthSquared =
        (bend[1] * bend[1] +
         bend[2] * bend[2]) +
        bend[0] * bend[0];
    dist = sqrtl(lengthSquared);
    return dist * 0.25f > maxError;
}

/* Source: CoDUOMP.exe 0x0041dba0..0x0041dc20.
 * Name and signature: exact same-module Mac symbol CM_Subdivide. Retail
 * multiplies by the binary32 0.5f (0x005b9b6c); the second midpoint stays on
 * the x87 stack after its store and the first is reloaded for the center.
 * MSVC also inlines this body into CM_SubdivideGridColumns. */
void CM_Subdivide(
    const vec3_t point0, const vec3_t point1,
    const vec3_t point2, vec3_t midpoint01,
    vec3_t center, vec3_t midpoint12)
{
    int32_t axis;

    for (axis = 0; axis < CM_PATCH_VECTOR_AXIS_COUNT; axis++) {
        midpoint01[axis] = (point0[axis] + point1[axis]) * 0.5f;
        midpoint12[axis] = (point1[axis] + point2[axis]) * 0.5f;
        center[axis] = (midpoint12[axis] + midpoint01[axis]) * 0.5f;
    }
}

/* Source: CoDUOMP.exe 0x0041dc30..0x0041dd82.
 * Name and grid interface: exact same-module Mac symbol CM_TransposeGrid.
 * The two rectangular-grid paths preserve the original one-sided copies
 * outside the square overlap before swapping dimensions and wrap flags. */
void CM_TransposeGrid(cGrid_t *grid)
{
    int32_t i;
    int32_t j;
    int32_t l;
    vec3_t temp;
    qboolean tempWrap;

    if (grid->width > grid->height) {
        for (i = 0; i < grid->height; i++) {
            for (j = i + 1; j < grid->width; j++) {
                if (j < grid->height) {
                    /* swap the value */
                    VectorCopy(grid->points[i][j], temp);
                    VectorCopy(grid->points[j][i], grid->points[i][j]);
                    VectorCopy(temp, grid->points[j][i]);
                } else {
                    /* just copy */
                    VectorCopy(grid->points[j][i], grid->points[i][j]);
                }
            }
        }
    } else {
        for (i = 0; i < grid->width; i++) {
            for (j = i + 1; j < grid->height; j++) {
                if (j < grid->width) {
                    /* swap the value */
                    VectorCopy(grid->points[j][i], temp);
                    VectorCopy(grid->points[i][j], grid->points[j][i]);
                    VectorCopy(temp, grid->points[i][j]);
                } else {
                    /* just copy */
                    VectorCopy(grid->points[i][j], grid->points[j][i]);
                }
            }
        }
    }

    l = grid->width;
    grid->width = grid->height;
    grid->height = l;

    tempWrap = grid->wrapWidth;
    grid->wrapWidth = grid->wrapHeight;
    grid->wrapHeight = tempWrap;
}

/* Source: CoDUOMP.exe 0x0041dd90..0x0041de24.
 * Name and grid interface: exact same-module Mac symbol
 * CM_SetGridWrapWidth. The ordered long-double comparisons preserve the
 * original x87 subtraction against the exact double +/-0.1 constants. */
void CM_SetGridWrapWidth(cGrid_t *grid)
{
    int32_t y;

    for (y = 0; y < grid->height; ++y) {
        int32_t axis;

        for (axis = 0; axis < 3; ++axis) {
            const long double delta =
                (long double)grid->points[0][y][axis] -
                (long double)
                    grid->points[grid->width - 1][y][axis];

            if (delta <
                    -(long double)CM_PATCH_GRID_POINT_EPSILON ||
                delta >
                    (long double)CM_PATCH_GRID_POINT_EPSILON) {
                break;
            }
        }
        if (axis != 3) {
            break;
        }
    }

    grid->wrapWidth =
        y == grid->height ? qtrue : qfalse;
}

/* Source: CoDUOMP.exe 0x0041de30..0x0041e165.
 * Name and max-error interface: exact same-module Mac symbol
 * CM_SubdivideGridColumns. Windows proves the x87 bend-length test,
 * two-column insertion shift, and float-rounded three-point subdivision. */
void CM_SubdivideGridColumns(cGrid_t *grid, int32_t maxError)
{
    int32_t i;
    int32_t j;
    int32_t k;
    vec3_t prev;
    vec3_t mid;
    vec3_t next;

    for (i = 0; i < grid->width - 2;) {
        for (j = 0; j < grid->height; j++) {
            if (CM_NeedsSubdivision(grid->points[i][j], grid->points[i + 1][j], grid->points[i + 2][j], maxError))
                break;
        }
        if (j == grid->height) {
            i += 2;
            continue;
        }

        for (j = 0; j < grid->height; j++) {
            VectorCopy(grid->points[i][j], prev);
            VectorCopy(grid->points[i + 1][j], mid);
            VectorCopy(grid->points[i + 2][j], next);
            for (k = grid->width - 1; k > i + 1; k--)
                VectorCopy(grid->points[k][j], grid->points[k + 2][j]);
            CM_Subdivide(prev, mid, next, grid->points[i + 1][j], grid->points[i + 2][j], grid->points[i + 3][j]);
        }
        grid->width += 2;
    }
}

/* Source: CoDUOMP.exe 0x0041e170..0x0041e1d9. Name and signature: exact same-module Mac symbol CM_ComparePoints.
 * The retained Windows body performs each float subtraction in x87 extended
 * precision and accepts the inclusive double-precision +/-0.1 interval. */
qboolean CM_ComparePoints(const float *a, const float *b)
{
    float d;

    d = a[0] - b[0];
    if (d < -CM_PATCH_GRID_POINT_EPSILON || d > CM_PATCH_GRID_POINT_EPSILON) {
        return qfalse;
    }
    d = a[1] - b[1];
    if (d < -CM_PATCH_GRID_POINT_EPSILON || d > CM_PATCH_GRID_POINT_EPSILON) {
        return qfalse;
    }
    d = a[2] - b[2];
    if (d < -CM_PATCH_GRID_POINT_EPSILON || d > CM_PATCH_GRID_POINT_EPSILON) {
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0041e1e0..0x0041e309.
 * Name and grid interface: exact same-module Mac symbol
 * CM_RemoveDegenerateColumns. Column equality retains the original x87
 * subtraction and exact double +/-0.1 comparisons. */
void CM_RemoveDegenerateColumns(cGrid_t *grid)
{
    int32_t i;
    int32_t j;
    int32_t k;

    for (i = 0; i < grid->width - 1; i++) {
        for (j = 0; j < grid->height; j++) {
            if (!CM_ComparePoints(grid->points[i][j], grid->points[i + 1][j])) {
                break;
            }
        }

        if (j != grid->height) {
            continue; /* not degenerate */
        }

        for (j = 0; j < grid->height; j++) {
            /* remove the column */
            for (k = i + 2; k < grid->width; k++) {
                VectorCopy(grid->points[k][j], grid->points[k - 1][j]);
            }
        }
        grid->width--;

        /* check against the next column */
        i--;
    }
}

/* Source: CoDUOMP.exe 0x0041e310..0x0041e3ff.
 * Name: exact same-module Mac symbol CM_PlaneEqual. The normal tolerance is
 * the original double 0.0001 (0x3f1a36e2eb1c432d), and the distance tolerance
 * is double 0.02 (0x3f947ae147ae147b). Both comparisons are strict. */
qboolean CM_PlaneEqual(
    const vec4_t left, const vec4_t right,
    qboolean *flipped)
{
    float invplane[4];

    if (fabs(right[0] - left[0]) < CM_PATCH_PLANE_NORMAL_EPSILON &&
        fabs(right[1] - left[1]) < CM_PATCH_PLANE_NORMAL_EPSILON &&
        fabs(right[2] - left[2]) < CM_PATCH_PLANE_NORMAL_EPSILON &&
        fabs(right[3] - left[3]) < CM_PATCH_PLANE_DISTANCE_EPSILON) {
        *flipped = qfalse;
        return qtrue;
    }

    VectorNegate(left, invplane);
    invplane[3] = -left[3];

    if (fabs(right[0] - invplane[0]) < CM_PATCH_PLANE_NORMAL_EPSILON &&
        fabs(right[1] - invplane[1]) < CM_PATCH_PLANE_NORMAL_EPSILON &&
        fabs(right[2] - invplane[2]) < CM_PATCH_PLANE_NORMAL_EPSILON &&
        fabs(right[3] - invplane[3]) < CM_PATCH_PLANE_DISTANCE_EPSILON) {
        *flipped = qtrue;
        return qtrue;
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x0041e400..0x0041e45f.
 * Name: exact same-module Mac symbol CM_SnapVector. Only the first component
 * within the strict double 0.0001 tolerance is used. */
void CM_SnapVector(vec3_t normal)
{
    int i;

    for (i = 0; i < 3; i++) {
        if (fabs(normal[i] - 1) < CM_PATCH_PLANE_NORMAL_EPSILON) {
            VectorClear(normal);
            normal[i] = 1;
            break;
        }
        if (fabs(normal[i] - -1) < CM_PATCH_PLANE_NORMAL_EPSILON) {
            VectorClear(normal);
            normal[i] = -1;
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x0041e460..0x0041e535.
 * Name: exact same-module Mac symbol CM_FindPlane2. */
int32_t CM_FindPlane2(
    const vec4_t plane, qboolean *flipped)
{
    int32_t i;

    /* see if the points are close enough to an existing plane */
    for (i = 0; i < numPlanes; i++) {
        if (CM_PlaneEqual(plane, planes[i].plane, flipped))
            return i;
    }

    /* add a new plane */
    if (numPlanes == CM_PATCH_PLANE_LIMIT)
        Com_Error(ERR_DROP, "\x15" "MAX_PATCH_PLANES");

    Vector4Copy(plane, planes[numPlanes].plane);
    planes[numPlanes].signbits = CM_SignbitsForNormal(plane);
    numPlanes++;
    *flipped = qfalse;
    return numPlanes - 1;
}

/* Source: CoDUOMP.exe 0x0041e540..0x0041e6f6.
 * Name: exact same-module Mac symbol CM_FindPlane. Candidate planes must face
 * the same direction and contain all three input points within the original
 * double 0.1 tolerance. The x87 expressions group Y+Z before X and remain
 * extended through each comparison; the source preserves that ordering. */
int32_t CM_FindPlane(
    const vec3_t point0, const vec3_t point1,
    const vec3_t point2)
{
    vec4_t plane;
    int32_t i;
    float d;

    if (!CM_PlaneFromPoints(plane, point0, point1, point2))
        return -1;

    /* see if the points are close enough to an existing plane */
    for (i = 0; i < numPlanes; i++) {
        if (DotProduct(plane, planes[i].plane) < 0)
            continue; /* allow backwards planes? */

        d = DotProduct(point0, planes[i].plane) - planes[i].plane[3];
        if (d < -CM_PATCH_POINT_PLANE_EPSILON || d > CM_PATCH_POINT_PLANE_EPSILON)
            continue;

        d = DotProduct(point1, planes[i].plane) - planes[i].plane[3];
        if (d < -CM_PATCH_POINT_PLANE_EPSILON || d > CM_PATCH_POINT_PLANE_EPSILON)
            continue;

        d = DotProduct(point2, planes[i].plane) - planes[i].plane[3];
        if (d < -CM_PATCH_POINT_PLANE_EPSILON || d > CM_PATCH_POINT_PLANE_EPSILON)
            continue;

        /* found it */
        return i;
    }

    /* add a new plane */
    if (numPlanes == CM_PATCH_PLANE_LIMIT)
        Com_Error(ERR_DROP, "\x15" "MAX_PATCH_PLANES");

    Vector4Copy(plane, planes[numPlanes].plane);
    planes[numPlanes].signbits = CM_SignbitsForNormal(plane);
    numPlanes++;
    return numPlanes - 1;
}

/* Source: CoDUOMP.exe 0x0041e700..0x0041e754. Name and signature: exact same-module Mac symbol
 * CM_PointOnPlaneSide. The Windows body retains the dot product in x87
 * extended precision and groups the Z and Y terms before adding X. */
int32_t CM_PointOnPlaneSide(const vec3_t point, int32_t planeIndex)
{
    const patchPlane_t *plane;
    long double distance;

    if (planeIndex == -1)
        return CM_WINDING_SIDE_ON;

    plane =
        &planes[planeIndex];
    distance =
        ((long double)point[2] *
             (long double)plane->plane[2] +
         (long double)point[1] *
             (long double)plane->plane[1]) +
        (long double)point[0] *
            (long double)plane->plane[0] -
        (long double)plane->plane[3];

    if (distance > CM_PATCH_POINT_PLANE_EPSILON) {
        return CM_WINDING_SIDE_FRONT;
    }
    if (distance < -CM_PATCH_POINT_PLANE_EPSILON) {
        return CM_WINDING_SIDE_BACK;
    }
    return CM_WINDING_SIDE_ON;
}

/* Source: CoDUOMP.exe 0x0041e760..0x0041e78b.
 * Name and signature: exact same-module Mac symbol CM_GridPlane. If the
 * requested triangle has no plane, the other triangle in the same grid cell
 * supplies the fallback value. */
int32_t CM_GridPlane(const patchPlaneGrid_t planeGrid,
                     int32_t x, int32_t y, int32_t triangle)
{
    int32_t plane;

    plane = planeGrid[x][y][triangle];
    if (plane != -1)
        return plane;
    plane = planeGrid[x][y][!triangle];
    if (plane != -1)
        return plane;
    /* Retail keeps Quake 3's unresolvable-plane result without its warning. */
    return -1;
}

/* Source: CoDUOMP.exe 0x0041e790..0x0041e9f5.
 * Name: exact same-module Mac symbol CM_EdgePlaneNum. The adjacent surface
 * plane supplies a point pushed four units along its normal; that third point
 * and the selected edge define the border plane. */
int32_t CM_EdgePlaneNum(
    const cGrid_t *grid,
    const patchPlaneGrid_t planeGrid,
    int32_t x, int32_t y, int32_t edge)
{
    const float *p1, *p2;
    vec3_t up;
    int32_t p;

    switch (edge) {
    case CM_PATCH_EDGE_BOTTOM:
        p1 = grid->points[x][y];
        p2 = grid->points[x + 1][y];
        p = CM_GridPlane(planeGrid, x, y, 0);
        if (p < 0)
            return -1;
        VectorMA(p1, 4, planes[p].plane, up);
        return CM_FindPlane(p1, p2, up);

    case CM_PATCH_EDGE_TOP:
        p1 = grid->points[x][y + 1];
        p2 = grid->points[x + 1][y + 1];
        p = CM_GridPlane(planeGrid, x, y, 1);
        if (p < 0)
            return -1;
        VectorMA(p1, 4, planes[p].plane, up);
        return CM_FindPlane(p2, p1, up);

    case CM_PATCH_EDGE_LEFT:
        p1 = grid->points[x][y];
        p2 = grid->points[x][y + 1];
        p = CM_GridPlane(planeGrid, x, y, 1);
        if (p < 0)
            return -1;
        VectorMA(p1, 4, planes[p].plane, up);
        return CM_FindPlane(p2, p1, up);

    case CM_PATCH_EDGE_RIGHT:
        p1 = grid->points[x + 1][y];
        p2 = grid->points[x + 1][y + 1];
        p = CM_GridPlane(planeGrid, x, y, 0);
        if (p < 0)
            return -1;
        VectorMA(p1, 4, planes[p].plane, up);
        return CM_FindPlane(p1, p2, up);

    case CM_PATCH_EDGE_DIAGONAL_DESCENDING:
        p1 = grid->points[x + 1][y + 1];
        p2 = grid->points[x][y];
        p = CM_GridPlane(planeGrid, x, y, 0);
        if (p < 0)
            return -1;
        VectorMA(p1, 4, planes[p].plane, up);
        return CM_FindPlane(p1, p2, up);

    case CM_PATCH_EDGE_DIAGONAL_ASCENDING:
        p1 = grid->points[x][y];
        p2 = grid->points[x + 1][y + 1];
        p = CM_GridPlane(planeGrid, x, y, 1);
        if (p < 0)
            return -1;
        VectorMA(p1, 4, planes[p].plane, up);
        return CM_FindPlane(p1, p2, up);
    }

    Com_Error(ERR_DROP,
              "\x15"
              "CM_EdgePlaneNum: bad edge name");
    return -1;
}

/* Source: CoDUOMP.exe 0x0041ea10..0x0041ed42.
 * Name: exact same-module Mac symbol CM_SetBorderInward. Every border plane is
 * classified against the three triangle vertices or four quad vertices.
 * Distances remain extended and use strict double ±0.1 thresholds. */
void CM_SetBorderInward(
    facet_t *facet,
    const cGrid_t *grid,
    const patchPlaneGrid_t planeGrid,
    int32_t x, int32_t y, int32_t mode)
{
    int32_t k, l;
    const float *points[4];
    int32_t numPoints;

    (void)planeGrid;

    switch (mode) {
    case CM_PATCH_BORDER_INWARD_QUAD:
        points[0] = grid->points[x][y];
        points[1] = grid->points[x + 1][y];
        points[2] = grid->points[x + 1][y + 1];
        points[3] = grid->points[x][y + 1];
        numPoints = 4;
        break;
    case CM_PATCH_BORDER_INWARD_LOWER_TRIANGLE:
        points[0] = grid->points[x][y];
        points[1] = grid->points[x + 1][y];
        points[2] = grid->points[x + 1][y + 1];
        numPoints = 3;
        break;
    case CM_PATCH_BORDER_INWARD_UPPER_TRIANGLE:
        points[0] = grid->points[x + 1][y + 1];
        points[1] = grid->points[x][y + 1];
        points[2] = grid->points[x][y];
        numPoints = 3;
        break;
    default:
        numPoints = 0;
        Com_Error(ERR_FATAL, "\x15" "CM_SetBorderInward: bad parameter");
        break;
    }

    for (k = 0; k < facet->numBorders; k++) {
        int32_t front, back;

        front = 0;
        back = 0;

        for (l = 0; l < numPoints; l++) {
            int32_t side;

            side = CM_PointOnPlaneSide(points[l], facet->borderPlanes[k]);
            if (side == CM_WINDING_SIDE_FRONT) {
                front++;
            }
            if (side == CM_WINDING_SIDE_BACK) {
                back++;
            }
        }

        if (front && !back) {
            facet->borderInward[k] = qtrue;
        } else if (back && !front) {
            facet->borderInward[k] = qfalse;
        } else if (!front && !back) {
            // flat side border
            facet->borderPlanes[k] = -1;
        } else {
            // bisecting side border
            Com_DPrintf("WARNING: CM_SetBorderInward: mixed plane sides\n");
            facet->borderInward[k] = qfalse;
        }
    }
}

/* Source: CoDUOMP.exe 0x0041ed50..0x0041ef37.
 * Name: exact same-module Mac symbol CM_ValidateFacet. Clipping must leave a
 * nonempty winding whose bounds stay inside the original ±131072 world
 * coordinate domain and whose extent does not exceed 131072 on any axis. */
qboolean CM_ValidateFacet(
    const facet_t *facet)
{
    float plane[4];
    int32_t j;
    winding_t *w;
    vec3_t bounds[2];

    if (facet->surfacePlane == -1)
        return qfalse;

    Vector4Copy(planes[facet->surfacePlane].plane, plane);
    w = BaseWindingForPlane(plane, plane[3]);
    for (j = 0; j < facet->numBorders && w; j++) {
        if (facet->borderPlanes[j] == -1) {
            FreeWinding(w);
            return qfalse;
        }
        Vector4Copy(planes[facet->borderPlanes[j]].plane, plane);
        if (!facet->borderInward[j]) {
            VectorNegate(plane, plane);
            plane[3] = -plane[3];
        }
        ChopWindingInPlace(&w, plane, plane[3], CM_PATCH_CHOP_EPSILON);
    }

    if (!w)
        return qfalse; // winding was completely chopped away

    // see if the facet is unreasonably large
    WindingBounds(w, bounds[0], bounds[1]);
    FreeWinding(w);

    for (j = 0; j < 3; j++) {
        if (bounds[1][j] - bounds[0][j] > CM_PATCH_WORLD_COORD_LIMIT)
            return qfalse; // we must be missing a plane
        if (bounds[0][j] >= CM_PATCH_WORLD_COORD_LIMIT)
            return qfalse;
        if (bounds[1][j] <= -CM_PATCH_WORLD_COORD_LIMIT)
            return qfalse;
    }
    return qtrue; // winding is fine
}

/* Source: CoDUOMP.exe 0x0041ef40..0x0041f7a3.
 * Name: exact same-module Mac symbol CM_AddFacetBevels. */
void CM_AddFacetBevels(facet_t *facet)
{
    int32_t i, j, k, l;
    int32_t axis, dir;
    qboolean flipped;
    qboolean back;
    float plane[4], d, newplane[4];
    winding_t *w, *w2;
    vec3_t mins, maxs, vec, vec2;

    Vector4Copy(planes[facet->surfacePlane].plane, plane);

    w = BaseWindingForPlane(plane, plane[3]);
    for (j = 0; j < facet->numBorders && w; j++) {
        if (facet->borderPlanes[j] == facet->surfacePlane)
            continue;
        Vector4Copy(planes[facet->borderPlanes[j]].plane, plane);

        if (!facet->borderInward[j]) {
            VectorNegate(plane, plane);
            plane[3] = -plane[3];
        }

        ChopWindingInPlace(&w, plane, plane[3], CM_PATCH_CHOP_EPSILON);
    }
    if (!w)
        return;

    WindingBounds(w, mins, maxs);

    // add the axial planes
    for (axis = 0; axis < 3; axis++) {
        for (dir = -1; dir <= 1; dir += 2) {
            VectorClear(plane);
            plane[axis] = dir;
            if (dir == 1)
                plane[3] = maxs[axis];
            else
                plane[3] = -mins[axis];
            // if it's the surface plane
            if (CM_PlaneEqual(plane, planes[facet->surfacePlane].plane, &flipped))
                continue;
            // see if the plane is allready present
            for (i = 0; i < facet->numBorders; i++) {
                if (CM_PlaneEqual(plane, planes[facet->borderPlanes[i]].plane, &flipped))
                    break;
            }

            if (i == facet->numBorders) {
                if (facet->numBorders > CM_MAX_FACET_BEVELS)
                    Com_Printf("ERROR: too many bevels\n");
                facet->borderPlanes[facet->numBorders] = CM_FindPlane2(plane, &flipped);
                facet->borderNoAdjust[facet->numBorders] = 0;
                facet->borderInward[facet->numBorders] = flipped;
                facet->numBorders++;
            }
        }
    }

    //
    // add the edge bevels
    //
    // test the non-axial plane edges
    for (j = 0; j < w->numpoints; j++) {
        k = (j + 1) % w->numpoints;
        VectorSubtract(w->p[j], w->p[k], vec);
        // if it's a degenerate edge
        if (VectorNormalize(vec) < CM_PATCH_BEVEL_EDGE_LENGTH_MIN)
            continue;
        CM_SnapVector(vec);
        for (k = 0; k < 3; k++)
            if (vec[k] == -1 || vec[k] == 1)
                break; // axial
        if (k < 3)
            continue; // only test non-axial edges

        // try the six possible slanted axials from this edge
        for (axis = 0; axis < 3; axis++) {
            for (dir = -1; dir <= 1; dir += 2) {
                // construct a plane
                VectorClear(vec2);
                vec2[axis] = dir;
                CrossProduct(vec, vec2, plane);
                if (VectorNormalize(plane) < CM_PATCH_BEVEL_EDGE_LENGTH_MIN)
                    continue;
                plane[3] = w->p[j][0] * plane[0] + (w->p[j][1] * plane[1] + w->p[j][2] * plane[2]);

                // if all the points of the facet winding are
                // behind this plane, it is a proper edge bevel
                back = qfalse;
                for (l = 0; l < w->numpoints; l++) {
                    d = DotProduct(w->p[l], plane) - plane[3];
                    if (d > CM_PATCH_BEVEL_PLANE_EPSILON)
                        break; // point in front
                    if (d < -CM_PATCH_BEVEL_PLANE_EPSILON)
                        back = qtrue;
                }
                if (l < w->numpoints)
                    continue;
                if (!back)
                    continue;

                // see if the plane is allready present
                for (i = 0; i < facet->numBorders; i++) {
                    if (CM_PlaneEqual(plane, planes[facet->borderPlanes[i]].plane, &flipped))
                        break;
                }

                if (i == facet->numBorders) {
                    if (facet->numBorders > CM_MAX_FACET_BEVELS)
                        Com_Printf("ERROR: too many bevels\n");
                    facet->borderPlanes[facet->numBorders] = CM_FindPlane2(plane, &flipped);

                    for (k = 0; k < facet->numBorders; k++) {
                        if (facet->borderPlanes[facet->numBorders] == facet->borderPlanes[k])
                            Com_Printf("WARNING: bevel plane already used\n");
                    }

                    facet->borderNoAdjust[facet->numBorders] = 0;
                    facet->borderInward[facet->numBorders] = flipped;
                    //
                    w2 = CopyWinding(w);
                    Vector4Copy(planes[facet->borderPlanes[facet->numBorders]].plane, newplane);
                    if (!facet->borderInward[facet->numBorders]) {
                        VectorNegate(newplane, newplane);
                        newplane[3] = -newplane[3];
                    }
                    ChopWindingInPlace(&w2, newplane, newplane[3], CM_PATCH_CHOP_EPSILON);
                    if (!w2) {
                        Com_DPrintf("WARNING: CM_AddFacetBevels... invalid bevel\n");
                        continue;
                    } else {
                        FreeWinding(w2);
                    }
                    //
                    facet->numBorders++;
                }
            }
        }
    }
    FreeWinding(w);

    // add opposite plane
    facet->borderPlanes[facet->numBorders] = facet->surfacePlane;
    facet->borderNoAdjust[facet->numBorders] = 0;
    facet->borderInward[facet->numBorders] = qtrue;
    facet->numBorders++;
}

/* Source: CoDUOMP.exe 0x0041f7b0..0x0041ffb6.
 *
 * Name: exact same-module Mac symbol CM_PatchCollideFromGrid.
 *
 * The 0x708a8-byte probed Windows stack frame contains planeGrid and facets.
 * Keeping both arrays local preserves the client executable's ownership; they
 * are copied into permanent hunk storage before the function returns. */
void CM_PatchCollideFromGrid(const cGrid_t *grid,
                             patchCollide_t *patchCollide)
{
    int32_t i, j;
    const float *p1, *p2, *p3;
    patchPlaneGrid_t gridPlanes;
    facet_t facets[CM_PATCH_MAX_FACETS];
    int32_t numFacets;
    facet_t *facet;
    int32_t borders[4];
    qboolean noAdjust[4];

    numPlanes = 0;
    numFacets = 0;

    // find the planes for each triangle of the grid
    for (i = 0; i < grid->width - 1; i++) {
        for (j = 0; j < grid->height - 1; j++) {
            p1 = grid->points[i][j];
            p2 = grid->points[i + 1][j];
            p3 = grid->points[i + 1][j + 1];
            gridPlanes[i][j][0] = CM_FindPlane(p1, p2, p3);

            p1 = grid->points[i + 1][j + 1];
            p2 = grid->points[i][j + 1];
            p3 = grid->points[i][j];
            gridPlanes[i][j][1] = CM_FindPlane(p1, p2, p3);
        }
    }

    // create the borders for each facet
    for (i = 0; i < grid->width - 1; i++) {
        for (j = 0; j < grid->height - 1; j++) {

            borders[CM_PATCH_EDGE_BOTTOM] = -1;
            if (j > 0) {
                borders[CM_PATCH_EDGE_BOTTOM] = gridPlanes[i][j - 1][1];
            } else if (grid->wrapHeight) {
                borders[CM_PATCH_EDGE_BOTTOM] = gridPlanes[i][grid->height - 2][1];
            }
            noAdjust[CM_PATCH_EDGE_BOTTOM] = (borders[CM_PATCH_EDGE_BOTTOM] == gridPlanes[i][j][0]);
            if (borders[CM_PATCH_EDGE_BOTTOM] == -1 || noAdjust[CM_PATCH_EDGE_BOTTOM]) {
                borders[CM_PATCH_EDGE_BOTTOM] = CM_EdgePlaneNum(grid, gridPlanes, i, j, CM_PATCH_EDGE_BOTTOM);
            }

            borders[CM_PATCH_EDGE_TOP] = -1;
            if (j < grid->height - 2) {
                borders[CM_PATCH_EDGE_TOP] = gridPlanes[i][j + 1][0];
            } else if (grid->wrapHeight) {
                borders[CM_PATCH_EDGE_TOP] = gridPlanes[i][0][0];
            }
            noAdjust[CM_PATCH_EDGE_TOP] = (borders[CM_PATCH_EDGE_TOP] == gridPlanes[i][j][1]);
            if (borders[CM_PATCH_EDGE_TOP] == -1 || noAdjust[CM_PATCH_EDGE_TOP]) {
                borders[CM_PATCH_EDGE_TOP] = CM_EdgePlaneNum(grid, gridPlanes, i, j, CM_PATCH_EDGE_TOP);
            }

            borders[CM_PATCH_EDGE_LEFT] = -1;
            if (i > 0) {
                borders[CM_PATCH_EDGE_LEFT] = gridPlanes[i - 1][j][0];
            } else if (grid->wrapWidth) {
                borders[CM_PATCH_EDGE_LEFT] = gridPlanes[grid->width - 2][j][0];
            }
            noAdjust[CM_PATCH_EDGE_LEFT] = (borders[CM_PATCH_EDGE_LEFT] == gridPlanes[i][j][1]);
            if (borders[CM_PATCH_EDGE_LEFT] == -1 || noAdjust[CM_PATCH_EDGE_LEFT]) {
                borders[CM_PATCH_EDGE_LEFT] = CM_EdgePlaneNum(grid, gridPlanes, i, j, CM_PATCH_EDGE_LEFT);
            }

            borders[CM_PATCH_EDGE_RIGHT] = -1;
            if (i < grid->width - 2) {
                borders[CM_PATCH_EDGE_RIGHT] = gridPlanes[i + 1][j][1];
            } else if (grid->wrapWidth) {
                borders[CM_PATCH_EDGE_RIGHT] = gridPlanes[0][j][1];
            }
            noAdjust[CM_PATCH_EDGE_RIGHT] = (borders[CM_PATCH_EDGE_RIGHT] == gridPlanes[i][j][0]);
            if (borders[CM_PATCH_EDGE_RIGHT] == -1 || noAdjust[CM_PATCH_EDGE_RIGHT]) {
                borders[CM_PATCH_EDGE_RIGHT] = CM_EdgePlaneNum(grid, gridPlanes, i, j, CM_PATCH_EDGE_RIGHT);
            }

            if (numFacets == CM_PATCH_MAX_FACETS) {
                Com_Error(ERR_DROP, "\x15" "MAX_FACETS");
            }
            facet = &facets[numFacets];
            Com_Memset(facet, 0, sizeof(*facet));

            if (gridPlanes[i][j][0] == gridPlanes[i][j][1]) {
                if (gridPlanes[i][j][0] == -1) {
                    continue; // degenrate
                }
                facet->surfacePlane = gridPlanes[i][j][0];
                facet->numBorders = 4;
                facet->borderPlanes[0] = borders[CM_PATCH_EDGE_BOTTOM];
                facet->borderNoAdjust[0] = noAdjust[CM_PATCH_EDGE_BOTTOM];
                facet->borderPlanes[1] = borders[CM_PATCH_EDGE_RIGHT];
                facet->borderNoAdjust[1] = noAdjust[CM_PATCH_EDGE_RIGHT];
                facet->borderPlanes[2] = borders[CM_PATCH_EDGE_TOP];
                facet->borderNoAdjust[2] = noAdjust[CM_PATCH_EDGE_TOP];
                facet->borderPlanes[3] = borders[CM_PATCH_EDGE_LEFT];
                facet->borderNoAdjust[3] = noAdjust[CM_PATCH_EDGE_LEFT];
                CM_SetBorderInward(facet, grid, gridPlanes, i, j, CM_PATCH_BORDER_INWARD_QUAD);
                if (CM_ValidateFacet(facet)) {
                    CM_AddFacetBevels(facet);
                    numFacets++;
                }
            } else {
                // two seperate triangles
                facet->surfacePlane = gridPlanes[i][j][0];
                facet->numBorders = 3;
                facet->borderPlanes[0] = borders[CM_PATCH_EDGE_BOTTOM];
                facet->borderNoAdjust[0] = noAdjust[CM_PATCH_EDGE_BOTTOM];
                facet->borderPlanes[1] = borders[CM_PATCH_EDGE_RIGHT];
                facet->borderNoAdjust[1] = noAdjust[CM_PATCH_EDGE_RIGHT];
                facet->borderPlanes[2] = gridPlanes[i][j][1];
                if (facet->borderPlanes[2] == -1) {
                    facet->borderPlanes[2] = borders[CM_PATCH_EDGE_TOP];
                    if (facet->borderPlanes[2] == -1) {
                        facet->borderPlanes[2] = CM_EdgePlaneNum(grid, gridPlanes, i, j, CM_PATCH_EDGE_DIAGONAL_DESCENDING);
                    }
                }
                CM_SetBorderInward(facet, grid, gridPlanes, i, j, CM_PATCH_BORDER_INWARD_LOWER_TRIANGLE);
                if (CM_ValidateFacet(facet)) {
                    CM_AddFacetBevels(facet);
                    numFacets++;
                }

                if (numFacets == CM_PATCH_MAX_FACETS) {
                    Com_Error(ERR_DROP, "\x15" "MAX_FACETS");
                }
                facet = &facets[numFacets];
                Com_Memset(facet, 0, sizeof(*facet));

                facet->surfacePlane = gridPlanes[i][j][1];
                facet->numBorders = 3;
                facet->borderPlanes[0] = borders[CM_PATCH_EDGE_TOP];
                facet->borderNoAdjust[0] = noAdjust[CM_PATCH_EDGE_TOP];
                facet->borderPlanes[1] = borders[CM_PATCH_EDGE_LEFT];
                facet->borderNoAdjust[1] = noAdjust[CM_PATCH_EDGE_LEFT];
                facet->borderPlanes[2] = gridPlanes[i][j][0];
                if (facet->borderPlanes[2] == -1) {
                    facet->borderPlanes[2] = borders[CM_PATCH_EDGE_BOTTOM];
                    if (facet->borderPlanes[2] == -1) {
                        facet->borderPlanes[2] = CM_EdgePlaneNum(grid, gridPlanes, i, j, CM_PATCH_EDGE_DIAGONAL_ASCENDING);
                    }
                }
                CM_SetBorderInward(facet, grid, gridPlanes, i, j, CM_PATCH_BORDER_INWARD_UPPER_TRIANGLE);
                if (CM_ValidateFacet(facet)) {
                    CM_AddFacetBevels(facet);
                    numFacets++;
                }
            }
        }
    }

    // copy the results out
    patchCollide->numPlanes = numPlanes;
    patchCollide->numFacets = numFacets;
    patchCollide->facets = Hunk_AllocInternal(numFacets * sizeof(*patchCollide->facets));
    Com_Memcpy(patchCollide->facets, facets, numFacets * sizeof(*patchCollide->facets));
    patchCollide->planes = Hunk_AllocInternal(numPlanes * sizeof(*patchCollide->planes));
    Com_Memcpy(patchCollide->planes, planes, numPlanes * sizeof(*patchCollide->planes));
}

/* Source: CoDUOMP.exe 0x0041ffc0..0x0042038b.
 *
 * Name and signature: exact same-module Mac symbol
 * CM_GeneratePatchCollide. Windows proves the grid dimensions and parity
 * checks, transposed source-to-grid copy, two subdivision passes, native
 * patch-collide allocation, transformed-grid bounds, and one-unit expansion.
 */
patchCollide_t *CM_GeneratePatchCollide(int width, int height, int32_t maxError,
                                        const vec3_t *points, vec3_t bounds[2])
{
    patchCollide_t *pf;
    cGrid_t grid;
    int i, j;

    if (width <= 2 || height <= 2 || !points) {
        Com_Error(ERR_DROP, "\x15" "CM_GeneratePatchFacets: bad parameters: (%i, %i, %p)", width, height, points);
    }

    if (!(width & 1) || !(height & 1)) {
        Com_Error(ERR_DROP, "\x15" "CM_GeneratePatchFacets: even sizes are invalid for quadratic meshes");
    }

    if (width > CM_PATCH_POINT_GRID_SIZE || height > CM_PATCH_POINT_GRID_SIZE) {
        Com_Error(ERR_DROP, "\x15" "CM_GeneratePatchFacets: source is > MAX_GRID_SIZE");
    }

    // build a grid
    grid.width = width;
    grid.height = height;
    grid.wrapWidth = qfalse;
    grid.wrapHeight = qfalse;
    for (i = 0; i < width; i++) {
        for (j = 0; j < height; j++) {
            grid.points[i][j][0] = points[j * width + i][0];
            grid.points[i][j][1] = points[j * width + i][1];
            grid.points[i][j][2] = points[j * width + i][2];
        }
    }

    // subdivide the grid
    CM_SetGridWrapWidth(&grid);
    CM_SubdivideGridColumns(&grid, maxError);
    CM_RemoveDegenerateColumns(&grid);

    CM_TransposeGrid(&grid);

    CM_SetGridWrapWidth(&grid);
    CM_SubdivideGridColumns(&grid, maxError);
    CM_RemoveDegenerateColumns(&grid);

    // we now have a grid of points exactly on the curve
    // the aproximate surface defined by these points will be
    // collided against
    pf = Hunk_AllocInternal(sizeof(*pf));
    ClearBounds(bounds[0], bounds[1]);
    for (i = 0; i < grid.width; i++) {
        for (j = 0; j < grid.height; j++) {
            AddPointToBounds(grid.points[i][j], bounds[0], bounds[1]);
        }
    }

    // generate a bsp tree for the surface
    CM_PatchCollideFromGrid(&grid, pf);

    // expand by one unit for epsilon purposes
    bounds[0][0] -= 1;
    bounds[0][1] -= 1;
    bounds[0][2] -= 1;

    bounds[1][0] += 1;
    bounds[1][1] += 1;
    bounds[1][2] += 1;

    return pf;
}
