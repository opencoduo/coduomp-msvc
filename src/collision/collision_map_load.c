#include "reference_static_assert.h"
#include "compat/coduo_layout.h"
#include "collision_map_load.h"

#include "collision_area.h"
#include "collision_map_load_services.h"
#include "collision_patch_build.h"
#include "collision_queries.h"
#include "collision_static_models.h"
#include "collision_triangle_soup.h"
#include "collision_world_sector.h"
#include "filesystem/filesystem.h"
#include "qcommon/hunk.h"
#include "qcommon/bsp_types.h"
#include "qcommon/q_checksum.h"
#include "qcommon/q_cvar.h"
#include "qcommon/q_endian.h"
#include "qcommon/q_memory.h"
#include "qcommon/q_string.h"
#include "q_temp_error_binding.h"

#include <stddef.h>
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
    CM_LOAD_HUNK_ALIGNMENT = 32,
    CM_MAP_NAME_SIZE = 64,
    CM_BSP_LUMP_ALIGNMENT = 4,
    CM_WORLD_MODEL_INDEX = 0,
    CM_BRUSH_AXIAL_SIDE_COUNT = 6,
    CM_MAX_TERRAIN_VERTICES = 65536,
    CM_MAX_TERRAIN_INDICES = 393216,
    CM_LOADING_KEEPALIVE_MASK = 3,
    CM_VISIBILITY_ALIGNMENT = 32
};

REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load, __LINE__, (int32_t)CM_MAP_NAME_SIZE == (int32_t)MAX_QPATH,
               "collision map-name capacity diverged from MAX_QPATH");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load, __LINE__, __alignof(dheader_t) == 4,
               "collision BSP header alignment changed");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load, __LINE__, offsetof(dheader_t, ident) == 0x00,
               "collision BSP header ident moved");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load, __LINE__, offsetof(dheader_t, version) == 0x04,
               "collision BSP header version moved");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load, __LINE__, offsetof(dheader_t, lumps) == 0x08,
               "collision BSP header lump table moved");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load, __LINE__, CODUO_ARRAY_OFFSET(dheader_t, lumps, HEADER_LUMPS - 1) == 0x108,
               "collision BSP header last lump moved");
REFERENCE_STATIC_ASSERT_MSG(collision_collision_map_load, __LINE__, sizeof(dheader_t) == 0x110,
               "collision BSP header size changed");

#define CM_BRUSH_CONTENTS_MASK UINT32_C(0xdfff7ffb)

void Com_DPrintf(const char *format, ...);
void Sys_OutOfMemory(void);

/* Win32 is little-endian: LittleShort/LittleLong/LittleFloat are the inlined
 * identity statics of qcommon/q_endian.h (this unit's copies 0x0041c3d0..0x0041c3f4); the byte-order pass over
 * the BSP header survives in retail only as its empty counting loop (0x0041d70c). */

/* Temporary map-lump owner shared by CM_LoadMapLump and CM_FreeMapLump.
 * The original retained this otherwise-unreferenced pair in the Windows
 * executable at 0x0041d6b0 and 0x0041d780. */
static void *cm_loadedMapLump; /* original 0x008d09a4: region-1 static of the cm_load unit */

/*
 * Complete collision-map/BSP loader shared by the Windows client/listen
 * server and Linux dedicated engine. Direct comparison of CoDUOMP.exe
 * 0x0041c400..0x0041d7d1 with coduo_lnxded
 * 0x0804a06c..0x0804bc57 proves the same fifteen-function loader graph.
 * Linux's intervening CM_Little* calls are identity operations on its
 * authoritative i386 target, and its Hunk_AllocInternal resolves to the same
 * 32-byte aligned allocation used explicitly by Windows. The platform-owned
 * loading keepalive and optional diagnostics are bound at the source edge.
 */

/* Source: CoDUOMP.exe 0x0041cb00..0x0041cc08.
 * Name and lump argument: exact same-module Mac symbol CMod_LoadPlanes.
 * Windows proves the 16-byte disk plane, 20-byte runtime plane, sign-bit
 * accumulation, and axial type selection. */
/* Quake 3 plane types; PlaneTypeForNormal compares against double 1.0. */
#define PLANE_X 0
#define PLANE_Y 1
#define PLANE_Z 2
#define PLANE_NON_AXIAL 3
#define PlaneTypeForNormal(x) (x[0] == 1.0 ? PLANE_X : (x[1] == 1.0 ? PLANE_Y : (x[2] == 1.0 ? PLANE_Z : PLANE_NON_AXIAL)))
#define VIS_HEADER 8

/* Source: CoDUOMP.exe 0x0041c400..0x0041c47d.
 * Name and lump argument: exact same-module Mac symbol CMod_LoadShaders.
 * Windows proves the 72-byte disk/runtime record identity, one-record
 * allocation prefix, 32-byte hunk alignment, and direct byte copy. */
void CMod_LoadShaders(const lump_t *lump)
{
    const dshader_t *in;
    dshader_t *out;
    int32_t i, count;

    in = (const dshader_t *)(cmod_base + lump->fileofs);
    if (lump->filelen % sizeof(*in))
        Com_Error(ERR_DROP, "\x15" "CMod_LoadShaders: funny lump size");
    count = lump->filelen / sizeof(*in);
    if (count < 1)
        Com_Error(ERR_DROP, "\x15" "Map with no shaders");

    /* One leading record is reserved ahead of the published material array. */
    cm.materials = Hunk_AllocInternal((count + 1) * sizeof(*cm.materials));
    cm.materials++;
    cm.numMaterials = count;
    Com_Memcpy(cm.materials, in, count * sizeof(*in));

    /* Quake 3 byte-order pass (coduo_lnxded 0x0804a12d..0x0804a197: LittleLong(1) test, then contentFlags before
     * surfaceFlags; Mac 0x338a0 +0xb8 lwbrx loop). The test folds on little-endian Win32 (retail 0x0041c400). */
    if (LittleLong(1) != 1) {
        out = cm.materials;
        for (i = 0; i < count; i++, in++, out++) {
            out->contentFlags = LittleLong(out->contentFlags);
            out->surfaceFlags = LittleLong(out->surfaceFlags);
        }
    }
}

/* Source: CoDUOMP.exe 0x0041c480..0x0041c611.
 * Name and lump argument: exact same-module Mac symbol CMod_LoadSubmodels.
 * Windows proves the 48-byte disk stride, 40-byte i386 runtime stride,
 * expanded bounds, world-model exception, inline brush-index allocation,
 * and all three 16-bit range checks. */
void CMod_LoadSubmodels(const lump_t *lump)
{
    const dmodel_t *in;
    collisionModel_t *out;
    int32_t *indexes;
    int32_t i, j, count;
    int32_t numLeafBrushes;
    int32_t numLeafSurfaces;
    int32_t firstLeafSurface;

    in = (const dmodel_t *)(cmod_base + lump->fileofs);
    if (lump->filelen % sizeof(*in))
        Com_Error(ERR_DROP, "\x15" "CMod_LoadSubmodels: funny lump size");
    count = lump->filelen / sizeof(*in);
    if (count < 1)
        Com_Error(ERR_DROP, "\x15" "Map with no models");

    cm.cmodels = Hunk_AllocInternal(count * sizeof(*cm.cmodels));
    cm.numSubModels = count;
    if (count > MAX_SUBMODELS)
        Com_Error(ERR_DROP, "\x15" "MAX_SUBMODELS exceeded");

    for (i = 0; i < count; i++, in++) {
        out = &cm.cmodels[i];

        /* spread the mins / maxs by a pixel */
        for (j = 0; j < 3; j++) {
            out->mins[j] = LittleFloat(in->mins[j]) - 1.0f;
            out->maxs[j] = LittleFloat(in->maxs[j]) + 1.0f;
        }

        if (i == CM_WORLD_MODEL_INDEX)
            continue; /* world model doesn't need other info */

        /* make a "leaf" just to hold the model's brushes and surfaces */
        numLeafBrushes = LittleLong(in->numLeafBrushes);
        out->leaf.numLeafBrushes = numLeafBrushes;
        if (out->leaf.numLeafBrushes != numLeafBrushes)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadSubmodels: numLeafBrushes exceeded");

        indexes = Hunk_AllocInternal(numLeafBrushes * sizeof(*indexes));
        out->leaf.firstLeafBrush = indexes - cm.leafbrushes;
        for (j = 0; j < numLeafBrushes; j++)
            indexes[j] = LittleLong(in->firstLeafBrush) + j;

        numLeafSurfaces = LittleLong(in->numLeafSurfaces);
        out->leaf.numLeafTerrainPatches = numLeafSurfaces;
        if (out->leaf.numLeafTerrainPatches != numLeafSurfaces)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadSubmodels: numLeafSurfaces exceeded");

        firstLeafSurface = LittleLong(in->firstLeafSurface);
        out->leaf.firstLeafTerrainPatch = firstLeafSurface;
        if (out->leaf.firstLeafTerrainPatch != firstLeafSurface)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadSubmodels: firstLeafSurface exceeded");
    }
}

/* Source: CoDUOMP.exe 0x0041c620..0x0041c704.
 * Name and lump argument: exact same-module Mac symbol CMod_LoadNodes.
 * Windows proves the 36-byte disk stride, plane-index scaling, two signed
 * 16-bit runtime children, overflow diagnostics, and 32-byte allocation
 * alignment. */
void CMod_LoadNodes(const lump_t *lump)
{
    const dnode_t *in;
    int32_t child;
    collisionNode_t *out;
    int32_t i, j, count;

    in = (const dnode_t *)(cmod_base + lump->fileofs);
    if (lump->filelen % sizeof(*in))
        Com_Error(ERR_DROP, "\x15" "MOD_LoadBmodel: funny lump size");
    count = lump->filelen / sizeof(*in);
    if (count < 1)
        Com_Error(ERR_DROP, "\x15" "Map has no nodes");

    cm.nodes = Hunk_AllocInternal(count * sizeof(*cm.nodes));
    cm.numNodes = count;

    out = cm.nodes;
    for (i = 0; i < count; i++, out++, in++) {
        out->plane = cm.planes + LittleLong(in->planeNum);
        for (j = 0; j < 2; j++) {
            child = LittleLong(in->children[j]);
            out->children[j] = child;
            if (out->children[j] != child)
                Com_Error(ERR_DROP, "\x15" "CMod_LoadNodes: children exceeded");
        }
    }
}

/* Source: CoDUOMP.exe 0x0041c710..0x0041c959.
 * Name and two-lump interface: exact same-module Mac symbol
 * CMod_LoadBrushes. Windows proves the compact 4-byte brush and 8-byte
 * brush-side disk records, six axial sides per brush, 52-byte i386 runtime
 * brush stride, side-plane pointer conversion, material checks, and contents
 * mask. */
void CMod_LoadBrushes(const lump_t *brushLump,
                      const lump_t *brushSideLump)
{
    const dbrush_t *in;
    const dbrushside_t *sideIn;
    collisionBrush_t *out;
    collisionBrushSide_t *sides;
    int i, j, count, sideCount;
    int axis, side;
    int shaderNum;

    in = (const dbrush_t *)(cmod_base + brushLump->fileofs);
    if (brushLump->filelen % sizeof(*in)) {
        Com_Error(ERR_DROP, "\x15" "CMod_LoadBrushes: funny lump size");
    }
    count = brushLump->filelen / sizeof(*in);

    sideIn = (const dbrushside_t *)(cmod_base + brushSideLump->fileofs);
    if (brushSideLump->filelen % sizeof(*sideIn)) {
        Com_Error(ERR_DROP, "\x15" "CMod_LoadBrushes: funny lump size");
    }
    sideCount = brushSideLump->filelen / sizeof(*sideIn) - count * CM_BRUSH_AXIAL_SIDE_COUNT;
    if (sideCount < 0) {
        Com_Error(ERR_DROP, "\x15" "CMod_LoadBrushes: bad side count");
    }

    if (sideCount)
        cm.brushsides = Hunk_AllocInternal(sideCount * sizeof(*cm.brushsides));
    else
        cm.brushsides = NULL;
    cm.numBrushSides = sideCount;
    sides = cm.brushsides;

    cm.brushes = Hunk_AllocInternal((count + 1) * sizeof(*cm.brushes));
    cm.numBrushes = count;

    out = cm.brushes;
    for (i = 0; i < count; i++, out++, in++) {
        out->nonAxialSideCount = LittleLong(in->numSides) - CM_BRUSH_AXIAL_SIDE_COUNT;
        if (out->nonAxialSideCount < 0) {
            Com_Error(ERR_DROP, "\x15" "CMod_LoadBrushes: brush has less than 6 sides");
        }
        out->nonAxialSides = out->nonAxialSideCount ? sides : NULL;

        for (axis = 0; axis < 3; axis++) {
            for (side = 0; side < 2; side++, sideIn++) {
                /* Retail 0x0041c830 stores through one bounds[side][axis]
                 * cursor: mins and maxs are the two rows of one array. */
                (&out->mins)[side][axis] = LittleFloat(sideIn->plane.dist);
                shaderNum = LittleLong(sideIn->shaderNum);
                if (shaderNum < 0 || shaderNum >= cm.numMaterials) {
                    Com_Error(ERR_DROP, "\x15" "CMod_LoadBrushes: bad shaderNum: %i", shaderNum);
                }
                out->axialMaterialIndices[side * 3 + axis] = shaderNum;
                if (out->axialMaterialIndices[side * 3 + axis] != shaderNum) {
                    Com_Error(ERR_DROP, "\x15" "CMod_LoadBrushes: axialShaderNum exceeded");
                }
            }
        }

        for (j = 0; j < out->nonAxialSideCount; j++, sideIn++, sides++) {
            sides->plane = &cm.planes[LittleLong(sideIn->plane.planeNum)];
            sides->materialIndex = LittleLong(sideIn->shaderNum);
            if (sides->materialIndex < 0 || sides->materialIndex >= cm.numMaterials) {
                Com_Error(ERR_DROP, "\x15" "CMod_LoadBrushes: bad shaderNum: %i", sides->materialIndex);
            }
        }

        shaderNum = LittleLong(in->shaderNum);
        if (shaderNum < 0 || shaderNum >= cm.numMaterials) {
            Com_Error(ERR_DROP, "\x15" "CMod_LoadBrushes: bad shaderNum: %i", shaderNum);
        }
        out->contents = cm.materials[shaderNum].contentFlags & CM_BRUSH_CONTENTS_MASK;
    }
}

/* Source: CoDUOMP.exe 0x0041c960..0x0041caf5.
 * Name and lump argument: exact same-module Mac symbol CMod_LoadLeafs.
 * Windows proves the 36-byte disk record, 16-byte runtime record, signed
 * cluster/area/cell narrowing, unsigned brush/terrain range checks, maximum
 * cluster/area tracking, and area/portal allocation sizes. */
void CMod_LoadLeafs(const lump_t *lump)
{
    const dleaf_t *in;
    collisionLeaf_t *out;
    int32_t i, count;
    int32_t cellNum, cluster, area;
    int32_t numLeafBrushes, firstLeafTerrainPatch, numLeafTerrainPatches;

    in = (const dleaf_t *)(cmod_base + lump->fileofs);
    if (lump->filelen % sizeof(*in))
        Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafs: funny lump size");
    count = lump->filelen / sizeof(*in);
    if (count < 1)
        Com_Error(ERR_DROP, "\x15" "Map with no leafs");

    cm.leafs = Hunk_AllocInternal(count * sizeof(*cm.leafs));
    cm.numLeafs = count;

    out = cm.leafs;
    for (i = 0; i < count; i++, in++, out++) {
        cellNum = in->cellNum;
        out->cellNum = cellNum;
        if (out->cellNum != cellNum)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafs: cellnum exceeded");

        cluster = LittleLong(in->cluster);
        out->cluster = cluster;
        if (out->cluster != cluster)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafs: cluster exceeded");

        area = LittleLong(in->area);
        out->area = area;
        if (out->area != area)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafs: area exceeded");

        out->firstLeafBrush = LittleLong(in->firstLeafBrush);
        numLeafBrushes = LittleLong(in->numLeafBrushes);
        out->numLeafBrushes = numLeafBrushes;
        if (out->numLeafBrushes != numLeafBrushes)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafs: numLeafBrushes exceeded");

        firstLeafTerrainPatch = LittleLong(in->firstLeafTerrainPatch);
        out->firstLeafTerrainPatch = firstLeafTerrainPatch;
        if (out->firstLeafTerrainPatch != firstLeafTerrainPatch)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafs: firstLeafSurface exceeded");

        numLeafTerrainPatches = LittleLong(in->numLeafTerrainPatches);
        out->numLeafTerrainPatches = numLeafTerrainPatches;
        if (out->numLeafTerrainPatches != numLeafTerrainPatches)
            Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafs: numLeafSurfaces exceeded");

        if (cluster >= cm.numClusters)
            cm.numClusters = cluster + 1;
        if (area >= cm.numAreas)
            cm.numAreas = area + 1;
    }

    cm.areas = Hunk_AllocInternal(cm.numAreas * sizeof(*cm.areas));
    cm.areaPortals = Hunk_AllocInternal(cm.numAreas * cm.numAreas * sizeof(*cm.areaPortals));
}

void CMod_LoadPlanes(const lump_t *lump)
{
    int32_t i, j;
    cplane_t *out;
    const dplane_t *in;
    int32_t count;
    uint8_t bits;

    in = (const dplane_t *)(cmod_base + lump->fileofs);
    if (lump->filelen % sizeof(*in))
        Com_Error(ERR_DROP, "\x15" "MOD_LoadBmodel: funny lump size");
    count = lump->filelen / sizeof(*in);
    if (count < 1)
        Com_Error(ERR_DROP, "\x15" "Map with no planes");

    cm.planes = Hunk_AllocInternal(count * sizeof(*out));
    cm.numPlanes = count;

    out = cm.planes;
    for (i = 0; i < count; i++, in++, out++) {
        bits = 0;
        for (j = 0; j < 3; j++) {
            out->normal[j] = LittleFloat(in->normal[j]);
            if (out->normal[j] < 0)
                bits |= 1 << j;
        }
        out->dist = LittleFloat(in->dist);
        out->type = PlaneTypeForNormal(out->normal);
        out->signbits = bits;
    }
}

/* Source: CoDUOMP.exe 0x0041cc10..0x0041cc6f.
 * Name and lump argument: exact same-module Mac symbol
 * CMod_LoadLeafBrushes. The extra allocated index is the original loader's
 * sentinel/storage reserve; only the count-addressed entries are copied. */
void CMod_LoadLeafBrushes(const lump_t *lump)
{
    int32_t i;
    int32_t *out;
    const int32_t *in;
    int32_t count;

    in = (const int32_t *)(cmod_base + lump->fileofs);
    if (lump->filelen % sizeof(*in))
        Com_Error(ERR_DROP, "\x15" "MOD_LoadBmodel: funny lump size");
    count = lump->filelen / sizeof(*in);

    /* One extra entry is the original loader's sentinel/storage reserve. */
    cm.leafbrushes = Hunk_AllocInternal((count + 1) * sizeof(*cm.leafbrushes));
    cm.numLeafBrushes = count;
    out = cm.leafbrushes;
    for (i = 0; i < count; i++, in++, out++)
        *out = LittleLong(*in);
}

/* Source: CoDUOMP.exe 0x0041cc70..0x0041cccf.
 * Name and lump argument: exact same-module Mac symbol
 * CMod_LoadLeafSurfaces. */
void CMod_LoadLeafSurfaces(const lump_t *lump)
{
    int32_t i;
    int32_t *out;
    const int32_t *in;
    int32_t count;

    in = (const int32_t *)(cmod_base + lump->fileofs);
    if (lump->filelen % sizeof(*in))
        Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafSurfaces: funny lump size");
    count = lump->filelen / sizeof(*in);

    cm.leafsurfaces = Hunk_AllocInternal(count * sizeof(*cm.leafsurfaces));
    cm.numLeafSurfaces = count;
    out = cm.leafsurfaces;
    for (i = 0; i < count; i++, in++, out++)
        *out = LittleLong(*in);
}

/* Source: CoDUOMP.exe 0x0041ccd0..0x0041d0ab.
 * Name and three-lump interface: exact same-module Mac symbol
 * CMod_LoadLeafCurvesAndTerrain. Windows proves the 16-byte disk descriptor,
 * 44-byte i386 runtime record, curve/terrain branch selector, stack workspace
 * capacities, source offsets, backend calls, and inlined loading keepalive. */
void CMod_LoadLeafCurvesAndTerrain(const lump_t *l, const lump_t *vertLump, const lump_t *indexLump)
{
    int i, j;
    const dterrainPatch_t *in;
    collisionTerrainPatch_t *out;
    const vec3_t *dv;
    const vec3_t *dv_p;
    const int16_t *dindexes;
    const int16_t *di_p;
    int count;
    int width, height;
    int numVerts, numIndexes;
    int shaderNum;
    vec3_t points[CM_MAX_TERRAIN_VERTICES];
    int16_t indexes[CM_MAX_TERRAIN_INDICES];

    in = (const dterrainPatch_t *)(cmod_base + l->fileofs);
    if (l->filelen % sizeof(*in))
        Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: funny lump size");
    count = l->filelen / sizeof(*in);
    dv = (const vec3_t *)(cmod_base + vertLump->fileofs);
    if (vertLump->filelen % sizeof(*dv))
        Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: funny lump size");
    dindexes = (const int16_t *)(cmod_base + indexLump->fileofs);
    if (indexLump->filelen % sizeof(*dindexes))
        Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: funny lump size");

    cm.numTerrainPatches = count;
    cm.terrainPatches = Hunk_AllocInternal(count * sizeof(*cm.terrainPatches));
    out = cm.terrainPatches;

    for (i = 0; i < count; i++, in++, out++) {
        shaderNum = LittleShort(in->shaderNum);
        out->checkcount = 0;
        out->materialIndex = shaderNum;
        out->contents = cm.materials[shaderNum].contentFlags;

        if (in->collisionMode) {
            numVerts = LittleShort(in->data.terrain.numVerts);
            if ((unsigned)numVerts > CM_MAX_TERRAIN_VERTICES)
                Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: more than %i verts in terrain\n",
                          CM_MAX_TERRAIN_VERTICES);
            dv_p = &dv[LittleLong(in->data.terrain.firstVert)];
            for (j = 0; j < numVerts; j++, dv_p++) {
                points[j][0] = LittleFloat((*dv_p)[0]);
                points[j][1] = LittleFloat((*dv_p)[1]);
                points[j][2] = LittleFloat((*dv_p)[2]);
            }

            numIndexes = LittleShort(in->data.terrain.numIndexes);
            if ((unsigned)numIndexes > CM_MAX_TERRAIN_INDICES)
                Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: more than %i indexes in terrain\n",
                          CM_MAX_TERRAIN_INDICES);
            di_p = &dindexes[LittleLong(in->data.terrain.firstIndex)];
            for (j = 0; j < numIndexes; j++)
                indexes[j] = LittleShort(di_p[j]);

            out->curveCollide = NULL;
            out->terrainCollide = CM_GenerateTerrainCollide(numIndexes, indexes, numVerts, points, out->bounds);
        } else {
            width = LittleShort(in->data.curve.width);
            height = LittleShort(in->data.curve.height);
            numVerts = width * height;
            if ((unsigned)numVerts > CM_MAX_TERRAIN_VERTICES)
                Com_Error(ERR_DROP, "\x15" "CMod_LoadLeafpatchesAndTerrain: more than %i verts in curve\n",
                          CM_MAX_TERRAIN_VERTICES);
            dv_p = &dv[LittleLong(in->data.curve.firstVert)];
            for (j = 0; j < numVerts; j++, dv_p++) {
                points[j][0] = LittleFloat((*dv_p)[0]);
                points[j][1] = LittleFloat((*dv_p)[1]);
                points[j][2] = LittleFloat((*dv_p)[2]);
            }

            out->curveCollide = CM_GeneratePatchCollide(width, height, LittleLong(in->data.curve.maxError), points, out->bounds);
            out->terrainCollide = NULL;
        }

        /* Mac 0x36cb0 calls Sys_LoadingKeepAlive here (retail 0x0046bb20); retail inlines it at 0x0041d01f. */
        if ((count & CM_LOADING_KEEPALIVE_MASK) == CM_LOADING_KEEPALIVE_MASK)
            Sys_LoadingKeepAlive();
    }
}

/* Source: CoDUOMP.exe 0x0041d0b0..0x0041d0e4.
 * Name and lump argument: exact same-module Mac symbol
 * CMod_LoadEntityString. */
void CMod_LoadEntityString(const lump_t *lump)
{
    cm.entityString = Hunk_AllocInternal(lump->filelen);
    cm.numEntityChars = lump->filelen;
    Com_Memcpy(cm.entityString, cmod_base + lump->fileofs, lump->filelen);
}

/* Source: CoDUOMP.exe 0x0041d0f0..0x0041d17a.
 * Name and lump argument: exact same-module Mac symbol
 * CMod_LoadVisibility. Windows proves the no-visibility 32-byte cluster
 * rounding and 0xff fill, and the loaded header/data allocation behavior. */
void CMod_LoadVisibility(const lump_t *lump)
{
    int32_t len;
    uint8_t *buf;

    len = lump->filelen;
    if (!len) {
        cm.clusterBytes = (cm.numClusters + CM_VISIBILITY_ALIGNMENT - 1) & ~(CM_VISIBILITY_ALIGNMENT - 1);
        cm.visibility = Hunk_AllocInternal(cm.clusterBytes);
        Com_Memset(cm.visibility, 255, cm.clusterBytes);
        return;
    }

    buf = cmod_base + lump->fileofs;
    cm.vised = qtrue;
    cm.visibility = Hunk_AllocInternal(len);
    cm.numClusters = LittleLong(((int32_t *)buf)[0]);
    cm.clusterBytes = LittleLong(((int32_t *)buf)[1]);
    Com_Memcpy(cm.visibility, buf + VIS_HEADER, len - VIS_HEADER);
}

/* Source: CoDUOMP.exe 0x0041d180..0x0041d3f2.
 * Name and signature: exact same-module Mac symbol CM_LoadMap. The Windows
 * body proves the cvar registration and cache path, complete collision-state
 * reset, 33-lump/version-59 BSP header, loader order, entity-string copy, and
 * final collision/world initialization order. The original clears the one
 * contiguous clipMap_t global with a single Com_Memset (0x0041d245). */
void CM_LoadMap(const char *mapName, qboolean clientLoad,
                int32_t *checksum)
{
    static uint32_t last_checksum; /* Quake 3 name; original 0x008d09a8 */
    char localMapName[CM_MAP_NAME_SIZE];
    void *fileBuffer;
    int32_t fileLength;
    dheader_t header;
    int32_t i;

    if (mapName == NULL || mapName[0] == '\0') {
        Com_Error(
            ERR_DROP,
            "\x15" "CM_LoadMap: NULL name");
    }

    Q_strncpyz(localMapName, mapName, sizeof(localMapName));

    cm_noCurves = Cvar_Get(
        "cm_noCurves", "0", CVAR_CHEAT);
    cm_playerCurveClip = Cvar_Get(
        "cm_playerCurveClip", "1",
        CVAR_ARCHIVE | CVAR_CHEAT);

    Com_DPrintf(
        "CM_LoadMap( %s, %i )\n",
        localMapName, clientLoad);

    if (clientLoad != qfalse &&
        com_sv_running->integer != 0) {
        *checksum = last_checksum;
        return;
    }

    Com_Memset(&cm, 0, sizeof(cm));

    fileLength = FS_ReadFile(
        localMapName, &fileBuffer);
    if (!fileBuffer) {
        Com_Error(ERR_DROP, va("EXE_ERR_COULDNT_LOAD\x15%s", localMapName));
    }

    last_checksum = Com_BlockChecksum(fileBuffer, fileLength);
    *checksum = last_checksum;

    header = *(dheader_t *)fileBuffer;
    for (i = 0; i < sizeof(dheader_t) / 4; i++)
        ((int32_t *)&header)[i] = LittleLong(((int32_t *)&header)[i]);

    if (header.version != BSP_VERSION) {
        Com_Error(ERR_DROP,
                  va("EXE_ERR_WRONG_MAP_VERSION_NUM\x15%s\x15(%i "
                     "\x14" "EXE_ERR_SHOULD_BE\x15 %i)",
                     localMapName, header.version, BSP_VERSION));
    }

    cmod_base = fileBuffer;
    CMod_LoadShaders(
        &header.lumps[BSP_LUMP_SHADERS]);
    CMod_LoadPlanes(
        &header.lumps[BSP_LUMP_PLANES]);
    CMod_LoadBrushes(
        &header.lumps[BSP_LUMP_BRUSHES],
        &header.lumps[BSP_LUMP_BRUSH_SIDES]);
    CMod_LoadNodes(
        &header.lumps[BSP_LUMP_NODES]);
    CMod_LoadLeafs(
        &header.lumps[BSP_LUMP_LEAFS]);
    CMod_LoadLeafBrushes(
        &header.lumps[BSP_LUMP_LEAF_BRUSHES]);
    CMod_LoadLeafSurfaces(
        &header.lumps[BSP_LUMP_LEAF_SURFACES]);
    CMod_LoadLeafCurvesAndTerrain(
        &header.lumps[BSP_LUMP_TERRAIN_PATCHES],
        &header.lumps[BSP_LUMP_TERRAIN_VERTICES],
        &header.lumps[BSP_LUMP_TERRAIN_INDICES]);
    CMod_LoadSubmodels(
        &header.lumps[BSP_LUMP_MODELS]);
    CMod_LoadVisibility(
        &header.lumps[BSP_LUMP_VISIBILITY]);

    CMod_LoadEntityString(
        &header.lumps[BSP_LUMP_ENTITIES]);

    FS_FreeFile(fileBuffer);
    CM_InitBoxHull();
    CM_FloodAreaConnections();
    CM_ClearWorld();
    CM_LoadStaticModels();

    if (clientLoad == qfalse) {
        Q_strncpyz(cm.name, localMapName, sizeof(cm.name));
    }

}

/* Source: CoDUOMP.exe 0x0041d400..0x0041d6a5.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol CM_SaveLump. The renderer import-table
 * call at 0x004c8224 proves the four arguments. The function rebuilds all 33
 * BSP lumps with four-byte alignment, temporarily clears a loose map file's
 * read-only bit, writes the replacement image, and optionally returns its
 * checksum. */
void CM_SaveLump(int32_t lumpIndex, const void *replacementData,
                 int32_t replacementLength, int32_t *checksum)
{
    void *fileBuffer;
    dheader_t header;
    int32_t i;
    uint8_t *newFile;
    int32_t length; /* coduo_lnxded 0x0804b7a2: one variable for size and offset */
    qboolean restoreReadOnly;

    FS_ReadFile(cm.name, &fileBuffer);
    if (!fileBuffer)
        Com_Error(ERR_DROP, va("EXE_ERR_COULDNT_LOAD\x15%s", cm.name));

    header = *(dheader_t *)fileBuffer;
    for (i = 0; i < sizeof(dheader_t) / 4; i++)
        ((int32_t *)&header)[i] = LittleLong(((int32_t *)&header)[i]);

    length = sizeof(header);
    for (i = 0; i < HEADER_LUMPS; i++) {
        if (i == lumpIndex)
            header.lumps[i].filelen = replacementLength;
        length += (header.lumps[i].filelen + (CM_BSP_LUMP_ALIGNMENT - 1)) & ~(CM_BSP_LUMP_ALIGNMENT - 1);
    }

    newFile = Z_MallocInternal(length);

    length = sizeof(header);
    for (i = 0; i < HEADER_LUMPS; i++) {
        if (header.lumps[i].filelen) {
            Com_Memcpy(newFile + length,
                       i != lumpIndex ? (uint8_t *)fileBuffer + header.lumps[i].fileofs : replacementData,
                       header.lumps[i].filelen);
        }
        header.lumps[i].fileofs = length;
        length += (header.lumps[i].filelen + (CM_BSP_LUMP_ALIGNMENT - 1)) & ~(CM_BSP_LUMP_ALIGNMENT - 1);
    }

    for (i = 0; i < sizeof(dheader_t) / 4; i++)
        ((int32_t *)&header)[i] = LittleLong(((int32_t *)&header)[i]);
    Com_Memcpy(newFile, &header, sizeof(header));

    restoreReadOnly = FS_MakeReadOnly(cm.name, qfalse);
    FS_WriteFile(cm.name, newFile, length);
    if (restoreReadOnly)
        FS_MakeReadOnly(cm.name, qtrue);

    if (checksum)
        *checksum = Com_BlockChecksum(newFile, length);

    Z_FreeInternal(newFile);
    FS_FreeFile(fileBuffer);
}

/* Source: CoDUOMP.exe 0x0041d6b0..0x0041d77a.
 * Evidence: repaired executable-gap record.
 * Name and conventional signature: matching recovered Linux engine
 * CM_LoadMapLump. The retained Windows body has no live xrefs and uses an
 * LTCG register assignment for lumpIndex, but proves the header read, relative
 * seek, temporary-hunk allocation, published buffer, and returned byte count. */
int32_t CM_LoadMapLump(int32_t lumpIndex, void **buffer)
{
    int32_t f;
    dheader_t header;
    int32_t i;
    int32_t len;

    FS_FOpenFileRead(cm.name, &f, qfalse);
    if (!f)
        Com_Error(ERR_DROP, va("EXE_ERR_COULDNT_LOAD\x15%s", cm.name));

    FS_Read(&header, sizeof(header), f);
    for (i = 0; i < sizeof(dheader_t) / 4; i++)
        ((int32_t *)&header)[i] = LittleLong(((int32_t *)&header)[i]);

    len = header.lumps[lumpIndex].filelen;
    if (!len) {
        FS_FCloseFile(f);
        return 0;
    }

    FS_Seek(f, header.lumps[lumpIndex].fileofs - sizeof(header), FS_SEEK_ORIGIN_CURRENT);
    cm_loadedMapLump = Hunk_AllocateTempMemoryInternal(len);
    FS_Read(cm_loadedMapLump, len, f);
    FS_FCloseFile(f);
    *buffer = cm_loadedMapLump;
    return len;
}

/* Source: CoDUOMP.exe 0x0041d780..0x0041d7d1.
 * Evidence: repaired executable-gap record.
 * Name and ignored public argument: matching recovered Linux engine
 * CM_FreeMapLump. Windows proves that the saved allocation, rather than the
 * caller's argument, is passed to Hunk_FreeTempMemory. */
void CM_FreeMapLump(void *buffer)
{
    (void)buffer;
    Hunk_FreeTempMemory(cm_loadedMapLump);
}
