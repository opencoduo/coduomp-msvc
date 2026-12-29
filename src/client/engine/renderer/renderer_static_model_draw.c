#include "backend.h"

#include "../math/vector_math.h"

/* Source: CoDUOMP.exe 0x00519d60..0x0051a069.
 * Name and source-level loop shape: exact same-module Mac symbol
 * R_AddStaticModelSurfaces. Windows behavior is authoritative for cache
 * eligibility, lighting setup, draw-surface selection, and the two developer
 * counters. Both counter strings use the shared colorCyan (0x0058fc28, also
 * addressed by R_FilterModelsIntoCells), not a private copy. the
 * named cache result and debug-string locals add caller symbols ahead of the
 * inlined parameter copies; with them the global allocator colours the loop
 * as retail does. */
void R_AddStaticModelSurfaces(trRefEntity_t *entity)
{
    renderer_registered_static_model_t *registration =
        entity->e.staticModelRegistration;
    int32_t lodIndex;
    renderer_static_model_lod_t *lod;
    axis_t inverseAxis;
    int32_t firstSurfaceIndex;
    int32_t totalIndexCount;
    qboolean lightingInitialized;
    qboolean needsLighting;
    int32_t surfaceIndex;
    int32_t earlierLod;
    renderer_cached_static_model_surface_t *cachedSurface;

    lodIndex = XModelGetLodForDist(registration->model, R_GetLodDist(entity));
    if (lodIndex < 0)
        return;

    firstSurfaceIndex = 0;
    for (earlierLod = 0; earlierLod < lodIndex; ++earlierLod)
        firstSurfaceIndex += registration->lods[earlierLod]->surfaceCount;

    /* 0x00519db8..0x00519dcc: the per-LOD state is cleared before the LOD
     * pointer is stored; every surface and cache-slot use below is indexed
     * in place and re-reads the entity's lighting record (0x00519e80,
     * 0x00519e4e, 0x00519f2e). The cached path is the fall-through arm. */
    lightingInitialized = qfalse;
    needsLighting = qfalse;
    totalIndexCount = 0;
    lod = registration->lods[lodIndex];
    for (surfaceIndex = 0;
         surfaceIndex < lod->surfaceCount;
         ++surfaceIndex) {
        if (entity->staticModelLighting->surfaceLightingCache[firstSurfaceIndex + surfaceIndex] == NULL &&
            lod->surfaces[surfaceIndex].cachedShader != NULL) {
            if (lightingInitialized == qfalse) {
                MatrixInverse(entity->e.axis, inverseAxis);
                R_SetupStaticModelLighting(&tr.refdef, entity);
                lightingInitialized = qtrue;
            }

            if (entity->hasDynamicLights == 0) {
                cachedSurface = R_CacheStaticModelSurface(&lod->surfaces[surfaceIndex], entity->staticModelLighting, firstSurfaceIndex + surfaceIndex, entity, inverseAxis);
                entity->staticModelLighting->surfaceLightingCache[firstSurfaceIndex + surfaceIndex] = cachedSurface;
            }
        }

        if (entity->staticModelLighting->surfaceLightingCache[firstSurfaceIndex + surfaceIndex] != NULL) {
            R_UsedCachedStaticModelSurface(
                entity->staticModelLighting->surfaceLightingCache[firstSurfaceIndex + surfaceIndex]);

            /* 0x00519eb5..0x00519f79: the entity-lit arm is laid out first;
             * both cached-surface submissions share one block. */
            if ((lod->surfaces[surfaceIndex].shader->lightingFlags &
                 SHADER_LIGHTING_ENTITY_MASK) != 0) {
                R_SetupStaticModelLighting(&tr.refdef, entity);
                if (entity->hasDynamicLights != 0) {
                    R_AddDrawSurf((renderer_surface_t *)&lod->surfaces[surfaceIndex],
                                  lod->surfaces[surfaceIndex].storageSource,
                                  lod->surfaces[surfaceIndex].shader, 0, 0, 0);
                } else {
                    R_AddDrawSurf((renderer_surface_t *)entity->staticModelLighting->surfaceLightingCache[firstSurfaceIndex + surfaceIndex],
                                  tr.cachedStaticModelStorageSource,
                                  lod->surfaces[surfaceIndex].cachedShader, 0, 0, 0);
                }
            } else {
                R_AddDrawSurf((renderer_surface_t *)entity->staticModelLighting->surfaceLightingCache[firstSurfaceIndex + surfaceIndex],
                              tr.cachedStaticModelStorageSource,
                              lod->surfaces[surfaceIndex].cachedShader, 0, 0, 0);
            }
        } else {
            R_AddDrawSurf((renderer_surface_t *)&lod->surfaces[surfaceIndex],
                          lod->surfaces[surfaceIndex].storageSource,
                          lod->surfaces[surfaceIndex].shader, 0, 0, 0);
            if ((lod->surfaces[surfaceIndex].shader->lightingFlags &
                 SHADER_LIGHTING_ENTITY_MASK) != 0) {
                needsLighting = qtrue;
            }
        }

        totalIndexCount += lod->surfaces[surfaceIndex].indexCount;
    }

    /* 0x00519ff7..0x0051a032: each counter cvar is tested before the
     * depth-hack flag. */
    if (r_showtricounts->integer != 0 &&
        (entity->e.renderfx & RF_DEPTHHACK) == 0) {
        const char *countText;

        countText = va("%i", totalIndexCount / 3);
        R_AddScaledDebugString(entity->e.origin, colorCyan, countText);
    } else if (r_showsurfcounts->integer != 0 &&
               (entity->e.renderfx & RF_DEPTHHACK) == 0) {
        const char *surfaceText;

        surfaceText = va("%i", lod->surfaceCount);
        R_AddScaledDebugString(entity->e.origin, colorCyan, surfaceText);
    }

    if (needsLighting != qfalse)
        R_SetupStaticModelLighting(&tr.refdef, entity);
}
