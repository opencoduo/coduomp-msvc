#include "backend.h"

#include "qcommon/hunk.h"

enum {
    /* The original function reserves exactly 0x1000 bytes for this qboolean
     * table and indexes one entry per surface in the current model LOD. */
    R_MAX_XMODEL_SURFACES_PER_LOD = 1024
};

/* Source: CoDUOMP.exe 0x00517c40..0x00517e13.
 * Name and source-level XModel/XSurface helper calls: exact same-module Mac
 * symbol R_OptimizeXModelSurfaces. Both binaries prove the global optimization
 * gates, per-LOD large-surface table, duplicate-shader suppression for smaller
 * surfaces, rigid-surface optimization, and final XModelSetOptimize state. */
void R_OptimizeXModelSurfaces(void)
{
    qboolean largeSurface[R_MAX_XMODEL_SURFACES_PER_LOD];
    int32_t modelIndex;

    if (r_optimize->integer == 0 || r_optimizeXModels->integer <= 0)
        return;

    for (modelIndex = 1; modelIndex < tr.modelCount; ++modelIndex) {
        model_t *model = tr.models[modelIndex];
        XSurface **surfaces;
        int32_t lodCount;
        int32_t lodIndex;

        if (model->xmodel == NULL)
            continue;

        lodCount = XModelGetNumLods(model->xmodel);
        for (lodIndex = 0; lodIndex < lodCount; ++lodIndex) {
            int32_t surfaceCount;
            int32_t surfaceIndex;

            /* 0x00517d33..0x00517d3a re-read model->shaderHandles[lodIndex]
             * for every surface; there is no table-capacity check. */
            surfaceCount =
                XModelGetSurfaces(model->xmodel, &surfaces, lodIndex);

            for (surfaceIndex = 0;
                 surfaceIndex < surfaceCount; ++surfaceIndex) {
                largeSurface[surfaceIndex] = qfalse;
                if (model->shaderHandles[lodIndex][surfaceIndex] != 0 &&
                    XSurfaceGetNumVerts(surfaces[surfaceIndex]) >=
                        r_optimizeXModels->integer) {
                    largeSurface[surfaceIndex] = qtrue;
                }
            }

            for (surfaceIndex = 0;
                 surfaceIndex < surfaceCount; ++surfaceIndex) {
                int32_t shaderHandle;

                shaderHandle = model->shaderHandles[lodIndex][surfaceIndex];

                if (shaderHandle == 0)
                    continue;

                if (largeSurface[surfaceIndex] == qfalse) {
                    int32_t matchingSurface;

                    /* 0x00517d50..0x00517d61: a shared shader jumps straight
                     * to the next surface; loop exit falls into the
                     * optimizer without a second count test. The repeated
                     * largeSurface test (Mac 0x7f490 also tests it inside
                     * the match loop) gives largeSurface its second address
                     * use, so c2 keeps it as the loop's base IV and rebases
                     * the shader array against it (0x00517d2d). */
                    for (matchingSurface = 0;
                         matchingSurface < surfaceCount;
                         ++matchingSurface) {
                        if (matchingSurface != surfaceIndex &&
                            model->shaderHandles[lodIndex][matchingSurface] == shaderHandle &&
                            largeSurface[surfaceIndex] == qfalse) {
                            goto nextSurface;
                        }
                    }
                }

                XSurfaceOptimize(
                    surfaces[surfaceIndex], Hunk_AllocXModelPrecacheMesh);
nextSurface:
                ;
            }
        }
    }

    XModelSetOptimize(qtrue);
}
