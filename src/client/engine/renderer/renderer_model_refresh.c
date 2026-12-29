#include "backend.h"

/* Source: CoDUOMP.exe 0x00518220..0x005182c9.
 * Name and source-level XModel accessor calls: exact same-module Mac symbol
 * R_RefreshXModels_ARB. The Windows optimizer inlines XModelGetNumLods and
 * XModelGetSurfaces but preserves the same model/LOD/surface traversal. */
void R_RefreshXModels_ARB(
    renderer_vbo_refresh_components_t refreshComponents)
{
    int32_t modelIndex;

    for (modelIndex = 0; modelIndex < tr.modelCount; ++modelIndex) {
        int32_t lodCount;
        int32_t lodIndex;

        if (tr.models[modelIndex]->xmodel == NULL)
            continue;

        lodCount = XModelGetNumLods(tr.models[modelIndex]->xmodel);
        for (lodIndex = 0; lodIndex < lodCount; ++lodIndex) {
            XSurface **surfaces;
            int32_t surfaceCount;
            int32_t surfaceIndex;

            surfaceCount = XModelGetSurfaces(
                tr.models[modelIndex]->xmodel, &surfaces, lodIndex);

            for (surfaceIndex = 0;
                 surfaceIndex < surfaceCount; ++surfaceIndex) {
                XSurfaceRefresh_ARB(surfaces[surfaceIndex],
                                    (uint32_t)refreshComponents);
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x005182d0..0x00518391.
 * Name and source-level XModel accessor calls: exact same-module Mac symbol
 * R_IncrementalRefreshXModels_ARB. Both binaries prove that the persistent
 * surface cursor is incremented before the selected surface is refreshed;
 * retain that ordering even though index zero is consequently not selected
 * by this incremental path. At most one XSurface is refreshed per call. */
void R_IncrementalRefreshXModels_ARB(
    renderer_vbo_refresh_components_t refreshComponents)
{
    int32_t visitedModelCount = 0;

    for (;;) {
        int32_t previousModelIndex;

        if (tr.models[tr.xmodelRefreshModelIndex]->xmodel != NULL) {
            XSurface **surfaces;
            int32_t surfaceCount;
            int32_t lodCount;

            surfaceCount = XModelGetSurfaces(
                tr.models[tr.xmodelRefreshModelIndex]->xmodel, &surfaces,
                tr.xmodelRefreshLodIndex);

            ++tr.xmodelRefreshSurfaceIndex;
            if (tr.xmodelRefreshSurfaceIndex < surfaceCount) {
                XSurfaceRefresh_ARB(
                    surfaces[tr.xmodelRefreshSurfaceIndex],
                    (uint32_t)refreshComponents);
                return;
            }

            tr.xmodelRefreshSurfaceIndex = 0;
            lodCount = XModelGetNumLods(tr.models[tr.xmodelRefreshModelIndex]->xmodel);
            ++tr.xmodelRefreshLodIndex;
            if (tr.xmodelRefreshLodIndex < lodCount)
                continue;
        }

        tr.xmodelRefreshLodIndex = 0;
        previousModelIndex = tr.xmodelRefreshModelIndex;

        for (;;) {
            ++visitedModelCount;
            if (visitedModelCount >= tr.modelCount)
                return;

            ++tr.xmodelRefreshModelIndex;
            if (tr.xmodelRefreshModelIndex >= tr.modelCount)
                tr.xmodelRefreshModelIndex = 0;

            if (tr.xmodelRefreshModelIndex == previousModelIndex)
                return;

            if (tr.models[tr.xmodelRefreshModelIndex]->xmodel != NULL)
                break;
        }
    }
}
