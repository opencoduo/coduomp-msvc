#ifndef RENDERER_TEXTURE_REMAP_C_DECLS
#define RENDERER_TEXTURE_REMAP_C_DECLS
#include "backend.h"

#define R_MAX_PICMIP 3
#endif /* RENDERER_TEXTURE_REMAP_C_DECLS */

#if !defined(RENDERER_TEXTURE_REMAP_C_PIECE) || RENDERER_TEXTURE_REMAP_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00503b20..0x00503c0f.
 * Name and ordinary five-argument signature: exact same-module Mac symbol
 * R_SetupTextureCoordinateRemap. Windows instructions prove the primary-image
 * and texture-sheet fields, image-flag picmip selection, sheet-relative
 * offsets, coordinate-axis selection, and the two post-picmip scales. */
void R_SetupTextureCoordinateRemap(shader_t *shader, vec2_t scale,
                                   vec2_t offset,
                                   int32_t *sourceUIndex,
                                   int32_t *sourceVIndex)
{
    image_t *image = shader->primaryImage;
    image_t *textureSheet = image->link.textureSheet;
    int32_t picmip;
    int32_t clampedPicmip;

    *sourceUIndex = image->width < image->height;
    *sourceVIndex = 1 - *sourceUIndex;
    /* 0x00503b4a..0x00503b7d select the cvar pointer before the load and clamp
     * through a select into a second register, unlike the out-of-line
     * R_PicmipForImageFlags body, so this copy is written in place. */
    picmip = ((image->flags & IMAGE_FLAG_USE_PICMIP2) != 0 ? r_picmip2 : r_picmip)->integer;
    if ((image->flags & IMAGE_FLAG_ALLOW_PICMIP) == 0) {
        picmip = 0;
    } else {
        clampedPicmip = picmip > R_MAX_PICMIP ? R_MAX_PICMIP : picmip;
        picmip = clampedPicmip & ~(clampedPicmip >> 31);
    }

    scale[0] = 1.0f / (float)textureSheet->width;
    scale[1] = 1.0f / (float)textureSheet->height;
    offset[0] = (float)image->state.sheet.x * scale[0];
    offset[1] = (float)image->state.sheet.y * scale[1];

    scale[*sourceUIndex] *= (float)(image->width >> picmip);
    scale[*sourceVIndex] *= (float)(image->height >> picmip);
}

/* Source: CoDUOMP.exe 0x00503c10..0x00503d41.
 *
 * Name: exact same-module Mac symbol R_RemapTextureCoordinatesForSheet.
 * Parameter order shader, texCoords, vertexCount: the Mac caller passes
 * them in r3/r4/r5; on Windows LTCG keeps texCoords in EDI either way, but
 * right-to-left evaluation of this order puts the caller's texCoords add
 * after the vertexCount push (EDX scratch at 0x00519156).
 *
 * Both source components are captured before either destination component is
 * written. That is required for rotated sheet entries, where the source axes
 * are swapped and an in-place first write would otherwise destroy the second
 * source value. */
void R_RemapTextureCoordinatesForSheet(shader_t *shader,
                                       vec2_t *texCoords,
                                       int32_t vertexCount)
{
    vec2_t scale;
    vec2_t offset;
    int32_t sourceUIndex;
    int32_t sourceVIndex;
    int32_t vertexIndex;

    R_SetupTextureCoordinateRemap(
        shader, scale, offset, &sourceUIndex, &sourceVIndex);

    for (vertexIndex = 0;
         vertexIndex < vertexCount;
         ++vertexIndex) {
        const float sourceU =
            texCoords[vertexIndex][sourceUIndex];
        const float sourceV =
            texCoords[vertexIndex][sourceVIndex];

        texCoords[vertexIndex][0] =
            sourceU * scale[0] + offset[0];
        texCoords[vertexIndex][1] =
            sourceV * scale[1] + offset[1];
    }
}
#endif

#if !defined(RENDERER_TEXTURE_REMAP_C_PIECE) || RENDERER_TEXTURE_REMAP_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00504740..0x00504776.
 * Name: same-module Mac symbol R_PicmipForImageFlags. MSVC LTCG also emits
 * the same operation inline in R_SetupTextureCoordinateRemap. */
int32_t R_PicmipForImageFlags(uint32_t imageFlags)
{
    int32_t picmip =
        (imageFlags & IMAGE_FLAG_USE_PICMIP2) != 0
            ? r_picmip2->integer
            : r_picmip->integer;

    if ((imageFlags & IMAGE_FLAG_ALLOW_PICMIP) == 0)
        return 0;
    if (picmip > R_MAX_PICMIP)
        picmip = R_MAX_PICMIP;
    /* 0x0050476d..0x00504774: SAR/NOT/AND clamp of negative values. */
    return picmip & ~(picmip >> 31);
}
#endif
