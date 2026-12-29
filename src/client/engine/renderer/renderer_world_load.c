#include "reference_static_assert.h"
#include "backend.h"
#include "reference_client_crt.h"

#include "gl_api.h"
#include "gl_state.h"
#include "../platform/crt_boundary.h"
#include "../math/vector_math.h"
#include "math/vector_macros.h"
#include "../system_event.h"
#include "animation/xmodel.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))

enum {
    R_WORLD_SURFACE_SHADER_USAGE = 8,
    R_TRIANGLE_SOUP_INDEX_COUNT = 3,
    R_MAX_INDEXED_LIGHTS_PER_LEAF = 15,
    R_MAX_MAP_CORONAS = 512,
    R_MAX_ENTITY_PAIRS = 64,
    R_CORONA_SHADER_USAGE = 4,
    R_ENTITY_KEY_CHARS = 2048,
    R_ENTITY_VALUE_CHARS = 2048
};

/* The renderer's luminance weights (renderer_init.c). */
extern const vec3_t rendererLuminanceWeights;
#define R_LUMINANCE_RED rendererLuminanceWeights[0]
#define R_LUMINANCE_GREEN rendererLuminanceWeights[1]
#define R_LUMINANCE_BLUE rendererLuminanceWeights[2]
#define R_LOCAL_LIGHT_AMBIENT_SCALE 0.1f
#define R_LOCAL_LIGHT_DIFFUSE_SCALE 0.8f
#define R_RADIANS_TO_DEGREES 57.29577791868205 /* 180 / pi, double */

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, __alignof(dheader_t) == 4,
               "renderer BSP header alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dheader_t, ident) == 0,
               "renderer BSP header ident moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dheader_t, version) == 4,
               "renderer BSP header version moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dheader_t, lumps) == 8,
               "renderer BSP header lump table moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, sizeof(dheader_t) == 272,
               "renderer BSP header layout changed");

/* R_LoadEntities stores each parsed entity as fixed key/value records. Record
 * zero is always the classname pair; the lookup helpers deliberately begin at
 * record one because callers already dispatch on that classname. */
typedef struct renderer_entity_pair_s {
    char key[R_ENTITY_KEY_CHARS];
    char value[R_ENTITY_VALUE_CHARS];
} renderer_entity_pair_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, __alignof(renderer_entity_pair_t) == 1,
               "renderer entity-pair alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_entity_pair_t, key) == 0,
               "renderer entity-pair key moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_entity_pair_t, value) == 2048,
               "renderer entity-pair value moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, sizeof(renderer_entity_pair_t) == 4096,
               "renderer entity-pair layout changed");

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, __alignof(dmodel_t) == 4,
               "renderer disk-submodel alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, sizeof(dmodel_t) == 0x30,
               "renderer disk-submodel layout changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dmodel_t, mins) == 0x00,
               "renderer disk-submodel minimum bounds moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dmodel_t, maxs) == 0x0c,
               "renderer disk-submodel maximum bounds moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dmodel_t, firstSurface) == 0x18,
               "renderer disk-submodel first surface moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dmodel_t, numSurfaces) == 0x1c,
               "renderer disk-submodel surface count moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dmodel_t, firstLeafSurface) == 0x20,
               "renderer disk-submodel first leaf surface moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dmodel_t, numLeafSurfaces) == 0x24,
               "renderer disk-submodel leaf-surface count moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dmodel_t, firstLeafBrush) == 0x28,
               "renderer disk-submodel first leaf brush moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dmodel_t, numLeafBrushes) == 0x2c,
               "renderer disk-submodel leaf-brush count moved");

/* The node and leaf lumps both use 36-byte records. R_LoadNodesAndLeafs
 * consumes only the node prefix and the marked leaf fields. The sibling
 * collision-format declaration identifies the node tail as serialized bounds,
 * but CoDUOMP.exe and coduo_lnxded both advance over it without reading it.
 * The collision loader consumes the other five leaf fields from this same disk
 * record. */
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, __alignof(dnode_t) == 4,
               "renderer disk-node alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dnode_t, planeNum) == 0x00,
               "renderer disk-node plane index moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dnode_t, children) == 0x04,
               "renderer disk-node children moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dnode_t, mins) == 0x0c,
               "renderer disk-node minimum bounds moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dnode_t, maxs) == 0x18,
               "renderer disk-node maximum bounds moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, sizeof(dnode_t) == 0x24,
               "renderer disk-node layout changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, __alignof(dleaf_t) == 4,
               "renderer disk-leaf alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, sizeof(dleaf_t) == 0x24,
               "renderer disk-leaf layout changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t, cluster) == 0x00,
               "renderer disk-leaf cluster moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t, area) == 0x04,
               "renderer disk-leaf area moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t,
                        firstLeafTerrainPatch) == 0x08,
               "renderer disk-leaf first terrain patch moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t,
                        numLeafTerrainPatches) == 0x0c,
               "renderer disk-leaf terrain-patch count moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t, firstLeafBrush) == 0x10,
               "renderer disk-leaf first brush moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t, numLeafBrushes) == 0x14,
               "renderer disk-leaf brush count moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t, cellNum) == 0x18,
               "renderer disk-leaf cell offset moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t, firstLightIndex) == 0x1c,
               "renderer disk-leaf first light moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(dleaf_t, lightCount) == 0x20,
               "renderer disk-leaf light count moved");

/* Serialized type-selected light payload. The shorter variants deliberately
 * remain short: customSpot proves the complete 16-byte union allocation, so
 * the bytes after another active member are alternate storage, not padding in
 * a padded substructure. */
typedef union renderer_disk_light_parameters_u {
    struct {
        float linearAttenuation;            /* payload +0x00 */
    } linearPoint;
    struct {
        float quadraticAttenuation;         /* payload +0x00 */
        float constantAttenuation;          /* payload +0x04 */
    } customPoint;
    struct {
        float cutoffCos;                    /* payload +0x00 */
        int32_t exponent;                   /* payload +0x04 */
    } spot;
    struct {
        float quadraticAttenuation;         /* payload +0x00 */
        float constantAttenuation;          /* payload +0x04 */
        float cutoffCos;                    /* payload +0x08 */
        int32_t exponent;                   /* payload +0x0c */
    } customSpot;
} renderer_disk_light_parameters_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, __alignof(renderer_disk_light_parameters_t) == 4,
               "renderer disk-light parameter alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, sizeof(renderer_disk_light_parameters_t) == 0x10,
               "renderer disk-light parameter allocation changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        linearPoint.linearAttenuation) == 0x00,
               "renderer disk linear attenuation moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        customPoint.quadraticAttenuation) == 0x00,
               "renderer disk custom-point quadratic attenuation moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        customPoint.constantAttenuation) == 0x04,
               "renderer disk custom-point constant attenuation moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        spot.cutoffCos) == 0x00,
               "renderer disk spot cutoff moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        spot.exponent) == 0x04,
               "renderer disk spot exponent moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        customSpot.quadraticAttenuation) == 0x00,
               "renderer disk custom-spot quadratic attenuation moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        customSpot.constantAttenuation) == 0x04,
               "renderer disk custom-spot constant attenuation moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        customSpot.cutoffCos) == 0x08,
               "renderer disk custom-spot cutoff moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_parameters_t,
                        customSpot.exponent) == 0x0c,
               "renderer disk custom-spot exponent moved");

/* Serialized 72-byte static-light record. Windows and both shipped PPC
 * clients consume only +0x00..+0x37. No CoDUOMP renderer path reads the final
 * 16 bytes, and their source meaning remains unproved. */
typedef struct renderer_disk_light_s {
    renderer_light_type_t type;            /* disk +0x00 */
    vec3_t color;                          /* disk +0x04 */
    vec3_t position;                       /* disk +0x10 */
    vec3_t direction;                      /* disk +0x1c */
    renderer_disk_light_parameters_t parameters; /* disk +0x28 */
    uint8_t unconsumed038[16];             /* disk +0x38; renderer-unused */
} renderer_disk_light_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, __alignof(renderer_disk_light_t) == 4,
               "renderer disk-light alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, sizeof(renderer_disk_light_t) == 0x48,
               "renderer disk-light layout changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_t, type) == 0x00,
               "renderer disk-light type moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_t, color) == 0x04,
               "renderer disk-light color moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_t, position) == 0x10,
               "renderer disk-light position moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_t, direction) == 0x1c,
               "renderer disk-light direction moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_t, parameters) == 0x28,
               "renderer disk-light parameters moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_t,
                        parameters.customSpot.cutoffCos) == 0x30,
               "renderer disk-light custom-spot cutoff moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_t,
                        parameters.customSpot.exponent) == 0x34,
               "renderer disk-light custom-spot exponent moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_world_load, __LINE__, offsetof(renderer_disk_light_t, unconsumed038) == 0x38,
               "renderer disk-light unconsumed tail moved");

/* Source: CoDUOMP.exe 0x0050bdf0..0x0050be5e and same-module Mac symbol
 * ParseTriangleSoup at source address 0x10055c00..0x10055cf7.
 * Windows LTCG retains this out-of-line body and also inlines it into
 * R_LoadSurfaces at 0x0050c0e6..0x0050c151. Both builds prove the six source
 * arguments and the same disk-record field accesses. */
void ParseTriangleSoup(
    const dsurface_t *diskSurface,
    renderer_shader_surface_build_t *build,
    const renderer_lightmap_placement_t *lightmapPlacements,
    const drawVert_t *vertices,
    msurface_t *worldSurface,
    const uint16_t *indices)
{
    const renderer_lightmap_placement_t *lightmapPlacement;
    int16_t lightmapNum;
    int32_t numVerts;
    int32_t numIndexes;

    lightmapNum = LittleShort(diskSurface->lightmapNum);
    worldSurface->shader = build->shader;
    if (r_singleShader->integer != 0 &&
        (worldSurface->shader->flags & SHADER_FLAG_SKY) == 0) {
        worldSurface->shader = tr.defaultShader;
    }

    numVerts = diskSurface->numVerts;
    /* Named like numVerts: R_LoadSurfaces' inlined copy loads both counts
     * together before the lightmap test (0x0050c110..0x0050c113). */
    numIndexes = diskSurface->numIndexes;
    if (lightmapNum >= 0)
        lightmapPlacement = &lightmapPlacements[lightmapNum];
    else
        lightmapPlacement = NULL;

    (void)BuildOptimizedSurface(
        worldSurface, build, lightmapPlacement,
        numVerts,
        &vertices[LittleLong(diskSurface->firstVert)],
        numIndexes,
        &indices[LittleLong(diskSurface->firstIndex)]);
}

/* Source: CoDUOMP.exe 0x0050be60..0x0050c240.
 * Name, four-lump/placement signature, ParseTriangleSoup boundary, and
 * Sys_LoadingKeepAlive boundary: exact same-module Mac symbol R_LoadSurfaces.
 * Windows LTCG inlines ShaderForShaderNum, ParseTriangleSoup, and the Win32
 * body of Sys_LoadingKeepAlive; this source restores those original calls. */
void R_LoadSurfaces(
    const lump_t *surfaceLump,
    const lump_t *vertexLump,
    const lump_t *indexLump,
    const renderer_lightmap_placement_t *lightmapPlacements)
{
    const dsurface_t *diskSurfaces =
        (const dsurface_t *)(
            fileBase + surfaceLump->fileofs);
    const drawVert_t *vertices;
    const uint16_t *indices;
    int32_t surfaceCount;
    msurface_t *out;
    int32_t *surfaceGroupMarkers;
    int32_t groupMarker;
    shader_t *skyShader;
    /* 0x0050c20c..0x0050c224 and 0x0050c198..0x0050c1b0: both loop indices
     * are 16-bit, sign-extended for the loop tests. */
    int16_t shaderIndex;
    if (((uint32_t)surfaceLump->filelen %
         sizeof(*diskSurfaces)) != 0) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    /* 0x0050bebe: the count is formed before the vertex-lump test. */
    surfaceCount =
        (int32_t)((uint32_t)surfaceLump->filelen /
                  sizeof(*diskSurfaces));

    vertices =
        (const drawVert_t *)(
            fileBase + vertexLump->fileofs);
    if (((uint32_t)vertexLump->filelen % sizeof(*vertices)) != 0) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }

    indices = (const uint16_t *)(
        fileBase + indexLump->fileofs);
    if (((uint32_t)indexLump->filelen % sizeof(*indices)) != 0) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }

    s_worldData.numsurfaces = surfaceCount;
    if (surfaceCount == 0) {
        ri.Error(ERR_DROP, "\x15LoadMap: no surfaces in %s",
                 s_worldData.name);
    }

    /* 0x0050bf16: the surface array size is reloaded from the global. */
    /* 0x0050bf32..0x0050bf37: the global is stored before the local. */
    out = s_worldData.surfaces = ri.Hunk_Alloc(s_worldData.numsurfaces * sizeof(*out));

    surfaceGroupMarkers =
        ri.Hunk_AllocateTempMemory(
            (size_t)surfaceCount * sizeof(*surfaceGroupMarkers));
    memset(surfaceGroupMarkers, 0,
           (size_t)surfaceCount * sizeof(*surfaceGroupMarkers));

    groupMarker = 0;
    skyShader = NULL;
    for (shaderIndex = 0;
         shaderIndex < s_worldData.numShaders;
         ++shaderIndex) {
        int16_t lightmapIndex;

        for (lightmapIndex = -1;
             lightmapIndex < tr.lightmapCount;
             ++lightmapIndex) {
            int32_t selectedSurfaceCount;
            int32_t totalVertexCount;
            int32_t surfaceIndex;
            shader_t *shader;
            renderer_shader_surface_build_t build;

            ++groupMarker;
            /* 0x0050bfa5..0x0050bfa7: the vertex total is cleared first. */
            totalVertexCount = 0;
            selectedSurfaceCount = 0;

            /* 0x0050bfc0..0x0050c000: 16-bit shader and lightmap compares;
             * retail has no group vertex-count bound here. */
            for (surfaceIndex = 0;
                 surfaceIndex < surfaceCount;
                 ++surfaceIndex) {
                int16_t mappedLightmapIndex;

                if (LittleShort(diskSurfaces[surfaceIndex].shaderNum) != shaderIndex)
                    continue;

                mappedLightmapIndex = LittleShort(diskSurfaces[surfaceIndex].lightmapNum);
                if (mappedLightmapIndex >= 0) {
                    mappedLightmapIndex =
                        lightmapPlacements[mappedLightmapIndex].atlasIndex;
                }
                if (mappedLightmapIndex != lightmapIndex)
                    continue;

                totalVertexCount += diskSurfaces[surfaceIndex].numVerts;
                ++selectedSurfaceCount;
                surfaceGroupMarkers[surfaceIndex] = groupMarker;
            }

            if (totalVertexCount == 0)
                continue;

            shader = ShaderForShaderNum(
                shaderIndex, lightmapIndex,
                R_WORLD_SURFACE_SHADER_USAGE);
            BeginShaderSurfaces(shader, totalVertexCount, &build);

            /* 0x0050c06b and 0x0050c155: the sky test is repeated per
             * surface rather than kept in a local. */
            if (shader->optimalStageIteratorFunc == RB_StageIteratorSky) {
                if (lightmapIndex != -1) {
                    ri.Error(ERR_DROP,
                             "\x15sky shader '%s' has a lightmap\n",
                             shader->name);
                }
                if (skyShader != NULL) {
                    ri.Error(
                        ERR_DROP,
                        "\x15more than one sky shader: at least '%s' and '%s'\n",
                        shader->name, skyShader->name);
                }
                skyShader = shader;
                s_worldData.skySurfaces =
                    ri.Hunk_Alloc(
                        selectedSurfaceCount *
                        sizeof(*s_worldData.skySurfaces));
            }

            for (surfaceIndex = 0;
                 surfaceIndex < surfaceCount;
                 ++surfaceIndex) {
                if (surfaceGroupMarkers[surfaceIndex] != groupMarker)
                    continue;

                ParseTriangleSoup(
                    &diskSurfaces[surfaceIndex], &build,
                    lightmapPlacements, vertices, &out[surfaceIndex],
                    indices);

                if (shader->optimalStageIteratorFunc == RB_StageIteratorSky) {
                    s_worldData.skySurfaces[
                        s_worldData.skySurfaceCount++] =
                        &out[surfaceIndex];
                }
            }
        }

        Sys_LoadingKeepAlive();
    }

    ri.Hunk_FreeTempMemory(surfaceGroupMarkers);
}

/* Source: CoDUOMP.exe 0x0050c240..0x0050c36f.
 * Name, lump signature, and source-level R_AllocModel call: exact same-module
 * Mac symbol R_LoadSubmodels. Windows LTCG inlines R_AllocModel; the original
 * source creates one renderer model named "*n" for every BSP brush model. */
void R_LoadSubmodels(const lump_t *l)
{
    const dmodel_t *in;
    bmodel_t *out;
    model_t *model;
    int i;
    int j;
    int count;

    in = (const dmodel_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    s_worldData.bmodels = out = ri.Hunk_Alloc(count * sizeof(*out));

    /* ORIGINAL_BINARY_BEHAVIOR: retail does not check the R_AllocModel
     * result (0x0050c2bc); a full model table dereferences NULL. */
    for (i = 0; i < count; i++, in++, out++) {
        model = R_AllocModel();
        model->type = MODEL_BMODEL;
        model->bmodel = out;
        Com_sprintf(model->name, sizeof(model->name), "*%d", i);

        for (j = 0; j < 3; j++) {
            out->bounds[0][j] = LittleFloat(in->mins[j]);
            out->bounds[1][j] = LittleFloat(in->maxs[j]);
        }
        out->firstSurface = s_worldData.surfaces + LittleLong(in->firstSurface);
        out->numSurfaces = LittleLong(in->numSurfaces);
    }
}

/* Source: CoDUOMP.exe 0x0050c370..0x0050c3b4.
 * Name and ordinary node/parent signature: exact same-module Mac symbol
 * R_SetParentAndCell. An internal node inherits a concrete cell only when
 * both child subtrees resolve to the same cell. */
void R_SetParentAndCell(mnode_t *node,
                        mnode_t *parent)
{
    node->parent = parent;
    if (node->contents != R_WORLD_NODE_NO_CELL)
        return;

    R_SetParentAndCell(node->data.node.children[0], node);
    R_SetParentAndCell(node->data.node.children[1], node);
    node->cellIndex = R_WORLD_NODE_INTERNAL;
    if (node->data.node.children[0]->cellIndex ==
        node->data.node.children[1]->cellIndex) {
        node->cellIndex = node->data.node.children[0]->cellIndex;
    }
}

/* Source: CoDUOMP.exe 0x0050c3c0..0x0050c594.
 * Name, two-lump signature, disk strides, and R_SetParentAndCell boundary:
 * exact same-module Mac symbol R_LoadNodesAndLeafs. */
void R_LoadNodesAndLeafs(const lump_t *nodeLump,
                         const lump_t *leafLump)
{
    const dnode_t *in;
    const dleaf_t *inLeaf;
    mnode_t *out;
    int i;
    int j;
    int p;
    int numNodes;
    int numLeafs;

    in = (const dnode_t *)(fileBase + nodeLump->fileofs);
    if (nodeLump->filelen % sizeof(dnode_t) ||
        leafLump->filelen % sizeof(dleaf_t)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    numNodes = nodeLump->filelen / sizeof(dnode_t);
    numLeafs = leafLump->filelen / sizeof(dleaf_t);

    out = ri.Hunk_Alloc((numNodes + numLeafs) * sizeof(*out));
    s_worldData.nodes = out;
    s_worldData.numnodes = numNodes + numLeafs;
    s_worldData.numDecisionNodes = numNodes;

    for (i = 0; i < numNodes; i++, in++, out++) {
        p = LittleLong(in->planeNum);
        out->data.node.plane = ri.CM_PlaneForIndex(p);
        out->contents = R_WORLD_NODE_NO_CELL;
        for (j = 0; j < 2; j++) {
            p = LittleLong(in->children[j]);
            if (p >= 0)
                out->data.node.children[j] = s_worldData.nodes + p;
            else
                out->data.node.children[j] = s_worldData.nodes + numNodes + (-1 - p);
        }
    }

    inLeaf = (const dleaf_t *)(fileBase + leafLump->fileofs);
    for (i = 0; i < numLeafs; i++, inLeaf++, out++) {
        out->cellIndex = LittleLong(inLeaf->cellNum);
        out->data.leaf.cluster = LittleLong(inLeaf->cluster);
        if (out->data.leaf.cluster >= s_worldData.numClusters)
            s_worldData.numClusters = out->data.leaf.cluster + 1;

        out->data.leaf.firstLightIndex = LittleLong(inLeaf->firstLightIndex);
        out->data.leaf.lightCount = LittleLong(inLeaf->lightCount);
        out->data.leaf.hasSunLight = qfalse;
        if (out->data.leaf.lightCount &&
            s_worldData.lightIndexes[out->data.leaf.firstLightIndex] < 0) {
            out->data.leaf.firstLightIndex++;
            out->data.leaf.lightCount--;
            out->data.leaf.hasSunLight = qtrue;
        }

        if (out->data.leaf.lightCount > R_MAX_INDEXED_LIGHTS_PER_LEAF) {
            ri.Error(ERR_DROP,
                     "\x15R_LoadNodesAndLeafs: too many lights in leaf. The map needs to be recompiled.");
        }
    }

    R_SetParentAndCell(s_worldData.nodes, NULL);
}

/* Source: CoDUOMP.exe 0x0050c5a0..0x0050c61e.
 * Name and one-lump signature: exact same-module Mac symbol R_LoadShaders.
 * Mac byte-swaps surfaceFlags/contentFlags after the copy; the original
 * Windows body proves that this normalization is a no-op on every maintained
 * little-endian target. */
/* LittleLong is the unit's inlined identity static (qcommon/q_endian.h; body 0x0050aab0). Retail
 * keeps the counted pointer walk of the swap loop (0x0050c611..0x0050c618). */

void R_LoadShaders(const lump_t *l)
{
    int32_t i;
    int32_t count;
    const dshader_t *in;
    dshader_t *out;

    in = (const dshader_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));

    s_worldData.shaders = out;
    s_worldData.numShaders = count;

    memcpy(out, in, count * sizeof(*out));

    for (i = 0; i < count; i++) {
        out[i].surfaceFlags = LittleLong(out[i].surfaceFlags);
        out[i].contentFlags = LittleLong(out[i].contentFlags);
    }
}

/* Source: CoDUOMP.exe 0x0050c620..0x0050c95e.
 * Name and one-lump signature: exact same-module Mac symbol R_LoadLights.
 * Windows proves the native little-endian field reads; Mac independently
 * proves the same disk layout through LittleLong/LittleFloat conversions.
 * The spot-direction reads go through the little-endian float identity
 * (Mac LittleFloat before each fneg, 0x59518..0x59520; the tr_bsp unit's identity
 * static is 0x0050aac0). LTCG inlines it, but the call makes R_LoadLights wait for
 * its callee in code generation: retail's float pool holds R_LoadLights'
 * constants in the late tail (0x005b9d38..0x005b9d48) and its acos follows
 * Q_SwayRand's cos in the late math group. */
void R_LoadLights(const lump_t *lightLump)
{
    const renderer_disk_light_t *in;
    renderer_light_t *out;
    int32_t count;
    int32_t lightIndex;
    int32_t component;
    vec3_t color;
    float scale;

    /* 0x0050c620..0x0050c95d: every declared record is read in place. */
    in = (const renderer_disk_light_t *)(fileBase + lightLump->fileofs);
    if (lightLump->filelen % sizeof(*in) != 0) {
        ri.Error(ERR_DROP, "\x15R_LoadLights: funny lump size in %s",
                 s_worldData.name);
    }

    count = lightLump->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));
    s_worldData.sunLight = NULL;
    s_worldData.lights = out;
    s_worldData.lightCount = count;

    for (lightIndex = 0; lightIndex < count; ++lightIndex, ++in, ++out) {
        out->type = LittleLong(in->type);
        color[0] = tr.identityLight * LittleFloat(in->color[0]);
        color[1] = tr.identityLight * LittleFloat(in->color[1]);
        color[2] = tr.identityLight * LittleFloat(in->color[2]);
        out->intensity = color[2] * R_LUMINANCE_BLUE + color[1] * R_LUMINANCE_GREEN + color[0] * R_LUMINANCE_RED;
        scale = out->intensity;
        if (scale != 0.0f)
            scale = 1.0f / scale;
        out->color[0] = color[0] * scale;
        out->color[1] = color[1] * scale;
        out->color[2] = color[2] * scale;

        if (out->type == R_LIGHT_TYPE_SUN) {
            out->ambient[0] = 0.0f;
            out->ambient[1] = 0.0f;
            out->ambient[2] = 0.0f;
            out->ambient[3] = 0.0f;
            out->diffuse[0] = s_worldData.sunDiffuseColor[0];
            out->diffuse[1] = s_worldData.sunDiffuseColor[1];
            out->diffuse[2] = s_worldData.sunDiffuseColor[2];
            out->diffuse[3] = s_worldData.sunDiffuseColor[3];
            out->intensity = (out->diffuse[2] * R_LUMINANCE_BLUE + out->diffuse[0] * R_LUMINANCE_RED +
                             out->diffuse[1] * R_LUMINANCE_GREEN);
            s_worldData.sunLight = out;
            s_worldData.entitySunLightIntensity =
                s_worldData.entityAmbientScale[0] * R_LUMINANCE_RED +
                s_worldData.entityAmbientScale[1] * R_LUMINANCE_GREEN +
                s_worldData.entityAmbientScale[2] * R_LUMINANCE_BLUE;
        } else {
            out->ambient[0] = color[0] * R_LOCAL_LIGHT_AMBIENT_SCALE;
            out->ambient[1] = color[1] * R_LOCAL_LIGHT_AMBIENT_SCALE;
            out->ambient[2] = color[2] * R_LOCAL_LIGHT_AMBIENT_SCALE;
            out->diffuse[0] = color[0] * R_LOCAL_LIGHT_DIFFUSE_SCALE;
            out->diffuse[1] = color[1] * R_LOCAL_LIGHT_DIFFUSE_SCALE;
            out->diffuse[2] = color[2] * R_LOCAL_LIGHT_DIFFUSE_SCALE;
            out->ambient[3] = 1.0f;
            out->diffuse[3] = 1.0f;
        }

        out->specular[0] = 0.0f;
        out->specular[1] = 0.0f;
        out->specular[2] = 0.0f;
        out->specular[3] = 1.0f;
        out->constantAttenuation = 0.0f;
        out->linearAttenuation = 0.0f;
        out->quadraticAttenuation = 0.0f;
        out->spotCutoff = 180.0f;
        out->spotExponent = 0.0f;

        switch (out->type) {
        case R_LIGHT_TYPE_SUN:
            out->position[0] = LittleFloat(in->direction[0]);
            out->position[1] = LittleFloat(in->direction[1]);
            out->position[2] = LittleFloat(in->direction[2]);
            out->position[3] = 0.0f;
            out->constantAttenuation = 1.0f;
            break;

        case R_LIGHT_TYPE_POINT:
            out->position[0] = LittleFloat(in->position[0]);
            out->position[1] = LittleFloat(in->position[1]);
            out->position[2] = LittleFloat(in->position[2]);
            out->position[3] = 1.0f;
            out->quadraticAttenuation = 1.0f;
            break;

        case R_LIGHT_TYPE_LINEAR_POINT:
            out->position[0] = LittleFloat(in->position[0]);
            out->position[1] = LittleFloat(in->position[1]);
            out->position[2] = LittleFloat(in->position[2]);
            out->position[3] = 1.0f;
            out->linearAttenuation = LittleFloat(in->parameters.linearPoint.linearAttenuation);
            break;

        case R_LIGHT_TYPE_CUSTOM_POINT:
            out->position[0] = LittleFloat(in->position[0]);
            out->position[1] = LittleFloat(in->position[1]);
            out->position[2] = LittleFloat(in->position[2]);
            out->position[3] = 1.0f;
            out->quadraticAttenuation = LittleFloat(in->parameters.customPoint.quadraticAttenuation);
            out->constantAttenuation = LittleFloat(in->parameters.customPoint.constantAttenuation);
            break;

        case R_LIGHT_TYPE_SPOT:
            out->position[0] = LittleFloat(in->position[0]);
            out->position[1] = LittleFloat(in->position[1]);
            out->position[2] = LittleFloat(in->position[2]);
            out->position[3] = 1.0f;
            out->quadraticAttenuation = 1.0f;
            for (component = 0; component < 3; ++component)
                out->spotDirection[component] = -LittleFloat(in->direction[component]);
            out->spotCutoff = acos(in->parameters.spot.cutoffCos) * R_RADIANS_TO_DEGREES;
            out->spotExponent = LittleLong(in->parameters.spot.exponent);
            break;

        case R_LIGHT_TYPE_CUSTOM_SPOT:
            out->position[0] = LittleFloat(in->position[0]);
            out->position[1] = LittleFloat(in->position[1]);
            out->position[2] = LittleFloat(in->position[2]);
            out->position[3] = 1.0f;
            out->quadraticAttenuation = LittleFloat(in->parameters.customSpot.quadraticAttenuation);
            out->constantAttenuation = LittleFloat(in->parameters.customSpot.constantAttenuation);
            for (component = 0; component < 3; ++component)
                out->spotDirection[component] = -LittleFloat(in->direction[component]);
            out->spotCutoff = acos(in->parameters.customSpot.cutoffCos) * R_RADIANS_TO_DEGREES;
            out->spotExponent = LittleLong(in->parameters.customSpot.exponent);
            break;

        default:
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x0050c980..0x0050c9e0.
 * Name and one-lump signature: exact same-module Mac symbol
 * R_LoadLightIndexes. Windows proves direct little-endian 16-bit copies; Mac
 * performs the corresponding LittleShort conversion. */

void R_LoadLightIndexes(const lump_t *l)
{
    int32_t i;
    int32_t count;
    const int16_t *in;
    int16_t *out;

    in = (const int16_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15R_LoadLightIndexes: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));

    s_worldData.lightIndexes = out;
    s_worldData.lightIndexCount = count;

    for (i = 0; i < count; i++)
        out[i] = LittleShort(in[i]);
}

/* Source: CoDUOMP.exe 0x0050c9e0..0x0050ca14.
 * Name and one-lump signature: exact same-module Mac symbol
 * R_LoadLightVisCache. */
void R_LoadLightVisCache(const lump_t *lightVisLump)
{
    const renderer_light_vis_disk_entry_t *diskCache =
        (const renderer_light_vis_disk_entry_t *)(
            fileBase + lightVisLump->fileofs);

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (lightVisLump->filelen > 0 &&
        R_InitLightVisCacheFromBuffer(diskCache,
                                      lightVisLump->filelen) == qfalse) {
        ri.Error(ERR_DROP,
                 "\x15R_LoadLightVisCache: funny lump size in %s",
                 s_worldData.name);
    }
}

/* Source: CoDUOMP.exe 0x0050ca20..0x0050ca71.
 * Name and lookup direction: exact same-module Mac symbol R_ValueForKey.
 * Windows proves the 4096-byte record stride and value offset 2048.
 * Parameter order: Mac argument registers and Windows stack order. */
const char *R_ValueForKey(const char *key,
                          const renderer_entity_pair_t *pairs,
                          int32_t pairCount)
{
    int32_t pairIndex;

    for (pairIndex = 1; pairIndex < pairCount; ++pairIndex) {
        if (coduo_crt_stricmp(pairs[pairIndex].key, key) == 0)
            return pairs[pairIndex].value;
    }

    return NULL;
}

/* Source: CoDUOMP.exe 0x0050ca80..0x0050ca9c.
 * Name and default-value behavior: exact same-module Mac symbol
 * R_FloatForKey. */
float R_FloatForKey(int32_t pairCount,
                    const renderer_entity_pair_t *pairs,
                    const char *key, float defaultValue)
{
    const char *value = R_ValueForKey(key, pairs, pairCount);
    if (value == NULL)
        return defaultValue;
    return (float)coduo_compat_atof(value);
}

/* Source: CoDUOMP.exe 0x0050caa0..0x0050cad5.
 * Name, boolean result, and default-text behavior: exact same-module Mac
 * symbol R_VectorForKey. */
qboolean R_VectorForKey(int32_t pairCount,
                        const renderer_entity_pair_t *pairs,
                        const char *key, const char *defaultValue,
                        vec3_t vector)
{
    qboolean found = qtrue;
    const char *value = R_ValueForKey(key, pairs, pairCount);

    if (value == NULL) {
        found = qfalse;
        value = defaultValue;
    }

    (void)sscanf(value, "%f %f %f", &vector[0], &vector[1], &vector[2]);
    return found;
}

/* Source: CoDUOMP.exe 0x0050cae0..0x0050ccc9.
 * Name and source-level helper boundaries: exact same-module Mac symbol
 * R_LoadMiscModel. Windows inlines portions of R_VectorForKey but proves the
 * same keys, defaults, nonzero scalar-angle gate, shadow-model exclusion,
 * and R_CreateStaticModel call. */
void R_LoadMiscModel(int32_t pairCount,
                     const renderer_entity_pair_t *pairs)
{
    const char *model;
    vec3_t angles;
    const char *angle;
    float scalarAngle;
    vec3_t scale;
    vec3_t lightingPrecalc;
    enum { R_SHADOW_MODEL_PREFIX_LENGTH = 14 };

    vec3_t origin;
    if (R_VectorForKey(pairCount, pairs, "origin", "0 0 0",
                       origin) == qfalse) {
        ri.Error(ERR_DROP,
                 "\x15R_LoadMiscModel: no origin specified\n");
    }

    model = R_ValueForKey("model", pairs, pairCount);
    if (model == NULL) {
        ri.Error(ERR_DROP,
                 "\x15R_LoadMiscModel: no model specified in misc_model at (%.0f %.0f %.0f)\n",
                 origin[0], origin[1], origin[2]);
    }

    if (coduo_crt_strnicmp(model, "xmodel/shadow_",
                             R_SHADOW_MODEL_PREFIX_LENGTH) == 0) {
        return;
    }

    angle = R_ValueForKey("angle", pairs, pairCount);
    if (angle != NULL && (scalarAngle = coduo_compat_atof(angle)) != 0) {
        angles[0] = 0.0f;
        angles[1] = scalarAngle;
        angles[2] = 0.0f;
    } else {
        (void)R_VectorForKey(pairCount, pairs, "angles", "0 0 0",
                             angles);
    }

    if (R_VectorForKey(pairCount, pairs, "modelscale_vec", "1 1 1",
                       scale) == qfalse) {
        const float uniformScale =
            R_FloatForKey(pairCount, pairs, "modelscale", 1.0f);
        scale[0] = uniformScale;
        scale[1] = uniformScale;
        scale[2] = uniformScale;
    }

    (void)R_VectorForKey(pairCount, pairs, "lightingPrecalc",
                         "1 1 1", lightingPrecalc);
    R_CreateStaticModel(model, origin, angles, scale, lightingPrecalc);
}

#define R_CORONA_SCALE 25.5f
#define R_CORONA_DEFAULT_ZCUTOFF -0.15000000596046448f
#define R_CORONA_DEFAULT_ZFADEOUT -0.25f

/* Source: CoDUOMP.exe 0x0050ccd0..0x0050cf4f.
 * Name, entity keys, defaults, 512-record limit, and complete 32-byte output
 * layout: exact same-module Mac symbol R_LoadCorona plus Windows operand
 * widths and world-relative addresses. */
void R_LoadCorona(int32_t pairCount,
                  const renderer_entity_pair_t *pairs)
{
    renderer_world_corona_t *corona;
    float scale;
    vec3_t color;

    if (s_worldData.coronaCount >= R_MAX_MAP_CORONAS) {
        ri.Error(
            ERR_DROP,
            va("\x15MAX_MAP_CORONAS(%i) exceeded", R_MAX_MAP_CORONAS));
    }

    corona =
        &s_worldData.coronas[s_worldData.coronaCount++];
    corona->shader = R_FindShader("flareShader", -1, qtrue,
                                  R_CORONA_SHADER_USAGE);

    (void)R_VectorForKey(pairCount, pairs, "origin", "0 0 0",
                         corona->origin);

    /* 0x0050cd5f..0x0050cd93: the inlined R_FloatForKey value is stored
     * as float but the positivity test consumes the retained atof result. */
    scale = R_FloatForKey(pairCount, pairs, "scale", 1.0f);
    if (scale <= 0.0f)
        ri.Error(ERR_DROP, "\x15" "corona scale must be > 0");
    corona->scale = scale * R_CORONA_SCALE;
    corona->zCutoff =
        R_FloatForKey(pairCount, pairs, "zcutoff", R_CORONA_DEFAULT_ZCUTOFF);
    corona->zFadeOut =
        R_FloatForKey(pairCount, pairs, "zfadeout", R_CORONA_DEFAULT_ZFADEOUT);

    (void)R_VectorForKey(pairCount, pairs, "dl_color", "1 1 1", color);
    /* 0x0050ce2f..0x0050cf18: CRT clamp macros, constant first. */
    corona->color[0] = (uint8_t)__min(255, __max(0, color[0] * 255.0f));
    corona->color[1] = (uint8_t)__min(255, __max(0, color[1] * 255.0f));
    corona->color[2] = (uint8_t)__min(255, __max(0, color[2] * 255.0f));
    corona->color[3] = 255;
}

/* Source: CoDUOMP.exe 0x0050cf50..0x0050d6cb.
 * Name and one-lump signature: exact same-module Mac symbol R_LoadEntities.
 * Windows proves the 64 fixed key/value records, worldspawn lighting formulas,
 * classname dispatch, temporary 512-corona table, and final hunk copy. */
void R_LoadEntities(const lump_t *entityLump)
{
    const float legacyAmbientScale =
        0.01568627543747425f; /* 4 / 255 */
    char *parse;
    char *token;
    float ambient;
    vec3_t entityAmbientColor;
    float diffuseFraction;
    vec3_t sunColor;
    vec3_t sunDiffuseColor;
    qboolean hasSunDiffuseColor;
    float sunlight;
    char key[R_ENTITY_KEY_CHARS];
    char value[R_ENTITY_VALUE_CHARS];
    float sunScale;
    float directScale;
    float diffuseScale;
    renderer_world_corona_t temporaryCoronas[R_MAX_MAP_CORONAS];
    renderer_entity_pair_t pairs[R_MAX_ENTITY_PAIRS];

    /* 0x0050cf50..0x0050cfd9: the lump is copied with an unbounded strcpy
     * and parsing continues through the lump data itself. */
    parse = (char *)(fileBase + entityLump->fileofs);
    s_worldData.entityString = ri.Hunk_Alloc(entityLump->filelen + 1);
    strcpy(s_worldData.entityString, parse);
    s_worldData.entityParsePoint = s_worldData.entityString;

    token = Com_Parse(&parse);
    if (token[0] == '\0' || token[0] != '{')
        return;

    ambient = 0.0f;
    hasSunDiffuseColor = qfalse;
    sunlight = 1.0f;
    diffuseFraction = 0.5f;
    VectorClear(entityAmbientColor);
    VectorClear(sunColor);
    VectorClear(sunDiffuseColor);

    for (;;) {
        token = Com_Parse(&parse);
        if (token[0] == '\0' || token[0] == '}')
            break;
        Q_strncpyz(key, token, (int32_t)sizeof(key));

        token = Com_Parse(&parse);
        if (token[0] == '\0' || token[0] == '}')
            break;
        Q_strncpyz(value, token, (int32_t)sizeof(value));

        if (Q_stricmp(key, "ambient") == 0) {
            /* 0x0050d133 stores ambient as float while comparing retained
             * atof precision with the legacy-scale threshold. */
            ambient = (float)coduo_compat_atof(value);
            if (ambient > 2.0f) {
                ri.Printf(
                    R_PRINT_ALL,
                    "^3WARNING: ambient too big, assuming it uses the old 0-255 scale instead of the proper 0-1 scale (value = '%s')\n",
                    value);
                ambient *= legacyAmbientScale;
            }
        } else if (Q_stricmp(key, "_color") == 0) {
            (void)sscanf(value, "%f %f %f", &entityAmbientColor[0],
                         &entityAmbientColor[1], &entityAmbientColor[2]);
        } else if (Q_stricmp(key, "diffuseFraction") == 0) {
            diffuseFraction = (float)coduo_compat_atof(value);
        } else if (Q_stricmp(key, "suncolor") == 0) {
            (void)sscanf(value, "%f %f %f", &sunColor[0],
                         &sunColor[1], &sunColor[2]);
            (void)ColorNormalize(sunColor, sunColor);
        } else if (Q_stricmp(key, "sundiffusecolor") == 0) {
            (void)sscanf(value, "%f %f %f", &sunDiffuseColor[0],
                         &sunDiffuseColor[1], &sunDiffuseColor[2]);
            (void)ColorNormalize(sunDiffuseColor, sunDiffuseColor);
            hasSunDiffuseColor = qtrue;
        } else if (Q_stricmp(key, "sunlight") == 0) {
            sunlight = (float)coduo_compat_atof(value);
        } else if (Q_stricmp(key, "sundirection") == 0) {
            vec3_t sunDirectionAngles;
            (void)sscanf(value, "%f %f %f", &sunDirectionAngles[0],
                         &sunDirectionAngles[1], &sunDirectionAngles[2]);
            AngleVectors(sunDirectionAngles, tr.sunDirection, NULL, NULL);
        }
    }

    s_worldData.entityAmbientBase[3] = 1.0f;
    if (ambient != 0.0f &&
        ColorNormalize(entityAmbientColor, entityAmbientColor) != 0.0f) {
        VectorScale(entityAmbientColor, tr.identityLight * ambient, s_worldData.entityAmbientBase);
        qglLightModelfv(GL_LIGHT_MODEL_AMBIENT,
                        s_worldData.entityAmbientBase);
    }

    if (hasSunDiffuseColor == qfalse)
        VectorCopy(sunColor, sunDiffuseColor);

    sunScale = (sunlight - ambient) * tr.identityLight;
    directScale = (1.0f - diffuseFraction) * sunScale;
    VectorScale(sunColor, directScale, s_worldData.sunDiffuseColor);
    /* 0x0050d3fb multiplies the still-live sunScale by diffuseFraction for
     * the authored sundiffusecolor path. */
    diffuseScale = sunScale * diffuseFraction;
    VectorScale(sunDiffuseColor, diffuseScale, s_worldData.entityAmbientScale);
    s_worldData.sunDiffuseColor[3] = 1.0f;
    s_worldData.entityAmbientScale[3] = 1.0f;

    s_worldData.coronas = temporaryCoronas;
    s_worldData.coronaCount = 0;

    for (;;) {
        int32_t pairCount;

        token = Com_Parse(&parse);
        if (token[0] == '\0' || token[0] != '{')
            break;

        pairs[0].key[0] = '\0';
        pairCount = 1;
        for (;;) {
            token = Com_Parse(&parse);
            if (token[0] == '\0' || token[0] == '}')
                break;

            if (strcmp(token, "classname") == 0) {
                strcpy(pairs[0].key, token);
                token = Com_Parse(&parse);
                strcpy(pairs[0].value, token);
                continue;
            }

            if (pairCount == R_MAX_ENTITY_PAIRS) {
                ri.Error(ERR_DROP,
                         "\x15R_LoadEntities: MAX_SPAWN_VARS (%i) reached\n",
                         R_MAX_ENTITY_PAIRS);
            }

            strcpy(pairs[pairCount].key, token);
            token = Com_Parse(&parse);
            strcpy(pairs[pairCount].value, token);
            ++pairCount;
        }

        if (pairs[0].key[0] == '\0') {
            ri.Error(ERR_DROP,
                     "\x15R_LoadEntities: entity without a classname\n");
        }

        if (coduo_crt_stricmp(pairs[0].value, "misc_model") == 0) {
            R_LoadMiscModel(pairCount, pairs);
        } else if (coduo_crt_stricmp(pairs[0].value, "corona") == 0) {
            R_LoadCorona(pairCount, pairs);
        }
    }

    if (s_worldData.coronaCount != 0) {
        s_worldData.coronas = ri.Hunk_Alloc(s_worldData.coronaCount * sizeof(*s_worldData.coronas));
        Com_Memcpy(s_worldData.coronas, temporaryCoronas, s_worldData.coronaCount * sizeof(*s_worldData.coronas));
    } else {
        s_worldData.coronas = NULL;
    }
}

/* Source: CoDUOMP.exe 0x0050d6d0..0x0050d756.
 * Name and public renderer-export signature: exact same-module Mac symbol
 * R_GetEntityToken and renderer export-table slot 45. The exhausted path
 * rewinds the parse cursor so the next caller starts at the worldspawn. */
qboolean R_GetEntityToken(char *buffer, int32_t bufferSize)
{
    char *token = Com_Parse(&s_worldData.entityParsePoint);
    Q_strncpyz(buffer, token, bufferSize);

    if (s_worldData.entityParsePoint != NULL && token[0] != '\0')
        return qtrue;

    s_worldData.entityParsePoint = s_worldData.entityString;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0050d760..0x0050d843.
 * Name and recursive two-argument signature: exact same-module Mac symbol
 * R_FinishLoadingAABBTrees_r. Windows inlines ClearBounds, then expands a
 * terminal tree from surface bounds or an internal tree from its children. */
int32_t R_FinishLoadingAABBTrees_r(renderer_aabb_tree_t *tree,
                                   int32_t nextTreeIndex)
{
    int32_t index;

    ClearBounds(tree->bounds[0], tree->bounds[1]);

    if (tree->childCount == 0) {
        for (index = 0; index < tree->surfaceCount; ++index) {
            ExpandBounds(((const renderer_lit_surface_t *)tree->surfaces[index].data)->bounds[0],
                         ((const renderer_lit_surface_t *)tree->surfaces[index].data)->bounds[1],
                         tree->bounds[0], tree->bounds[1]);
        }
    } else {
        /* 0x0050d7d4..0x0050d83c: each child address is re-formed from the
         * stored child pointer after the recursive call. The single shared
         * return lets both paths reuse the parameter home slots. */
        tree->children = &s_worldData.aabbTrees[nextTreeIndex];
        nextTreeIndex += tree->childCount;
        for (index = 0; index < tree->childCount; ++index) {
            nextTreeIndex = R_FinishLoadingAABBTrees_r(&tree->children[index], nextTreeIndex);
            ExpandBounds(tree->children[index].bounds[0], tree->children[index].bounds[1], tree->bounds[0], tree->bounds[1]);
        }
    }
    return nextTreeIndex;
}

/* Source: CoDUOMP.exe 0x0050d850..0x0050d90f.
 * Name and one-lump signature: exact same-module Mac symbol R_LoadAABBTrees.
 * The disk records encode child ownership by depth-first ordering; the final
 * pass resolves those spans and derives every tree's bounds. */
void R_LoadAABBTrees(const lump_t *l)
{
    const renderer_disk_aabb_tree_t *in;
    renderer_aabb_tree_t *out;
    int i;
    int count;

    in = (const renderer_disk_aabb_tree_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));
    s_worldData.aabbTrees = out;
    s_worldData.aabbTreeCount = count;

    for (i = 0; i < count; i++) {
        out[i].surfaces = s_worldData.surfaces + LittleLong(in[i].firstSurface);
        out[i].surfaceCount = LittleLong(in[i].surfaceCount);
        out[i].childCount = LittleLong(in[i].childCount);
    }

    for (i = 0; i < count; )
        i = R_FinishLoadingAABBTrees_r(&s_worldData.aabbTrees[i], i + 1);
}

/* Source: CoDUOMP.exe 0x0050d910..0x0050dcb6.
 * Name and one-lump signature: exact same-module Mac symbol R_LoadCells. The
 * large Windows body is one four-record unroll of this ordinary conversion
 * loop. Portal indexes remain scalar until R_LoadPortals allocates that table;
 * every other authored index is resolved immediately to native storage. */
void R_LoadCells(const lump_t *l)
{
    const renderer_disk_cell_t *in;
    renderer_world_cell_t *out;
    int i;
    int count;

    in = (const renderer_disk_cell_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));
    s_worldData.cells = out;
    s_worldData.cellCount = count;

    for (i = 0; i < count; i++) {
        out[i].mins[0] = LittleFloat(in[i].mins[0]);
        out[i].mins[1] = LittleFloat(in[i].mins[1]);
        out[i].mins[2] = LittleFloat(in[i].mins[2]);
        out[i].maxs[0] = LittleFloat(in[i].maxs[0]);
        out[i].maxs[1] = LittleFloat(in[i].maxs[1]);
        out[i].maxs[2] = LittleFloat(in[i].maxs[2]);
        out[i].aabbTree = s_worldData.aabbTrees + LittleLong(in[i].aabbTreeIndex);
        /* The portal table is still NULL here; R_LoadPortals rebases it. */
        out[i].portalReference.portals =
            s_worldData.portals + LittleLong(in[i].firstPortal);
        out[i].portalCount = LittleLong(in[i].portalCount);
        out[i].cullGroups =
            s_worldData.cullGroupIndexes + LittleLong(in[i].firstCullGroup);
        out[i].cullGroupCount = LittleLong(in[i].cullGroupCount);
        out[i].occluders =
            s_worldData.occluderIndexes + LittleLong(in[i].firstOccluder);
        out[i].occluderCount = LittleLong(in[i].occluderCount);
    }
}

/* Source: CoDUOMP.exe 0x0050dcc0..0x0050ddcf.
 * Name and one-lump signature: exact same-module Mac symbol R_LoadPortalVerts.
 * The Windows four-record unroll copies the three float words verbatim. */
void R_LoadPortalVerts(const lump_t *l)
{
    const vec3_t *in;
    vec3_t *out;
    int i;
    int count;

    in = (const vec3_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));
    s_worldData.portalVerts = out;

    for (i = 0; i < count; i++) {
        out[i][0] = LittleFloat(in[i][0]);
        out[i][1] = LittleFloat(in[i][1]);
        out[i][2] = LittleFloat(in[i][2]);
    }
}

/* Source: CoDUOMP.exe 0x0050ddd0..0x0050df19.
 * Name and one-lump signature: exact same-module Mac symbol R_LoadPortals.
 * The original loader subtracts the exact float32 0.001 plane epsilon, builds
 * the three DPVS bounds selectors, and then resolves the temporary per-cell
 * first-portal values after the portal table exists. */
void R_LoadPortals(const lump_t *l)
{
    const renderer_disk_portal_t *in;
    renderer_portal_t *out;
    const cplane_t *plane;
    int i;
    int count;
    int planeNum;

    in = (const renderer_disk_portal_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));
    s_worldData.portals = out;
    s_worldData.portalCount = count;

    /* ORIGINAL_BINARY_BEHAVIOR: retail does not bound vertexCount here. */
    for (i = 0; i < count; i++) {
        /* 0x0050de30: the plane index goes through a named temporary (EAX). */
        planeNum = LittleLong(in[i].planeIndex);
        plane = ri.CM_PlaneForIndex(planeNum);
        out[i].plane.normal[0] = plane->normal[0];
        out[i].plane.normal[1] = plane->normal[1];
        out[i].plane.normal[2] = plane->normal[2];
        out[i].plane.distance = plane->dist;
        R_SetPlaneSidesDPVS(&out[i].plane);
        out[i].cell = s_worldData.cells + LittleLong(in[i].cellIndex);
        out[i].vertices = s_worldData.portalVerts + LittleLong(in[i].firstVertex);
        out[i].vertexCount = LittleLong(in[i].vertexCount);
        out[i].recursionActive = qfalse;
    }

    for (i = 0; i < s_worldData.cellCount; i++) {
        s_worldData.cells[i].portalReference.portals =
            s_worldData.portals +
            (s_worldData.cells[i].portalReference.portals -
             (renderer_portal_t *)0);
    }
}

/* Source: CoDUOMP.exe 0x0050df20..0x0050dfcc.
 * Name and one-lump signature: exact same-module Mac symbol R_LoadCullGroups. */
void R_LoadCullGroups(const lump_t *l)
{
    const renderer_disk_cull_group_t *in;
    renderer_cull_group_t *out;
    int i;
    int j;
    int count;

    in = (const renderer_disk_cull_group_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));
    s_worldData.cullGroups = out;
    s_worldData.cullGroupCount = count;

    for (i = 0; i < count; i++) {
        for (j = 0; j < 3; j++) {
            out[i].bounds[0][j] = LittleFloat(in[i].mins[j]);
            out[i].bounds[1][j] = LittleFloat(in[i].maxs[j]);
        }
        out[i].surfaces = s_worldData.surfaces + LittleLong(in[i].firstSurface);
        out[i].surfaceCount = LittleLong(in[i].surfaceCount);
    }
}

/* Source: CoDUOMP.exe 0x0050dfd0..0x0050e03c.
 * Name and one-lump signature: exact same-module Mac symbol
 * R_LoadCullGroupIndexes. Serialized int32 indexes become native pointers. */
void R_LoadCullGroupIndexes(const lump_t *l)
{
    int32_t i;
    int32_t count;
    const int32_t *in;
    struct renderer_cull_group_s **out;

    in = (const int32_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));

    s_worldData.cullGroupIndexes = out;
    s_worldData.cullGroupIndexCount = count;

    for (i = 0; i < count; i++)
        out[i] = &s_worldData.cullGroups[LittleLong(in[i])];
}

/* Source: CoDUOMP.exe 0x0050e040..0x0050e2c8.
 * Name and three-lump signature: exact same-module Mac symbol R_LoadOccluders.
 * Plane-index words select collision planes; each four-byte edge record then
 * selects two of those resolved planes and two portal vertices. */
void R_LoadOccluders(const lump_t *l, const lump_t *planeLump,
                     const lump_t *edgeLump)
{
    const renderer_disk_occluder_t *in;
    renderer_occluder_t *out;
    const int *planeIndexes;
    renderer_dpvs_plane_t *planes;
    const renderer_disk_occluder_edge_t *diskEdges;
    renderer_occluder_edge_t *edges;
    const cplane_t *plane;
    int i;
    int j;
    int count;

    in = (const renderer_disk_occluder_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));

    planeIndexes = (const int *)(fileBase + planeLump->fileofs);
    if (planeLump->filelen % sizeof(*planeIndexes)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    planes = ri.Hunk_Alloc(planeLump->filelen / sizeof(*planeIndexes) *
                           sizeof(*planes));

    diskEdges = (const renderer_disk_occluder_edge_t *)(
        fileBase + edgeLump->fileofs);
    if (edgeLump->filelen % sizeof(*diskEdges)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    /* 0x0050e109: the edge count goes through j (EAX), not an inline size. */
    j = edgeLump->filelen / sizeof(*diskEdges);
    edges = ri.Hunk_Alloc(j * sizeof(*edges));

    s_worldData.occluders = out;
    s_worldData.occluderCount = count;

    for (i = 0; i < count; i++) {
        int firstPlane;

        out[i].planeCount = LittleShort(in[i].planeCount);
        /* 0x0050e14d: the first plane index is read once per occluder. */
        firstPlane = LittleLong(in[i].firstPlane);
        out[i].planes = planes + firstPlane;
        for (j = 0; j < out[i].planeCount; j++) {
            plane = ri.CM_PlaneForIndex(LittleLong(planeIndexes[firstPlane + j]));
            out[i].planes[j].normal[0] = plane->normal[0];
            out[i].planes[j].normal[1] = plane->normal[1];
            out[i].planes[j].normal[2] = plane->normal[2];
            out[i].planes[j].distance = plane->dist;
            R_SetPlaneSidesDPVS(&out[i].planes[j]);
        }

        out[i].vertices = s_worldData.portalVerts + LittleLong(in[i].firstVertex);
        out[i].vertexCount = LittleShort(in[i].vertexCount);
        out[i].edgeCount = LittleShort(in[i].edgeCount);
        out[i].edges = edges + LittleLong(in[i].firstEdge);
        /* ORIGINAL_BINARY_BEHAVIOR: 0x0050e237 reads the disk edges from the
         * start of the lump for every occluder; firstEdge selects only the
         * runtime destination span. */
        for (j = 0; j < out[i].edgeCount; j++) {
            out[i].edges[j].planes[0] = out[i].planes + diskEdges[j].planeIndices[0];
            out[i].edges[j].planes[1] = out[i].planes + diskEdges[j].planeIndices[1];
            out[i].edges[j].vertices[0] = out[i].vertices + diskEdges[j].vertexIndices[0];
            out[i].edges[j].vertices[1] = out[i].vertices + diskEdges[j].vertexIndices[1];
        }

        out[i].activePlaneCount = 0;
        out[i].activePlanes = NULL;
    }
}

/* Source: CoDUOMP.exe 0x0050e2d0..0x0050e33c.
 * Name and one-lump signature: exact same-module Mac symbol
 * R_LoadOccluderIndexes. Serialized signed 16-bit indexes become native
 * pointers into the runtime occluder table. */
void R_LoadOccluderIndexes(const lump_t *l)
{
    int32_t i;
    int32_t count;
    const int16_t *in;
    struct renderer_occluder_s **out;

    in = (const int16_t *)(fileBase + l->fileofs);
    if (l->filelen % sizeof(*in)) {
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s",
                 s_worldData.name);
    }
    count = l->filelen / sizeof(*in);
    out = ri.Hunk_Alloc(count * sizeof(*out));

    s_worldData.occluderIndexes = out;
    s_worldData.occluderIndexCount = count;

    for (i = 0; i < count; i++)
        out[i] = &s_worldData.occluders[LittleShort(in[i])];
}

/* Source: CoDUOMP.exe 0x0050e340..0x0050e774.
 * Name and public two-argument renderer-export signature: exact same-module
 * Mac symbol RE_LoadWorldMap and renderer export-table slot 6. Windows proves
 * the complete 33-lump call order, every loading-screen update, the version
 * and checksum gates, and the final world publication. Its source-level
 * R_FlushSun and R_LoadLightVisCache calls were inlined by LTCG. */
void RE_LoadWorldMap(const char *name, int32_t *checksum)
{
    void *fileBuffer;
    renderer_lightmap_placement_t
        lightmapPlacements[R_MAX_LIGHTMAPS];
    int32_t fileLength;
    uint8_t *hunkStart;
    dheader_t *header;
    int i;

    skyboxportal = 0;
    if (tr.worldMapLoaded != qfalse) {
        ri.Error(ERR_DROP,
                 "\x15" "ERROR: attempted to redundantly load world map\n");
    }

    R_InitStaticModelCache();
    tr.sunDirection[0] = 0.44999998807907104f; /* 0x3ee66666 */
    tr.sunDirection[1] = 0.30000001192092896f; /* 0x3e99999a */
    tr.sunDirection[2] = 0.89999997615814209f; /* 0x3f666666 */
    R_FlushSun();
    tr.sunName[0] = '\0';
    glfogsettings[R_FOG_SKYBOX_VIEW].registered = qfalse;
    glfogsettings[R_FOG_PORTAL_VIEW].registered = qfalse;
    glfogsettings[R_FOG_RESET_SLOT].registered = qfalse;
    glfogsettings[R_FOG_WORLD_VIEW].registered = qfalse;
    glfogsettings[R_FOG_TRANSITION_TO].registered = qfalse;
    glfogsettings[R_FOG_CONFIG_VIEW].registered = qfalse;
    (void)VectorNormalize(tr.sunDirection);

    tr.worldMapLoaded = qtrue;
    fileLength = ri.FS_ReadFile(name, &fileBuffer);
    if (fileBuffer == NULL) {
        ri.Error(ERR_DROP,
                 "\x15" "RE_LoadWorldMap: %s not found", name);
    }

    if (checksum != NULL) {
        *checksum = (int32_t)Com_BlockChecksum(fileBuffer, fileLength);
    }

    tr.world = NULL;
    memset(&s_worldData, 0, sizeof(s_worldData));
    Q_strncpyz(s_worldData.name, name,
               (int32_t)sizeof(s_worldData.name));
    Q_strncpyz(s_worldData.baseName,
               Com_SkipPath(s_worldData.name),
               (int32_t)sizeof(s_worldData.baseName));
    Com_StripExtension(s_worldData.baseName,
                       s_worldData.baseName);

    R_SetSkyBox(&s_worldData.skyVertexStorage);
    hunkStart = (uint8_t *)ri.Hunk_Alloc(0);

    header = (dheader_t *)fileBuffer;
    fileBase = (uint8_t *)fileBuffer;

    /* Quake 3 / Mac (0x52920 +0x248 lwbrx, cmpwi 59): the version goes through LittleLong into i. */
    i = LittleLong(header->version);
    if (i != BSP_VERSION) {
        ri.Error(
            ERR_DROP,
            va("EXE_ERR_WRONG_MAP_VERSION_NUM\x15%s\x15(%i "
               "\x14" "EXE_ERR_SHOULD_BE\x15 %i)",
               name, i, BSP_VERSION));
    }

    /* 0x0050e4f8..0x0050e504: the identity LittleLong swap of the 68 header
     * words compiles to an empty counted loop. */
    for (i = 0; i < sizeof(dheader_t) / 4; i++)
        ((int *)header)[i] = LittleLong(((int *)header)[i]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadShaders(&header->lumps[BSP_LUMP_SHADERS]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadLightmaps(&header->lumps[BSP_LUMP_LIGHTMAPS],
                    &header->lumps[BSP_LUMP_SURFACES],
                    lightmapPlacements);

        ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    ri.Printf(R_PRINT_ALL, "Loading surfaces...\n");
    R_LoadSurfaces(&header->lumps[BSP_LUMP_SURFACES],
                   &header->lumps[BSP_LUMP_DRAW_VERTICES],
                   &header->lumps[BSP_LUMP_DRAW_INDICES],
                   lightmapPlacements);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    ri.Printf(R_PRINT_ALL, "Loading cull groups...\n");
    R_LoadCullGroups(&header->lumps[BSP_LUMP_CULL_GROUPS]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadCullGroupIndexes(
        &header->lumps[BSP_LUMP_CULL_GROUP_INDICES]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    ri.Printf(R_PRINT_ALL, "Loading visibility info...\n");
    R_LoadPortalVerts(&header->lumps[BSP_LUMP_PORTAL_VERTICES]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadOccluders(&header->lumps[BSP_LUMP_OCCLUDERS],
                    &header->lumps[BSP_LUMP_OCCLUDER_PLANES],
                    &header->lumps[BSP_LUMP_OCCLUDER_EDGES]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadOccluderIndexes(
        &header->lumps[BSP_LUMP_OCCLUDER_INDICES]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadAABBTrees(&header->lumps[BSP_LUMP_AABB_TREES]);
    R_LoadCells(&header->lumps[BSP_LUMP_CELLS]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadPortals(&header->lumps[BSP_LUMP_PORTALS]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadLightIndexes(&header->lumps[BSP_LUMP_LIGHT_INDICES]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadNodesAndLeafs(&header->lumps[BSP_LUMP_NODES],
                        &header->lumps[BSP_LUMP_LEAFS]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    ri.Printf(R_PRINT_ALL, "Loading models and entities...\n");
    R_LoadSubmodels(&header->lumps[BSP_LUMP_MODELS]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadEntities(&header->lumps[BSP_LUMP_ENTITIES]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    ri.Printf(R_PRINT_ALL, "Loading lights...\n");
    R_LoadLights(&header->lumps[BSP_LUMP_LIGHTS]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    R_LoadLightVisCache(&header->lumps[BSP_LUMP_LIGHT_VIS_CACHE]);

    ri.Cmd_ExecuteText(EXEC_NOW, "updatescreen\n");
    s_worldData.dataSize = (int32_t)(
        (uint8_t *)ri.Hunk_Alloc(0) - hunkStart);
    tr.world = &s_worldData;

    if (r_vc_compile->integer != 0)
        R_PrecalcLightVisCache(checksum);
    R_InitLightVisHistory();

    if (tr.sunName[0] != '\0')
        R_LoadSunThroughCvars(tr.sunName);

    ri.FS_FreeFile(fileBuffer);
}
