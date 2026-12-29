#include "reference_static_assert.h"
#include "backend.h"

#include "../math/vector_math.h"
#include "gl_api.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

enum {
    R_STATIC_MODEL_CACHE_VERTEX_CAPACITY = 65536,
    R_STATIC_MODEL_CACHE_VERTEX_BYTES = 24,
    R_STATIC_MODEL_CACHE_STORAGE_BYTES =
        R_STATIC_MODEL_CACHE_VERTEX_CAPACITY *
        R_STATIC_MODEL_CACHE_VERTEX_BYTES,
    SMC_PAGE_COUNT = 128,
    SMC_PAGE_VERTEX_COUNT = 512,
    SMC_SURFACES_PER_PAGE = 16,
    SMC_TREE_NODE_COUNT = 31,
    SMC_MIN_BLOCK_VERTEX_COUNT = 32,
    SMC_SIZE_CLASS_COUNT = 5,
    SMC_MIN_SIZE_SHIFT = 5,
    SMC_MAX_SIZE_SHIFT = 9
};

/* Packed RGBA dwords written into the cached vertex colour (0x005135a0,
 * 0x005135bc). */
#define SMC_COLOR_WHITE       (-1)
#define SMC_COLOR_BYTE_SPREAD 0x01010101

typedef struct smc_tree_node_s {
    uint16_t usedVertexCount;                 /* original +0x00 */
    uint8_t allocated;                        /* original +0x02 */
    uint8_t padding03; /* original +0x03; unused by CoDUOMP.exe. */
} smc_tree_node_t;

typedef struct smc_page_s {
    renderer_static_model_cache_link_t lruLink; /* original +0x000 */
    int32_t lastUsedFrame;                       /* original +0x008 */
    smc_tree_node_t tree[SMC_TREE_NODE_COUNT];   /* original +0x00c */
    renderer_cached_static_model_surface_t
        surfaces[SMC_SURFACES_PER_PAGE];         /* original +0x088 */
} smc_page_t;

typedef struct smc_cache_s {
    smc_page_t pages[SMC_PAGE_COUNT];
    renderer_static_model_cache_link_t
        freeLists[SMC_SIZE_CLASS_COUNT];          /* original +0xe400 */
    renderer_static_model_cache_link_t lruList;  /* original +0xe428 */
    int32_t allocatedVertexCapacity;              /* original +0xe430 */
    int32_t usedVertexCount;                      /* original +0xe434 */
} smc_cache_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, __alignof(smc_tree_node_t) == 0x2,
               "smc_tree_node_t original alignment");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_tree_node_t, usedVertexCount) == 0x00,
               "smc_tree_node_t usedVertexCount offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_tree_node_t *)0)->usedVertexCount) == 0x02,
               "smc_tree_node_t usedVertexCount extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_tree_node_t, allocated) == 0x02,
               "smc_tree_node_t allocated offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_tree_node_t *)0)->allocated) == 0x01,
               "smc_tree_node_t allocated extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_tree_node_t, padding03) == 0x03,
               "smc_tree_node_t padding03 offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_tree_node_t *)0)->padding03) == 0x01,
               "smc_tree_node_t padding03 extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(smc_tree_node_t) == 0x04,
               "smc_tree_node_t original size");

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, __alignof(smc_page_t) == 0x4,
               "smc_page_t original alignment");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_page_t, lruLink) == 0x000,
               "smc_page_t lruLink offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_page_t *)0)->lruLink) == 0x008,
               "smc_page_t lruLink extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_page_t, lastUsedFrame) == 0x008,
               "smc_page_t lastUsedFrame offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_page_t *)0)->lastUsedFrame) == 0x004,
               "smc_page_t lastUsedFrame extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_page_t, tree) == 0x00c,
               "smc_page_t tree offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_page_t *)0)->tree) == 0x07c,
               "smc_page_t tree extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_page_t, surfaces) == 0x088,
               "smc_page_t surfaces offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_page_t *)0)->surfaces) == 0x140,
               "smc_page_t surfaces extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(smc_page_t) == 0x1c8,
               "smc_page_t original size");

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, __alignof(smc_cache_t) == 0x4,
               "smc_cache_t original alignment");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_cache_t, pages) == 0x0000,
               "smc_cache_t pages offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_cache_t *)0)->pages) == 0xe400,
               "smc_cache_t pages extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_cache_t, freeLists) == 0xe400,
               "smc_cache_t freeLists offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_cache_t *)0)->freeLists) == 0x0028,
               "smc_cache_t freeLists extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_cache_t, lruList) == 0xe428,
               "smc_cache_t lruList offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_cache_t *)0)->lruList) == 0x0008,
               "smc_cache_t lruList extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_cache_t, allocatedVertexCapacity) == 0xe430,
               "smc_cache_t allocatedVertexCapacity offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_cache_t *)0)->allocatedVertexCapacity) == 0x0004,
               "smc_cache_t allocatedVertexCapacity extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, offsetof(smc_cache_t, usedVertexCount) == 0xe434,
               "smc_cache_t usedVertexCount offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(((smc_cache_t *)0)->usedVertexCount) == 0x0004,
               "smc_cache_t usedVertexCount extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_static_model_cache, __LINE__, sizeof(smc_cache_t) == 0xe438,
               "smc_cache_t original size");

/* Original 0x0388c968..0x0389ad9f: tr_smodel_cache's only region-1 object, a file static. */
static smc_cache_t rendererStaticModelCache;

/* Two-link sentinel initialization, inline in R_InitStaticModelCache (macro: retail keeps no body). */
#define SMC_InitList(sentinel) \
    ((sentinel)->next = (sentinel), \
     (sentinel)->previous = (sentinel))

/* The intrusive list insertion and unlink sequences are macros: retail
 * re-evaluates each argument expression at every use (SMC_ForceFreeBlock
 * 0x00512bb0 loads the sentinel's previous link through the cache base) and
 * links the successor back through link->next (`mov [ecx+4],eax` at
 * 0x00512bbc, ECX holding the stored sentinel). */
#define SMC_AppendToList(sentinel, link) \
    ((link)->next = (sentinel), \
     (link)->previous = (sentinel)->previous, \
     (link)->next->previous = (link), \
     (link)->previous->next = (link))

#define SMC_RemoveFromList(link) \
    ((link)->previous->next = (link)->next, \
     (link)->next->previous = (link)->previous)


/* Page lookup: a signed cache-relative division by the 0x1c8 page stride (0x00512c39, 0x00512d39,
 * 0x005137c0); a macro, as retail keeps no body. */
#define SMC_PageForSurface(cache, surface) \
    (&(cache)->pages[(smc_page_t *)(surface) - (cache)->pages])

/* Source: CoDUOMP.exe 0x00512ab0..0x00512b6f.
 * Name and source recursion boundary: same-module Mac symbol
 * SMC_FreeCachedSurface_r. */
static void SMC_FreeCachedSurface_r(smc_cache_t *cache, smc_page_t *page,
                                    int32_t nodeIndex, int32_t depth)
{
    renderer_cached_static_model_surface_t *surface;

    if (page->tree[nodeIndex].usedVertexCount == 0) {
        /* 0x00512b00..0x00512b22 form the link address once (EAX). */
        surface =
            &page->surfaces[((nodeIndex + 1) << depth) - SMC_SURFACES_PER_PAGE];
        SMC_RemoveFromList(&surface->freeLink);
        return;
    }

    page->tree[nodeIndex].usedVertexCount = 0;
    if (page->tree[nodeIndex].allocated == 0) {
        SMC_FreeCachedSurface_r(cache, page, nodeIndex * 2 + 1,
                                depth - 1);
        SMC_FreeCachedSurface_r(cache, page, nodeIndex * 2 + 2,
                                depth - 1);
        return;
    }

    surface =
        &page->surfaces[((nodeIndex + 1) << depth) - SMC_SURFACES_PER_PAGE];

    surface->cached.owner->surfaceLightingCache[surface->cached.surfaceIndex] =
        NULL;
    cache->allocatedVertexCapacity -= 1 << (depth + SMC_MIN_SIZE_SHIFT);
    cache->usedVertexCount -= surface->cached.source->vertexCount;
    page->tree[nodeIndex].allocated = 0;
}

/* Source: CoDUOMP.exe 0x00512b70..0x00512bd0.
 * Name: same-module Mac symbol SMC_ForceFreeBlock. */
static qboolean SMC_ForceFreeBlock(smc_cache_t *cache)
{
    renderer_static_model_cache_link_t *pageLink = cache->lruList.next;
    smc_page_t *page = (smc_page_t *)pageLink;

    if (page->lastUsedFrame == tr.frameCount)
        return qfalse;

    SMC_FreeCachedSurface_r(cache, page, 0, SMC_SIZE_CLASS_COUNT - 1);
    SMC_RemoveFromList(&page->lruLink);
    SMC_AppendToList(&cache->freeLists[0],
                     &page->surfaces[0].freeLink);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00512be0..0x00512ce8.
 * Name: same-module Mac symbol SMC_GetFreeBlockOfSize. */
static qboolean SMC_GetFreeBlockOfSize(smc_cache_t *cache,
                                       int32_t listIndex)
{
    renderer_cached_static_model_surface_t *block;
    renderer_cached_static_model_surface_t *buddy;
    smc_page_t *page;

    if (listIndex == 0)
        return SMC_ForceFreeBlock(cache);

    if (cache->freeLists[listIndex - 1].previous == &cache->freeLists[listIndex - 1] &&
        SMC_GetFreeBlockOfSize(cache, listIndex - 1) == qfalse) {
        return qfalse;
    }

    block =
        (renderer_cached_static_model_surface_t *)cache->freeLists[listIndex - 1].previous;
    SMC_RemoveFromList(&block->freeLink);

    page = SMC_PageForSurface(cache, block);
    if (listIndex == 1)
        SMC_AppendToList(&cache->lruList, &page->lruLink);

    /* 0x00512c78..0x00512cd4: the block is linked before its buddy index is
     * derived from the page-relative surface index. */
    SMC_AppendToList(&cache->freeLists[listIndex], &block->freeLink);
    buddy = &page->surfaces[(block - page->surfaces) + (1 << ((SMC_SIZE_CLASS_COUNT - 1) - listIndex))];
    SMC_AppendToList(&cache->freeLists[listIndex], &buddy->freeLink);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00512cf0..0x00512dd9.
 * Name and source parameter order: same-module Mac symbol SMC_Allocate. */
static renderer_cached_static_model_surface_t *SMC_Allocate(
    smc_cache_t *cache, int32_t sizeShift)
{
    const int32_t listIndex = SMC_MAX_SIZE_SHIFT - sizeShift;
    renderer_cached_static_model_surface_t *surface;
    smc_page_t *page;
    int32_t pageIndex;
    int32_t surfaceIndex;
    int32_t nodeIndex;

    if (cache->freeLists[listIndex].previous == &cache->freeLists[listIndex] &&
        SMC_GetFreeBlockOfSize(cache, listIndex) == qfalse) {
        return NULL;
    }

    surface =
        (renderer_cached_static_model_surface_t *)cache->freeLists[listIndex].previous;
    SMC_RemoveFromList(&surface->freeLink);

    /* 0x00512d49..0x00512dd2: the page index stays live for the vertex
     * offset, and the result is re-addressed from the page and index. */
    pageIndex = (smc_page_t *)surface - cache->pages;
    page = &cache->pages[pageIndex];
    if (listIndex == 0)
        SMC_AppendToList(&cache->lruList, &page->lruLink);

    surfaceIndex = surface - page->surfaces;
    nodeIndex = ((surfaceIndex + SMC_SURFACES_PER_PAGE) >> ((SMC_SIZE_CLASS_COUNT - 1) - listIndex)) - 1;

    page->tree[nodeIndex].allocated = 1;
    for (; nodeIndex >= 0; nodeIndex = (nodeIndex - 1) >> 1)
        page->tree[nodeIndex].usedVertexCount += 1 << sizeShift;

    page->surfaces[surfaceIndex].cached.vertexOffset = (pageIndex * SMC_SURFACES_PER_PAGE + surfaceIndex) * SMC_MIN_BLOCK_VERTEX_COUNT;
    return &page->surfaces[surfaceIndex];
}

/* Source: CoDUOMP.exe 0x00512de0..0x0051333c.
 * Name and source parameter roles: same-module Mac symbol
 * R_EvaluateLightingAtPoint. Windows is authoritative for the little-endian
 * color order and has no Mac byte-swapping branch. */
static void R_EvaluateLightingAtPoint(trRefEntity_t *entity,
                                      const vec3_t point,
                                      const vec3_t normal,
                                      uint8_t color[4])
{
    vec4_t accumulated;
    int32_t lightIndex;

    if (tr.world->lightIndexCount == 0) {
        color[0] = (uint8_t)tr.identityLightByte;
        color[1] = (uint8_t)tr.identityLightByte;
        color[2] = (uint8_t)tr.identityLightByte;
        color[3] = 255;
        return;
    }

    accumulated[0] = tr.world->entityAmbientBase[0] +
        entity->diffuseSunContribution * tr.world->entityAmbientScale[0];
    accumulated[1] = tr.world->entityAmbientBase[1] +
        entity->diffuseSunContribution * tr.world->entityAmbientScale[1];
    accumulated[2] = tr.world->entityAmbientBase[2] +
        entity->diffuseSunContribution * tr.world->entityAmbientScale[2];
    accumulated[3] = tr.world->entityAmbientBase[3] +
        entity->diffuseSunContribution * tr.world->entityAmbientScale[3];

    for (lightIndex = 0; lightIndex < entity->lightCount; ++lightIndex) {
        const renderer_light_t *light = entity->lights[lightIndex].light;
        float attenuation = entity->lights[lightIndex].scale;
        float diffuseFactor;

        if (light->position[3] == 0.0f) {
            diffuseFactor = normal[2] * light->position[2] + normal[0] * light->position[0] + normal[1] * light->position[1];
            if (diffuseFactor < 0.0f)
                diffuseFactor = 0.0f;
        } else {
            vec3_t direction;
            float distance;

            direction[0] = light->position[0] - point[0];
            direction[1] = light->position[1] - point[1];
            direction[2] = light->position[2] - point[2];
            distance = VectorNormalize(direction);

            diffuseFactor = normal[2] * direction[2] + normal[1] * direction[1] + normal[0] * direction[0];
            if (diffuseFactor < 0.0f)
                diffuseFactor = 0.0f;

            attenuation /= light->constantAttenuation + distance * (light->linearAttenuation + distance * light->quadraticAttenuation);

            if (light->spotCutoff != 180.0f) {
                const float spotFactor = direction[2] * light->spotDirection[2] + direction[1] * light->spotDirection[1] + direction[0] * light->spotDirection[0];
                const int32_t tableIndex = FastRound((light->spotCutoff + 90.0f) * 2.8444445133209228515625f) & 1023;

                /* 0x00512fc1..0x00512fdc: spotFactor is loaded first and an
                 * ordered <= takes the zero branch, so NaN keeps the loop. */
                if (spotFactor <= tr.sinTable[tableIndex]) {
                    attenuation = 0.0f;
                } else {
                    int32_t exponent;

                    for (exponent = 0; (float)exponent < light->spotExponent; ++exponent)
                        attenuation *= spotFactor;
                }
            }
        }

        accumulated[0] += attenuation * (diffuseFactor * light->diffuse[0] + light->ambient[0]);
        accumulated[1] += attenuation * (diffuseFactor * light->diffuse[1] + light->ambient[1]);
        accumulated[2] += attenuation * (diffuseFactor * light->diffuse[2] + light->ambient[2]);
        accumulated[3] += attenuation * (diffuseFactor * light->diffuse[3] + light->ambient[3]);
    }

    /* 0x005130a2..0x0051333c: constant-first CRT clamps; LTCG inlines
     * FastRound (0x00408e90) for each macro operand. */
    color[0] = (uint8_t)__min(255, __max(0, FastRound(accumulated[0] * 255.0f)));
    color[1] = (uint8_t)__min(255, __max(0, FastRound(accumulated[1] * 255.0f)));
    color[2] = (uint8_t)__min(255, __max(0, FastRound(accumulated[2] * 255.0f)));
    color[3] = (uint8_t)__min(255, __max(0, FastRound(accumulated[3] * 255.0f)));
}

/* Source: CoDUOMP.exe 0x00513340..0x00513784.
 * Name and source parameter roles: same-module Mac symbol
 * R_CacheStaticModelSurface. Windows proves the five-argument source boundary
 * despite LTCG carrying the first two arguments in EAX and ECX. */
renderer_cached_static_model_surface_t *R_CacheStaticModelSurface(
    renderer_static_model_surface_t *source,
    renderer_static_model_t *owner,
    int32_t surfaceIndex,
    trRefEntity_t *entity,
    const axis_t inverseAxis)
{
    renderer_cached_static_model_surface_t *cached;
    renderer_cached_static_model_vertex_t *vertices;
    int32_t sizeShift;
    int vertexIndex;
    int32_t color;
    uint8_t alpha;

    if (r_smc_enable->integer == 0)
        return NULL;
    if (source->vertexCount > SMC_PAGE_VERTEX_COUNT)
        return NULL;

    sizeShift = SMC_MIN_SIZE_SHIFT;
    while (source->vertexCount > (1 << sizeShift))
        ++sizeShift;

    cached = SMC_Allocate(&rendererStaticModelCache, sizeShift);
    if (cached == NULL)
        return NULL;

    rendererStaticModelCache.allocatedVertexCapacity += 1 << sizeShift;
    rendererStaticModelCache.usedVertexCount += source->vertexCount;
    cached->cached.surfaceType = tr.cachedStaticModelSurfaceType;
    cached->cached.owner = owner;
    cached->cached.source = source;
    cached->cached.surfaceIndex = surfaceIndex;

    vertices = ri.Hunk_AllocateTempMemory(source->vertexCount * sizeof(*vertices));

    /* 0x00513410..0x00513493: the source arrays are re-read for every
     * component. Emission folds X as Y,Z,X and Y/Z as Z,Y,X with the axis
     * word loaded first for the X term (0x0051343a, 0x0051345b,
     * 0x00513480); the origin is added last. The `(float)(... * 1.0f)`
     * on Y and Z is value-neutral: each adds IL nodes (two in the first
     * pass, more in the loop's copy pass) that set the later temporaries'
     * numbers mod 4, which c2 uses to order equal-rank products. */
    for (vertexIndex = 0; vertexIndex < source->vertexCount; ++vertexIndex) {
        vertices[vertexIndex].texCoord[0] = source->texCoords[vertexIndex][0];
        vertices[vertexIndex].texCoord[1] = source->texCoords[vertexIndex][1];
        vertices[vertexIndex].position[0] = owner->entity.origin[0] + (source->vertices[vertexIndex][0] * owner->entity.axis[0][0] + (source->vertices[vertexIndex][2] * owner->entity.axis[2][0] + source->vertices[vertexIndex][1] * owner->entity.axis[1][0]));
        vertices[vertexIndex].position[1] = (float)((source->vertices[vertexIndex][0] * owner->entity.axis[0][1] + source->vertices[vertexIndex][1] * owner->entity.axis[1][1] + source->vertices[vertexIndex][2] * owner->entity.axis[2][1] + owner->entity.origin[1]) * 1.0f);
        vertices[vertexIndex].position[2] = (float)((owner->entity.origin[2] + (source->vertices[vertexIndex][0] * owner->entity.axis[0][2] + (source->vertices[vertexIndex][1] * owner->entity.axis[1][2] + source->vertices[vertexIndex][2] * owner->entity.axis[2][2]))) * 1.0f);
    }

    /* 0x0051349d..0x00513686: the first stage is re-read through the cached
     * shader for the colour switch and again for the alpha switch. */
    switch (source->cachedShader->stages[0]->rgbGen) {
    case CGEN_LIGHTING_DIFFUSE:
        for (vertexIndex = 0;
             vertexIndex < source->vertexCount;
             ++vertexIndex) {
            vec3_t normal;

            /* 0x005134e5..0x0051353a: every product reloads its normal
             * component; lanes fold y,z,x / y,x,z / z,x,y. */
            /* Operand order is c2's stable rank sort on equal keys, keyed by
             * the temporaries' numbers mod 4. Every lane
             * is stored directly; the two temporaries that put lane 2's
             * products in retail's order (0x00513525..0x00513538) come
             * from the CGEN_IDENTITY `color` copy below, outside this loop,
             * so the VectorNormalize result pop stays after the
             * R_EvaluateLightingAtPoint `lea` (0x00513543). */
            normal[0] = inverseAxis[0][1] * source->normals[vertexIndex][1] + source->normals[vertexIndex][2] * inverseAxis[0][2] + source->normals[vertexIndex][0] * inverseAxis[0][0];
            normal[1] = inverseAxis[1][1] * source->normals[vertexIndex][1] + source->normals[vertexIndex][0] * inverseAxis[1][0] + inverseAxis[1][2] * source->normals[vertexIndex][2];
            normal[2] = source->normals[vertexIndex][2] * inverseAxis[2][2] + source->normals[vertexIndex][0] * inverseAxis[2][0] + source->normals[vertexIndex][1] * inverseAxis[2][1];

            (void)VectorNormalize(normal);
            R_EvaluateLightingAtPoint(entity,
                                      vertices[vertexIndex].position,
                                      normal,
                                      vertices[vertexIndex].color);
        }
        break;

    /* 0x0051358d..0x00513621: every flat colour is held in a register
     * dword before its loop; the case bodies are laid out diffuse,
     * identity, identity lighting, constant, precalc. */
    case CGEN_IDENTITY:
        /* The white constant goes through `color` like the other flat
         * colours; its copy adds the two temporaries the diffuse loop's
         * lane-2 order needs. */
        color = SMC_COLOR_WHITE;
        for (vertexIndex = 0; vertexIndex < source->vertexCount; ++vertexIndex)
            *(int32_t *)vertices[vertexIndex].color = color;
        break;

    case CGEN_IDENTITY_LIGHTING:
        color = tr.identityLightByte * SMC_COLOR_BYTE_SPREAD;
        for (vertexIndex = 0; vertexIndex < source->vertexCount; ++vertexIndex)
            *(int32_t *)vertices[vertexIndex].color = color;
        break;

    case CGEN_CONSTANT:
        color = *(int32_t *)source->cachedShader->stages[0]->constantColor;
        for (vertexIndex = 0; vertexIndex < source->vertexCount; ++vertexIndex)
            *(int32_t *)vertices[vertexIndex].color = color;
        break;

    case CGEN_LIGHTING_PRECALC:
        color = *(int32_t *)entity->e.shaderRGBA;
        for (vertexIndex = 0; vertexIndex < source->vertexCount; ++vertexIndex)
            *(int32_t *)vertices[vertexIndex].color = color;
        break;

    default:
        break;
    }

    /* 0x00513621..0x00513684: alpha switch; the constant case body is laid
     * out first and its alpha byte is held before the loop. */
    switch (source->cachedShader->stages[0]->alphaGen) {
    case AGEN_CONSTANT:
        if (source->cachedShader->stages[0]->rgbGen != CGEN_CONSTANT) {
            alpha = source->cachedShader->stages[0]->constantColor[3];
            for (vertexIndex = 0; vertexIndex < source->vertexCount; ++vertexIndex)
                vertices[vertexIndex].color[3] = alpha;
        }
        break;

    case AGEN_UNSPECIFIED:
        if (source->cachedShader->stages[0]->rgbGen != CGEN_IDENTITY) {
            for (vertexIndex = 0; vertexIndex < source->vertexCount; ++vertexIndex)
                vertices[vertexIndex].color[3] = UINT8_MAX;
        }
        break;

    default:
        break;
    }

    /* 0x00513686..0x0051376f: the generic and NV copies are separate case
     * bodies sharing one copy tail. */
    switch (tr.cachedStaticModelSurfaceType) {
    case R_SURFACE_CACHED_STATIC_MODEL_GENERIC:
        memcpy(tr.cachedStaticModelStorage.address + (size_t)cached->cached.vertexOffset * sizeof(*vertices),
               vertices, source->vertexCount * sizeof(*vertices));
        break;

    case R_SURFACE_CACHED_STATIC_MODEL_ARB:
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, tr.cachedStaticModelStorage.glBuffer);
        qglBufferSubDataARB(GL_ARRAY_BUFFER_ARB, (size_t)cached->cached.vertexOffset * sizeof(*vertices),
                            source->vertexCount * sizeof(*vertices), vertices);
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
        break;

    case R_SURFACE_CACHED_STATIC_MODEL_ATI:
        qglUpdateObjectBufferATI(tr.cachedStaticModelStorage.atiObjectBuffer,
                                 (uint32_t)(tr.cachedStaticModelStorageOffset + (size_t)cached->cached.vertexOffset * sizeof(*vertices)),
                                 source->vertexCount * sizeof(*vertices), vertices, GL_PRESERVE_ATI);
        break;

    case R_SURFACE_CACHED_STATIC_MODEL_NV:
        memcpy(tr.cachedStaticModelStorage.address + (size_t)cached->cached.vertexOffset * sizeof(*vertices),
               vertices, source->vertexCount * sizeof(*vertices));
        break;

    default:
        break;
    }

    ri.Hunk_FreeTempMemory(vertices);
    return cached;
}

/* Source: CoDUOMP.exe 0x005137c0..0x00513816.
 * Name and source structure: exact same-module Mac symbol
 * R_UsedCachedStaticModelSurface. MSVC LTCG also inlines this exact
 * page-touch/move-to-tail sequence in the Windows R_AddStaticModelSurfaces
 * body at 0x00519d60..0x0051a069. */
void R_UsedCachedStaticModelSurface(
    renderer_cached_static_model_surface_t *surface)
{
    smc_page_t *page = SMC_PageForSurface(&rendererStaticModelCache, surface);

    page->lastUsedFrame = tr.frameCount;
    SMC_RemoveFromList(&page->lruLink);
    SMC_AppendToList(&rendererStaticModelCache.lruList, &page->lruLink);
}

/* Source: CoDUOMP.exe 0x00513820..0x0051383d.
 * Name and signature: exact same-module Mac symbol
 * R_AllocStaticModelCacheGeneric. MSVC LTCG also inlines this source helper
 * in the Windows allocation functions below. */
static void R_AllocStaticModelCacheGeneric(void)
{
    tr.cachedStaticModelStorage.address =
        ri.Hunk_Alloc(R_STATIC_MODEL_CACHE_STORAGE_BYTES);
    tr.cachedStaticModelSurfaceType =
        R_SURFACE_CACHED_STATIC_MODEL_GENERIC;
}

/* Source: CoDUOMP.exe 0x00513840..0x00513899.
 * Name: same-module Mac symbol R_AllocStaticModelCacheARB. */
static void R_AllocStaticModelCacheARB(void)
{
    tr.cachedStaticModelStorage.glBuffer =
        R_CreateBufferARB(GL_ARRAY_BUFFER_ARB,
                          R_STATIC_MODEL_CACHE_STORAGE_BYTES,
                          NULL, tr.vboUsage);

    if (tr.cachedStaticModelStorage.glBuffer == 0) {
        R_AllocStaticModelCacheGeneric();
        return;
    }

    tr.cachedStaticModelStorageSource = tr.defaultStorageMode;
    tr.cachedStaticModelSurfaceType =
        R_SURFACE_CACHED_STATIC_MODEL_ARB;
}

/* Source: CoDUOMP.exe 0x005138a0..0x0051395d.
 * Name: same-module Mac symbol R_AllocStaticModelCacheATI. */
static void R_AllocStaticModelCacheATI(void)
{
    tr.cachedStaticModelStorage.address = NULL;
    tr.cachedStaticModelStorageSource = R_AllocMemoryATI(
        R_STATIC_VERTEX_MEMORY_PRIMARY,
        R_STATIC_MODEL_CACHE_STORAGE_BYTES,
        &tr.cachedStaticModelStorageOffset);

    if (tr.cachedStaticModelStorageSource ==
        R_STATIC_VERTEX_MEMORY_PRIMARY) {
        tr.cachedStaticModelStorageSource =
            R_STATIC_VERTEX_MEMORY_HUNK;
        tr.cachedStaticModelStorage.atiObjectBuffer =
            tr.staticVertexMemoryPrimary.base.atiObjectBuffer;
        tr.cachedStaticModelSurfaceType =
            R_SURFACE_CACHED_STATIC_MODEL_ATI;
        return;
    }

    if (tr.cachedStaticModelStorageSource ==
        R_STATIC_VERTEX_MEMORY_SECONDARY) {
        tr.cachedStaticModelStorageSource =
            R_STATIC_VERTEX_MEMORY_HUNK;
        tr.cachedStaticModelStorage.atiObjectBuffer =
            tr.staticVertexMemorySecondary.base.atiObjectBuffer;
        tr.cachedStaticModelSurfaceType =
            R_SURFACE_CACHED_STATIC_MODEL_ATI;
        return;
    }

    ri.Printf(R_PRINT_ALL,
              "^3Couldn't allocate memory for the static model surface "
              "cache using ATI optimizations");
    R_AllocStaticModelCacheGeneric();
}

/* Source: CoDUOMP.exe 0x00513960..0x00513a0e.
 * Name: same-module Mac symbol R_AllocStaticModelCacheNV. The allocator body
 * is source-level R_AllocMemoryNV inlined by Windows LTCG. */
static void R_AllocStaticModelCacheNV(void)
{
    tr.cachedStaticModelStorage.address = NULL;
    tr.cachedStaticModelStorageSource = R_AllocMemoryNV(
        R_STATIC_VERTEX_MEMORY_PRIMARY,
        R_STATIC_MODEL_CACHE_STORAGE_BYTES,
        &tr.cachedStaticModelStorage.address);
    tr.cachedStaticModelSurfaceType =
        R_SURFACE_CACHED_STATIC_MODEL_NV;
}

/* Source: CoDUOMP.exe 0x00513a10..0x00513b78.
 * Name and source initialization shape: same-module Mac symbol
 * R_InitStaticModelCache. */
void R_InitStaticModelCache(void)
{
    int32_t listIndex;
    int32_t pageIndex;
    smc_page_t *page;

    if (glConfig.vertexBufferObjectAvailable) {
        R_AllocStaticModelCacheARB();
    } else if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE) {
        R_AllocStaticModelCacheNV();
    } else if (glConfig.vertexArrayObjectATIAvailable) {
        R_AllocStaticModelCacheATI();
    } else {
        R_AllocStaticModelCacheGeneric();
    }

    memset(&rendererStaticModelCache, 0, sizeof(rendererStaticModelCache));
    SMC_InitList(&rendererStaticModelCache.lruList);
    for (listIndex = 0; listIndex < SMC_SIZE_CLASS_COUNT; ++listIndex)
        SMC_InitList(&rendererStaticModelCache.freeLists[listIndex]);

    for (pageIndex = 0, page = rendererStaticModelCache.pages;
         pageIndex < SMC_PAGE_COUNT; ++pageIndex, ++page) {
        SMC_AppendToList(&rendererStaticModelCache.freeLists[0],
                         &page->surfaces[0].freeLink);
    }
}

/* Source: CoDUOMP.exe 0x00513b80..0x00513bd3. Name: same-module Mac symbol R_StaticModelCacheStats_f. */
void R_StaticModelCacheStats_f(void)
{
    const float cachePercentPerVertex = 0.00152587890625f;

    ri.Printf(R_PRINT_ALL,
              "%.2f%% of cache is currently allocated.\n",
              (double)(rendererStaticModelCache.allocatedVertexCapacity *
                       cachePercentPerVertex));

    if (rendererStaticModelCache.allocatedVertexCapacity != 0) {
        ri.Printf(
            R_PRINT_ALL,
            "%.2f%% allocated cache vertices are used.\n",
            (double)(rendererStaticModelCache.usedVertexCount * 100.0f /
                     rendererStaticModelCache.allocatedVertexCapacity));
    }
}

/* Source: CoDUOMP.exe 0x00513be0..0x00513c4f. Name: same-module Mac symbol R_StaticModelCacheFlush_f. */
void R_StaticModelCacheFlush_f(void)
{
    while (rendererStaticModelCache.lruList.previous !=
           &rendererStaticModelCache.lruList) {
        smc_page_t *page =
            (smc_page_t *)rendererStaticModelCache.lruList.previous;

        SMC_FreeCachedSurface_r(&rendererStaticModelCache, page, 0,
                                SMC_SIZE_CLASS_COUNT - 1);
        /* 0x00513bff and 0x00513c0b re-read the list tail for the unlink. */
        SMC_RemoveFromList(rendererStaticModelCache.lruList.previous);
        SMC_AppendToList(&rendererStaticModelCache.freeLists[0],
                         &page->surfaces[0].freeLink);
    }
}

