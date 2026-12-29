#ifndef RENDERER_LIGHTMAP_C_DECLS
#define RENDERER_LIGHTMAP_C_DECLS
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef R_LIGHTMAP_SIZE
#define R_LIGHTMAP_SIZE 512
#endif
#ifndef R_LIGHTMAP_SOURCE_COMPONENTS
#define R_LIGHTMAP_SOURCE_COMPONENTS 3
#endif
#ifndef R_LIGHTMAP_DESTINATION_COMPONENTS
#define R_LIGHTMAP_DESTINATION_COMPONENTS 4
#endif
#endif /* RENDERER_LIGHTMAP_C_DECLS */

#if !defined(RENDERER_LIGHTMAP_C_PIECE) || RENDERER_LIGHTMAP_C_PIECE == 1
/* Quake 3 tr_bsp.c file statics `static world_t s_worldData; static byte *fileBase;` (region 1: fileBase
 * 0x0388bed8, s_worldData 0x0388bee0; the Quake 3 names give retail's key order).
 * RE_LoadWorldMap owns the loaded BSP byte stream and the one world object. The name and disk-shader objects
 * formerly declared here as separate globals are fields at +0x00 and +0x84/+0x88. */
static uint8_t *fileBase;
static world_t s_worldData;

/* Source: CoDUOMP.exe 0x0050ab70..0x0050af03.
 * Name and ordinary three-argument signature: exact same-module Mac symbol
 * R_BuildLightmapMergability. Windows 0x0050abc2..0x0050ac2d and both shipped
 * PowerPC clients traverse 16-byte dsurface_t records and read
 * shaderIndex at +0, lightmapIndex at +2, and unsigned vertexCount at +8. The
 * remaining surface fields are consumed by R_LoadSurfaces, not by this pass.
 * The matrix accumulates shared-shader vertex counts for every pair of
 * lightmaps, then greedily groups the strongest pairs into hardware-sized
 * atlases. */
int32_t R_BuildLightmapMergability(
    const lump_t *surfaceLump,
    int32_t atlasDimensions[R_MAX_LIGHTMAPS][2],
    int32_t lightmapOrder[R_MAX_LIGHTMAPS])
{
    const dsurface_t *in;
    int32_t count;
    int32_t numLightmaps;
    int32_t i;
    int32_t j;
    int32_t shaderNum;
    int32_t lightmapVerts[R_MAX_LIGHTMAPS];
    int32_t lightmapMerge[R_MAX_LIGHTMAPS][R_MAX_LIGHTMAPS];
    int32_t atlasCount;
    int32_t assigned;
    int32_t width;
    int32_t height;
    int32_t capacity;
    int32_t bestI;
    int32_t bestJ;
    int32_t slot;

    in = (const dsurface_t *)(fileBase + surfaceLump->fileofs);
    if (surfaceLump->filelen % sizeof(*in))
        ri.Error(ERR_DROP, "\x15LoadMap: funny lump size in %s", s_worldData.name);
    count = surfaceLump->filelen / sizeof(*in);

    numLightmaps = 0;
    /* Mac 0x574c0 +0x98: one LittleShort per record, the result compared and incremented. */
    for (i = 0; i < count; i++) {
        j = LittleShort(in[i].lightmapNum);
        if (numLightmaps <= j)
            numLightmaps = j + 1;
    }

    /* Per-lightmap vertex totals while the merge matrix is built; the same
     * array is then cleared and reused as the assigned-lightmap markers. */
    memset(lightmapVerts, 0, sizeof(lightmapVerts));
    memset(lightmapMerge, 0, sizeof(lightmapMerge));

    for (shaderNum = 0; shaderNum < s_worldData.numShaders; shaderNum++) {
        for (i = 0; i < count; i++) {
            if (LittleShort(in[i].shaderNum) != shaderNum)
                continue;
            /* 0x0050ac1a: the lightmap number is read once. */
            j = LittleShort(in[i].lightmapNum);
            if (j >= 0)
                lightmapVerts[j] += in[i].numVerts;
        }

        for (i = 0; i < numLightmaps; i++) {
            if (!lightmapVerts[i])
                continue;
            for (j = i + 1; j < numLightmaps; j++) {
                if (!lightmapVerts[j])
                    continue;
                /* 0x0050ac74..0x0050ac78: the signed sum saturates. */
                lightmapMerge[i][j] += lightmapVerts[j] + lightmapVerts[i];
                if (lightmapMerge[i][j] < 0)
                    lightmapMerge[i][j] = INT32_MAX;
                lightmapMerge[j][i] = lightmapMerge[i][j];
            }
            lightmapVerts[i] = 0;
        }
    }

    memset(lightmapVerts, 0, sizeof(lightmapVerts));

    /* 0x0050acda..0x0050ad01: retail stores atlasCount before the two
     * dimensions; it divides once and copies the quotient into both
     * (two identical divisions CSE to one temp). */
    atlasCount = 0;
    width = glConfig.maxTextureSize / R_LIGHTMAP_SIZE;
    height = glConfig.maxTextureSize / R_LIGHTMAP_SIZE;
    assigned = 0;

    while (assigned < numLightmaps) {
        while (width * height > numLightmaps - assigned) {
            if (width >= height)
                width >>= 1;
            else
                height >>= 1;
        }

        /* 0x0050ad3b: the capacity is formed again after the shrink loop. */
        capacity = width * height;

        if (capacity >= 2) {
            bestI = -1;
            bestJ = -1;
            for (i = 0; i < numLightmaps; i++) {
                if (lightmapVerts[i])
                    continue;
                for (j = i + 1; j < numLightmaps; j++) {
                    if (lightmapVerts[j])
                        continue;
                    if (bestI < 0 || lightmapMerge[i][j] > lightmapMerge[bestI][bestJ]) {
                        bestI = i;
                        bestJ = j;
                    }
                }
            }

            lightmapOrder[assigned++] = bestJ;
            lightmapOrder[assigned++] = bestI;
            lightmapVerts[bestJ] = 1;
            lightmapVerts[bestI] = 1;

            for (slot = 2; slot < capacity; slot++) {
                for (i = 0; i < numLightmaps; i++) {
                    lightmapMerge[bestI][i] += lightmapMerge[bestJ][i];
                    lightmapMerge[i][bestI] = lightmapMerge[bestI][i];
                }

                /* 0x0050ae3b..0x0050ae8b: the search writes bestJ directly
                 * (one value with the pair's second index, EAX in retail). */
                bestJ = -1;
                for (i = 0; i < numLightmaps; i++) {
                    if (lightmapVerts[i])
                        continue;
                    if (bestJ < 0 || lightmapMerge[bestI][i] > lightmapMerge[bestI][bestJ])
                        bestJ = i;
                }

                lightmapOrder[assigned++] = bestJ;
                lightmapVerts[bestJ] = 1;
            }
        } else {
            /* 0x0050aedb..0x0050aeeb: the scan is bounded by the lightmap
             * count; finding no free lightmap assigns nothing. */
            for (i = 0; i < numLightmaps; i++) {
                if (!lightmapVerts[i]) {
                    lightmapOrder[assigned++] = i;
                    lightmapVerts[i] = 1;
                    break;
                }
            }
        }

        atlasDimensions[atlasCount][0] = width;
        atlasDimensions[atlasCount][1] = height;
        atlasCount++;
    }

    ri.Printf(R_PRINT_ALL, "%i merged lightmaps from %i original lightmaps\n", atlasCount, numLightmaps);
    return numLightmaps;
}
#endif

#if !defined(RENDERER_LIGHTMAP_C_PIECE) || RENDERER_LIGHTMAP_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0050af80..0x0050b260.
 * Name and three-argument source signature: exact same-module Mac symbol
 * R_LoadLightmaps. Windows inlines the source-level R_CreateImage call, while
 * Mac retains it; the generated atlas dimensions, placement records, flags,
 * and image order agree between both builds. */
void R_LoadLightmaps(
    const lump_t *lightmapLump,
    const lump_t *surfaceLump,
    renderer_lightmap_placement_t placements[R_MAX_LIGHTMAPS])
{
    const uint8_t *buf;
    int32_t len;
    int32_t atlasDimensions[R_MAX_LIGHTMAPS][2];
    int32_t lightmapOrder[R_MAX_LIGHTMAPS];
    int32_t numLightmaps;
    int32_t bufferSize;
    uint8_t *image;
    int32_t k;
    int16_t i;
    int16_t j;
    int32_t lightmapNum;
    int32_t imageWidth;
    int32_t imageHeight;
    int32_t lightmapIndex;
    int32_t x;
    int32_t y;

    /* 0x0050af86..0x0050af92: the length is read before the offset. */
    len = lightmapLump->filelen;
    buf = fileBase + lightmapLump->fileofs;

    R_SyncRenderThread();

    /* 0x0050afd3..0x0050afde clears only the atlas dimensions; the order
     * table is filled by R_BuildLightmapMergability. */
    memset(atlasDimensions, 0, sizeof(atlasDimensions));
    numLightmaps = R_BuildLightmapMergability(surfaceLump, atlasDimensions, lightmapOrder);
    if (len && numLightmaps * (R_LIGHTMAP_SIZE * R_LIGHTMAP_SIZE * R_LIGHTMAP_SOURCE_COMPONENTS) != len)
        ri.Error(ERR_DROP, "\x15R_LoadLightmaps: incorrect lightmap lump size");

    if (r_fullbright->integer)
        len = 0;

    bufferSize = atlasDimensions[0][0] * atlasDimensions[0][1] *
                 (R_LIGHTMAP_SIZE * R_LIGHTMAP_SIZE * R_LIGHTMAP_DESTINATION_COMPONENTS);
    image = ri.Hunk_AllocateTempMemory(bufferSize);

    /* 0x0050b061..0x0050b07b rereads tr.identityLightByte for every byte
     * store. */
    if (!len) {
        for (k = 0; k < bufferSize; k += R_LIGHTMAP_DESTINATION_COMPONENTS) {
            image[k + 0] = tr.identityLightByte;
            image[k + 1] = tr.identityLightByte;
            image[k + 2] = tr.identityLightByte;
            image[k + 3] = 255;
        }
    }

    for (i = 0, lightmapNum = 0; lightmapNum < numLightmaps; i++) {
        imageWidth = atlasDimensions[i][0] * R_LIGHTMAP_SIZE;
        imageHeight = atlasDimensions[i][1] * R_LIGHTMAP_SIZE;

        /* 0x0050b0b1..0x0050b0ea: the tile count, width copy and both
         * reciprocals are hoisted out of the tile loop; the offsets reuse
         * the reciprocals still on the x87 stack. */
        for (j = 0; j < atlasDimensions[i][0] * atlasDimensions[i][1]; j++) {
            lightmapIndex = lightmapOrder[lightmapNum + j];
            x = j % atlasDimensions[i][0];
            y = j / atlasDimensions[i][0];
            if (len) {
                R_CopyLightmap(image, buf + lightmapIndex * (R_LIGHTMAP_SIZE * R_LIGHTMAP_SIZE * R_LIGHTMAP_SOURCE_COMPONENTS),
                               x * R_LIGHTMAP_SIZE, y * R_LIGHTMAP_SIZE, imageWidth);
            }
            placements[lightmapIndex].sScale = 1.0f / atlasDimensions[i][0];
            placements[lightmapIndex].tScale = 1.0f / atlasDimensions[i][1];
            placements[lightmapIndex].atlasIndex = i;
            placements[lightmapIndex].sOffset = x * placements[lightmapIndex].sScale;
            placements[lightmapIndex].tOffset = y * placements[lightmapIndex].tScale;
        }

        tr.lightmaps[i] = R_CreateImage(
            va("*lightmap%d", i), image,
            imageWidth, imageHeight, GL_RGBA,
            IMAGE_FLAG_LIGHTMAP | IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T,
            R_IMAGE_TRACK_LIGHTMAP, NULL);
        lightmapNum += atlasDimensions[i][0] * atlasDimensions[i][1];
    }

    tr.lightmapCount = i;
    ri.Hunk_FreeTempMemory(image);
}

/* Source: CoDUOMP.exe 0x0050b270..0x0050b2c7.
 * Name and three-argument order: exact same-module Mac symbol
 * ShaderForShaderNum. The retained Windows body tests shaderNum as a 16-bit
 * register (0x0050b270) and sign-extends a 16-bit lightmapIndex slot. */
shader_t *ShaderForShaderNum(int16_t shaderNum, int16_t lightmapIndex,
                             int32_t shaderUsage)
{
    shader_t *shader;
    dshader_t *dsh;

    if (shaderNum < 0 || shaderNum >= s_worldData.numShaders) {
        ri.Error(ERR_DROP, "\x15ShaderForShaderNum: bad num %i",
                 shaderNum);
    }

    dsh = &s_worldData.shaders[shaderNum];
    shader = R_FindShader(dsh->shader, lightmapIndex, qtrue, shaderUsage);
    if ((shader->flags & SHADER_FLAG_DEFAULTED) != 0)
        return tr.defaultShader;
    return shader;
}
#endif
