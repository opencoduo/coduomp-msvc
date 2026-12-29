#ifndef RENDERER_MODEL_REGISTER_C_DECLS
#define RENDERER_MODEL_REGISTER_C_DECLS
#include "backend.h"

#include "../platform/crt_boundary.h"

#include <stddef.h>
#include <string.h>

enum {
    R_MODEL_SHADER_USAGE = 8
};
#endif /* RENDERER_MODEL_REGISTER_C_DECLS */

#if !defined(RENDERER_MODEL_REGISTER_C_PIECE) || RENDERER_MODEL_REGISTER_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0050a9a0..0x0050aa8f.
 * Name and ordinary two-argument signature: renderer export slot 10 and the
 * exact same-module Mac symbol RE_GetShaderFromModel. Brush surfaces whose
 * shader has a lightmap are re-registered without one for this external model
 * query; the source image's mipmap flag is retained when that image exists. */
int32_t RE_GetShaderFromModel(int32_t modelHandle, int32_t surfaceIndex)
{
    model_t *model;
    bmodel_t *bmodel;
    msurface_t *surface;
    shader_t *shader;

    if (surfaceIndex < 0)
        surfaceIndex = 0;

    model = tr.models[modelHandle];
    if (model) {
        bmodel = model->bmodel;
        if (bmodel && bmodel->firstSurface) {
            if (surfaceIndex >= bmodel->numSurfaces)
                surfaceIndex = 0;

            /* 0x0050a9db..0x0050aa8b: the shader is re-read through the
             * surface for the hash, comparison and lookup. */
            surface = bmodel->firstSurface + surfaceIndex;
            if (surface->shader->lightmapIndex > LIGHTMAP_NONE) {
                image_t *image;
                long hash;
                qboolean mipRawImage = qtrue;

                hash = generateHashValue(surface->shader->name);
                for (image = hashTable[hash]; image; image = image->hashNext) {
                    if (!strcmp(surface->shader->name, image->imgName)) {
                        mipRawImage = image->flags & IMAGE_FLAG_MIPMAP;
                        break;
                    }
                }
                shader = R_FindShader(surface->shader->name, LIGHTMAP_NONE, mipRawImage, R_MODEL_SHADER_USAGE);
                shader->stages[0]->rgbGen = CGEN_LIGHTING_DIFFUSE;
                shader->stages[0]->stateBits = GLS_LIGHTING | GLS_DEPTHMASK_TRUE;
            } else {
                shader = surface->shader;
            }

            return shader->index;
        }
    }

    return 0;
}
#endif

#if !defined(RENDERER_MODEL_REGISTER_C_PIECE) || RENDERER_MODEL_REGISTER_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00517410..0x00517417.
 * Name and normal source signature: same-module Mac R_GetModelByHandle. The
 * Windows internal helper receives modelHandle in EAX but performs the same
 * unchecked registry lookup. */
model_t *R_GetModelByHandle(int32_t modelHandle)
{
    return tr.models[modelHandle];
}

/* Source: CoDUOMP.exe 0x00517420..0x0051742e.
 * Name and signature: same-module Mac RE_GetXModelByHandle and renderer export
 * slot 2. Both binaries prove the direct unchecked model-registry lookup. */
XModel *RE_GetXModelByHandle(int32_t modelHandle)
{
    return R_GetModelByHandle(modelHandle)->xmodel;
}
#endif

#if !defined(RENDERER_MODEL_REGISTER_C_PIECE) || RENDERER_MODEL_REGISTER_C_PIECE == 3
/* Source operation: same-module Mac symbol R_AllocModel. The Windows compiler
 * emitted one standalone copy at 0x00517e20..0x00517e5d and inlined the same
 * operation into RE_RegisterModel at 0x00517f0a..0x00517f3e. Both binaries
 * prove the 2,048-entry limit, native renderer-import allocation, assigned
 * registry index, and append order. The original allocator does not clear the
 * remaining model fields. */
model_t *R_AllocModel(void)
{
    model_t *model;

    if (tr.modelCount == R_MAX_MODELS)
        return NULL;

    model = ri.Hunk_Alloc(sizeof(*model));
    model->index = tr.modelCount;
    tr.models[tr.modelCount] = model;
    ++tr.modelCount;
    return model;
}

/* Source: CoDUOMP.exe 0x00517e60..0x00517ff9.
 * Name and source-level helper split: same-module Mac RE_RegisterModel and
 * R_AllocModel symbols. The Windows body inlines R_AllocModel and its /GS
 * cookie check; the latter is compiler machinery rather than source behavior.
 * The Windows instructions remain authoritative for null registry slots,
 * return values, allocation order, and the XModel-only format dispatch. */
int32_t RE_RegisterModel(const char *name, int32_t loadMode)
{
    char normalizedName[MAX_QPATH];
    model_t *model;
    char character;
    const char *src;
    int32_t modelIndex;

    if (name == NULL || name[0] == '\0')
        return 0;

    if (strlen(name) >= sizeof(normalizedName)) {
        Com_Printf("Model name exceeds MAX_QPATH\n");
        return 0;
    }

    /* 0x00517ebd..0x00517ed0: the copy walks the source pointer and stores
     * at the same offset in the destination. */
    src = name;
    do {
        character = *src;
        if (character == '\\')
            character = '/';
        normalizedName[src - name] = character;
        src++;
    } while (character);

    for (modelIndex = 1; modelIndex < tr.modelCount; ++modelIndex) {
        model = tr.models[modelIndex];
        if (model != NULL && Q_stricmp(model->name, normalizedName) == 0)
            return model->type != MODEL_BAD ? modelIndex : 0;
    }

    model = R_AllocModel();
    if (model == NULL) {
        ri.Printf(R_PRINT_WARNING,
                  "RE_RegisterModel: R_AllocModel() failed for '%s'\n",
                  normalizedName);
        return 0;
    }

    Q_strncpyz(model->name, normalizedName, sizeof(model->name));
    R_SyncRenderThread();
    model->numLods = 0;

    if (coduo_crt_strnicmp(normalizedName, "xmodel/", 7) == 0) {
        R_LoadXModel(model, normalizedName + 7, loadMode);
        return model->index;
    }

    model->type = MODEL_BAD;
    return 0;
}
#endif

#if !defined(RENDERER_MODEL_REGISTER_C_PIECE) || RENDERER_MODEL_REGISTER_C_PIECE == 4
/* Source: CoDUOMP.exe 0x00518170..0x005181af, also emitted inline in R_Init at
 * 0x004c4fca..0x004c500c.
 * Name and source-level call to R_AllocModel: same-module Mac R_ModelInit.
 * Windows LTCG inlines the allocator in both copies. */
void R_ModelInit(void)
{
    model_t *model;

    tr.modelCount = 0;
    model = R_AllocModel();
    model->type = MODEL_BAD;
}
#endif
