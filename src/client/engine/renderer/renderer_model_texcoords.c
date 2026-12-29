#include "reference_static_assert.h"
#include "backend.h"

#include "qcommon/hunk.h"
#include "reference_client_crt.h"

#include <stdint.h>
#include <stdlib.h>

enum {
    R_MAX_XSURFACE_REMAPS = 65536
};

typedef struct xsurface_remap_s {
    /* Sort/search key: original surface first, then original shader. */
    shader_t *sourceShader;
    XSurface *sourceSurface;
    /* Clone when another record still owns the source; otherwise the source. */
    XSurface *remappedSurface;
} xsurface_remap_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_model_texcoords, __LINE__, __alignof(xsurface_remap_t) == 4,
               "i386 XSurface remap alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_model_texcoords, __LINE__, offsetof(xsurface_remap_t, sourceShader) == 0x00,
               "i386 XSurface remap source shader moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_model_texcoords, __LINE__, offsetof(xsurface_remap_t, sourceSurface) == 0x04,
               "i386 XSurface remap source surface moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_model_texcoords, __LINE__, offsetof(xsurface_remap_t, remappedSurface) == 0x08,
               "i386 XSurface remap result surface moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_model_texcoords, __LINE__, sizeof(xsurface_remap_t) == 0x0c,
               "i386 XSurface remap size changed");

/* Source: CoDUOMP.exe 0x00517880..0x005178aa.
 * Name: exact same-module Mac symbol compare_xsurface_remap. The original
 * comparator returns the raw surface-address difference, then the shader-array
 * index difference (pointer difference divided by the 0x198 shader stride).
 * qsort consumes only the sign. */
static int compare_xsurface_remap(const void *leftValue,
                                  const void *rightValue)
{
    const xsurface_remap_t *left = leftValue;
    const xsurface_remap_t *right = rightValue;
    int diff;

    diff = (int)left->sourceSurface - (int)right->sourceSurface;
    if (diff != 0)
        return diff;
    return left->sourceShader - right->sourceShader;
}

/* Source: CoDUOMP.exe 0x005178b0..0x00517c3b.
 * Name and source-level helper calls: exact same-module Mac symbol
 * R_FixupXModelTexCoords. Both binaries prove the two model walks, unique
 * (shader,surface) records, address ordering, shared-surface cloning, texture-
 * sheet UV remapping, remapped shader handles, and final surface replacement. */
void R_FixupXModelTexCoords(void)
{
    /* ORIGINAL_BINARY_BEHAVIOR: the Windows 0x0c0028-byte frame holds exactly
     * 65536 records at [esp+0x38] (0x005178b6, 0x00517982). Its clone-selection
     * loop reads the slot after the final initialized record, which for a full
     * table lies past the array. */
    xsurface_remap_t remaps[R_MAX_XSURFACE_REMAPS];
    int32_t remapCount = 0;
    int32_t modelIndex;
    int32_t remapIndex;
    /* Function-scope locals shared by both model walks reproduce retail's
     * spill-slot assignment (0x005178d2..0x00517b95). */
    model_t *model;
    XSurface **surfaces;
    int32_t lodCount;
    int32_t lodIndex;
    int32_t surfaceCount;
    int32_t surfaceIndex;
    int32_t shaderHandle;
    shader_t *sourceShader;
    uint16_t *shaderHandleSlot;
    vec2_t scale;
    vec2_t offset;
    int32_t sourceUIndex;
    int32_t sourceVIndex;

    for (modelIndex = 1; modelIndex < tr.modelCount; ++modelIndex) {
        model = tr.models[modelIndex];

        if (model->xmodel == NULL)
            continue;

        lodCount = XModelGetNumLods(model->xmodel);
        for (lodIndex = 0; lodIndex < lodCount; ++lodIndex) {

            surfaceCount =
                XModelGetSurfaces(model->xmodel, &surfaces, lodIndex);

            for (surfaceIndex = 0;
                 surfaceIndex < surfaceCount; ++surfaceIndex) {
                shaderHandle =
                    model->shaderHandles[lodIndex][surfaceIndex];

                if (shaderHandle == 0)
                    continue;

                sourceShader = tr.shaders[shaderHandle];
                if ((sourceShader->flags & SHADER_FLAG_REMAPPED) == 0)
                    sourceShader = NULL;

                if (remapCount == R_MAX_XSURFACE_REMAPS) {
                    ri.Error(
                        ERR_DROP,
                        "\x15More than %i xmodel surfaces need to be remapped\n"
                        "You may need to set r_optimizeTextures temporarily to 0\n"
                        "Eventually you want to use fewer unique model surfaces\n",
                        remapCount);
                }

                /* 0x0051797e..0x00517995: a duplicate jumps straight to the
                 * next surface; loop exit falls into the append. */
                for (remapIndex = 0; remapIndex < remapCount;
                     ++remapIndex) {
                    if (remaps[remapIndex].sourceSurface ==
                            surfaces[surfaceIndex] &&
                        remaps[remapIndex].sourceShader == sourceShader) {
                        goto nextSurface;
                    }
                }

                remaps[remapCount].sourceShader = sourceShader;
                remaps[remapCount].sourceSurface = surfaces[surfaceIndex];
                remaps[remapCount].remappedSurface = NULL;
                ++remapCount;
nextSurface:
                ;
            }
        }
    }

    if (remapCount == 0)
        return;

    coduo_crt_qsort(remaps, (size_t)remapCount, sizeof(remaps[0]),
                        compare_xsurface_remap);

    /* 0x00517a12..0x00517a2a: no sentinel is written; for the last record
     * the clone test below reads the uninitialized following slot. */

    /* 0x00517a2a..0x00517b0c: records are indexed in place; the loop pointer
     * is biased to sourceSurface. */
    for (remapIndex = 0;
         remapIndex < remapCount; ++remapIndex) {
        /* 0x00517a28: the always-true index test is retail's. */
        if (remapIndex < remapCount &&
            remaps[remapIndex + 1].sourceSurface == remaps[remapIndex].sourceSurface) {
            remaps[remapIndex].remappedSurface =
                XSurfaceCloneSurface(remaps[remapIndex].sourceSurface, Hunk_AllocInternal);
        } else {
            remaps[remapIndex].remappedSurface = remaps[remapIndex].sourceSurface;
        }

        if (remaps[remapIndex].sourceShader != NULL) {

            R_SetupTextureCoordinateRemap(
                remaps[remapIndex].sourceShader, scale, offset,
                &sourceUIndex, &sourceVIndex);
            XSurfaceRemapTextureCoordinates(
                remaps[remapIndex].remappedSurface, scale, offset,
                sourceUIndex, sourceVIndex);
        }
    }

    for (modelIndex = 1; modelIndex < tr.modelCount; ++modelIndex) {
        model = tr.models[modelIndex];

        if (model->xmodel == NULL)
            continue;

        lodCount = XModelGetNumLods(model->xmodel);
        for (lodIndex = 0; lodIndex < lodCount; ++lodIndex) {

            surfaceCount =
                XModelGetSurfaces(model->xmodel, &surfaces, lodIndex);

            for (surfaceIndex = 0;
                 surfaceIndex < surfaceCount; ++surfaceIndex) {

                shaderHandleSlot =
                    &model->shaderHandles[lodIndex][surfaceIndex];
                shaderHandle = *shaderHandleSlot;

                if (shaderHandle == 0)
                    continue;

                /* 0x00517bad..0x00517bc3: the handle word is stored back on
                 * both arms, unchanged when the shader is not remapped. */
                sourceShader = tr.shaders[shaderHandle];
                if ((sourceShader->flags & SHADER_FLAG_REMAPPED) == 0)
                    sourceShader = NULL;
                else
                    shaderHandle = sourceShader->remappedShader->index;
                *shaderHandleSlot = (uint16_t)shaderHandle;

                for (remapIndex = 0;
                     remapIndex < remapCount; ++remapIndex) {
                    if (remaps[remapIndex].sourceShader == sourceShader &&
                        remaps[remapIndex].sourceSurface ==
                            surfaces[surfaceIndex]) {
                        surfaces[surfaceIndex] =
                            remaps[remapIndex].remappedSurface;
                        break;
                    }
                }
            }
        }
    }
}
