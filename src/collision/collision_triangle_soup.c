#include "reference_static_assert.h"
#include "compat/coduo_layout.h"
#include "collision_triangle_soup.h"

#include "math/q_math.h"
#include "qcommon/hunk.h"
#include "qcommon/q_shared_types.h"

#include <string.h>

void Com_Error(errorParm_t code, const char *format, ...);


enum {
    CM_TRIANGLE_SOUP_HUNK_ALIGNMENT = 32
};

typedef struct collisionSoupBuildEdge_s {
    int16_t vertexIndices[2];
} collisionSoupBuildEdge_t;

REFERENCE_STATIC_ASSERT_MSG(collision_collision_triangle_soup, __LINE__, __alignof(collisionSoupBuildEdge_t) == 2,
               "i386 soup-build edge alignment changed");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_triangle_soup, __LINE__, CODUO_ARRAY_OFFSET(collisionSoupBuildEdge_t, vertexIndices, 0) == 0x00,
               "i386 soup-build edge first vertex index moved");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_triangle_soup, __LINE__, CODUO_ARRAY_OFFSET(collisionSoupBuildEdge_t, vertexIndices, 1) == 0x02,
               "i386 soup-build edge second vertex index moved");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_triangle_soup, __LINE__, sizeof(collisionSoupBuildEdge_t) == 0x04,
               "i386 soup-build edge size changed");

/* Exact original single-precision constants:
 * 0x005b9eac = 0x31dbe6ff, the coplanar-edge scale;
 * 0x005b9b44/0x005b9b8c = +/-0x3a83126f, approximately +/-0.001. */
#define CM_TRIANGLE_SOUP_COPLANAR_EDGE_SCALE 6.4000000854491645e-09f
#define CM_TRIANGLE_SOUP_POSITIVE_Z_EPSILON 0.0010000000474974513f
#define CM_TRIANGLE_SOUP_NEGATIVE_Z_EPSILON (-0.0010000000474974513f)

/* Original build workspace:
 *   0x008e49b8 collisionSoupBuildEdges
 *   0x009249b8 collisionSoupBuildOppositeVertices
 *   0x009449b8 collisionSoupBuildVertexRemap
 * It is scratch state used only while one terrain triangle soup is built. */
static collisionSoupBuildEdge_t
    collisionSoupBuildEdges[CM_TRIANGLE_SOUP_EDGE_LIMIT]; /* 0x008e49b8 */
static int16_t
    collisionSoupBuildOppositeVertices[CM_TRIANGLE_SOUP_EDGE_LIMIT]; /* 0x009249b8 */
static int16_t
    collisionSoupBuildVertexRemap[CM_TRIANGLE_SOUP_VERTEX_LIMIT]; /* 0x009449b8 */

/* Source: CoDUOMP.exe 0x004239a0..0x004239ca. The descriptive name follows its proven role. The same search is also
 * inlined at 0x00423ac0 and 0x00424120..0x004241dd. */
static int32_t
FindEdge(int32_t edgeCount, const collisionSoupBuildEdge_t *edges, int16_t first, int16_t second)
{
    int32_t edgeIndex;
    for (edgeIndex = 0; edgeIndex < edgeCount; ++edgeIndex) {
        /* coduo_lnxded 0x08053fa4 tests the reversed pair first. */
        if ((edges[edgeIndex].vertexIndices[0] == second &&
             edges[edgeIndex].vertexIndices[1] == first) ||
            (edges[edgeIndex].vertexIndices[0] == first &&
             edges[edgeIndex].vertexIndices[1] == second)) {
            return edgeIndex;
        }
    }

    return -1;
}

/* Source: CoDUOMP.exe 0x004239d0..0x004247b1.
 *
 * Name: exact same-module Mac symbol CM_GenerateTerrainCollide.
 *
 * The PE was link-time registerized: the caller carries vertices in EBX while
 * pushing the other five source arguments. Local order and reuse, the macro
 * vector operations and the three-index naming follow coduo_lnxded
 * 0x0805403e; MSVC 7.1 forms the shared reciprocals of the two scale
 * divisions. */
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

collisionTriangleSoup_t *
CM_GenerateTerrainCollide(int32_t numIndexes, const int16_t *indexes,
                          int32_t numVerts, const vec3_t *verts,
                          vec3_t bounds[2])
{
    collisionTriangleSoup_t *soup;
    collisionSoupVertex_t *soupVerts;
    collisionSoupEdge_t *soupEdges;
    int32_t edgeCount;
    int32_t removedEdgeCount;
    int32_t soupVertCount;
    int32_t edgeIndex;
    vec3_t toFirst;
    vec3_t toSecond;
    vec3_t toOther;
    vec3_t cross;
    float concavity;
    float maxDistSq;
    float distSq[2];
    int32_t i;
    int32_t j;
    vec3_t sdir;
    vec3_t tdir;
    float slen;
    float tlen;
    float dot;
    float scale;
    uint8_t hasNegativeZ;
    uint8_t hasPositiveZ;
    int16_t i0;
    int16_t i1;
    int16_t i2;

    if (numIndexes % CM_TRIANGLE_VERTEX_COUNT)
        Com_Error(ERR_DROP, "\x15" "CM_GenerateTerrainCollide: numIndexes % 3 != 0, corrupt bsp?");
    if ((uint32_t)numVerts >= CM_TRIANGLE_SOUP_VERTEX_LIMIT)
        Com_Error(ERR_DROP, "\x15" "CM_GenerateTerrainCollide: too many vertices");

    edgeCount = 0;
    removedEdgeCount = 0;
    for (i = 0; i < numIndexes; i += CM_TRIANGLE_VERTEX_COUNT) {
        for (j = 0; j < CM_TRIANGLE_VERTEX_COUNT; j++) {
            i0 = indexes[i + j];
            i1 = indexes[i + (j + 1) % CM_TRIANGLE_VERTEX_COUNT];
            i2 = indexes[i + (j + 2) % CM_TRIANGLE_VERTEX_COUNT];
            if (i0 == i1)
                Com_Error(ERR_DROP, "\x15" "CM_GenerateTerrainCollide: degenerate triangle, corrupt bsp?");

            edgeIndex = FindEdge(edgeCount, collisionSoupBuildEdges, i0, i1);
            /* if/else, not `continue`: coduo_lnxded 0x080541e8 and Mac 0x39dc0+0x144 cannot separate the two, and
             * only the else arm gives retail's quotient/soupVertCount registers (0x00423de4). */
            if (edgeIndex < 0) {
                if ((uint32_t)edgeCount >= CM_TRIANGLE_SOUP_EDGE_LIMIT)
                    Com_Error(ERR_DROP, "\x15" "CM_GenerateTerrainCollide: too many edges");
                collisionSoupBuildEdges[edgeCount].vertexIndices[0] = i0;
                collisionSoupBuildEdges[edgeCount].vertexIndices[1] = i1;
                collisionSoupBuildOppositeVertices[edgeCount] = i2;
                edgeCount++;
            } else {
                VectorSubtract(verts[i0], verts[i2], toFirst);
                VectorSubtract(verts[i1], verts[i2], toSecond);
                VectorSubtract(verts[collisionSoupBuildOppositeVertices[edgeIndex]], verts[i2], toOther);
                CrossProduct(toSecond, toFirst, cross);
                concavity = DotProduct(cross, toOther);
                if (concavity > 0) {
                    distSq[0] = VectorDistanceSquared(verts[i0], verts[collisionSoupBuildOppositeVertices[edgeIndex]]);
                    distSq[1] = VectorDistanceSquared(verts[i1], verts[collisionSoupBuildOppositeVertices[edgeIndex]]);
                    maxDistSq = distSq[0] > distSq[1] ? distSq[0] : distSq[1];
                    if (maxDistSq * CM_TRIANGLE_SOUP_COPLANAR_EDGE_SCALE > DotProduct(cross, cross)) {
                        edgeCount--;
                        removedEdgeCount++;
                        collisionSoupBuildEdges[edgeIndex].vertexIndices[0] = collisionSoupBuildEdges[edgeCount].vertexIndices[0];
                        collisionSoupBuildEdges[edgeIndex].vertexIndices[1] = collisionSoupBuildEdges[edgeCount].vertexIndices[1];
                        collisionSoupBuildOppositeVertices[edgeIndex] = collisionSoupBuildOppositeVertices[edgeCount];
                    }
                }
            }
        }
    }

    memset(collisionSoupBuildVertexRemap, -1, sizeof(collisionSoupBuildVertexRemap));
    soupVertCount = 0;
    for (i = 0; i < edgeCount; i++) {
        if (collisionSoupBuildVertexRemap[collisionSoupBuildEdges[i].vertexIndices[0]] < 0) {
            collisionSoupBuildVertexRemap[collisionSoupBuildEdges[i].vertexIndices[0]] = soupVertCount;
            soupVertCount++;
        }
        if (collisionSoupBuildVertexRemap[collisionSoupBuildEdges[i].vertexIndices[1]] < 0) {
            collisionSoupBuildVertexRemap[collisionSoupBuildEdges[i].vertexIndices[1]] = soupVertCount;
            soupVertCount++;
        }
    }

    soup = Hunk_AllocInternal(sizeof(*soup) + numIndexes / CM_TRIANGLE_VERTEX_COUNT * sizeof(soup->triangles[0]));
    soupVerts = Hunk_AllocInternal(soupVertCount * sizeof(*soupVerts));
    soupEdges = Hunk_AllocInternal(edgeCount * sizeof(*soupEdges));
    hasNegativeZ = qfalse;
    hasPositiveZ = qfalse;
    soup->triangleCount = numIndexes / CM_TRIANGLE_VERTEX_COUNT;
    for (i = 0; i < soup->triangleCount; i++) {
        /* Retail gives the triangle-loop indices their own frame homes
         * (0x00423e8a), apart from the edge-loop i2 (0x00423a95). */
        int16_t i0, i1, i2;
        i2 = indexes[i * CM_TRIANGLE_VERTEX_COUNT + 0];
        i1 = indexes[i * CM_TRIANGLE_VERTEX_COUNT + 1];
        i0 = indexes[i * CM_TRIANGLE_VERTEX_COUNT + 2];
        PlaneFromPoints(soup->triangles[i].plane.equation, verts[i2], verts[i1], verts[i0]);
        if (soup->triangles[i].plane.components.normal[2] < CM_TRIANGLE_SOUP_NEGATIVE_Z_EPSILON)
            hasNegativeZ = qtrue;
        else if (soup->triangles[i].plane.components.normal[2] > CM_TRIANGLE_SOUP_POSITIVE_Z_EPSILON)
            hasPositiveZ = qtrue;

        VectorSubtract(verts[i1], verts[i2], sdir);
        slen = VectorNormalize(sdir);
        VectorSubtract(verts[i0], verts[i2], tdir);
        tlen = VectorNormalize(tdir);
        dot = DotProduct(sdir, tdir);
        scale = 1 / (1 - dot * dot);
        VectorScale(sdir, scale, sdir);
        VectorScale(tdir, scale, tdir);

        VectorMA(sdir, -dot, tdir, soup->triangles[i].svec);
        VectorScale(soup->triangles[i].svec, 1 / slen, soup->triangles[i].svec);
        /* coduo_lnxded 0x080546f4+ sums x, y, z (DotProduct); retail's y, z, x
         * order is c2's rank sort (code-identical to an
         * explicit (y + z) + x grouping). */
        soup->triangles[i].svec[3] = DotProduct(soup->triangles[i].svec, verts[i2]);
        VectorMA(tdir, -dot, sdir, soup->triangles[i].tvec);
        VectorScale(soup->triangles[i].tvec, 1 / tlen, soup->triangles[i].tvec);
        soup->triangles[i].tvec[3] = DotProduct(soup->triangles[i].tvec, verts[i2]);

        soup->triangles[i].vertices[0] = collisionSoupBuildVertexRemap[i2] >= 0 ? &soupVerts[collisionSoupBuildVertexRemap[i2]] : NULL;
        soup->triangles[i].vertices[1] = collisionSoupBuildVertexRemap[i1] >= 0 ? &soupVerts[collisionSoupBuildVertexRemap[i1]] : NULL;
        soup->triangles[i].vertices[2] = collisionSoupBuildVertexRemap[i0] >= 0 ? &soupVerts[collisionSoupBuildVertexRemap[i0]] : NULL;

        edgeIndex = FindEdge(edgeCount, collisionSoupBuildEdges, i1, i0);
        soup->triangles[i].oppositeEdges[0] = edgeIndex >= 0 ? &soupEdges[edgeIndex] : NULL;
        edgeIndex = FindEdge(edgeCount, collisionSoupBuildEdges, i0, i2);
        soup->triangles[i].oppositeEdges[1] = edgeIndex >= 0 ? &soupEdges[edgeIndex] : NULL;
        edgeIndex = FindEdge(edgeCount, collisionSoupBuildEdges, i2, i1);
        soup->triangles[i].oppositeEdges[2] = edgeIndex >= 0 ? &soupEdges[edgeIndex] : NULL;
    }
    soup->negativeZOnly = hasNegativeZ && !hasPositiveZ;

    ClearBounds(bounds[0], bounds[1]);
    for (i = 0; i < numVerts; i++) {
        AddPointToBounds(verts[i], bounds[0], bounds[1]);
        if (collisionSoupBuildVertexRemap[i] >= 0) {
            soupVerts[collisionSoupBuildVertexRemap[i]].checkcount = 0;
            VectorCopy(verts[i], soupVerts[collisionSoupBuildVertexRemap[i]].position);
        }
    }

    for (i = 0; i < edgeCount; i++) {
        soupEdges[i].checkcount = 0;
        VectorCopy(verts[collisionSoupBuildEdges[i].vertexIndices[0]], soupEdges[i].origin);
        /* The function's other vector macros extend to this subtract; the
         * coduo_lnxded 0x0805403e lanes agree.  With the chained ClearBounds
         * it gives retail's operand roles in the inlined CrossProduct's lane 0
         * (0x00424765, 0x0042477e); against the earlier memcpy ClearBounds it
         * needed a lane-0 (float) cast (171). */
        VectorSubtract(verts[collisionSoupBuildEdges[i].vertexIndices[1]], verts[collisionSoupBuildEdges[i].vertexIndices[0]], soupEdges[i].unitDirection);
        soupEdges[i].length = VectorNormalize(soupEdges[i].unitDirection);
        PerpendicularVector(soupEdges[i].radialAxes[0], soupEdges[i].unitDirection);
        CrossProduct(soupEdges[i].unitDirection, soupEdges[i].radialAxes[0], soupEdges[i].radialAxes[1]);
    }

    return soup;
}
