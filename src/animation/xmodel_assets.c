#ifndef XMODEL_ASSETS_C_DECLS
#define XMODEL_ASSETS_C_DECLS
#include "animation_private.h"
#include "qcommon/q_endian.h"
#include "collision/collision_trace_bounds.h"
#include "filesystem/filesystem.h"
#include "math/q_math.h"
#include "qcommon/com_sprintf.h"
#include "xanim_asset_load.h"
#include "xmodel.h"
#include "math/vector_macros.h"

#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])

/* XModelPartsPrecache requests 0x68 bytes plus 0x18 per non-root part; only
 * the record header, packed rotations and translations are written. */
#define XMODEL_PARTS_ALLOC_BASE_SIZE 0x68
#define XMODEL_PARTS_ALLOC_CHILD_SIZE 0x18

#include <float.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>

/* binary32 1.0 / 32767.0 (0x005b9b90). */
#define XMODEL_PACKED_QUAT_SCALE 3.0518509447574615e-05f

#define XMODEL_COLLISION_CONTENTS_MASK UINT32_C(0xdfff7ffb)
#define XMODEL_COLLISION_BOUNDS_EPSILON 0.001f
#define XMODEL_TRACE_PLANE_EPSILON 0.125f
#define XMODEL_TRACE_BARYCENTRIC_MIN -0.0010000000474974513f
#define XMODEL_TRACE_BARYCENTRIC_MAX 1.0010000467300415f

/* Runtime objects use pointer-typed XModelPartsData. This carrier supplies
 * only the original i386 header width when preserving the stock allocation. */
typedef struct xmodel_parts_data_stock_i386_layout_s {
    uint32_t partNameTableSlotAddress;
    int16_t rootPartCount;
    uint8_t padding06[2];
    uint32_t partCollisionsAddress;
    uint32_t baseRotationsAddress;
    uint32_t baseTranslationsAddress;
    uint32_t partStateIndicesAddress;
} xmodel_parts_data_stock_i386_layout_t;

#ifndef XMODEL_TRIANGLE_INDEX_COUNT
#define XMODEL_TRIANGLE_INDEX_COUNT XSURFACE_TRIANGLE_INDEX_COUNT
#endif
enum {
    XMODEL_ASSET_VERSION = 14,
    XMODEL_DEFAULT_BONE_COUNT = 1,
    XMODEL_DEFAULT_LOD_COUNT = 1,
    XMODEL_DEFAULT_SURFACE_COUNT = 1,
    XMODEL_DEFAULT_VERTEX_COUNT = 3,
    XMODEL_NO_SINGLE_BONE = -1,
    XMODEL_TRACE_NO_HIT = -1,
    XMODEL_BONE_INDEX_SHIFT = 6,
    XMODEL_BONE_USAGE_SHIFT = 3,
    XMODEL_BONE_USAGE_MASK = 7,
    XMODEL_BONE_USAGE_CAPACITY =
        XSURFACE_BONE_USAGE_WORD_COUNT * 32,
    XMODEL_MAX_BONES = 127,
    XMODEL_PART_NAME_STRING_TYPE = 10,
    XMODEL_SURFACE_NAME_STRING_TYPE = 8,
    XMODEL_BOUNDS_CORNER_COUNT = 8
};

#endif /* XMODEL_ASSETS_C_DECLS */

#if !defined(XMODEL_ASSETS_C_PIECE) || XMODEL_ASSETS_C_PIECE == 1
/* The default-model assets are one object: CoDUOMP.exe 0x00b8d378..0x00b8d4ff and Linux coduo_lnxded
 * 0x084567e0..0x08456967 hold every member at the same offset (Linux aligns the object, not its 0x48-
 * and 0x68-byte members, to 32 bytes; retail's two large members are not 8-aligned), so they are not
 * separate definitions. Name chosen for region-1 key order (no source name known). */
typedef struct XModelDefaultGlob_s {
    XModelPartNameTable partNameTable;
    XModelPartNameTableSlot partNameSlot;
    XSurface surface;
    XSurface *surfacePtrs[XMODEL_DEFAULT_SURFACE_COUNT];
    XModelInfo info;
    XModelPartsData parts;
    XModelSurfsData surfs;
    XModelPartColl partCollision;
    XModel model;
    fileData_t partsEntry;
    XModelSurfs surfsEntry;
    XSurfaceRigidVert rigidVertices[XMODEL_DEFAULT_VERTEX_COUNT];
    vec2_t texCoords[XMODEL_DEFAULT_VERTEX_COUNT];
    /* +0x17c: two bytes before the triangle indices in both layouts (Windows 0x00b8d4f4, Linux
     * 0x0845695c); no code in either binary reads or writes them. */
    uint16_t unreferenced;
    XSurfaceTriangle triangles[XMODEL_DEFAULT_SURFACE_COUNT];
    uint8_t partStateIndices[XMODEL_DEFAULT_BONE_COUNT];
    uint16_t surfaceNames[XMODEL_DEFAULT_SURFACE_COUNT];
} XModelDefaultGlob;

XModelDefaultGlob xmodel_defaultGlob;
/* Explicit zero: retail region 2 0x0389fe70 (with xmodel_optimizeEnabled at 0x0389fe74). */
XModelSurfsData *xmodel_surfsCloneHead = 0;
/* Windows CoDUOMP.exe 0x00b8d4f8 and Linux coduo_lnxded
 * RVA 0x000af330 both initialize this missing-asset policy latch to true. */
qboolean xmodel_enforceExist = qtrue;
/* Original writable (.data) 0x005cd1a4..0x005cd1af: an unreferenced { 1, 1, 1 } between xmodel_enforceExist
 * and the effects/generic-parser data (no CoDUOMP.exe code addresses it). Its owner unit (xmodel, xsurface or
 * effects) and name are unproven; it is kept here for the .data layout. */
vec3_t xmodelUnreferencedOnes = { 1.0f, 1.0f, 1.0f };
qboolean xmodel_optimizeEnabled = 0;


/* Sources: CoDUOMP.exe 0x0049ee10..0x0049f099;
 * coduo_lnxded 0x080c4658..0x080c4892.
 * Name: same-module Mac symbol XModelGetBasePose. The scale literal is the
 * exact float stored at original Windows .rdata bits 0x38000100.
 *
 * Windows inlines the quaternion and point transforms while Linux calls the
 * stock shared helpers. Both sides store the packed rotations to binary32
 * before quaternion multiplication and store every helper result to the same
 * binary32 DObjSkelMat fields. Calling the Windows shared helpers
 * therefore preserves each platform's finite arithmetic without duplicating
 * this common control flow. */
/* Retail rounds each packed lane through a binary32 stack store (0x0049ee9b)
 * and the inlined QuatMultiply reads the quaternion back from memory: the
 * /Op shape. */

/* Source: CoDUOMP.exe 0x0049cd50..0x0049cd55.
 * Name: exact same-module Mac symbol XModelEnforceExist. The destination is
 * the cl_xmodelcheck value read by XModel precache paths. */
void XModelEnforceExist(qboolean enforce)
{
    xmodel_enforceExist = enforce;
}

/* Source: CoDUOMP.exe 0x0049cd60..0x0049cd6e.
 * Name: exact same-module Mac symbol XModelBad. The standalone body compares
 * model->info with the process-wide default collision payload at
 * 0x00b8d3bc. */
qboolean XModelBad(const XModel *model)
{
    return model->info == &xmodel_defaultGlob.info
               ? qtrue
               : qfalse;
}

/* Source: CoDUOMP.exe 0x0049cd70..0x0049cd75.
 * Name: same-module Mac symbol XModelSetOptimize.  XModelPrecache consumes the
 * stored flag before preprocessing loaded surface data. */
void XModelSetOptimize(qboolean enabled)
{
    xmodel_optimizeEnabled = enabled;
}
#endif

#if !defined(XMODEL_ASSETS_C_PIECE) || XMODEL_ASSETS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0049d090..0x0049d0ee, exporter-gap recovery. */
void ReadBlend(XSurface *surface, XSimpleBlendInfo *blend,
               const uint8_t **position)
{
    int32_t boneIndex;

    boneIndex = *(const int16_t *)*position;
    ((uint8_t *)surface->boneUsage)[boneIndex >> XMODEL_BONE_USAGE_SHIFT] |= 1 << (boneIndex & XMODEL_BONE_USAGE_MASK);
    blend->boneMatrixOffset = boneIndex << XMODEL_BONE_INDEX_SHIFT;
    *position += sizeof(int16_t);
    blend->position[0] = *(const float *)*position;
    *position += sizeof(float);
    blend->position[1] = *(const float *)*position;
    *position += sizeof(float);
    blend->position[2] = *(const float *)*position;
    *position += sizeof(float);
}

/* Source: CoDUOMP.exe 0x0049d0f0..0x0049d1dd. */
void XSurfaceUnstrip(const XStripInfo *strips,
                     XSurfaceTriangle *triangles)
{
    const uint16_t *stripIndex;
    int32_t strip;
    int32_t vertexCount;
    int32_t vertex;
    uint16_t tri[XMODEL_TRIANGLE_INDEX_COUNT];

    stripIndex = strips->stripIndices;
    for (strip = 0; strip < strips->stripCount; strip++) {
        vertexCount = strips->stripVertexCounts[strip];
        tri[0] = stripIndex[0];
        tri[1] = stripIndex[1];
        tri[2] = stripIndex[2];
        stripIndex += XMODEL_TRIANGLE_INDEX_COUNT;
        if (tri[0] != tri[1] && tri[0] != tri[2] && tri[1] != tri[2]) {
            (*triangles)[0] = tri[0];
            (*triangles)[1] = tri[1];
            (*triangles)[2] = tri[2];
            triangles++;
        }

        for (vertex = XMODEL_TRIANGLE_INDEX_COUNT; vertex < vertexCount; vertex++) {
            tri[0] = tri[2];
            tri[2] = *stripIndex++;
            if (tri[0] != tri[1] && tri[0] != tri[2] && tri[1] != tri[2]) {
                (*triangles)[0] = tri[0];
                (*triangles)[1] = tri[1];
                (*triangles)[2] = tri[2];
                triangles++;
            }

            if (++vertex >= vertexCount)
                break;

            tri[1] = tri[2];
            tri[2] = *stripIndex++;
            if (tri[0] != tri[1] && tri[0] != tri[2] && tri[1] != tri[2]) {
                (*triangles)[0] = tri[0];
                (*triangles)[1] = tri[1];
                (*triangles)[2] = tri[2];
                triangles++;
            }
        }
    }
}

/* Sources: CoDUOMP.exe 0x0049d1e0..0x0049d769;
 * coduo_lnxded 0x080c1d6c..0x080c23bc.
 * Retail reads every field through *position, copies the strip records into
 * two _alloca scratch arrays and trusts every count in the stream.
 * coduo_lnxded wraps this function's 7 shorts and 10 floats (and ReadBlend's bone index and position) in the
 * xmodel unit's LittleShort/LittleFloat statics (0x080c1d6c..0x080c23bc, 0x080c1b12). The six header shorts are
 * restored; adding the vertex-loop short/floats, or ReadBlend's four alone, re-rolls the strip-count loop's
 * base/index order (0x0049d2f2 movzx [ecx+eax]; replays x1..x5), so they stay
 * plain reads. */
void XModelReadSurface(XSurface *surface, const uint8_t **position,
                       void *(*alloc)(size_t size))
{
    /* coduo_lnxded 0x080c1d6c declares these locals in this order. */
    int i;
    int k;
    uint16_t *indices;
    int weightedPointCount;
    uint8_t *vertex;
    XSurfaceTexCoord *texCoord;
    XSurfaceWeightedPoint *point;
    int16_t compactVertexCount;
    int boneIndex;
    unsigned char vertexCount;
    int indexCount;
    int offset;
    XStripInfo strips;

    surface->tileMode = **position;
    (*position)++;
    surface->vertexCount = LittleShort(*(const int16_t *)*position);
    *position += sizeof(int16_t);
    surface->triangleCount = LittleShort(*(const int16_t *)*position);
    *position += sizeof(int16_t);
    strips.stripCount = LittleShort(*(const int16_t *)*position);
    *position += sizeof(int16_t);
    boneIndex = LittleShort(*(const int16_t *)*position);
    *position += sizeof(int16_t);
    Com_Memset(surface->boneUsage, 0, sizeof(surface->boneUsage));

    if (boneIndex == XMODEL_NO_SINGLE_BONE) {
        weightedPointCount = LittleShort(*(const int16_t *)*position);
        *position += sizeof(int16_t);
        compactVertexCount = LittleShort(*(const int16_t *)*position);
        *position += sizeof(int16_t);
        surface->boneIndex = XMODEL_NO_SINGLE_BONE;
        surface->vertexData.blendPrimaryStream =
            (uint8_t *)alloc(surface->vertexCount * sizeof(XSurfaceBlendVert) - compactVertexCount * sizeof(float));
        surface->weightedPoints = (XSurfaceWeightedPoint *)alloc(weightedPointCount * sizeof(XSurfaceWeightedPoint));
        surface->texCoords = (XSurfaceTexCoord *)alloc(surface->vertexCount * sizeof(XSurfaceTexCoord));
    } else {
        surface->boneIndex = boneIndex << XMODEL_BONE_INDEX_SHIFT;
        ((uint8_t *)surface->boneUsage)[boneIndex >> XMODEL_BONE_USAGE_SHIFT] |= 1 << (boneIndex & XMODEL_BONE_USAGE_MASK);
        weightedPointCount = 0;
        surface->vertexData.rigidVertices = (XSurfaceRigidVert *)alloc(surface->vertexCount * sizeof(XSurfaceRigidVert));
        surface->weightedPoints = NULL;
        surface->texCoords = (XSurfaceTexCoord *)alloc(surface->vertexCount * sizeof(XSurfaceTexCoord));
    }

    indexCount = 0;
    offset = 0;
    for (i = 0; i < strips.stripCount; i++) {
        vertexCount = (*position)[offset];
        indexCount += vertexCount;
        offset += vertexCount * sizeof(uint16_t) + 1;
    }

    strips.stripVertexCounts = (const uint8_t *)_alloca(strips.stripCount);
    strips.stripIndices = (const uint16_t *)_alloca(indexCount * sizeof(uint16_t));
    indices = (uint16_t *)strips.stripIndices;
    for (i = 0; i < strips.stripCount; i++) {
        vertexCount = **position;
        ((uint8_t *)strips.stripVertexCounts)[i] = vertexCount;
        (*position)++;
        memcpy(indices, *position, vertexCount * sizeof(uint16_t));
        *position += vertexCount * sizeof(uint16_t);
        indices += vertexCount;
    }

    texCoord = surface->texCoords;
    vertex = surface->vertexData.blendPrimaryStream;
    for (k = 0; k < surface->vertexCount; k++) {
        ((XSurfaceRigidVert *)vertex)->normal[0] = *(const float *)*position;
        *position += sizeof(float);
        ((XSurfaceRigidVert *)vertex)->normal[1] = *(const float *)*position;
        *position += sizeof(float);
        ((XSurfaceRigidVert *)vertex)->normal[2] = *(const float *)*position;
        *position += sizeof(float);
        (*texCoord)[0] = *(const float *)*position;
        *position += sizeof(float);
        (*texCoord)[1] = *(const float *)*position;
        *position += sizeof(float);
        if (boneIndex == XMODEL_NO_SINGLE_BONE) {
            ((XSurfaceBlendVert *)vertex)->additiveWeightCount = *(const int16_t *)*position;
            *position += sizeof(int16_t);
            ReadBlend(surface, &((XSurfaceBlendVert *)vertex)->blend, position);
            if (((XSurfaceBlendVert *)vertex)->additiveWeightCount) {
                ((XSurfaceBlendVert *)vertex)->primaryWeight = *(const float *)*position;
                *position += sizeof(float);
                vertex += sizeof(XSurfaceBlendVert);
            } else {
                vertex += sizeof(XSurfaceBlendVertNoWeight);
            }
            texCoord++;
        } else {
            ((XSurfaceRigidVert *)vertex)->position[0] = *(const float *)*position;
            *position += sizeof(float);
            ((XSurfaceRigidVert *)vertex)->position[1] = *(const float *)*position;
            *position += sizeof(float);
            ((XSurfaceRigidVert *)vertex)->position[2] = *(const float *)*position;
            *position += sizeof(float);
            vertex += sizeof(XSurfaceRigidVert);
            texCoord++;
        }
    }

    point = surface->weightedPoints;
    for (k = 0; k < weightedPointCount; k++) {
        ReadBlend(surface, &point->blend, position);
        point->weight = *(const float *)*position;
        *position += sizeof(float);
        point++;
    }

    if (surface->triangleCount & 1) {
        surface->triangleCount++;
        surface->triangles = (XSurfaceTriangle *)alloc(surface->triangleCount * sizeof(XSurfaceTriangle));
        XSurfaceUnstrip(&strips, surface->triangles);
        surface->triangles[surface->triangleCount - 1][0] = surface->triangles[surface->triangleCount - 2][2];
        surface->triangles[surface->triangleCount - 1][1] = surface->triangles[surface->triangleCount - 2][2];
        surface->triangles[surface->triangleCount - 1][2] = surface->triangles[surface->triangleCount - 2][2];
    } else {
        surface->triangles = (XSurfaceTriangle *)alloc(surface->triangleCount * sizeof(XSurfaceTriangle));
        XSurfaceUnstrip(&strips, surface->triangles);
    }
}

/* Source: CoDUOMP.exe 0x0049d770..0x0049d7fe.
 * Name: exact same-module Mac symbol XModelCreateDefaultSurface. */
void XModelCreateDefaultSurface(XSurface *surface)
{
    int32_t vertex;
    XSurfaceRigidVert *vert;
    XSurfaceTexCoord *texCoord;

    surface->triangleCount = XMODEL_DEFAULT_SURFACE_COUNT;
    surface->vertexCount = XMODEL_DEFAULT_VERTEX_COUNT;
    Com_Memset(surface->boneUsage, 0, sizeof(surface->boneUsage));
    surface->vertexData.rigidVertices = xmodel_defaultGlob.rigidVertices;
    surface->texCoords = xmodel_defaultGlob.texCoords;
    surface->boneIndex = 0;
    surface->weightedPoints = NULL;
    surface->triangles = xmodel_defaultGlob.triangles;

    xmodel_defaultGlob.triangles[0][0] = 0;
    xmodel_defaultGlob.triangles[0][1] = 1;
    xmodel_defaultGlob.triangles[0][2] = 2;

    vert = surface->vertexData.rigidVertices;
    texCoord = surface->texCoords;
    for (vertex = 0; vertex < surface->vertexCount; vertex++) {
        vert->normal[0] = 1.0f;
        vert->normal[1] = 0.0f;
        vert->normal[2] = 0.0f;
        (*texCoord)[0] = 0.0f;
        (*texCoord)[1] = 0.0f;
        vert->position[0] = 0.0f;
        vert->position[1] = 0.0f;
        vert->position[2] = 0.0f;
        vert++;
        texCoord++;
    }
}

/* Source: CoDUOMP.exe 0x0049d800..0x0049d8ac.
 * Name: exact same-module Mac symbol XModelCreateDefaultParts. */
fileData_t *XModelCreateDefaultParts(void)
{
    xmodel_defaultGlob.parts.baseRotations = NULL;
    xmodel_defaultGlob.parts.baseTranslations = NULL;
    xmodel_defaultGlob.partStateIndices[0] = 0;
    xmodel_defaultGlob.partNameTable.count = XMODEL_DEFAULT_BONE_COUNT;
    xmodel_defaultGlob.partNameTable.handles[0] = 0;
    xmodel_defaultGlob.partNameSlot.partNameTable = &xmodel_defaultGlob.partNameTable;
    xmodel_defaultGlob.parts.partNameTableSlot = &xmodel_defaultGlob.partNameSlot;
    xmodel_defaultGlob.parts.rootPartCount = XMODEL_DEFAULT_BONE_COUNT;
    xmodel_defaultGlob.parts.partStateIndices = xmodel_defaultGlob.partStateIndices;

    xmodel_defaultGlob.partCollision.mins[0] = -16.0f;
    xmodel_defaultGlob.partCollision.mins[1] = -16.0f;
    xmodel_defaultGlob.partCollision.mins[2] = -16.0f;
    xmodel_defaultGlob.partCollision.maxs[0] = 16.0f;
    xmodel_defaultGlob.partCollision.maxs[1] = 16.0f;
    xmodel_defaultGlob.partCollision.maxs[2] = 16.0f;
    xmodel_defaultGlob.parts.partCollisions = &xmodel_defaultGlob.partCollision;

    xmodel_defaultGlob.partsEntry.freeData = NULL;
    xmodel_defaultGlob.partsEntry.data.xmodelParts = &xmodel_defaultGlob.parts;
    xmodel_defaultGlob.partsEntry.name = XMODEL_DEFAULT_NAME;
    return &xmodel_defaultGlob.partsEntry;
}

/* Source: CoDUOMP.exe 0x0049d8b0..0x0049d8f8, exporter-gap recovery.
 * Name: exact same-module Mac symbol XModelCreateDefaultSurfs. */
XModelSurfs *XModelCreateDefaultSurfs(void)
{
    xmodel_defaultGlob.surfs.surfaceCount = XMODEL_DEFAULT_SURFACE_COUNT;
    xmodel_defaultGlob.surfacePtrs[0] = &xmodel_defaultGlob.surface;
    xmodel_defaultGlob.surfs.surfaces = xmodel_defaultGlob.surfacePtrs;
    XModelCreateDefaultSurface(&xmodel_defaultGlob.surface);

    xmodel_defaultGlob.surfsEntry.surfs = &xmodel_defaultGlob.surfs;
    xmodel_defaultGlob.surfsEntry.freeData = NULL;
    xmodel_defaultGlob.surfsEntry.name = XMODEL_DEFAULT_NAME;
    return &xmodel_defaultGlob.surfsEntry;
}

/* Source: CoDUOMP.exe 0x0049d900..0x0049d9a8.
 * Name: same-module Mac overload XModelCreateDefault(XModel_s *). */
void XModelCreateDefault(XModel *model)
{
    XModelInfo *info;
    int32_t lodIndex;
    int32_t surfIndex;

    info = &xmodel_defaultGlob.info;
    info->parts = XModelCreateDefaultParts();
    for (lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; lodIndex++) {
        info->lodRecords[lodIndex].surfs = NULL;
        info->lodRecords[lodIndex].name = "";
        info->lodRecords[lodIndex].distance = 0.0f;
        info->lodRecords[lodIndex].surfaceCount = XMODEL_DEFAULT_SURFACE_COUNT;
        info->lodRecords[lodIndex].surfaceNameTable = xmodel_defaultGlob.surfaceNames;
        for (surfIndex = 0; surfIndex < XMODEL_DEFAULT_SURFACE_COUNT; surfIndex++)
            info->lodRecords[lodIndex].surfaceNameTable[surfIndex] = 0;
    }

    info->lodRecords[0].surfs = XModelCreateDefaultSurfs();
    model->freeData = NULL;
    model->info = info;
    info->modelFileCount = 0;
    info->lodCount = XMODEL_DEFAULT_LOD_COUNT;
}

/* Source: CoDUOMP.exe 0x0049d9b0..0x0049d9cc, exporter-gap recovery.
 * Name: same-module Mac overload XModelCreateDefault(void). The trailing
 * underscore is the C spelling that distinguishes it from the pointer-taking
 * overload above; it is not a compatibility alias. */
XModel *XModelCreateDefault_(void)
{
    XModelCreateDefault(&xmodel_defaultGlob.model);
    xmodel_defaultGlob.model.name = XMODEL_DEFAULT_NAME;
    return &xmodel_defaultGlob.model;
}

/* Source: CoDUOMP.exe 0x0049d9d0..0x0049da26.
 * Name and clone ownership match the reconstructed Linux engine function. */
XModelSurfs *XModelSurfsCloneSurfs(const XModelSurfs *modelSurfs,
                                   void *(*alloc)(size_t size))
{
    XModelSurfsData *clone;
    XModelSurfs *entry;

    clone = (XModelSurfsData *)alloc(sizeof(*clone));
    clone->surfaceCount = modelSurfs->surfs->surfaceCount;
    clone->surfaces = (XSurface **)alloc(clone->surfaceCount * sizeof(clone->surfaces[0]));
    Com_Memcpy(clone->surfaces, modelSurfs->surfs->surfaces, clone->surfaceCount * sizeof(clone->surfaces[0]));
    clone->next = xmodel_surfsCloneHead;
    xmodel_surfsCloneHead = clone;

    entry = (XModelSurfs *)alloc(sizeof(*entry));
    entry->surfs = clone;
    entry->freeData = XModelSurfsFree;
    entry->name = modelSurfs->name;
    return entry;
}

/* Source: CoDUOMP.exe 0x0049da30..0x0049dc2e. */
XModelSurfs *XModelSurfsPrecache(const char *name,
                                 void *(*alloc)(size_t size))
{
    XModelSurfs *modelSurfs;
    char filename[XMODEL_PATH_BUFFER_SIZE];
    void *buf;
    const uint8_t *pos;
    int version;
    int16_t numsurfs;
    XModelSurfsData *surfs;
    XSurface *surface;
    int i;

    modelSurfs = (XModelSurfs *)FS_GetDataForFile("xmodelsurfs", name, "");
    if (!modelSurfs) {
        if (xmodel_enforceExist) {
            Com_Error(ERR_DROP, "\x15" "Cannot precache 'xmodelsurfs/%s'.\n"
                      "you may need to get latest and run converter to fix", name);
        } else {
            Com_Printf("ERROR: Cannot precache 'xmodelsurfs/%s'", name);
        }
        return NULL;
    }

    if (modelSurfs->surfs) {
        return XModelSurfsCloneSurfs(modelSurfs, alloc);
    }

    // retail formats the path with an unbounded sprintf
    sprintf(filename, "xmodelsurfs/%s", name);
    if (FS_ReadFile(filename, &buf) < 0) {
        Com_Error(ERR_DROP, "\x15" "Cannot find 'xmodelsurfs/%s'.", name);
        return NULL;
    }

    pos = (const uint8_t *)buf;
    version = LittleShort(*(const int16_t *)pos);
    pos += sizeof(int16_t);
    if (version != XMODEL_ASSET_VERSION) {
        FS_FreeFile(buf);
        Com_Error(ERR_DROP, "\x15" "xmodelsurfs '%s' out of date (version %d, expecting %d)",
                  name, version, XMODEL_ASSET_VERSION);
        return NULL;
    }

    numsurfs = LittleShort(*(const int16_t *)pos);
    pos += sizeof(int16_t);
    surfs = (XModelSurfsData *)alloc(sizeof(*surfs));
    surfs->surfaceCount = numsurfs;
    surfs->surfaces = (XSurface **)alloc(numsurfs * sizeof(surfs->surfaces[0]));
    surface = (XSurface *)alloc(numsurfs * sizeof(*surface));
    for (i = 0; i < numsurfs; i++) {
        surfs->surfaces[i] = &surface[i];
        XModelReadSurface(surfs->surfaces[i], &pos, alloc);
    }

    FS_FreeFile(buf);
    modelSurfs->surfs = surfs;
    modelSurfs->freeData = XModelSurfsFree;
    surfs->next = xmodel_surfsCloneHead;
    xmodel_surfsCloneHead = surfs;
    return modelSurfs;
}

/* Source: CoDUOMP.exe 0x0049dc30..0x0049dff4. */
fileData_t *XModelPartsPrecache(const char *name,
                                void *(*alloc)(size_t size))
{
    /* coduo_lnxded 0x080c2abe declares these locals in this order. */
    XModelPartsData *parts;
    fileData_t *modelParts;
    char filename[XMODEL_PATH_BUFFER_SIZE];
    void *buf;
    const uint8_t *pos;
    XModelPartNameTableSlot *slot;
    XModelPartNameTable *nameTable;
    uint16_t *names;
    uint8_t *deltas;
    XModelPartColl *partColl;
    int16_t numBones;
    int16_t numRootBones;
    int16_t numChildBones;
    int i;
    vec3_t *trans;
    float *mins;
    float *maxs;
    float *center;
    int len;
    int parentIndex;
    int version;
    xanim_int16_vec4_t *quats;
    vec3_t delta;

    modelParts = FS_GetDataForFile("xmodelparts", name, "");
    if (!modelParts) {
        if (xmodel_enforceExist) {
            Com_Error(ERR_DROP, "\x15" "Cannot precache 'xmodelparts/%s'.\n"
                      "you may need to get latest and run converter to fix", name);
        } else {
            Com_Printf("ERROR: Cannot precache 'xmodelparts/%s'", name);
        }
        return NULL;
    }
    if (modelParts->data.generic) {
        return modelParts;
    }

    // retail formats the path with an unbounded sprintf and trusts every
    // count, link, and string in the stream
    sprintf(filename, "xmodelparts/%s", name);
    if (FS_ReadFile(filename, &buf) < 0) {
        Com_Error(ERR_DROP, "\x15" "Cannot find 'xmodelparts/%s'.", name);
        return NULL;
    }

    pos = (const uint8_t *)buf;
    version = LittleShort(*(const int16_t *)pos);
    pos += sizeof(int16_t);
    if (version != XMODEL_ASSET_VERSION) {
        FS_FreeFile(buf);
        Com_Error(ERR_DROP, "\x15" "xmodelparts '%s' out of date (version %d, expecting %d)",
                  name, version, XMODEL_ASSET_VERSION);
        return NULL;
    }

    numChildBones = LittleShort(*(const int16_t *)pos);
    pos += sizeof(int16_t);
    numRootBones = LittleShort(*(const int16_t *)pos);
    pos += sizeof(int16_t);
    numBones = numRootBones + numChildBones;

    nameTable = (XModelPartNameTable *)alloc(sizeof(*nameTable) - sizeof(nameTable->handles[0]) + numBones * sizeof(nameTable->handles[0]));
    nameTable->count = numBones;
    if (numBones >= XMODEL_MAX_BONES + 1) {
        Com_Error(ERR_DROP, "\x15" "xmodel '%s' has more than %d bones", name, XMODEL_MAX_BONES);
        return NULL;
    }

    slot = (XModelPartNameTableSlot *)alloc(sizeof(*slot) - sizeof(slot->parentPartDeltas[0]) + numChildBones * sizeof(slot->parentPartDeltas[0]));
    slot->partNameTable = nameTable;
    deltas = slot->parentPartDeltas;

    parts = (XModelPartsData *)alloc(XMODEL_PARTS_ALLOC_BASE_SIZE + numChildBones * XMODEL_PARTS_ALLOC_CHILD_SIZE);
    parts->partNameTableSlot = slot;
    parts->baseRotations = (xanim_int16_vec4_t *)(parts + 1);
    parts->baseTranslations = numChildBones ? (vec3_t *)&parts->baseRotations[numChildBones] : NULL;
    parts->partStateIndices = (uint8_t *)alloc(numBones);
    parts->rootPartCount = numRootBones;
    partColl = (XModelPartColl *)alloc(numBones * sizeof(*partColl));

    quats = parts->baseRotations;
    trans = parts->baseTranslations;
    names = nameTable->handles;
    for (i = numRootBones; i < numBones; i++, quats++, trans++, deltas++) {
        parentIndex = *pos;
        pos++;
        *deltas = i - parentIndex;
        VectorCopy((const float *)pos, *trans);
        pos += sizeof(vec3_t);
        (*trans)[0] = LittleFloat((*trans)[0]);
        (*trans)[1] = LittleFloat((*trans)[1]);
        (*trans)[2] = LittleFloat((*trans)[2]);
        ReadQuat((const int16_t *)pos, quats);
        pos += 3 * sizeof(int16_t);
    }

    for (i = 0; i < numBones; i++) {
        len = strlen((const char *)pos) + 1;
        names[i] = SL_GetStringOfLen((const char *)pos, 0, len, XMODEL_PART_NAME_STRING_TYPE);
        pos += len;
        mins = partColl[i].mins;
        VectorCopy((const float *)pos, mins);
        pos += sizeof(vec3_t);
        mins[0] = LittleFloat(mins[0]);
        mins[1] = LittleFloat(mins[1]);
        mins[2] = LittleFloat(mins[2]);
        maxs = partColl[i].maxs;
        VectorCopy((const float *)pos, maxs);
        pos += sizeof(vec3_t);
        maxs[0] = LittleFloat(maxs[0]);
        maxs[1] = LittleFloat(maxs[1]);
        maxs[2] = LittleFloat(maxs[2]);
        center = partColl[i].center;
        VectorAdd(mins, maxs, center);
        VectorScale(center, 0.5f, center);
        VectorSubtract(maxs, center, delta);
        partColl[i].radiusSq = DotProduct(delta, delta);
    }

    memcpy(parts->partStateIndices, pos, numBones);
    pos += numBones;

    FS_FreeFile(buf);
    parts->partCollisions = partColl;
    modelParts->data.xmodelParts = parts;
    modelParts->freeData = XModelPartsFree;
    return modelParts;
}

/* Source: CoDUOMP.exe 0x0049e000..0x0049e0b6; coduo_lnxded 0x080c3310.
 * Name: exact same-module Mac symbol XModelLoadConfigFile. Linux calls the unit's LittleShort, LittleFloat (7)
 * and LittleLong statics on these reads; Mac calls LittleFloat 7 times. */
const uint8_t *XModelLoadConfigFile(const char *name,
                                    const uint8_t *cursor,
                                    XModelConfig *header)
{
    int32_t version;
    int32_t lodIndex;

    version = LittleShort(*(const int16_t *)cursor);
    cursor += sizeof(int16_t);
    if (version != XMODEL_ASSET_VERSION) {
        Com_Error(ERR_DROP,
                  "\x15" "xmodel '%s' out of date (version %d, "
                  "expecting %d)",
                  name, version, XMODEL_ASSET_VERSION);
        return NULL;
    }

    header->mins[0] = LittleFloat(*(const float *)cursor);
    cursor += sizeof(float);
    header->mins[1] = LittleFloat(*(const float *)cursor);
    cursor += sizeof(float);
    header->mins[2] = LittleFloat(*(const float *)cursor);
    cursor += sizeof(float);
    header->maxs[0] = LittleFloat(*(const float *)cursor);
    cursor += sizeof(float);
    header->maxs[1] = LittleFloat(*(const float *)cursor);
    cursor += sizeof(float);
    header->maxs[2] = LittleFloat(*(const float *)cursor);
    cursor += sizeof(float);

    for (lodIndex = 0; lodIndex < XMODEL_LOD_COUNT; ++lodIndex) {
        header->lods[lodIndex].distance = LittleFloat(*(const float *)cursor);
        cursor += sizeof(float);
        strcpy(header->lods[lodIndex].name, (const char *)cursor);
        cursor += strlen((const char *)cursor) + 1;
    }
    header->modelFileCount = LittleLong(*(const int32_t *)cursor);
    cursor += sizeof(int32_t);
    return cursor;
}

/* Sources: CoDUOMP.exe 0x0049e0c0..0x0049e24d;
 * coduo_lnxded 0x080c34b2..0x080c37f6. The decimal epsilon is the exact float
 * encoded by original .rdata bits 0x3a83126f.
 * Name: exact same-module Mac symbol XModelLoadCollData. Linux converts the five counts/ints with LittleLong
 * and the eighteen floats with LittleFloat; Mac calls LittleFloat 18 times. */
const uint8_t *XModelLoadCollData(
    const uint8_t *cursor, XModelInfo *collision,
    void *(*alloc)(size_t size))
{
    int surfaceIndex;
    int facetIndex;
    XModelCollSurf *surface;
    XModelCollTri *facet;

    collision->collisionSurfaceCount = LittleLong(*(const int *)cursor);
    cursor += 4;
    collision->contents = 0;
    if (!collision->collisionSurfaceCount) {
        collision->collisionSurfaces = NULL;
        return cursor;
    }

    collision->collisionSurfaces = (XModelCollSurf *)alloc(collision->collisionSurfaceCount * sizeof(XModelCollSurf));
    for (surfaceIndex = 0; surfaceIndex < collision->collisionSurfaceCount; ++surfaceIndex) {
        surface = &collision->collisionSurfaces[surfaceIndex];
        surface->numCollTris = LittleLong(*(const int *)cursor);
        cursor += 4;
        surface->collTris = (XModelCollTri *)alloc(surface->numCollTris * sizeof(XModelCollTri));
        for (facetIndex = 0; facetIndex < surface->numCollTris; ++facetIndex) {
            facet = &surface->collTris[facetIndex];
            facet->planes[0].normal[0] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[0].normal[1] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[0].normal[2] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[0].distance = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[1].normal[0] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[1].normal[1] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[1].normal[2] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[1].distance = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[2].normal[0] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[2].normal[1] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[2].normal[2] = LittleFloat(*(const float *)cursor);
            cursor += 4;
            facet->planes[2].distance = LittleFloat(*(const float *)cursor);
            cursor += 4;
        }

        surface->expandedMins[0] = LittleFloat(*(const float *)cursor) - XMODEL_COLLISION_BOUNDS_EPSILON;
        cursor += 4;
        surface->expandedMins[1] = LittleFloat(*(const float *)cursor) - XMODEL_COLLISION_BOUNDS_EPSILON;
        cursor += 4;
        surface->expandedMins[2] = LittleFloat(*(const float *)cursor) - XMODEL_COLLISION_BOUNDS_EPSILON;
        cursor += 4;
        surface->expandedMaxs[0] = LittleFloat(*(const float *)cursor) + XMODEL_COLLISION_BOUNDS_EPSILON;
        cursor += 4;
        surface->expandedMaxs[1] = LittleFloat(*(const float *)cursor) + XMODEL_COLLISION_BOUNDS_EPSILON;
        cursor += 4;
        surface->expandedMaxs[2] = LittleFloat(*(const float *)cursor) + XMODEL_COLLISION_BOUNDS_EPSILON;
        cursor += 4;
        surface->basePoseIndex = LittleLong(*(const int *)cursor);
        cursor += 4;
        surface->contents = LittleLong(*(const int *)cursor) & XMODEL_COLLISION_CONTENTS_MASK;
        cursor += 4;
        surface->surfaceFlags = LittleLong(*(const int *)cursor);
        cursor += 4;
        collision->contents |= surface->contents;
    }
    return cursor;
}

/* Source: CoDUOMP.exe 0x0049e250..0x0049e26c. */
qboolean XModelExists(const char *name)
{
    return FS_GetDataForFile("xmodel", name, "") != NULL
               ? qtrue
               : qfalse;
}

/* Source: CoDUOMP.exe 0x0049e270..0x0049e614.
 * Retail formats the path with an unbounded sprintf, reads the model stream
 * without an extent check, and trusts the serialized surface and bone
 * references of the separate parts and surfs files. */
XModel *XModelPrecache(const char *name, xmodel_load_mode_t loadMode,
                      void *(*alloc)(size_t size),
                      void *(*optionalAlloc)(size_t size))
{
    XModel *model;
    XModelInfo *info;
    XModelLodInfo *lod;
    char filename[XMODEL_PATH_BUFFER_SIZE];
    void *buf;
    XModelConfig config;
    const uint8_t *pos;
    int nameLen[XMODEL_LOD_COUNT];
    int totalNameLen;
    char *lodName;
    const char *surfName;
    int i;
    int j;

    model = (XModel *)FS_GetDataForFile("xmodel", name, "");
    if (!model) {
        if (xmodel_enforceExist) {
            Com_Error(ERR_DROP, "\x15" "Cannot precache 'xmodel/%s'.\n"
                      "you may need to get latest and run converter to fix", name);
            return NULL;
        }
        Com_Printf("ERROR: Cannot precache 'xmodel/%s'", name);
        return XModelCreateDefault_();
    }

    info = model->info;
    if (!info) {
        sprintf(filename, "xmodel/%s", name);
        if (FS_ReadFile(filename, &buf) < 0) {
            Com_Error(ERR_DROP, "\x15" "Cannot find 'xmodel/%s'.", name);
            return NULL;
        }

        pos = XModelLoadConfigFile(name, (const uint8_t *)buf, &config);
        if (!pos) {
            FS_FreeFile(buf);
            return NULL;
        }

        totalNameLen = 0;
        for (i = 0; i < XMODEL_LOD_COUNT; i++) {
            nameLen[i] = strlen(config.lods[i].name) + 1;
            totalNameLen += nameLen[i];
        }

        info = (XModelInfo *)alloc(sizeof(*info) + totalNameLen);
        pos = XModelLoadCollData(pos, info, alloc);
        info->lodCount = 0;

        lodName = (char *)(info + 1);
        for (i = 0; i < XMODEL_LOD_COUNT; i++) {
            strcpy(lodName, config.lods[i].name);
            info->lodRecords[i].name = lodName;
            if (info->lodRecords[i].name[0]) {
                info->lodCount++;
                info->lodRecords[i].surfaceCount = *(const int16_t *)pos;
                pos += sizeof(int16_t);
                info->lodRecords[i].surfaceNameTable =
                    (uint16_t *)alloc(info->lodRecords[i].surfaceCount * sizeof(info->lodRecords[i].surfaceNameTable[0]));
                for (j = 0; j < info->lodRecords[i].surfaceCount; j++) {
                    surfName = (const char *)pos;
                    pos += strlen(surfName) + 1;
                    info->lodRecords[i].surfaceNameTable[j] = SL_GetString_(surfName, 0, XMODEL_SURFACE_NAME_STRING_TYPE);
                }
            } else {
                info->lodRecords[i].surfaceNameTable = NULL;
            }
            info->lodRecords[i].distance = config.lods[i].distance;
            lodName += nameLen[i];
        }

        FS_FreeFile(buf);
        VectorCopy(config.mins, info->mins);
        VectorCopy(config.maxs, info->maxs);
        info->modelFileCount = config.modelFileCount;
        model->info = info;
        model->freeData = XModelFree;
        info->lodRecords[0].surfs = NULL;
        info->lodRecords[1].surfs = NULL;
        info->lodRecords[2].surfs = NULL;
    } else if (info == &xmodel_defaultGlob.info) {
        return model;
    }

    info->parts = XModelPartsPrecache(info->lodRecords[0].name, alloc);
    if (!info->parts) {
        XModelFree((fileData_t *)model);
        XModelCreateDefault(model);
        return model;
    }

    if (loadMode == XMODEL_LOAD_PARTS_ONLY) {
        return model;
    }

    for (i = 0; i < XMODEL_LOD_COUNT; i++) {
        lod = &info->lodRecords[i];
        if (!lod->name[0]) {
            break;
        }
        lod->surfs = XModelSurfsPrecache(lod->name, alloc);
        if (!lod->surfs) {
            XModelFree((fileData_t *)model);
            XModelCreateDefault(model);
            return model;
        }
        if (xmodel_optimizeEnabled && loadMode == XMODEL_LOAD_SURFACES_PREPROCESSED) {
            XModelOptimize(lod->surfs->surfs, optionalAlloc);
        }
    }
    return model;
}

/* Source: CoDUOMP.exe 0x0049e620..0x0049e68a.
 * Name: exact same-module Mac symbol XModelClearData. Allocator-range pointer
 * comparisons are intentionally expressed as integer addresses. */
void XModelClearData(void *rangeStart, void *rangeEnd)
{
    XModelSurfsData **prev;
    XModelSurfsData *surfs;
    XSurface *surface;
    int i;

    prev = &xmodel_surfsCloneHead;
    for (surfs = xmodel_surfsCloneHead; surfs; surfs = surfs->next) {
        if ((void *)surfs >= rangeStart && (void *)surfs < rangeEnd) {
            *prev = surfs->next;
            continue;
        }

        for (i = 0; i < surfs->surfaceCount; i++) {
            surface = surfs->surfaces[i];
            if (!surface)
                continue;
            if ((void *)surface->optimizedDataNV >= rangeStart &&
                (void *)surface->optimizedDataNV < rangeEnd)
                surface->optimizedDataNV = NULL;
            if ((void *)surface->optimizedDataATI >= rangeStart &&
                (void *)surface->optimizedDataATI < rangeEnd)
                surface->optimizedDataATI = NULL;
        }
        prev = &surfs->next;
    }
}
#endif

#if !defined(XMODEL_ASSETS_C_PIECE) || XMODEL_ASSETS_C_PIECE == 3
/* Sources: CoDUOMP.exe 0x0049e8e0, 0x0049e930 and 0x0049e9a0: the retained
 * copies of the per-vertex transforms XSurfaceGetVerts inlines.  No retail or
 * Mac symbol names them; the Linux XSurfaceGetVerts calls them (coduo_lnxded
 * 0x080c5086, 0x080c5132, 0x080c5204). */
void XSurfaceTransformPoint43(const vec3_t in, const DObjSkelMat *mat, vec3_t out)
{
    out[0] = in[0] * mat->axis[0][0] + in[1] * mat->axis[1][0] + in[2] * mat->axis[2][0] + mat->origin[0];
    out[1] = in[0] * mat->axis[0][1] + in[1] * mat->axis[1][1] + in[2] * mat->axis[2][1] + mat->origin[1];
    out[2] = in[0] * mat->axis[0][2] + in[1] * mat->axis[1][2] + in[2] * mat->axis[2][2] + mat->origin[2];
}

void XSurfaceAccumulateWeightedPoint43(const vec3_t in, float weight, const DObjSkelMat *mat, vec3_t out)
{
    out[0] = (in[0] * mat->axis[0][0] + in[1] * mat->axis[1][0] + in[2] * mat->axis[2][0] + mat->origin[0]) * weight + out[0];
    out[1] = (in[0] * mat->axis[0][1] + in[1] * mat->axis[1][1] + in[2] * mat->axis[2][1] + mat->origin[1]) * weight + out[1];
    out[2] = (in[0] * mat->axis[0][2] + in[1] * mat->axis[1][2] + in[2] * mat->axis[2][2] + mat->origin[2]) * weight + out[2];
}

void XSurfaceTransformNormal43(const vec3_t in, const DObjSkelMat *mat, vec3_t out)
{
    out[0] = in[0] * mat->axis[0][0] + in[1] * mat->axis[1][0] + in[2] * mat->axis[2][0];
    out[1] = in[0] * mat->axis[0][1] + in[1] * mat->axis[1][1] + in[2] * mat->axis[2][1];
    out[2] = in[0] * mat->axis[0][2] + in[1] * mat->axis[1][2] + in[2] * mat->axis[2][2];
}
#endif

#if !defined(XMODEL_ASSETS_C_PIECE) || XMODEL_ASSETS_C_PIECE == 4
/* Sources: CoDUOMP.exe 0x0049ea40..0x0049ece6;
 * coduo_lnxded 0x080c4342..0x080c4512.
 * Name: same-module Mac symbol XSurfaceGetVerts. */
void XSurfaceGetVerts(const XSurface *surface,
                      const DObjSkelMat *basePose,
                      vec3_t *outVerts, vec2_t *outTexCoords,
                      vec3_t *outNormals)
{
    const uint8_t *vert;
    int32_t boneOffset;
    const DObjSkelMat *pose;
    const XSurfaceWeightedPoint *weightedPoint;
    int32_t vertexCount;
    int32_t weightCount;
    const DObjSkelMat *mat;

    /* 0x0049ea4d..0x0049ea5a: the vertex stream and bone offset are read
     * before the texcoord copy; retail copies vertexCount * 8 bytes with no
     * count test. */
    vert = surface->vertexData.blendPrimaryStream;
    boneOffset = XSurfaceGetBoneIndex(surface);
    if (outTexCoords)
        memcpy(outTexCoords, surface->texCoords, surface->vertexCount * sizeof(surface->texCoords[0]));

    if (boneOffset != XMODEL_NO_SINGLE_BONE) {
        pose = (const DObjSkelMat *)(const void *)((const uint8_t *)basePose + boneOffset);
        for (vertexCount = surface->vertexCount; vertexCount; vertexCount--) {
            if (outNormals) {
                XSurfaceTransformNormal43(((const XSurfaceRigidVert *)(const void *)vert)->normal, pose, *outNormals);
                outNormals++;
            }
            XSurfaceTransformPoint43(((const XSurfaceRigidVert *)(const void *)vert)->position, pose, *outVerts);
            vert += sizeof(XSurfaceRigidVert);
            outVerts++;
        }
        return;
    }

    weightedPoint = surface->weightedPoints;
    for (vertexCount = surface->vertexCount; vertexCount; vertexCount--) {
        const XSurfaceBlendVert *blend = (const XSurfaceBlendVert *)(const void *)vert;

        if (outNormals) {
            XSurfaceTransformNormal43(blend->normal, (const DObjSkelMat *)(const void *)((const uint8_t *)basePose + blend->blend.boneMatrixOffset), *outNormals);
            outNormals++;
        }
        /* The named bone matrix and the field-spelled weight
         * test are LTCG numbering levers.  The inlined helpers' parameter
         * copies are numbered after every caller symbol, so `mat` shifts them
         * (bn/bp/acc x-product roles); testing the field and loading
         * weightCount in the weighted branch moves the blend-point in-x/in-y
         * load temps to retail lane order x, z, y.
         * both weight-count reads spelled through `vert`
         * reuse the rigid path's vert+0xc address temporary (one temporary
         * fewer before the primaryWeight address, which then has retail's
         * class: weight loaded first in all three products, 0x0049ec43), and
         * the parenthesised lane-0 product is one code-free node that puts
         * every later temporary back in place. */
        mat = (const DObjSkelMat *)(const void *)((const uint8_t *)basePose + blend->blend.boneMatrixOffset);
        XSurfaceTransformPoint43(blend->blend.position, mat, *outVerts);
        if (!((const XSurfaceBlendVert *)(const void *)vert)->additiveWeightCount) {
            vert += sizeof(XSurfaceBlendVertNoWeight);
        } else {
            weightCount = ((const XSurfaceBlendVert *)(const void *)vert)->additiveWeightCount;
            (*outVerts)[0] = ((*outVerts)[0] * blend->primaryWeight);
            (*outVerts)[1] *= blend->primaryWeight;
            (*outVerts)[2] *= blend->primaryWeight;
            do {
                XSurfaceAccumulateWeightedPoint43(weightedPoint->blend.position, weightedPoint->weight, (const DObjSkelMat *)(const void *)((const uint8_t *)basePose + weightedPoint->blend.boneMatrixOffset), *outVerts);
                weightCount--;
                weightedPoint++;
            } while (weightCount);
            vert += sizeof(XSurfaceBlendVert);
        }
        outVerts++;
    }
}
#endif

#if !defined(XMODEL_ASSETS_C_PIECE) || XMODEL_ASSETS_C_PIECE == 5
#pragma optimize("p", on)
void XModelGetBasePose(const XModel *model,
                       DObjSkelMat *basePose)
{
    /* coduo_lnxded 0x080c4658 declares these locals in this order and walks
     * one parent-delta pointer through both parented loops. */
    int i;
    const XModelPartsData *parts;
    const xanim_int16_vec4_t *quats;
    const vec3_t *trans;
    const XModelPartNameTableSlot *partNameTableSlot;
    int numBones;
    DObjSkelMat *mat;
    const uint8_t *parentDeltas;
    vec4_t quat;

    parts = model->info->parts->data.xmodelParts;
    partNameTableSlot = parts->partNameTableSlot;
    parentDeltas = partNameTableSlot->parentPartDeltas;
    numBones = partNameTableSlot->partNameTable->count;
    quats = parts->baseRotations;
    trans = parts->baseTranslations;
    mat = basePose;
    for (i = parts->rootPartCount; i; --i) {
        mat->axis[0][0] = 0.0f;
        mat->axis[0][1] = 0.0f;
        mat->axis[0][2] = 0.0f;
        mat->axis[0][3] = 1.0f;
        ++mat;
    }
    for (i = numBones - parts->rootPartCount; i; --i) {
        /* 0x0049ee9b: each packed lane is converted to binary32 before the
         * scale multiply. */
        quat[0] = (float)quats->components[0] * XMODEL_PACKED_QUAT_SCALE;
        quat[1] = (float)quats->components[1] * XMODEL_PACKED_QUAT_SCALE;
        quat[2] = (float)quats->components[2] * XMODEL_PACKED_QUAT_SCALE;
        quat[3] = (float)quats->components[3] * XMODEL_PACKED_QUAT_SCALE;
        QuatMultiply(quat, mat[-*parentDeltas].axis[0], mat->axis[0]);
        ++quats;
        ++mat;
        ++parentDeltas;
    }

    /* Retail 0x0049efc4 and Linux 0x080c4795 walk the basePose parameter
     * itself through the last two loops. */
    for (i = parts->rootPartCount; i; --i) {
        basePose->axis[0][0] = 1.0f;
        basePose->axis[0][1] = 0.0f;
        basePose->axis[0][2] = 0.0f;
        basePose->axis[1][0] = 0.0f;
        basePose->axis[1][1] = 1.0f;
        basePose->axis[1][2] = 0.0f;
        basePose->axis[2][0] = 0.0f;
        basePose->axis[2][1] = 0.0f;
        basePose->axis[2][2] = 1.0f;
        /* 0x0049efed..0x0049eff3: Q3 VectorClear order, origin[2] stored first. */
        basePose->origin[0] = basePose->origin[1] = basePose->origin[2] = 0.0f;
        ++basePose;
    }
    parentDeltas = partNameTableSlot->parentPartDeltas;
    for (i = numBones - parts->rootPartCount; i; --i) {
        XModelExpandQuatToAxis(basePose->axis[0]);
        XSurfaceTransformPoint43(*trans, &basePose[-*parentDeltas], basePose->origin);
        ++basePose;
        ++trans;
        ++parentDeltas;
    }
}

/* Sources: CoDUOMP.exe 0x0049f0a0..0x0049f40f;
 * coduo_lnxded 0x080c4892..0x080c4cb2.
 * Name: same-module Mac symbol XModelTraceLine. Constants preserve the exact
 * original float encodings 0x3e000000, 0xba83126f, and 0x3f8020c5. */
#pragma optimize("", on)
int32_t XModelTraceLine(const XModel *model,
                        trace_t *trace,
                        const DObjSkelMat *basePose,
                        const vec3_t start, const vec3_t end,
                        int32_t contentsMask)
{
    int32_t hitPart = XMODEL_TRACE_NO_HIT;
    const XModelInfo *collision = model->info;
    /* coduo_lnxded 0x080c48b1 reads the bone count into an unused local. */
    int32_t numBones = XModelNumBones(model);
    int32_t surfaceIndex;
    /* coduo_lnxded 0x080c4905 keeps one pose pointer for the surface loop
     * and the hit-normal transform. */
    const DObjSkelMat *pose;
    vec3_t worldNormal;
    int32_t axis;

    for (surfaceIndex = 0;
         surfaceIndex < collision->collisionSurfaceCount;
         ++surfaceIndex) {
        const XModelCollSurf *surface =
            &collision->collisionSurfaces[surfaceIndex];
        int32_t partIndex;
        float offset0;
        float offset1;
        float offset2;
        vec3_t localStart;
        vec3_t localEnd;
        vec3_t delta;
        int32_t facetIndex;
        if ((contentsMask & surface->contents) == 0) {
            continue;
        }

        partIndex = surface->basePoseIndex;
        pose = &basePose[partIndex];
        /* Retail 0x49f0fb keeps the three translation differences on the x87
         * stack until the rotated coordinates are stored. */
        offset0 = start[0] - pose->origin[0];
        offset1 = start[1] - pose->origin[1];
        offset2 = start[2] - pose->origin[2];
        localStart[0] = offset0 * pose->axis[0][0] + offset2 * pose->axis[0][2] + offset1 * pose->axis[0][1];
        localStart[1] = offset0 * pose->axis[1][0] + offset1 * pose->axis[1][1] + offset2 * pose->axis[1][2];
        localStart[2] = offset0 * pose->axis[2][0] + offset1 * pose->axis[2][1] + offset2 * pose->axis[2][2];
        offset0 = end[0] - pose->origin[0];
        offset1 = end[1] - pose->origin[1];
        offset2 = end[2] - pose->origin[2];
        localEnd[0] = offset0 * pose->axis[0][0] + offset2 * pose->axis[0][2] + offset1 * pose->axis[0][1];
        localEnd[1] = offset0 * pose->axis[1][0] + offset1 * pose->axis[1][1] + offset2 * pose->axis[1][2];
        localEnd[2] = offset0 * pose->axis[2][0] + offset1 * pose->axis[2][1] + offset2 * pose->axis[2][2];

        delta[0] = localEnd[0] - localStart[0];
        delta[1] = localEnd[1] - localStart[1];
        delta[2] = localEnd[2] - localStart[2];

        if (CM_TraceLineSkipsBox(
                localStart, localEnd, surface->expandedMins,
                surface->expandedMaxs, trace->fraction) != qfalse) {
            continue;
        }

        for (facetIndex = 0;
             facetIndex < surface->numCollTris;
             ++facetIndex) {
            const XModelCollTri *facet =
                &surface->collTris[facetIndex];
            float endDistance;
            float startDistance;
            float hitFraction;
            float planeFraction;
            vec3_t hitPoint;
            float barycentric0;
            float barycentric1;

            /* 0x0049f220 stores each distance but compares the retained
             * x87 value. */
            endDistance = (localEnd[0] * facet->planes[0].normal[0] + localEnd[2] * facet->planes[0].normal[2])
                + localEnd[1] * facet->planes[0].normal[1] - facet->planes[0].distance;
            if (endDistance >= 0.0f) {
                continue;
            }

            startDistance = (localStart[0] * facet->planes[0].normal[0] + localStart[2] * facet->planes[0].normal[2])
                + localStart[1] * facet->planes[0].normal[1] - facet->planes[0].distance;
            if (startDistance <= 0.0f) {
                continue;
            }

            hitFraction = (startDistance - XMODEL_TRACE_PLANE_EPSILON) / (startDistance - endDistance);
            if (hitFraction >= trace->fraction) {
                continue;
            }

            planeFraction = startDistance / (startDistance - endDistance);
            hitPoint[0] = delta[0] * planeFraction + localStart[0];
            hitPoint[1] = delta[1] * planeFraction + localStart[1];
            hitPoint[2] = delta[2] * planeFraction + localStart[2];
            barycentric0 = (hitPoint[2] * facet->planes[1].normal[2] + hitPoint[1] * facet->planes[1].normal[1])
                + hitPoint[0] * facet->planes[1].normal[0] - facet->planes[1].distance;
            if (barycentric0 < XMODEL_TRACE_BARYCENTRIC_MIN || barycentric0 > XMODEL_TRACE_BARYCENTRIC_MAX) {
                continue;
            }

            barycentric1 = (hitPoint[2] * facet->planes[2].normal[2] + hitPoint[1] * facet->planes[2].normal[1])
                + hitPoint[0] * facet->planes[2].normal[0] - facet->planes[2].distance;
            if (barycentric1 < XMODEL_TRACE_BARYCENTRIC_MIN
                || barycentric0 + barycentric1 > XMODEL_TRACE_BARYCENTRIC_MAX) {
                continue;
            }

            trace->startsolid = 0;
            trace->allsolid = 0;
            trace->fraction = hitFraction;
            trace->surfaceFlags = surface->surfaceFlags;
            trace->contents = surface->contents;
            trace->normal[0] = facet->planes[0].normal[0];
            trace->normal[1] = facet->planes[0].normal[1];
            hitPart = partIndex;
            trace->normal[2] = facet->planes[0].normal[2];
        }
    }

    if (hitPart < 0) {
        return XMODEL_TRACE_NO_HIT;
    }
    pose = &basePose[hitPart];
    for (axis = 0; axis < 3; ++axis) {
        worldNormal[axis] = (pose->axis[2][axis] * trace->normal[2] + pose->axis[1][axis] * trace->normal[1])
            + pose->axis[0][axis] * trace->normal[0];
    }
    trace->normal[0] = worldNormal[0];
    trace->normal[1] = worldNormal[1];
    trace->normal[2] = worldNormal[2];
    return hitPart;
}

/* Sources: CoDUOMP.exe 0x0049f410..0x0049f56f;
 * coduo_lnxded 0x080c4cb2..0x080c4e86.
 * Name: same-module Mac symbol XModelGetStaticBounds. */
#pragma optimize("p", on)
qboolean XModelGetStaticBounds(const XModel *model,
                               axis_t transform,
                               vec3_t mins, vec3_t maxs)
{
    const XModelInfo *collision = model->info;
    int32_t surfaceIndex;
    if (collision->collisionSurfaceCount == 0) {
        return qfalse;
    }

    mins[0] = FLT_MAX;
    mins[1] = FLT_MAX;
    mins[2] = FLT_MAX;
    maxs[0] = -FLT_MAX;
    maxs[1] = -FLT_MAX;
    maxs[2] = -FLT_MAX;

    for (surfaceIndex = 0;
         surfaceIndex < collision->collisionSurfaceCount;
         ++surfaceIndex) {
        const XModelCollSurf *surface =
            &collision->collisionSurfaces[surfaceIndex];
        int32_t corner;
        for (corner = 0;
             corner < XMODEL_BOUNDS_CORNER_COUNT;
             ++corner) {
            vec3_t localCorner;
            vec3_t transformedCorner;
            int32_t axis;
            /* Retail 0x49f470..0x49f4ab copies each selected bound through
             * an integer register into the local corner. */
            if (corner & 1) {
                localCorner[0] = surface->expandedMins[0];
            } else {
                localCorner[0] = surface->expandedMaxs[0];
            }
            if (corner & 2) {
                localCorner[1] = surface->expandedMins[1];
            } else {
                localCorner[1] = surface->expandedMaxs[1];
            }
            if (corner & 4) {
                localCorner[2] = surface->expandedMins[2];
            } else {
                localCorner[2] = surface->expandedMaxs[2];
            }
            /* 0x0049f4af..0x0049f503 stores all three transformed corners
             * as binary32 before either bounds comparison. */
            transformedCorner[0] = localCorner[0] * transform[0][0] + localCorner[2] * transform[2][0]
                + localCorner[1] * transform[1][0];
            transformedCorner[1] = localCorner[0] * transform[0][1] + localCorner[2] * transform[2][1]
                + localCorner[1] * transform[1][1];
            transformedCorner[2] = localCorner[2] * transform[2][2] + localCorner[1] * transform[1][2]
                + localCorner[0] * transform[0][2];

            for (axis = 0; axis < 3; ++axis) {
                if (mins[axis] > transformedCorner[axis]) {
                    mins[axis] = transformedCorner[axis];
                }
                if (maxs[axis] < transformedCorner[axis]) {
                    maxs[axis] = transformedCorner[axis];
                }
            }
        }
    }
    return qtrue;
}

#pragma optimize("", on)
#endif
