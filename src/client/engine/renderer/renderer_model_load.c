#ifndef RENDERER_MODEL_LOAD_C_DECLS
#define RENDERER_MODEL_LOAD_C_DECLS
#include "backend.h"

#include "qcommon/hunk.h"

#include <string.h>

#define R_XMODEL_SKIN_PREFIX "skins/"
#endif /* RENDERER_MODEL_LOAD_C_DECLS */

#if !defined(RENDERER_MODEL_LOAD_C_PIECE) || RENDERER_MODEL_LOAD_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00508d60..0x00508da5.
 * Name: same-module Mac symbol R_BeginDelayedImageGroup.
 * MSVC additionally inlines this body at the start of R_LoadXModel
 * (0x0051765e..0x005176a2) and the static-model loader
 * (0x00519457..0x005194a3). */
void R_BeginDelayedImageGroup(const char *modelName)
{
    if (tr.modelsFinishedLoading == qfalse) {
        ++tr.delayedImageGroupSequence;
        tr.delayedImageGroup = tr.delayedImageGroupSequence;
        return;
    }

    if (r_errorOnConflicts->integer != 0 &&
        tr.ignorePrecacheErrorCount == 0) {
        ri.Error(ERR_DROP, "\x15model '%s' not precached\n", modelName);
    }
}

/* Source: CoDUOMP.exe 0x00508dd0..0x00508de3.
 * Name: same-module Mac symbol R_SetImageGroupTriCount.
 * The conditional store is additionally inlined beside the tile mode at
 * 0x005177aa..0x005177c6. */
void R_SetImageGroupTriCount(int32_t triangleCount)
{
    if (tr.delayedImageGroup != 0)
        tr.delayedImageGroupTriCount = triangleCount;
}

/* Source: CoDUOMP.exe 0x00508db0..0x00508dc3.
 * Name: same-module Mac symbol R_SetImageGroupTileMode.
 * The conditional store is additionally inlined at
 * 0x005177aa..0x005177c6. */
void R_SetImageGroupTileMode(int32_t tileMode)
{
    if (tr.delayedImageGroup != 0)
        tr.delayedImageGroupTileMode = tileMode;
}

/* Source: CoDUOMP.exe 0x00508df0..0x00508dfd.
 * Name: same-module Mac symbol R_EndDelayedImageGroup.
 * MSVC additionally emits the two stores inline at
 * 0x00517861..0x00517868. */
void R_EndDelayedImageGroup(void)
{
    tr.delayedImageGroup = 0;
    tr.delayedImageGroupTriCount = 0;
}
#endif

#if !defined(RENDERER_MODEL_LOAD_C_PIECE) || RENDERER_MODEL_LOAD_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00517650..0x00517879.
 * Name, ordinary model/name/shaderUsage signature, and source-level helper
 * calls: exact same-module Mac symbol R_LoadXModel. Windows instructions prove
 * the combined LOD-pointer/surface-handle allocation, "skins/" construction,
 * shader lookup arguments, remapped/defaulted shader handling, and final model
 * fields. The distinct 0x0043d360/0x0043d370 callbacks both select
 * 32-byte-aligned high-hunk allocation in this executable. */
void R_LoadXModel(model_t *model, const char *name,
                  int32_t shaderUsage)
{
    int32_t totalSurfaceCount;
    XSurface **surfaces;
    XModel *xmodel;
    int32_t lodCount;
    int32_t lodIndex;
    uint16_t **shaderHandles;
    uint16_t *surfaceHandle;
    /* Function scope: retail 0x00517771 stores the prefix NUL before it
     * reloads the LOD table for the surface name. */
    char shaderName[MAX_QPATH];

    R_BeginDelayedImageGroup(name);

    xmodel = XModelPrecache(
        name, XMODEL_LOAD_SURFACES_PREPROCESSED,
        Hunk_AllocXModelPrecache, Hunk_AllocXModelPrecacheMesh);
    lodCount = XModelGetNumLods(xmodel);

    totalSurfaceCount = 0;
    for (lodIndex = 0; lodIndex < lodCount; ++lodIndex) {
        totalSurfaceCount +=
            XModelGetSurfaces(xmodel, &surfaces, lodIndex);
    }

    shaderHandles = Hunk_AllocInternal(lodCount * sizeof(shaderHandles[0]) + totalSurfaceCount * sizeof(shaderHandles[0][0]));
    surfaceHandle = (uint16_t *)(shaderHandles + lodCount);

    for (lodIndex = 0; lodIndex < lodCount; ++lodIndex) {
        int32_t surfaceCount;
        int32_t surfaceIndex;

        surfaceCount =
            XModelGetSurfaces(xmodel, &surfaces, lodIndex);
        shaderHandles[lodIndex] = surfaceHandle;
        surfaceHandle += surfaceCount;

        for (surfaceIndex = 0;
             surfaceIndex < surfaceCount; ++surfaceIndex) {
            shader_t *shader;

            /* 0x00517752..0x005177a8: unbounded inline strcpy of the
             * "skins/" prefix and then of the surface name after it. */
            strcpy(shaderName, R_XMODEL_SKIN_PREFIX);
            strcpy(shaderName + sizeof(R_XMODEL_SKIN_PREFIX) - 1,
                   XModelGetSurfaceName(xmodel, surfaceIndex, lodIndex));

            R_SetImageGroupTriCount(
                XSurfaceGetNumTris(surfaces[surfaceIndex]));
            R_SetImageGroupTileMode(
                XSurfaceTileMode(surfaces[surfaceIndex]));

            shader = R_FindShader(shaderName, -1, qtrue, shaderUsage);
            if ((shader->flags & SHADER_FLAG_REMAPPED) != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: model '%s' not precached, bad texturing will result on some surfaces\n",
                    name);
                shader = shader->remappedShader;
            }

            /* 0x0051780d..0x0051781a: the dword index is stored through
             * the re-read per-LOD pointer as a halfword. */
            shaderHandles[lodIndex][surfaceIndex] =
                (shader->flags & SHADER_FLAG_DEFAULTED) == 0
                    ? shader->index
                    : 0;
        }
    }

    model->type = MODEL_XMODEL;
    model->shaderHandles = shaderHandles;
    model->xmodel = xmodel;

    R_EndDelayedImageGroup();
}
#endif
