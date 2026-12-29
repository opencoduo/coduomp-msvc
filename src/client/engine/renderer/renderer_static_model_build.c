#include "backend.h"

#include "../animation/dobj.h"

#include <string.h>

#ifndef R_STATIC_MODEL_SHADER_USAGE
#define R_STATIC_MODEL_SHADER_USAGE 7
#endif
#ifndef R_STATIC_MODEL_LIGHTMAP_MODE
#define R_STATIC_MODEL_LIGHTMAP_MODE (-1)
#endif
enum {
    R_STATIC_MODEL_MAX_SOURCE_SURFACES = 1024
};

/* Source: CoDUOMP.exe 0x00518c20..0x00518cc4.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_SetupDObjToStaticModel. The Windows body proves both optimization gates,
 * the first DObj model as owner, and the single allocation containing the
 * variable LOD-pointer array followed by the copied registration name. */
renderer_registered_static_model_t *R_SetupDObjToStaticModel(
    const char *name, const DObj *obj)
{
    renderer_registered_static_model_t *staticModel;
    XModel *model;
    int32_t lodCount;

    /* 0x00518c20..0x00518cc6: each gate outcome has its own allocation,
     * inline strcpy and final field stores. */
    if (r_optimize->integer != 0 && r_optimizeSModels->integer != 0) {
        model = obj->models[0];
        lodCount = model->info->lodCount;
        staticModel = ri.Hunk_Alloc(sizeof(*staticModel) + lodCount * sizeof(staticModel->lods[0]) + strlen(name) + 1);
        staticModel->name = (char *)&staticModel->lods[lodCount];
        strcpy(staticModel->name, name);
        staticModel->lodCount = lodCount;
        staticModel->model = model;
    } else {
        staticModel = ri.Hunk_Alloc(sizeof(*staticModel) + strlen(name) + 1);
        staticModel->name = (char *)&staticModel->lods[0];
        strcpy(staticModel->name, name);
        staticModel->lodCount = 0;
        staticModel->model = NULL;
    }
    return staticModel;
}

/* Source: CoDUOMP.exe 0x00518cd0..0x0051920f.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_FinishDObjToStaticModel. Windows proves surface discovery, shader-based
 * grouping, packed geometry allocation, DObj base-pose selection, index
 * rebasing, texture-sheet remapping, and backend optimizer priority. */
void R_FinishDObjToStaticModel(
    renderer_registered_static_model_t *staticModel, const DObj *obj)
{
    int32_t lodCount;
    int32_t lodIndex;
    int32_t modelLodIndex;
    int32_t surfaceCount;
    dobj_surface_ref_t *surfaceRefs;
    uint32_t partBits[DOBJ_PART_BITSET_WORD_COUNT];
    int32_t i;
    int32_t groupCount;
    int32_t j;
    XSurface *xsurf;
    shader_t *shader;
    int32_t indexCount;
    int32_t vertexCount;
    renderer_static_model_lod_t *lod;
    renderer_static_model_surface_t *surface;
    const char *shaderName;
    uint8_t *geometry;
    size_t texCoordBytes;
    size_t normalBytes;
    size_t vertexBytes;
    size_t indexBytes;
    const DObjSkelMat *basePose;
    int32_t index;
    int32_t firstIndex;
    int32_t firstVertex;
    shader_t *surfaceShaders[R_STATIC_MODEL_MAX_SOURCE_SURFACES];
    int32_t surfaceGroups[R_STATIC_MODEL_MAX_SOURCE_SURFACES];
    int32_t groupVertexCounts[R_STATIC_MODEL_MAX_SOURCE_SURFACES];
    int32_t groupIndexCounts[R_STATIC_MODEL_MAX_SOURCE_SURFACES];
    shader_t *groupShaders[R_STATIC_MODEL_MAX_SOURCE_SURFACES];

    /* ORIGINAL_BINARY_BEHAVIOR: 0x00518d10..0x00518d26: a single LOD
     * selector word is copied from the LOD counter and passed as the
     * per-model selector array; the inlined DObjGetNumSurfaces reads one
     * word per DObj model from it. */
    lodCount = XModelGetNumLods(DObjGetModel(obj, 0));
    for (lodIndex = 0; lodIndex < lodCount; lodIndex++) {
        modelLodIndex = lodIndex;
        surfaceCount = DObjGetNumSurfaces(obj, &modelLodIndex);
        if (surfaceCount > R_STATIC_MODEL_MAX_SOURCE_SURFACES)
            ri.Error(ERR_DROP, "\x15model '%s' has %i surfaces, which is more than %i\n", staticModel->name, surfaceCount, R_STATIC_MODEL_MAX_SOURCE_SURFACES);
        surfaceRefs = CODUO_ALLOCA(surfaceCount * sizeof(surfaceRefs[0]));
        DObjGetSurfaces(obj, surfaceRefs, partBits, &modelLodIndex);

        groupCount = 0;
        for (i = 0; i < surfaceCount; i++) {
            xsurf = DObjGetSurface(obj, surfaceRefs[i].modelIndex, surfaceRefs[i].surfaceIndex, &modelLodIndex);
            shaderName = va("skins/%s", DObjGetSurfaceName(obj, surfaceRefs[i].modelIndex, surfaceRefs[i].surfaceIndex, &modelLodIndex));
            shader = R_FindShader(shaderName, R_STATIC_MODEL_LIGHTMAP_MODE, qtrue, R_STATIC_MODEL_SHADER_USAGE);
            /* 0x00518e38..0x00518e5a: the candidate group occupies slot
             * groupCount; the new-group arm indexes the counts by
             * groupCount and the duplicate arm by the matching group. */
            surfaceShaders[i] = shader;
            groupShaders[groupCount] = shader;
            if ((shader->flags & SHADER_FLAG_REMAPPED) != 0)
                groupShaders[groupCount] = shader->remappedShader;
            indexCount = XSurfaceGetNumTris(xsurf) * 3;
            vertexCount = XSurfaceGetNumVerts(xsurf);
            for (j = 0; j < groupCount; j++) {
                if (groupShaders[j] == groupShaders[groupCount]) {
                    surfaceGroups[i] = j;
                    groupIndexCounts[j] += indexCount;
                    groupVertexCounts[j] += vertexCount;
                    goto nextSurface;
                }
            }
            surfaceGroups[i] = groupCount;
            groupIndexCounts[groupCount] = indexCount;
            groupVertexCounts[groupCount] = vertexCount;
            groupCount++;
nextSurface:
            ;
        }

        lod = ri.Hunk_Alloc(sizeof(*lod) + groupCount * sizeof(lod->surfaces[0]));
        lod->surfaceCount = groupCount;
        for (i = 0; i < groupCount; i++) {
            surface = &lod->surfaces[i];
            surface->surfaceType = R_SURFACE_STATIC_MODEL;
            surface->storageSource = tr.defaultStorageMode;
            surface->shader = groupShaders[i];
            surface->cachedShader = R_CacheableStaticModelShader(surface->shader);
            surface->indexCount = groupIndexCounts[i];
            surface->vertexCount = groupVertexCounts[i];
            if (surface->indexCount != groupIndexCounts[i] || surface->vertexCount != groupVertexCounts[i])
                /* ORIGINAL_BINARY_BEHAVIOR: 0x00518f4c names the
                 * per-surface shader at the group index. */
                ri.Error(ERR_DROP, "\x15model %s surface %s has more than 65,535 vertices or more than 21,845 triangles", staticModel->name, surfaceShaders[i]->name);
            texCoordBytes = surface->vertexCount * sizeof(surface->texCoords[0]);
            normalBytes = surface->vertexCount * sizeof(surface->normals[0]);
            vertexBytes = surface->vertexCount * sizeof(surface->vertices[0]);
            indexBytes = surface->indexCount * sizeof(surface->indices[0]);
            geometry = ri.Hunk_Alloc(texCoordBytes + normalBytes + vertexBytes + indexBytes);
            surface->texCoords = (vec2_t *)geometry;
            surface->normals = (vec3_t *)(geometry + texCoordBytes);
            surface->vertices = (vec3_t *)(geometry + texCoordBytes + normalBytes);
            surface->indices = (uint16_t *)(geometry + texCoordBytes + normalBytes + vertexBytes);
            groupIndexCounts[i] = 0;
            groupVertexCounts[i] = 0;
        }

        /* 0x00518f9a..0x0051918f: Mac order; the group's first index and
         * first vertex are read once before the copies (the scaled offsets
         * stay in frame slots across XSurfaceGetVerts). */
        for (i = 0; i < surfaceCount; i++) {
            basePose = DObjGetMatrixArray(obj, surfaceRefs[i].modelIndex);
            xsurf = DObjGetSurface(obj, surfaceRefs[i].modelIndex, surfaceRefs[i].surfaceIndex, &modelLodIndex);
            surface = &lod->surfaces[surfaceGroups[i]];
            /* Mac order: both group offsets are read before the counts
             * (Mac 0xa687c/0xa6880, ahead of XSurfaceGetNumTris at 0xa688c).
             * The triangle copy is the memcpy XSurfaceGetTris performs for a
             * zero base index; spelled directly, the 0x005190a1..0x005190de
             * head (triangle-count product and doubled first index in EAX,
             * indices pointer loaded first) matches retail, which the
             * inlined helper call cannot reach (Mac calls
             * XSurfaceGetTris, Windows bytes decide). */
            firstIndex = groupIndexCounts[surfaceGroups[i]];
            firstVertex = groupVertexCounts[surfaceGroups[i]];
            indexCount = XSurfaceGetNumTris(xsurf) * 3;
            vertexCount = XSurfaceGetNumVerts(xsurf);
            memcpy(&surface->indices[firstIndex], xsurf->triangles, XSurfaceGetNumTris(xsurf) * sizeof(xsurf->triangles[0]));
            XSurfaceGetVerts(xsurf, basePose, &surface->vertices[firstVertex], &surface->texCoords[firstVertex], &surface->normals[firstVertex]);
            if (firstVertex != 0) {
                for (index = 0; index < indexCount; index++)
                    surface->indices[firstIndex + index] += firstVertex;
            }
            shader = surfaceShaders[i];
            if ((shader->flags & SHADER_FLAG_REMAPPED) != 0)
                R_RemapTextureCoordinatesForSheet(shader, &surface->texCoords[firstVertex], vertexCount);
            groupIndexCounts[surfaceGroups[i]] += indexCount;
            groupVertexCounts[surfaceGroups[i]] += vertexCount;
        }

        for (i = 0; i < groupCount; i++) {
            surface = &lod->surfaces[i];
            if (glConfig.vertexBufferObjectAvailable) {
                if (!R_OptimizeSModelSurfARB(surface))
                    R_OptimizeSModelSurfGeneric(surface);
            } else if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE) {
                R_OptimizeSModelSurfNV(surface);
            } else if (glConfig.vertexArrayObjectATIAvailable) {
                if (!R_OptimizeSModelSurfATI(surface))
                    R_OptimizeSModelSurfGeneric(surface);
            } else {
                R_OptimizeSModelSurfGeneric(surface);
            }
        }

        staticModel->lods[lodIndex] = lod;
    }
}


