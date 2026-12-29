#ifndef RENDERER_STATIC_MODEL_REGISTER_C_DECLS
#define RENDERER_STATIC_MODEL_REGISTER_C_DECLS
#include "backend.h"

#include "../animation/dobj.h"
#include "../math/vector_math.h"
#include "../platform/crt_boundary.h"
#include "gl_api.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef R_STATIC_MODEL_SHADER_USAGE
#define R_STATIC_MODEL_SHADER_USAGE 7
#endif
#ifndef R_STATIC_MODEL_LIGHTMAP_MODE
#define R_STATIC_MODEL_LIGHTMAP_MODE (-1)
#endif
enum {
    R_MAX_REGISTERED_STATIC_MODELS = 2048
};

#define R_AUTOSPRITE_BOUNDS_SCALE 0.550000011920929f /* 0x3f0ccccd */
#define R_AUTOSPRITE_BOUNDS_PAD   2.0f              /* 0x40000000 */
#define R_STATIC_MODEL_CENTER_SCALE 0.5f             /* 0x3f000000 */
#define R_STATIC_MODEL_COLOR_SCALE  255.0f           /* 0x437f0000 */
 /* 0x0389fec4 */

enum {
    R_STATIC_MODEL_REFRESH_VERTEX_CAPACITY = UINT16_MAX + 1U
};
#endif /* RENDERER_STATIC_MODEL_REGISTER_C_DECLS */

#if !defined(RENDERER_STATIC_MODEL_REGISTER_C_PIECE) || RENDERER_STATIC_MODEL_REGISTER_C_PIECE == 1
/* Explicit zero: retail region 2 0x0389fec4, tr_smodel's place after tr_image's allocation count. */
static renderer_static_model_instance_t *rendererStaticModelInstances = NULL;

/* Source: CoDUOMP.exe 0x00519790..0x00519b6b.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_AddStaticModelToWorld. Windows proves the optimized-registration and
 * fallback-DObj paths, variable surface-cache allocation, renderer-entity
 * construction, autosprite bounds expansion, precomputed color conversion,
 * BSP-cell insertion, and static-light candidate setup. */
/* 0x0051997e..0x00519ace: float-consistent code generation; the color is
 * stored after each assignment and the clamp's inner result is spilled. */

/* Source: CoDUOMP.exe 0x00519210..0x00519338.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_NeedsBoundsAdjustment. The Windows body proves both sources of shader
 * state: optimized static-model LOD zero when a registration exists, or the
 * entity DObj's LOD-zero surface names before registration has completed. */
qboolean R_NeedsBoundsAdjustment(const refEntity_t *entity)
{
    int32_t lodIndex;
    uint32_t partBits[DOBJ_PART_BITSET_WORD_COUNT];
    int32_t surfaceCount;
    dobj_surface_ref_t *surfaceRefs;
    int32_t surfaceIndex;
    shader_t *shader;

    /* Mac shape: the registration and the DObj are read through the
     * entity at each use. */
    if (entity->staticModelRegistration != NULL) {
        for (surfaceIndex = 0;
             surfaceIndex < entity->staticModelRegistration->lods[0]->surfaceCount; ++surfaceIndex) {
            if ((entity->staticModelRegistration->lods[0]->surfaces[surfaceIndex].shader->surfaceFlags &
                 SHADER_SURFACE_DEFORMED_POSITIONS) != 0) {
                return qtrue;
            }
        }
        return qfalse;
    }

    if (entity->dobj == NULL)
        return qfalse;

    lodIndex = 0;
    surfaceCount = DObjGetNumSurfaces(entity->dobj, &lodIndex);
    surfaceRefs = CODUO_ALLOCA(
        (size_t)surfaceCount * sizeof(surfaceRefs[0]));

    DObjGetSurfaces(entity->dobj, surfaceRefs, partBits, &lodIndex);

    for (surfaceIndex = 0;
         surfaceIndex < surfaceCount; ++surfaceIndex) {
        /* 0x005192b4: the DObj is re-read through the entity after each
         * shader lookup. */
        shader = R_FindShader(
            va("skins/%s", DObjGetSurfaceName(entity->dobj, surfaceRefs[surfaceIndex].modelIndex, surfaceRefs[surfaceIndex].surfaceIndex, &lodIndex)),
            R_STATIC_MODEL_LIGHTMAP_MODE, qtrue, R_STATIC_MODEL_SHADER_USAGE);

        if ((shader->surfaceFlags &
             SHADER_SURFACE_DEFORMED_POSITIONS) != 0)
            return qtrue;
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x00519340..0x005193e6.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_AdjustBoundsForAutosprite. The constants retain the original float bit
 * patterns; the radius uses the full opposite-corner distance. */
void R_AdjustBoundsForAutosprite(const refEntity_t *entity,
                                 vec3_t mins, vec3_t maxs)
{
    vec3_t mid;
    vec3_t delta;
    float radius;

    if (!R_NeedsBoundsAdjustment(entity))
        return;

    mid[0] = mins[0] + maxs[0];
    mid[1] = maxs[1] + mins[1];
    mid[2] = maxs[2] + mins[2];
    mid[0] = mid[0] * 0.5f;
    mid[1] = mid[1] * 0.5f;
    mid[2] = mid[2] * 0.5f;

    delta[0] = maxs[0] - mins[0];
    delta[1] = maxs[1] - mins[1];
    delta[2] = maxs[2] - mins[2];
    radius = sqrt(delta[2] * delta[2] + delta[1] * delta[1] +
                  delta[0] * delta[0]);
    radius = radius * R_AUTOSPRITE_BOUNDS_SCALE + R_AUTOSPRITE_BOUNDS_PAD;

    mins[0] = mid[0] - radius;
    mins[1] = mid[1] - radius;
    mins[2] = mid[2] - radius;
    maxs[0] = mid[0] + radius;
    maxs[1] = mid[1] + radius;
    maxs[2] = mid[2] + radius;
}

/* Source: CoDUOMP.exe 0x005193f0..0x005194d6.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_RegisterStaticModel. Windows proves the case-insensitive cache lookup,
 * hard 2048-entry limit, delayed-image group lifetime, and the rule that an
 * unoptimized registration is cached but returned to callers as NULL. */
renderer_registered_static_model_t *R_RegisterStaticModel(
    const char *name, const DObj *obj)
{
    int32_t modelIndex;
    renderer_registered_static_model_t *registration;

    for (modelIndex = 0;
         modelIndex < tr.registeredStaticModelCount; ++modelIndex) {
        registration =
            tr.registeredStaticModels[modelIndex];

        if (!Q_stricmp(registration->name, name))
            return registration->model != NULL ? registration : NULL;
    }

    if (tr.registeredStaticModelCount ==
        R_MAX_REGISTERED_STATIC_MODELS) {
        ri.Printf(
            R_PRINT_WARNING,
            "R_RegisterStaticModel failed for '%s' -- more than %i unique "
            "static models\n",
            name, tr.registeredStaticModelCount);
        return NULL;
    }

    R_BeginDelayedImageGroup(name);
    registration =
        R_SetupDObjToStaticModel(name, obj);
    R_EndDelayedImageGroup();

    tr.registeredStaticModels[tr.registeredStaticModelCount++] =
        registration;
    return registration->model != NULL ? registration : NULL;
}

/* Source: CoDUOMP.exe 0x005194e0..0x00519788.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_CreateStaticModel. Windows proves the five source arguments, stripped
 * xmodel/ name storage, temporary one-model DObj evaluation, scaled axis and
 * translated bounds, conditional optimized registration, and list prepend. */
void R_CreateStaticModel(const char *name, const vec3_t origin,
                         const vec3_t angles, const vec3_t scale,
                         const vec3_t lightingPrecalc)
{
    renderer_static_model_instance_t *instance;
    DObjModel model;
    DObj obj;
    dobj_eval_storage_t *storage;
    uint32_t partBits[DOBJ_PART_BITSET_WORD_COUNT];

    enum {
        R_STATIC_MODEL_PREFIX_LENGTH = 6,
        R_STATIC_MODEL_PREFIX_AND_SEPARATOR_LENGTH = 7,
        R_STATIC_MODEL_MAX_PATH_LENGTH = 57,
        R_STATIC_MODEL_SKEL_ALIGNMENT = 16
    };

    /* The separator test is a materialised boolean compared with qfalse: c2
     * numbers its extra compare node before the origin copy, which gives
     * retail's operand order in the scale and bounds blocks below. */
    if (coduo_crt_strnicmp(
            name, "xmodel", R_STATIC_MODEL_PREFIX_LENGTH) != 0 ||
        (name[R_STATIC_MODEL_PREFIX_LENGTH] == '/' ||
         name[R_STATIC_MODEL_PREFIX_LENGTH] == '\\') == qfalse) {
        Com_Printf("Model '%s' is not an xmodel\n", name);
        return;
    }

    if (strlen(name) >= R_STATIC_MODEL_MAX_PATH_LENGTH) {
        Com_Printf("Model '%s' has a name longer than %i characters\n",
                   name, R_STATIC_MODEL_MAX_PATH_LENGTH);
        return;
    }

    R_SyncRenderThread();
    instance =
        ri.Z_Malloc(sizeof(*instance));
    strcpy(instance->name,
           name + R_STATIC_MODEL_PREFIX_AND_SEPARATOR_LENGTH);

    /* 0x00519573..0x00519592: the model-index word is stored first, then
     * the other fields; the descriptor padding is not cleared. The handle
     * goes into the signed model-index word, which R_DObjGetSurfIndex later
     * uses to recover the renderer model and its per-LOD shader handles. */
    model.modelIndex = RE_RegisterModel(name, R_STATIC_MODEL_SHADER_USAGE);
    model.model = R_GetModelByHandle(model.modelIndex)->xmodel;
    model.tagName = NULL;
    model.ignoreCollision = qfalse;
    DObjCreate(&model, 1, NULL, &obj, 0);

    storage = (dobj_eval_storage_t *)(((int)CODUO_ALLOCA(DObjGetAllocSkelSize(&obj) + R_STATIC_MODEL_SKEL_ALIGNMENT) + R_STATIC_MODEL_SKEL_ALIGNMENT - 1) & ~(R_STATIC_MODEL_SKEL_ALIGNMENT - 1));
    DObjCreateSkel(&obj, storage);

    Com_Memset(partBits, 0xff, sizeof(partBits));
    DObjCalcAnim(&obj, partBits);
    DObjCalcSkel(&obj, partBits);

    instance->origin[0] = origin[0];
    instance->origin[1] = origin[1];
    instance->origin[2] = origin[2];
    AnglesToAxis(angles, instance->axis);
    instance->nonNormalizedAxes = 0.0f;

    if (scale[0] != 1.0f || scale[1] != 1.0f || scale[2] != 1.0f) {
        instance->axis[0][0] *= scale[0];
        instance->axis[0][1] *= scale[0];
        instance->axis[0][2] *= scale[0];
        instance->axis[1][0] *= scale[1];
        instance->axis[1][1] *= scale[1];
        instance->axis[1][2] *= scale[1];
        instance->axis[2][0] *= scale[2];
        instance->axis[2][1] *= scale[2];
        instance->axis[2][2] *= scale[2];
        instance->nonNormalizedAxes = VectorMax(scale);
    }

    R_GetXModelBounds(&obj, instance->axis,
                      instance->mins, instance->maxs);
    /* 0x005196b7..0x00519711: all of mins, then all of maxs. */
    instance->mins[0] += instance->origin[0];
    instance->mins[1] += instance->origin[1];
    instance->mins[2] += instance->origin[2];
    instance->maxs[0] += instance->origin[0];
    instance->maxs[1] += instance->origin[1];
    instance->maxs[2] += instance->origin[2];

    instance->lightingPrecalc[0] = lightingPrecalc[0];
    instance->lightingPrecalc[1] = lightingPrecalc[1];
    instance->lightingPrecalc[2] = lightingPrecalc[2];
    instance->registration = NULL;

    if (XModelBad(model.model) == qfalse)
        instance->registration = R_RegisterStaticModel(instance->name, &obj);

    instance->next = rendererStaticModelInstances;
    rendererStaticModelInstances = instance;
}

#pragma optimize("p", on)
void R_AddStaticModelToWorld(renderer_static_model_instance_t *instance)
{
    int32_t surfaceCacheCount = 0;
    DObj *obj;
    refEntityType_t entityType;
    renderer_static_model_t *worldModel;

    if (instance->registration != NULL) {
        int32_t lodIndex;

        entityType = RT_STATIC_MODEL;
        obj = NULL;
        for (lodIndex = 0;
             lodIndex < instance->registration->lodCount; ++lodIndex) {
            surfaceCacheCount +=
                instance->registration->lods[lodIndex]->surfaceCount;
        }
    } else {
        DObjModel model;
        uint32_t partBits[DOBJ_PART_BITSET_WORD_COUNT];
        int32_t skelSize;

        entityType = RT_MODEL;
        obj = ri.Hunk_Alloc(sizeof(*obj));

        /* 0x005197fa stores this handle in the descriptor before the model
         * pointer. Leaving the word zero makes R_AddXModelSurfaces reject
         * every fallback surface as belonging to renderer model zero
         * (MODEL_BAD). */
        model.modelIndex = RE_RegisterModel(
            va("xmodel/%s", instance->name), R_STATIC_MODEL_SHADER_USAGE);
        model.model = R_GetModelByHandle(model.modelIndex)->xmodel;
        model.tagName = NULL;
        model.ignoreCollision = qfalse;
        DObjCreate(&model, 1, NULL, obj, 0);

        skelSize = DObjGetAllocSkelSize(obj);
        DObjCreateSkel(obj, ri.Hunk_Alloc(skelSize));

        Com_Memset(partBits, 0xff, sizeof(partBits));
        DObjCalcAnim(obj, partBits);
        DObjCalcSkel(obj, partBits);
    }

    worldModel = ri.Hunk_Alloc(
        sizeof(*worldModel) +
        surfaceCacheCount * sizeof(worldModel->surfaceLightingCache[0]));

    /* The original clears exactly the 0x9c-byte refEntity prefix with an
     * inline `rep stos`. The light arrays and variable surface cache remain
     * owned, lazily filled storage. */
    memset(&worldModel->entity, 0, sizeof(worldModel->entity));
    worldModel->entity.reType = entityType;
    worldModel->entity.renderfx = RF_LIGHTING_ORIGIN;
    worldModel->entity.dobj = obj;
    worldModel->entity.staticModelRegistration = instance->registration;

    /* 0x005198cd..0x00519929: origin, then the nine axis words. */
    worldModel->entity.origin[0] = instance->origin[0];
    worldModel->entity.origin[1] = instance->origin[1];
    worldModel->entity.origin[2] = instance->origin[2];
    worldModel->entity.axis[0][0] = instance->axis[0][0];
    worldModel->entity.axis[0][1] = instance->axis[0][1];
    worldModel->entity.axis[0][2] = instance->axis[0][2];
    worldModel->entity.axis[1][0] = instance->axis[1][0];
    worldModel->entity.axis[1][1] = instance->axis[1][1];
    worldModel->entity.axis[1][2] = instance->axis[1][2];
    worldModel->entity.axis[2][0] = instance->axis[2][0];
    worldModel->entity.axis[2][1] = instance->axis[2][1];
    worldModel->entity.axis[2][2] = instance->axis[2][2];
    worldModel->entity.nonNormalizedAxes = instance->nonNormalizedAxes;

    R_AdjustBoundsForAutosprite(&worldModel->entity,
                                instance->mins, instance->maxs);

    /* 0x00519934..0x0051997b: the corner sum is stored, then scaled in
     * place. */
    worldModel->entity.lightingOrigin[0] = instance->mins[0] + instance->maxs[0];
    worldModel->entity.lightingOrigin[1] = instance->mins[1] + instance->maxs[1];
    worldModel->entity.lightingOrigin[2] = instance->mins[2] + instance->maxs[2];
    worldModel->entity.lightingOrigin[0] *= R_STATIC_MODEL_CENTER_SCALE;
    worldModel->entity.lightingOrigin[1] *= R_STATIC_MODEL_CENTER_SCALE;
    worldModel->entity.lightingOrigin[2] *= R_STATIC_MODEL_CENTER_SCALE;

    /* 0x0051997e..0x00519ace: CRT clamp macros, constant first, under
     * float-consistent code generation. */
    {
        float clampedColor = __min(255, __max(0, tr.identityLight * instance->lightingPrecalc[0] * R_STATIC_MODEL_COLOR_SCALE));
        worldModel->entity.shaderRGBA[0] = (uint8_t)clampedColor;
    }
    {
        float clampedColor = __min(255, __max(0, tr.identityLight * instance->lightingPrecalc[1] * R_STATIC_MODEL_COLOR_SCALE));
        worldModel->entity.shaderRGBA[1] = (uint8_t)clampedColor;
    }
    {
        float clampedColor = __min(255, __max(0, tr.identityLight * instance->lightingPrecalc[2] * R_STATIC_MODEL_COLOR_SCALE));
        worldModel->entity.shaderRGBA[2] = (uint8_t)clampedColor;
    }
    worldModel->entity.shaderRGBA[3] = UINT8_MAX;

    worldModel->bounds[0][0] = instance->mins[0];
    worldModel->bounds[0][1] = instance->mins[1];
    worldModel->bounds[0][2] = instance->mins[2];
    worldModel->bounds[1][0] = instance->maxs[0];
    worldModel->bounds[1][1] = instance->maxs[1];
    worldModel->bounds[1][2] = instance->maxs[2];
    worldModel->viewCount = 0;

    R_FilterStaticModelIntoCells_r(
        tr.world, tr.world->nodes, worldModel,
        worldModel->bounds[0], worldModel->bounds[1]);
    worldModel->lightCount = R_GetStaticLightContributions(
        worldModel->entity.lightingOrigin, worldModel->contributions,
        &worldModel->diffuseSunContribution, worldModel->lights);
}

/* Source: CoDUOMP.exe 0x00519b70..0x00519d16.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_FinishLoadingStaticModels. Registrations whose first LOD has not yet been
 * built are finished through a temporary evaluated DObj; every pending world
 * instance is then installed and released from the renderer zone. */
#pragma optimize("", on)
void R_FinishLoadingStaticModels(void)
{
    int32_t modelIndex;
    renderer_static_model_instance_t *instance;

    for (modelIndex = 0;
         modelIndex < tr.registeredStaticModelCount; ++modelIndex) {
        DObjModel model;
        DObj obj;
        dobj_eval_storage_t *storage;
        uint32_t partBits[DOBJ_PART_BITSET_WORD_COUNT];
        int32_t skelSize;

        if (tr.registeredStaticModels[modelIndex]->lods[0] != NULL)
            continue;

        /* Exact descriptor word store at 0x00519bd2, before the model
         * pointer; the padding is not cleared. */
        model.modelIndex = RE_RegisterModel(
            va("xmodel/%s", tr.registeredStaticModels[modelIndex]->name),
            R_STATIC_MODEL_SHADER_USAGE);
        model.model = R_GetModelByHandle(model.modelIndex)->xmodel;
        model.tagName = NULL;
        model.ignoreCollision = qfalse;
        DObjCreate(&model, 1, NULL, &obj, 0);

        /* 0x00519bf3..0x00519c04: the inlined size is computed into the
         * pushed EAX through an int temporary. */
        skelSize = DObjGetAllocSkelSize(&obj);
        storage = ri.Hunk_AllocateTempMemory(skelSize);
        DObjCreateSkel(&obj, storage);

        Com_Memset(partBits, 0xff, sizeof(partBits));
        DObjCalcAnim(&obj, partBits);
        DObjCalcSkel(&obj, partBits);
        R_FinishDObjToStaticModel(tr.registeredStaticModels[modelIndex], &obj);
        ri.Hunk_FreeTempMemory(storage);
    }

    instance =
        rendererStaticModelInstances;
    while (instance != NULL) {
        renderer_static_model_instance_t *next = instance->next;
        R_AddStaticModelToWorld(instance);
        ri.Z_Free(instance);
        instance = next;
    }
    rendererStaticModelInstances = NULL;
}

/* Source: CoDUOMP.exe 0x00519d20..0x00519d51.
 * and direct
 * objdump of the original executable. Exact same-module Mac symbol
 * R_ShutdownStaticModels. Only not-yet-installed zone instances remain owned
 * here; persistent registrations and world records belong to the hunk. */
void R_ShutdownStaticModels(void)
{
    renderer_static_model_instance_t *instance =
        rendererStaticModelInstances;
    while (instance != NULL) {
        renderer_static_model_instance_t *next = instance->next;
        ri.Z_Free(instance);
        instance = next;
    }
    rendererStaticModelInstances = NULL;
}
#endif

#if !defined(RENDERER_STATIC_MODEL_REGISTER_C_PIECE) || RENDERER_STATIC_MODEL_REGISTER_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0051b5c0..0x0051ba0b.
 * Exact same-module Mac symbol R_RefreshStaticModels_ARB. Windows proves the
 * registry/LOD/surface traversal, the requirement that both ARB buffer names
 * exist, the independent index/vertex flag bits, and the single upload used
 * for each selected buffer in the full refresh path. */
void R_RefreshStaticModels_ARB(
    renderer_vbo_refresh_components_t refreshComponents)
{
    int32_t modelIndex;
    int32_t lodIndex;
    int32_t surfaceIndex;
    int32_t vertexIndex;
    renderer_static_model_lod_t *lod;
    renderer_static_model_surface_t *surface;

    /* 0x0051b5f0..0x0051b9e9: the registration is re-read through the
     * registry for every LOD; both interleaved buffers live for the whole
     * vertex block, so they are separate frame arrays (0x340000 bytes). */
    for (modelIndex = 0; modelIndex < tr.registeredStaticModelCount; ++modelIndex) {
        for (lodIndex = 0; lodIndex < tr.registeredStaticModels[modelIndex]->lodCount; ++lodIndex) {
            lod = tr.registeredStaticModels[modelIndex]->lods[lodIndex];
            for (surfaceIndex = 0; surfaceIndex < lod->surfaceCount; ++surfaceIndex) {
                surface = &lod->surfaces[surfaceIndex];
                if (surface->optimized.vertexBuffer == 0 || surface->backend.arb.indexBuffer == 0)
                    continue;

                if ((refreshComponents & R_VBO_REFRESH_INDEXES) != 0) {
                    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, surface->backend.arb.indexBuffer);
                    qglBufferDataARB(GL_ELEMENT_ARRAY_BUFFER_ARB, surface->indexCount * sizeof(surface->indices[0]), surface->indices, GL_STATIC_DRAW_ARB);
                    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);
                }

                if ((refreshComponents & R_VBO_REFRESH_VERTICES) != 0) {
                    renderer_static_model_t2v3_vertex_t t2v3Vertices[R_STATIC_MODEL_REFRESH_VERTEX_CAPACITY];
                    renderer_static_model_t2n3v3_vertex_t t2n3v3Vertices[R_STATIC_MODEL_REFRESH_VERTEX_CAPACITY];

                    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, surface->optimized.vertexBuffer);
                    /* 0x0051b6a9..0x0051b8f3: the source arrays are read
                     * through the surface; both copy loops are unrolled by
                     * four and the remainder loops re-read them. */
                    if (surface->surfaceType == R_SURFACE_STATIC_MODEL_T2V3_ARB) {
                        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
                            t2v3Vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
                            t2v3Vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
                            t2v3Vertices[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
                            t2v3Vertices[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
                            t2v3Vertices[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
                        }
                        qglBufferDataARB(GL_ARRAY_BUFFER_ARB, surface->vertexCount * sizeof(t2v3Vertices[0]), t2v3Vertices, GL_STATIC_DRAW_ARB);
                    } else {
                        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
                            t2n3v3Vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
                            t2n3v3Vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
                            t2n3v3Vertices[vertexIndex].normal[0] = surface->normals[vertexIndex][0];
                            t2n3v3Vertices[vertexIndex].normal[1] = surface->normals[vertexIndex][1];
                            t2n3v3Vertices[vertexIndex].normal[2] = surface->normals[vertexIndex][2];
                            t2n3v3Vertices[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
                            t2n3v3Vertices[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
                            t2n3v3Vertices[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
                        }
                        qglBufferDataARB(GL_ARRAY_BUFFER_ARB, surface->vertexCount * sizeof(t2n3v3Vertices[0]), t2n3v3Vertices, GL_STATIC_DRAW_ARB);
                    }
                    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
                }
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x0051ba10..0x0051be85.
 * Exact same-module Mac symbol R_IncrementalRefreshStaticModels_ARB. The
 * persistent cursor advances its surface component before selection, skips
 * surfaces without both ARB buffers, and refreshes at most one surface per
 * call. Pending zone-owned static-model instances suppress the pass. Unlike
 * the full refresh, every selected buffer is orphaned before it is refilled.
 * Windows addresses the independent static-model cursor at
 * 0x04887b08/0x04887b0c/0x04887b10; the XModel cursor is the preceding three
 * words at 0x04887afc/0x04887b00/0x04887b04. */
void R_IncrementalRefreshStaticModels_ARB(
    renderer_vbo_refresh_components_t refreshComponents)
{
    int32_t initialModelIndex;
    renderer_static_model_surface_t *surface;

    if (tr.registeredStaticModelCount == 0 || rendererStaticModelInstances != NULL)
        return;

    /* 0x0051ba36..0x0051badf: the cursor is advanced through the registry
     * on every pass; no registration or LOD pointer is cached. */
    initialModelIndex = tr.staticModelRefreshModelIndex;
    for (;;) {
        ++tr.staticModelRefreshSurfaceIndex;
        if (tr.registeredStaticModels[tr.staticModelRefreshModelIndex]->model == NULL)
            return;

        if (tr.staticModelRefreshSurfaceIndex >= tr.registeredStaticModels[tr.staticModelRefreshModelIndex]->lods[tr.staticModelRefreshLodIndex]->surfaceCount) {
            tr.staticModelRefreshSurfaceIndex = 0;
            ++tr.staticModelRefreshLodIndex;
            if (tr.staticModelRefreshLodIndex >= tr.registeredStaticModels[tr.staticModelRefreshModelIndex]->lodCount) {
                tr.staticModelRefreshLodIndex = 0;
                ++tr.staticModelRefreshModelIndex;
                if (tr.staticModelRefreshModelIndex >= tr.registeredStaticModelCount)
                    tr.staticModelRefreshModelIndex = 0;
                if (tr.staticModelRefreshModelIndex == initialModelIndex)
                    return;
            }
        }

        surface = &tr.registeredStaticModels[tr.staticModelRefreshModelIndex]->lods[tr.staticModelRefreshLodIndex]->surfaces[tr.staticModelRefreshSurfaceIndex];
        if (surface->optimized.vertexBuffer != 0 && surface->backend.arb.indexBuffer != 0)
            break;
    }

    /* 0x0051baec..0x0051be7b: every selected buffer is orphaned before it is
     * refilled; the two interleaved forms share one 0x200000-byte frame
     * region because each array lives only in its own branch. */
    if ((refreshComponents & R_VBO_REFRESH_INDEXES) != 0) {
        qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, surface->backend.arb.indexBuffer);
        qglBufferDataARB(GL_ELEMENT_ARRAY_BUFFER_ARB, surface->indexCount * sizeof(surface->indices[0]), NULL, GL_STATIC_DRAW_ARB);
        qglBufferDataARB(GL_ELEMENT_ARRAY_BUFFER_ARB, surface->indexCount * sizeof(surface->indices[0]), surface->indices, GL_STATIC_DRAW_ARB);
        qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);
    }

    if ((refreshComponents & R_VBO_REFRESH_VERTICES) != 0) {
        int32_t vertexIndex;

        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, surface->optimized.vertexBuffer);
        if (surface->surfaceType == R_SURFACE_STATIC_MODEL_T2V3_ARB) {
            renderer_static_model_t2v3_vertex_t t2v3Vertices[R_STATIC_MODEL_REFRESH_VERTEX_CAPACITY];

            for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
                t2v3Vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
                t2v3Vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
                t2v3Vertices[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
                t2v3Vertices[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
                t2v3Vertices[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
            }
            qglBufferDataARB(GL_ARRAY_BUFFER_ARB, surface->vertexCount * sizeof(t2v3Vertices[0]), NULL, GL_STATIC_DRAW_ARB);
            qglBufferDataARB(GL_ARRAY_BUFFER_ARB, surface->vertexCount * sizeof(t2v3Vertices[0]), t2v3Vertices, GL_STATIC_DRAW_ARB);
        } else {
            renderer_static_model_t2n3v3_vertex_t t2n3v3Vertices[R_STATIC_MODEL_REFRESH_VERTEX_CAPACITY];

            for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
                t2n3v3Vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
                t2n3v3Vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
                t2n3v3Vertices[vertexIndex].normal[0] = surface->normals[vertexIndex][0];
                t2n3v3Vertices[vertexIndex].normal[1] = surface->normals[vertexIndex][1];
                t2n3v3Vertices[vertexIndex].normal[2] = surface->normals[vertexIndex][2];
                t2n3v3Vertices[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
                t2n3v3Vertices[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
                t2n3v3Vertices[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
            }
            qglBufferDataARB(GL_ARRAY_BUFFER_ARB, surface->vertexCount * sizeof(t2n3v3Vertices[0]), NULL, GL_STATIC_DRAW_ARB);
            qglBufferDataARB(GL_ARRAY_BUFFER_ARB, surface->vertexCount * sizeof(t2n3v3Vertices[0]), t2n3v3Vertices, GL_STATIC_DRAW_ARB);
        }
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    }
}
#endif
