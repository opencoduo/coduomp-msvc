#ifndef BACKEND_GEOMETRY_C_DECLS
#define BACKEND_GEOMETRY_C_DECLS
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "renderer_cvars.h"

#include <string.h>

/* These counts reproduce the coordinate entries explicitly initialized before
 * the original multitexture-setup calls: base plus lightmap for optimized
 * world surfaces, and base only for cached static models. They do not imply a
 * matching bound inside either setup routine. */
enum {
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    R_WORLD_BASE_TEXCOORD_COUNT = 2,
    R_CACHED_MODEL_BASE_TEXCOORD_COUNT = 1
};
#endif /* BACKEND_GEOMETRY_C_DECLS */

#if !defined(BACKEND_GEOMETRY_C_PIECE) || BACKEND_GEOMETRY_C_PIECE == 1
/* Mac calls RB_SetupStage/RB_SetupStageATI at both stage sites of every RB_EndSurface_*
 * function; retail inlines both (0x004eb260/0x004eb280 have no caller). */
/* Source: CoDUOMP.exe 0x004ed190..0x004ed4d4.
 *
 * Name: same-module Mac symbol RB_EndSurface_OptimizedGeneric, assigned by
 * the shader-owned 32-byte world-vertex stream and original selector.
 *
 * Optimized world vertices use the CPU-address member of the shader's
 * optimized storage union. The first two texture-coordinate pointers select
 * the base and lightmap pairs in the 32-byte interleaved vertex. */
void RB_EndSurface_OptimizedGeneric(void)
{
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    int32_t stageIndex;

    if (r_lightmap->integer != 0) {
        if (glState.texEnv[glState.currenttmu] != GL_REPLACE) {
            glState.texEnv[glState.currenttmu] = GL_REPLACE;
            qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        }
    } else {
        GL_TexEnv(tess.shader->stages[0]->bundle[1].textureEnvMode);
    }

    if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
        qglEnableClientState(GL_COLOR_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
    }
    if ((glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) != 0) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    qglColorPointer(4, GL_UNSIGNED_BYTE, sizeof(renderer_world_interleaved_vertex_t), ((renderer_world_interleaved_vertex_t *)tess.shader->optimizedVertexStorage.address)->color);
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_world_interleaved_vertex_t), ((renderer_world_interleaved_vertex_t *)tess.shader->optimizedVertexStorage.address)->position);

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    /* Retail 0x004edcd1 rereads the shader's vertex storage after the fog
     * and cull calls and records only the base and lightmap slots. */
    baseTexCoords[0] = ((renderer_world_interleaved_vertex_t *)tess.shader->optimizedVertexStorage.address)->texCoord;
    baseTexCoords[1] = ((renderer_world_interleaved_vertex_t *)tess.shader->optimizedVertexStorage.address)->lightmapCoord;

    for (stageIndex = 0;
         stageIndex < tess.activeStageCount;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_world_interleaved_vertex_t));
        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
    }

    if (r_showtris->integer != 0) {
        shaderStage_t *showTrisStage;

        if ((r_showtris->integer & 1) != 0)
            qglDepthRange(0.0, 0.10000000149011612);

        GL_Cull(tr.showTrisShader->cullType);
        showTrisStage = tr.showTrisShader->stages[0];
        RB_SetupStage(showTrisStage, baseTexCoords, sizeof(renderer_world_interleaved_vertex_t));

        if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) != 0) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }

        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(tess.renderedIndexCount);
        } else {
            qglColor3f(0.0f, tr.identityLight, 0.0f);
        }

        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
}

/* Source: CoDUOMP.exe 0x004ed4e0..0x004ed862.
 *
 * Name: same-module Mac symbol RB_EndSurface_OptimizedARB, assigned by the
 * shader-owned 32-byte world-vertex stream and original selector.
 *
 * This is the VBO counterpart of the generic optimized path. All vertex-array
 * pointers are byte offsets into the shader-owned GL_ARRAY_BUFFER_ARB. */
void RB_EndSurface_OptimizedARB(void)
{
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    int32_t stageIndex;

    if (r_logFile->integer != 0) {
        GLimp_LogComment(
            va("--- RB_SurfaceOptimizedARB( %s ) ---\n",
               tess.shader->name));
    }

    if (r_lightmap->integer != 0) {
        if (glState.texEnv[glState.currenttmu] != GL_REPLACE) {
            glState.texEnv[glState.currenttmu] = GL_REPLACE;
            qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        }
    } else {
        GL_TexEnv(tess.shader->stages[0]->bundle[1].textureEnvMode);
    }

    qglBindBufferARB(GL_ARRAY_BUFFER_ARB,
                     tess.shader->optimizedVertexStorage.glBuffer);

    if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
        qglEnableClientState(GL_COLOR_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
    }
    if ((glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) != 0) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    qglColorPointer(
        4, GL_UNSIGNED_BYTE,
        (int32_t)sizeof(renderer_world_interleaved_vertex_t),
        (const void *)(uintptr_t)
            offsetof(renderer_world_interleaved_vertex_t, color));
    qglVertexPointer(
        3, GL_FLOAT,
        (int32_t)sizeof(renderer_world_interleaved_vertex_t),
        (const void *)(uintptr_t)
            offsetof(renderer_world_interleaved_vertex_t, position));

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    /* Retail 0x004ed607 stores only the base and lightmap VBO offsets. */
    baseTexCoords[0] = NULL;
    baseTexCoords[1] = (const void *)offsetof(renderer_world_interleaved_vertex_t, lightmapCoord);

    for (stageIndex = 0;
         stageIndex < tess.activeStageCount;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SetupStage(stage, baseTexCoords, (int32_t)sizeof(renderer_world_interleaved_vertex_t));
        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
    }

    if (r_showtris->integer != 0) {
        shaderStage_t *showTrisStage;

        if ((r_showtris->integer & 1) != 0)
            qglDepthRange(0.0, 0.10000000149011612);

        GL_Cull(tr.showTrisShader->cullType);
        showTrisStage = tr.showTrisShader->stages[0];
        RB_SetupStage(showTrisStage, baseTexCoords, (int32_t)sizeof(renderer_world_interleaved_vertex_t));

        if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) != 0) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }

        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(tess.renderedIndexCount);
        } else {
            qglColor3f(0.0f, tr.identityLight, 0.0f);
        }

        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
        qglDepthRange(0.0, 1.0);
    }

    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    GLimp_LogComment("----------\n");
}

/* Source: CoDUOMP.exe 0x004ed870..0x004edbab.
 *
 * Name: same-module Mac symbol RB_EndSurface_OptimizedATI, assigned by the
 * shader-owned 32-byte world-vertex stream and original selector.
 *
 * ATI vertex-array objects identify their storage with an object-buffer name
 * plus a 32-bit byte offset; no host pointer is narrowed at this boundary. */
void RB_EndSurface_OptimizedATI(void)
{
    const uint32_t objectBuffer =
        tess.shader->optimizedVertexStorage.atiObjectBuffer;
    const uint32_t vertexOffset =
        (uint32_t)tess.shader->optimizedVertexStorageOffset;
    uint32_t texCoordOffsets[R_MAX_TEXTURE_UNITS];
    int32_t stageIndex;

    if (r_lightmap->integer != 0) {
        if (glState.texEnv[glState.currenttmu] != GL_REPLACE) {
            glState.texEnv[glState.currenttmu] = GL_REPLACE;
            qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        }
    } else {
        GL_TexEnv(tess.shader->stages[0]->bundle[1].textureEnvMode);
    }

    if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
        qglEnableClientState(GL_COLOR_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
    }
    if ((glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) != 0) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    qglArrayObjectATI(
        GL_COLOR_ARRAY, 4, GL_UNSIGNED_BYTE,
        (int32_t)sizeof(renderer_world_interleaved_vertex_t),
        objectBuffer,
        vertexOffset +
            (uint32_t)offsetof(renderer_world_interleaved_vertex_t,
                               color));
    qglArrayObjectATI(
        GL_VERTEX_ARRAY, 3, GL_FLOAT,
        (int32_t)sizeof(renderer_world_interleaved_vertex_t),
        objectBuffer,
        vertexOffset +
            (uint32_t)offsetof(renderer_world_interleaved_vertex_t,
                               position));

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    /* Retail 0x004ed95f stores only the base and lightmap offsets. */
    texCoordOffsets[0] = vertexOffset;
    texCoordOffsets[1] = vertexOffset + offsetof(renderer_world_interleaved_vertex_t, lightmapCoord);

    for (stageIndex = 0;
         stageIndex < tess.activeStageCount;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SetupStageATI(stage, objectBuffer, texCoordOffsets, (int32_t)sizeof(renderer_world_interleaved_vertex_t));
        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
    }

    if (r_showtris->integer != 0) {
        shaderStage_t *showTrisStage;

        if ((r_showtris->integer & 1) != 0)
            qglDepthRange(0.0, 0.10000000149011612);

        GL_Cull(tr.showTrisShader->cullType);
        showTrisStage = tr.showTrisShader->stages[0];
        RB_SetupStageATI(showTrisStage, objectBuffer, texCoordOffsets, (int32_t)sizeof(renderer_world_interleaved_vertex_t));

        if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) != 0) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }

        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(tess.renderedIndexCount);
        } else {
            qglColor3f(0.0f, tr.identityLight, 0.0f);
        }

        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
}

/* Source: CoDUOMP.exe 0x004edbb0..0x004edf35.
 *
 * Name: same-module Mac symbol RB_EndSurface_OptimizedNV, assigned by the
 * shader-owned 32-byte world-vertex stream and original selector.
 *
 * The NV vertex-array-range backend exposes optimized vertex memory as a native
 * CPU address, so its array setup matches the generic pointer path. */
void RB_EndSurface_OptimizedNV(void)
{
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    int32_t stageIndex;

    if (r_logFile->integer != 0) {
        GLimp_LogComment(
            va("--- RB_SurfaceOptimizedNV( %s ) ---\n",
               tess.shader->name));
    }

    if (r_lightmap->integer != 0) {
        if (glState.texEnv[glState.currenttmu] != GL_REPLACE) {
            glState.texEnv[glState.currenttmu] = GL_REPLACE;
            qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        }
    } else {
        GL_TexEnv(tess.shader->stages[0]->bundle[1].textureEnvMode);
    }

    if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
        qglEnableClientState(GL_COLOR_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
    }
    if ((glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) != 0) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    qglColorPointer(4, GL_UNSIGNED_BYTE, sizeof(renderer_world_interleaved_vertex_t), ((renderer_world_interleaved_vertex_t *)tess.shader->optimizedVertexStorage.address)->color);
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_world_interleaved_vertex_t), ((renderer_world_interleaved_vertex_t *)tess.shader->optimizedVertexStorage.address)->position);

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    /* Retail 0x004edcd1 rereads the shader's vertex storage after the fog
     * and cull calls and records only the base and lightmap slots. */
    baseTexCoords[0] = ((renderer_world_interleaved_vertex_t *)tess.shader->optimizedVertexStorage.address)->texCoord;
    baseTexCoords[1] = ((renderer_world_interleaved_vertex_t *)tess.shader->optimizedVertexStorage.address)->lightmapCoord;

    for (stageIndex = 0;
         stageIndex < tess.activeStageCount;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_world_interleaved_vertex_t));
        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
    }

    if (r_showtris->integer != 0) {
        shaderStage_t *showTrisStage;

        if ((r_showtris->integer & 1) != 0)
            qglDepthRange(0.0, 0.10000000149011612);

        GL_Cull(tr.showTrisShader->cullType);
        showTrisStage = tr.showTrisShader->stages[0];
        RB_SetupStage(showTrisStage, baseTexCoords, sizeof(renderer_world_interleaved_vertex_t));

        if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) != 0) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }

        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(tess.renderedIndexCount);
        } else {
            qglColor3f(0.0f, tr.identityLight, 0.0f);
        }

        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
}

/* Source: CoDUOMP.exe 0x004edf40..0x004ee223.
 *
 * Name: same-module Mac symbol RB_EndSurface_CachedStaticModelGeneric,
 * assigned by the shared 24-byte cache stream and original selector.
 *
 * Cached static-model batches address the shared cache stream directly.
 * That stream has one texture-coordinate pair and a 24-byte vertex stride. */
void RB_EndSurface_CachedStaticModelGeneric(void)
{
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    int32_t stageIndex;

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
        qglEnableClientState(GL_COLOR_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
    }
    if ((glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) != 0) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    /* Retail 0x004edf98 rereads the cached storage address for each pointer
     * and records only the base texture-coordinate slot that
     * R_CACHED_MODEL_BASE_TEXCOORD_COUNT names. */
    qglColorPointer(4, GL_UNSIGNED_BYTE, sizeof(renderer_cached_static_model_vertex_t), ((renderer_cached_static_model_vertex_t *)tr.cachedStaticModelStorage.address)->color);
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_cached_static_model_vertex_t), ((renderer_cached_static_model_vertex_t *)tr.cachedStaticModelStorage.address)->position);
    baseTexCoords[0] = ((renderer_cached_static_model_vertex_t *)tr.cachedStaticModelStorage.address)->texCoord;

    for (stageIndex = 0;
         stageIndex < tess.activeStageCount;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_cached_static_model_vertex_t));
        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
    }

    if (r_showtris->integer != 0) {
        shaderStage_t *showTrisStage;

        if ((r_showtris->integer & 1) != 0)
            qglDepthRange(0.0, 0.10000000149011612);

        GL_Cull(tr.showTrisShader->cullType);
        showTrisStage = tr.showTrisShader->stages[0];
        RB_SetupStage(showTrisStage, baseTexCoords, sizeof(renderer_cached_static_model_vertex_t));

        if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) != 0) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }

        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(tess.renderedIndexCount);
        } else {
            qglColor3f(tr.identityLight * 0.5f,
                       tr.identityLight, tr.identityLight);
        }

        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
}

/* Source: CoDUOMP.exe 0x004ee230..0x004ee521.
 *
 * Name: same-module Mac symbol RB_EndSurface_CachedStaticModelARB, assigned
 * by the shared 24-byte cache stream and original selector.
 *
 * The shared 24-byte static-model cache stream resides in an ARB vertex
 * buffer for this backend, so each array argument is a byte offset. */
void RB_EndSurface_CachedStaticModelARB(void)
{
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    int32_t stageIndex;

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    qglBindBufferARB(GL_ARRAY_BUFFER_ARB,
                     tr.cachedStaticModelStorage.glBuffer);

    if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
        qglEnableClientState(GL_COLOR_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
    }
    if ((glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) != 0) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    qglColorPointer(
        4, GL_UNSIGNED_BYTE,
        (int32_t)sizeof(renderer_cached_static_model_vertex_t),
        (const void *)(uintptr_t)
            offsetof(renderer_cached_static_model_vertex_t, color));
    qglVertexPointer(
        3, GL_FLOAT,
        (int32_t)sizeof(renderer_cached_static_model_vertex_t),
        (const void *)(uintptr_t)
            offsetof(renderer_cached_static_model_vertex_t, position));
    /* Retail 0x004ee2c5 stores only the base slot (a zero VBO offset). */
    baseTexCoords[0] = NULL;

    for (stageIndex = 0;
         stageIndex < tess.activeStageCount;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SetupStage(stage, baseTexCoords, (int32_t)sizeof(renderer_cached_static_model_vertex_t));
        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
    }

    if (r_showtris->integer != 0) {
        shaderStage_t *showTrisStage;

        if ((r_showtris->integer & 1) != 0)
            qglDepthRange(0.0, 0.10000000149011612);

        GL_Cull(tr.showTrisShader->cullType);
        showTrisStage = tr.showTrisShader->stages[0];
        RB_SetupStage(showTrisStage, baseTexCoords, (int32_t)sizeof(renderer_cached_static_model_vertex_t));

        if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) != 0) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }

        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(tess.renderedIndexCount);
        } else {
            qglColor3f(tr.identityLight * 0.5f,
                       tr.identityLight, tr.identityLight);
        }

        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
        qglDepthRange(0.0, 1.0);
    }

    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    GLimp_LogComment("----------\n");
}

/* Source: CoDUOMP.exe 0x004ee530..0x004ee7d8.
 *
 * Name: same-module Mac symbol RB_EndSurface_CachedStaticModelATI, assigned
 * by the shared 24-byte cache stream and original selector.
 *
 * The ATI path preserves two original differences in its show-triangle
 * replay: it neither changes culling nor disables the color array there. */
void RB_EndSurface_CachedStaticModelATI(void)
{
    const uint32_t objectBuffer =
        tr.cachedStaticModelStorage.atiObjectBuffer;
    const uint32_t vertexOffset =
        (uint32_t)tr.cachedStaticModelStorageOffset;
    uint32_t texCoordOffsets[R_MAX_TEXTURE_UNITS];
    int32_t stageIndex;

    if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
        qglEnableClientState(GL_COLOR_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
    }
    if ((glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) != 0) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    qglArrayObjectATI(
        GL_COLOR_ARRAY, 4, GL_UNSIGNED_BYTE,
        (int32_t)sizeof(renderer_cached_static_model_vertex_t),
        objectBuffer,
        vertexOffset +
            (uint32_t)offsetof(renderer_cached_static_model_vertex_t,
                               color));
    qglArrayObjectATI(
        GL_VERTEX_ARRAY, 3, GL_FLOAT,
        (int32_t)sizeof(renderer_cached_static_model_vertex_t),
        objectBuffer,
        vertexOffset +
            (uint32_t)offsetof(renderer_cached_static_model_vertex_t,
                               position));

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    /* Retail 0x004ee5cd stores only the base slot. */
    texCoordOffsets[0] = vertexOffset;

    for (stageIndex = 0;
         stageIndex < tess.activeStageCount;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SetupStageATI(stage, objectBuffer, texCoordOffsets, (int32_t)sizeof(renderer_cached_static_model_vertex_t));
        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
    }

    if (r_showtris->integer != 0) {
        shaderStage_t *showTrisStage;

        if ((r_showtris->integer & 1) != 0)
            qglDepthRange(0.0, 0.10000000149011612);

        showTrisStage =
            tr.showTrisShader->stages[0];
        RB_SetupStageATI(showTrisStage, objectBuffer, texCoordOffsets, (int32_t)sizeof(renderer_cached_static_model_vertex_t));

        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(tess.renderedIndexCount);
        } else {
            qglColor3f(tr.identityLight * 0.5f,
                       tr.identityLight, tr.identityLight);
        }

        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
        qglDepthRange(0.0, 1.0);
    }
}

/* Source: CoDUOMP.exe 0x004ee7e0..0x004eeac3.
 *
 * Name: same-module Mac symbol RB_EndSurface_CachedStaticModelNV, assigned
 * by the shared 24-byte cache stream and original selector.
 *
 * NV vertex-array-range storage remains directly CPU-addressable, so this
 * path consumes the shared cache stream through its native address member. */
void RB_EndSurface_CachedStaticModelNV(void)
{
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    int32_t stageIndex;

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
        qglEnableClientState(GL_COLOR_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
    }
    if ((glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) != 0) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    /* Retail 0x004edf98 rereads the cached storage address for each pointer
     * and records only the base texture-coordinate slot that
     * R_CACHED_MODEL_BASE_TEXCOORD_COUNT names. */
    qglColorPointer(4, GL_UNSIGNED_BYTE, sizeof(renderer_cached_static_model_vertex_t), ((renderer_cached_static_model_vertex_t *)tr.cachedStaticModelStorage.address)->color);
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_cached_static_model_vertex_t), ((renderer_cached_static_model_vertex_t *)tr.cachedStaticModelStorage.address)->position);
    baseTexCoords[0] = ((renderer_cached_static_model_vertex_t *)tr.cachedStaticModelStorage.address)->texCoord;

    for (stageIndex = 0;
         stageIndex < tess.activeStageCount;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_cached_static_model_vertex_t));
        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
    }

    if (r_showtris->integer != 0) {
        shaderStage_t *showTrisStage;

        if ((r_showtris->integer & 1) != 0)
            qglDepthRange(0.0, 0.10000000149011612);

        GL_Cull(tr.showTrisShader->cullType);
        showTrisStage = tr.showTrisShader->stages[0];
        RB_SetupStage(showTrisStage, baseTexCoords, sizeof(renderer_cached_static_model_vertex_t));

        if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) != 0) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }

        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(tess.renderedIndexCount);
        } else {
            qglColor3f(tr.identityLight * 0.5f,
                       tr.identityLight, tr.identityLight);
        }

        GL_DrawRangeElements(
            GL_TRIANGLES, (uint32_t)tess.optimizedFirstVertex,
            (uint32_t)tess.optimizedVertexEnd, tess.renderedIndexCount,
            GL_UNSIGNED_SHORT, tess.optimizedIndexes);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
}

/* Source: CoDUOMP.exe 0x004eead0..0x004eeb61.
 * Evidence: the inline
 * jump/selector tables at 0x004eeb64..0x004eeb98.
 * Name and eight source-level callees: same-module Mac symbols.
 *
 * Values 16..24 intentionally take the default arm. The Windows selector
 * table maps only the four cached-static-model and four optimized backends
 * below, then folds their separately accumulated counts into the ordinary
 * backend totals. */
void RB_EndSurface_Optimized(void)
{
    /* Retail case blocks (0x004eeaf7..0x004eeb28) follow this order. */
    switch (tess.shader->optimizedBackend) {
    case SHADER_BACKEND_OPTIMIZED_GENERIC:
        RB_EndSurface_OptimizedGeneric();
        break;
    case SHADER_BACKEND_OPTIMIZED_ARB:
        RB_EndSurface_OptimizedARB();
        break;
    case SHADER_BACKEND_OPTIMIZED_ATI:
        RB_EndSurface_OptimizedATI();
        break;
    case SHADER_BACKEND_OPTIMIZED_NV:
        RB_EndSurface_OptimizedNV();
        break;
    case SHADER_BACKEND_CACHED_STATIC_MODEL_GENERIC:
        RB_EndSurface_CachedStaticModelGeneric();
        break;
    case SHADER_BACKEND_CACHED_STATIC_MODEL_ARB:
        RB_EndSurface_CachedStaticModelARB();
        break;
    case SHADER_BACKEND_CACHED_STATIC_MODEL_ATI:
        RB_EndSurface_CachedStaticModelATI();
        break;
    case SHADER_BACKEND_CACHED_STATIC_MODEL_NV:
        RB_EndSurface_CachedStaticModelNV();
        break;
    default:
        break;
    }

    backEnd.pc.indexCount += tess.renderedIndexCount;
    backEnd.pc.vertexCount += tess.renderedVertexCount;
    tess.renderedIndexCount = 0;
    tess.renderedVertexCount = 0;
}

/* Source: CoDUOMP.exe 0x004eeba0..0x004eed81.
 *
 * Name: exact same-module Mac symbol RB_EndSurface.
 *
 * The two last-array probes are intentional overflow sentinels. Normal
 * overflow checks prevent live geometry from reaching either location, so a
 * nonzero value proves that an earlier producer overran the tessellation
 * batch. The Windows build inlines the final GLimp_LogComment null-file gate;
 * the maintained source restores that helper boundary. */
void RB_EndSurface(void)
{
    qboolean optimizedSurfaceEnded = qfalse;

    if (tess.renderedIndexCount != 0) {
        RB_EndSurface_Optimized();
        optimizedSurfaceEnded = qtrue;
    }

    if (tess.indexCount == 0)
        return;

    if (tess.indexes[R_MAX_TESS_INDEXES - 1] != 0) {
        ri.Error(ERR_DROP,
                 "\x15RB_EndSurface() - SHADER_MAX_INDEXES hit");
    }
    if (tess.xyz[(R_MAX_TESS_VERTICES - 1) *
                 tess.vertexComponentCount] != 0.0f) {
        ri.Error(ERR_DROP,
                 "\x15RB_EndSurface() - SHADER_MAX_VERTEXES hit");
    }

    if (tess.shader == tr.stencilShadowShader) {
        RB_ShadowTessEnd();
        tess.indexCount = 0;
        return;
    }

    if (r_debugSort->integer != 0 &&
        (float)r_debugSort->integer < tess.shader->sort) {
        tess.indexCount = 0;
        return;
    }

    if (skyboxportal != 0) {
        if ((backEnd.refdef.rdflags & RDF_SKYBOX_PORTAL) == 0) {
            if (tess.stageIterator == RB_StageIteratorSky) {
                tess.indexCount = 0;
                return;
            }
        } else if (drawskyboxportal == qfalse &&
                   tess.stageIterator != RB_StageIteratorSky) {
            tess.indexCount = 0;
            return;
        }
    }

    ++backEnd.pc.shaderCount;
    if (tess.activeStageCount != 0) {
        backEnd.pc.vertexCount += tess.vertexCount;
        backEnd.pc.indexCount += tess.indexCount;
    }

    tess.stageIterator(optimizedSurfaceEnded);

    if (r_showtris->integer != 0 && tess.indexCount != 0)
        DrawTris(&tess);

    if (r_shownormals->string[0] != '\0') {
        /* Retail calls the CRT _stricmp here (0x004eecfa, 0x004eed21). */
        if (!stricmp(r_shownormals->string, "white")) {
            DrawNormals(&tess);
        } else if (!stricmp(r_shownormals->string, "color")) {
            DrawColoredNormals(&tess);
        } else {
            Cvar_Set("r_shownormals", "");
            Com_Printf("Proper Usage: r_shownormals white | color\n");
        }
    }

    tess.indexCount = 0;
    GLimp_LogComment("----------\n");
}
#endif

#if !defined(BACKEND_GEOMETRY_C_PIECE) || BACKEND_GEOMETRY_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004f0c40..0x004f0ccd.
 *
 * Name: exact same-module Mac symbol RB_CheckOverflow.
 *
 * A batch that cannot accept the requested geometry is submitted and then
 * restarted with the same shader, vertex layout, and entity. The strict
 * single-request checks intentionally permit an exact-capacity request: the
 * next RB_EndSurface sentinel check is the original guard against a producer
 * actually writing the reserved last element. Retail calls it from twelve
 * producers, including the constant-argument 2D quads (0x004bf9d8), and
 * LTCG inlines it into DoLine, DoRailDiscs, RB_AddQuadStampExt and
 * RB_AddQuadStampExtFade (0x004f230b, 0x004f3019, 0x004f1127, 0x004f0d36).
 * The RB_CHECKOVERFLOW call in RB_AddQuadStampExt is LTCG's first path into
 * the backend call cycle (RB_EndSurface, the sky iterator, R_FindShader,
 * RB_ExecuteRenderCommands); the 2D quads are therefore compiled before this
 * body, call it with stack arguments and do not inline it. */
void RB_CheckOverflow(int32_t vertexCount, int32_t indexCount)
{
    if (tess.vertexCount + vertexCount < R_MAX_TESS_VERTICES &&
        tess.indexCount + indexCount < R_MAX_TESS_INDEXES) {
        return;
    }

    RB_EndSurface();

    if (vertexCount > R_MAX_TESS_VERTICES) {
        ri.Error(ERR_DROP,
                 "\x15RB_CheckOverflow: verts > MAX (%d > %d)",
                 vertexCount, R_MAX_TESS_VERTICES);
    }
    if (indexCount > R_MAX_TESS_INDEXES) {
        ri.Error(ERR_DROP,
                 "\x15RB_CheckOverflow: indices > MAX (%d > %d)",
                 indexCount, R_MAX_TESS_INDEXES);
    }

    backEnd.currentEntity = tess.entity;
    RB_BeginSurface(tess.shader, tess.vertexComponentCount);
}

/* Source: CoDUOMP.exe 0x004f0cd0..0x004f0cf7.
 * Name: exact same-module Mac symbol RB_CheckOverflow_Optimized. MSVC also
 * inlines this body into RB_SurfaceOptimized at 0x004f391d..0x004f3940. */
void RB_CheckOverflow_Optimized(void)
{
    RB_EndSurface();
    backEnd.currentEntity = tess.entity;
    RB_BeginSurface(tess.shader, tess.vertexComponentCount);
}

/* Source: CoDUOMP.exe 0x004f0d00..0x004f10e4.
 *
 * Exact source name unresolved: the role-proven provisional name describes
 * the five-vertex quad fan, whose supplied center color fades to zero alpha
 * at all four corners. The PE contains no call, branch, relocation, or table
 * reference to this emitted body, and the Mac symbol set has no counterpart;
 * it is retained because the instructions form complete renderer logic rather
 * than linker fill.
 *
 * The Windows optimizer passes origin, left, and up in ESI, EBX, and EDI. The
 * five ordinary stack arguments match RB_AddQuadStampExt. */
void RB_AddQuadStampExtFade(const vec3_t origin, const vec3_t left,
                            const vec3_t up, const uint8_t color[4],
                            float s1, float t1, float s2, float t2)
{
    /* Texture coordinates go through a tess pointer: a field-indexed
     * tess.texCoords[0][v + k] store would share c2's alias class with the
     * stageNormals/vertexColors store at the same field offset and reorder
     * the integer normal-z stores (retail 0x004f0f48..0x004f0f70). */
    shaderCommands_t *input = &tess;
    vec3_t normal;
    int32_t ndx;
    uint16_t vertex;
    float *xyz;
    uint8_t fadeColor[4];

    RB_CHECKOVERFLOW(5, 12);

    /* Retail 0x004f0d60 forms the word vertex base and the xyz cursor
     * before the index stores. */
    ndx = tess.vertexCount;
    vertex = ndx;
    xyz = &tess.xyz[vertex * tess.vertexComponentCount];

    /* four triangles fanned around the center vertex */
    tess.indexes[tess.indexCount] = ndx;
    tess.indexes[tess.indexCount + 1] = ndx + 1;
    tess.indexes[tess.indexCount + 2] = ndx + 4;

    tess.indexes[tess.indexCount + 3] = ndx + 1;
    tess.indexes[tess.indexCount + 4] = ndx + 2;
    tess.indexes[tess.indexCount + 5] = ndx + 4;

    tess.indexes[tess.indexCount + 6] = ndx + 2;
    tess.indexes[tess.indexCount + 7] = ndx + 3;
    tess.indexes[tess.indexCount + 8] = ndx + 4;

    tess.indexes[tess.indexCount + 9] = ndx + 3;
    tess.indexes[tess.indexCount + 10] = ndx;
    tess.indexes[tess.indexCount + 11] = ndx + 4;

    *xyz++ = left[0] + up[0] + origin[0];
    *xyz++ = origin[1] + up[1] + left[1];
    *xyz++ = origin[2] + up[2] + left[2];

    *xyz++ = origin[0] - left[0] + up[0];
    *xyz++ = origin[1] - left[1] + up[1];
    *xyz++ = origin[2] - left[2] + up[2];

    *xyz++ = origin[0] - left[0] - up[0];
    *xyz++ = origin[1] - left[1] - up[1];
    *xyz++ = origin[2] - left[2] - up[2];

    *xyz++ = left[0] + origin[0] - up[0];
    *xyz++ = origin[1] + left[1] - up[1];
    *xyz++ = origin[2] + left[2] - up[2];

    *xyz++ = origin[0];
    *xyz++ = origin[1];
    *xyz = origin[2];

    /* constant normal all the way around */
    normal[0] = -backEnd.viewParms.orientation.axis[0][0];
    normal[1] = -backEnd.viewParms.orientation.axis[0][1];
    normal[2] = -backEnd.viewParms.orientation.axis[0][2];

    tess.stageNormals[vertex][0] = tess.stageNormals[vertex + 1][0] = tess.stageNormals[vertex + 2][0] = tess.stageNormals[vertex + 3][0] = tess.stageNormals[vertex + 4][0] = normal[0];
    tess.stageNormals[vertex][1] = tess.stageNormals[vertex + 1][1] = tess.stageNormals[vertex + 2][1] = tess.stageNormals[vertex + 3][1] = tess.stageNormals[vertex + 4][1] = normal[1];
    tess.stageNormals[vertex][2] = tess.stageNormals[vertex + 1][2] = tess.stageNormals[vertex + 2][2] = tess.stageNormals[vertex + 3][2] = tess.stageNormals[vertex + 4][2] = normal[2];

    /* standard square texture coordinates */
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex][0] = s1;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex][1] = t1;

    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 1][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 1][0] = s2;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 1][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 1][1] = t1;

    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 2][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 2][0] = s2;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 2][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 2][1] = t2;

    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 3][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 3][0] = s1;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 3][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 3][1] = t2;

    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 4][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 4][0] = (s1 + s2) * 0.5f;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 4][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 4][1] = (t1 + t2) * 0.5f;

    /* full color at the center, zero alpha at the corners */
    tess.vertexColors[vertex + 4] = *(const uint32_t *)color;
    *(uint32_t *)fadeColor = *(const uint32_t *)color;
    fadeColor[3] = 0;
    tess.vertexColors[vertex] = tess.vertexColors[vertex + 1] = tess.vertexColors[vertex + 2] = tess.vertexColors[vertex + 3] = *(uint32_t *)fadeColor;

    tess.vertexCount += 5;
    tess.indexCount += 12;
}

/* Source: CoDUOMP.exe 0x004f10f0..0x004f13d8.
 *
 * Name: exact same-module Mac symbol RB_AddQuadStampExt.
 *
 * Q3 shape: RB_CHECKOVERFLOW's test followed by the inlined RB_CheckOverflow
 * (0x004f1104..0x004f1125 repeats the test). Retail writes the four
 * positions as twelve consecutive floats from &tess.xyz[ndx *
 * tess.vertexComponentCount] (0x004f11c4..0x004f1269, one walking pointer),
 * not one vertexComponentCount stride per corner. Normals, texture
 * coordinates and colors use the zero-extended low half of the vertex base
 * (0x004f127c). The chained stores write the lightmap set before the base
 * set and the last corner first. */
void RB_AddQuadStampExt(const vec3_t origin, const vec3_t left,
                        const vec3_t up, const uint8_t color[4],
                        float s1, float t1, float s2, float t2)
{
    /* Texture coordinates go through a tess pointer: a field-indexed
     * tess.texCoords[0][v + k] store would share c2's alias class with the
     * stageNormals/vertexColors store at the same field offset and reorder
     * the integer normal-z stores (retail 0x004f1291..0x004f12a9). */
    shaderCommands_t *input = &tess;
    vec3_t normal;
    int32_t ndx;
    uint16_t vertex;
    float *xyz;

    RB_CHECKOVERFLOW(4, 6);

    ndx = tess.vertexCount;
    xyz = &tess.xyz[tess.vertexCount * tess.vertexComponentCount];

    /* triangle indexes for a simple quad */
    tess.indexes[tess.indexCount] = ndx;
    tess.indexes[tess.indexCount + 1] = ndx + 1;
    tess.indexes[tess.indexCount + 2] = ndx + 3;

    tess.indexes[tess.indexCount + 3] = ndx + 3;
    tess.indexes[tess.indexCount + 4] = ndx + 1;
    tess.indexes[tess.indexCount + 5] = ndx + 2;

    *xyz++ = left[0] + up[0] + origin[0];
    *xyz++ = left[1] + origin[1] + up[1];
    *xyz++ = left[2] + origin[2] + up[2];

    *xyz++ = origin[0] - left[0] + up[0];
    *xyz++ = origin[1] - left[1] + up[1];
    *xyz++ = origin[2] - left[2] + up[2];

    *xyz++ = origin[0] - left[0] - up[0];
    *xyz++ = origin[1] - left[1] - up[1];
    *xyz++ = origin[2] - left[2] - up[2];

    *xyz++ = left[0] + origin[0] - up[0];
    *xyz++ = left[1] + origin[1] - up[1];
    *xyz = left[2] + origin[2] - up[2];

    /* constant normal all the way around */
    normal[0] = -backEnd.viewParms.orientation.axis[0][0];
    normal[1] = -backEnd.viewParms.orientation.axis[0][1];
    normal[2] = -backEnd.viewParms.orientation.axis[0][2];

    vertex = ndx;
    tess.stageNormals[vertex][0] = tess.stageNormals[vertex + 1][0] = tess.stageNormals[vertex + 2][0] = tess.stageNormals[vertex + 3][0] = normal[0];
    tess.stageNormals[vertex][1] = tess.stageNormals[vertex + 1][1] = tess.stageNormals[vertex + 2][1] = tess.stageNormals[vertex + 3][1] = normal[1];
    tess.stageNormals[vertex][2] = tess.stageNormals[vertex + 1][2] = tess.stageNormals[vertex + 2][2] = tess.stageNormals[vertex + 3][2] = normal[2];

    /* standard square texture coordinates */
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex][0] = s1;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex][1] = t1;

    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 1][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 1][0] = s2;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 1][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 1][1] = t1;

    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 2][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 2][0] = s2;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 2][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 2][1] = t2;

    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 3][0] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 3][0] = s1;
    input->texCoords[R_TESS_BASE_TEXCOORD_SET][vertex + 3][1] = input->texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][vertex + 3][1] = t2;

    /* constant color all the way around */
    tess.vertexColors[vertex] = tess.vertexColors[vertex + 1] = tess.vertexColors[vertex + 2] = tess.vertexColors[vertex + 3] = *(const uint32_t *)color;

    tess.vertexCount += 4;
    tess.indexCount += 6;
}

/* Source: CoDUOMP.exe 0x004f13e0..0x004f13ff.
 * Name: exact same-module Mac symbol RB_AddQuadStamp. The wrapper supplies
 * the complete [0,1] texture rectangle; several Windows callers inline it. */
void RB_AddQuadStamp(const vec3_t origin, const vec3_t left,
                     const vec3_t up, const uint8_t color[4])
{
    RB_AddQuadStampExt(origin, left, up, color,
                       0.0f, 0.0f, 1.0f, 1.0f);
}
#endif

#if !defined(BACKEND_GEOMETRY_C_PIECE) || BACKEND_GEOMETRY_C_PIECE == 3
/* Source: CoDUOMP.exe 0x004f3550..0x004f3722.
 * Evidence: repaired boundary.
 * Name and ordinary one-surface argument: same-module Mac symbol
 * RB_SurfaceTriangles. Both shipped builds copy adjusted indexes backward,
 * then copy the seven independently stored vertex arrays. */
void RB_SurfaceTriangles(renderer_surface_t *surfaceData)
{
    renderer_world_mesh_surface_t *surface =
        (renderer_world_mesh_surface_t *)surfaceData;
    int baseVertex;
    uint16_t *indexes;
    const uint16_t *srcIndexes;
    int numVerts;
    int i;

    RB_CHECKOVERFLOW(surface->vertexCount, surface->indexCount);

    /* Retail 0x004f3597 holds the vertex base and the index destination
     * across the backward index copy, which walks one pointer with a fixed
     * source delta (0x004f35b0); the copies below reread tess.vertexCount
     * after each call. */
    tess.dlightBits |= surface->dlightBits;
    srcIndexes = surface->indices;
    indexes = &tess.indexes[tess.indexCount];
    baseVertex = tess.vertexCount;

    for (i = surface->indexCount - 1; i >= 0; i--)
        indexes[i] = srcIndexes[i] + baseVertex;
    tess.indexCount += surface->indexCount;

    numVerts = surface->vertexCount;
    if ((tess.shader->surfaceFlags & SHADER_SURFACE_REQUIRES_VERTEX_BASIS) != 0 ||
        (r_dlightQuality->integer != 0 && tess.dlightBits != 0)) {
        Com_Memcpy(tess.stageNormals[tess.vertexCount], surface->normals, numVerts * sizeof(vec3_t));
        tess.requiresVertexBasis = qtrue;

        if ((tess.shader->surfaceFlags & SHADER_SURFACE_TANGENT_SPACE_INPUT_MASK) != 0) {
            if (surface->tangents != NULL) {
                Com_Memcpy(tess.stageTangents[tess.vertexCount], surface->tangents, numVerts * sizeof(vec3_t));
                tess.stageTangentsValid = qtrue;
            }
            if (surface->bitangents != NULL) {
                Com_Memcpy(tess.stageBitangents[tess.vertexCount], surface->bitangents, numVerts * sizeof(vec3_t));
                tess.stageBitangentsValid = qtrue;
            }
        }
    }

    Com_Memcpy(&tess.xyz[tess.vertexCount * 3], surface->positions, numVerts * sizeof(vec3_t));
    Com_Memcpy(tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount], surface->texCoords, numVerts * sizeof(vec2_t));
    Com_Memcpy(tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][tess.vertexCount], surface->lightmapCoords, numVerts * sizeof(vec2_t));
    Com_Memcpy(&tess.vertexColors[tess.vertexCount], surface->colors, numVerts * sizeof(tess.vertexColors[0]));

    tess.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x004f3730..0x004f38f7.
 * Name and ordinary one-surface argument: same-module Mac symbol
 * RB_DlightFallback. Optimized surface indexes retain their original shared
 * vertex base, so the fallback rebases them by subtracting indices[0] while
 * copying the referenced vertex span into the ordinary tessellation arrays. */
void RB_DlightFallback(renderer_world_mesh_surface_t *surface)
{
    int32_t adjustedVertexBase;
    int32_t index;

    RB_CHECKOVERFLOW(surface->vertexCount, surface->indexCount);

    if (r_dlightQuality->integer != 0) {
        Com_Memcpy(tess.stageTangents[tess.vertexCount], surface->tangents, surface->vertexCount * sizeof(vec3_t));
        Com_Memcpy(tess.stageBitangents[tess.vertexCount], surface->bitangents, surface->vertexCount * sizeof(vec3_t));
        Com_Memcpy(tess.stageNormals[tess.vertexCount], surface->normals, surface->vertexCount * sizeof(vec3_t));
        tess.stageTangentsValid = qtrue;
        tess.stageBitangentsValid = qtrue;
        tess.requiresVertexBasis = qtrue;
    }

    Com_Memcpy(tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount], surface->texCoords, surface->vertexCount * sizeof(vec2_t));
    Com_Memcpy(tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][tess.vertexCount], surface->lightmapCoords, surface->vertexCount * sizeof(vec2_t));
    Com_Memcpy(&tess.vertexColors[tess.vertexCount], surface->colors, surface->vertexCount * sizeof(tess.vertexColors[0]));
    Com_Memcpy(&tess.xyz[tess.vertexCount * 3], surface->positions, surface->vertexCount * sizeof(vec3_t));

    adjustedVertexBase =
        tess.vertexCount - (int32_t)surface->indices[0];
    for (index = 0; index < surface->indexCount; ++index) {
        tess.indexes[tess.indexCount + index] =
            (uint16_t)(surface->indices[index] + adjustedVertexBase);
    }

    tess.vertexCount += surface->vertexCount;
    tess.indexCount += surface->indexCount;
    tess.dlightBits |= surface->dlightBits;
}

/* Source: CoDUOMP.exe 0x004f3900..0x004f39f7.
 * Name, RB_CheckOverflow_Optimized boundary, and ordinary one-surface
 * argument: same-module Mac symbol RB_SurfaceOptimized. The optimized batch
 * records an exclusive vertex end and retains the surface's shared indexes
 * unchanged; only the dynamic-light fallback expands them into ordinary
 * tessellation storage. */
void RB_SurfaceOptimized(renderer_surface_t *surfaceData)
{
    renderer_world_mesh_surface_t *surface =
        (renderer_world_mesh_surface_t *)surfaceData;

    if (tess.renderedIndexCount + surface->indexCount >= R_MAX_OPTIMIZED_TESS_INDEXES)
        RB_CheckOverflow_Optimized();

    /* Retail 0x004f3943 rereads indices[0] for each bound it updates. */
    if (!tess.optimizedVertexEnd) {
        tess.optimizedFirstVertex = surface->indices[0];
        tess.optimizedVertexEnd = surface->indices[0] + surface->vertexCount;
    } else {
        if (tess.optimizedFirstVertex > surface->indices[0])
            tess.optimizedFirstVertex = surface->indices[0];
        if (tess.optimizedVertexEnd < surface->indices[0] + surface->vertexCount)
            tess.optimizedVertexEnd = surface->indices[0] + surface->vertexCount;
    }

    Com_Memcpy(&tess.optimizedIndexes[tess.renderedIndexCount], surface->indices, surface->indexCount * sizeof(surface->indices[0]));
    tess.renderedIndexCount += surface->indexCount;
    tess.renderedVertexCount += surface->vertexCount;

    if (backEnd.refdef.num_dlights != 0 &&
        surface->dlightBits != 0 &&
        (glConfig.vertexArrayRangeMode == R_VERTEX_ARRAY_RANGE_NONE ||
         tr.defaultStorageMode == glState.currentStorageMode)) {
        RB_DlightFallback(surface);
    }
}
#endif
