#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "renderer_cvars.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Source: CoDUOMP.exe 0x0051a070..0x0051a18c.
 * Name: exact same-module Mac symbol RB_SurfaceStaticModel. */
void RB_SurfaceStaticModel(renderer_surface_t *surfaceData)
{
    renderer_static_model_surface_t *surf =
        (renderer_static_model_surface_t *)surfaceData;
    int i;

    if (r_logFile->integer) {
        GLimp_LogComment(va("--- RB_SurfaceStaticModel( %s ) ---\n", tess.shader->name));
    }

    /* Retail 0x0051a0d2..0x0051a128 copies through Com_Memcpy. */
    Com_Memcpy(&tess.xyz[tess.vertexCount * tess.vertexComponentCount], surf->vertices, surf->vertexCount * sizeof(surf->vertices[0]));
    Com_Memcpy(tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount], surf->texCoords, surf->vertexCount * sizeof(surf->texCoords[0]));

    if (tess.shader->surfaceFlags & (SHADER_SURFACE_REQUIRES_VERTEX_BASIS | SHADER_SURFACE_REQUIRES_NORMAL_ARRAY)) {
        Com_Memcpy(tess.stageNormals[tess.vertexCount], surf->normals, surf->vertexCount * sizeof(surf->normals[0]));
        tess.requiresVertexBasis = qtrue;
    }

    for (i = 0; i < surf->indexCount; i++) {
        tess.indexes[tess.indexCount + i] = surf->indices[i] + tess.vertexCount;
    }
    tess.indexCount += surf->indexCount;
    tess.vertexCount += surf->vertexCount;
}

/* Source: CoDUOMP.exe 0x0051a190..0x0051a284.
 *
 * Name: exact same-module Mac symbol RB_SurfaceStaticModelCached.
 *
 * The original adds the same 16-bit vertex offset to two packed indices at
 * once. The 32-bit addition (including its inter-lane carry behavior) is
 * preserved with memcpy so the maintained C has no alignment/aliasing UB. */
void RB_SurfaceStaticModelCached(renderer_surface_t *surfaceData)
{
    renderer_cached_static_model_surface_t *surf =
        (renderer_cached_static_model_surface_t *)surfaceData;
    const int *src;
    int *dst;
    int packedOffset;
    int count;

    if (r_logFile->integer) {
        GLimp_LogComment(va("--- RB_SurfaceStaticModelCached( %s ) ---\n", tess.shader->name));
    }

    if (!tess.optimizedVertexEnd) {
        tess.optimizedFirstVertex = surf->cached.vertexOffset;
        tess.optimizedVertexEnd = surf->cached.vertexOffset + surf->cached.source->vertexCount;
    } else {
        if (tess.optimizedFirstVertex > surf->cached.vertexOffset)
            tess.optimizedFirstVertex = surf->cached.vertexOffset;
        if (tess.optimizedVertexEnd < surf->cached.vertexOffset + surf->cached.source->vertexCount)
            tess.optimizedVertexEnd = surf->cached.vertexOffset + surf->cached.source->vertexCount;
    }

    /* Retail 0x0051a223..0x0051a27f adds the packed 16-bit offset to two
     * indices per dword, six indices per pass, with no zero-count guard. */
    count = surf->cached.source->indexCount / 6;
    packedOffset = (surf->cached.vertexOffset << 16) | surf->cached.vertexOffset;
    src = (const int *)surf->cached.source->indices;
    dst = (int *)&tess.optimizedIndexes[tess.renderedIndexCount];
    tess.renderedIndexCount += surf->cached.source->indexCount;
    do {
        *dst++ = *src++ + packedOffset;
        *dst++ = *src++ + packedOffset;
        *dst++ = *src++ + packedOffset;
    } while (--count);
}

/* Mac calls RB_SetupStage/RB_SetupStageATI (GL_State plus multitexture setup) at every stage
 * site of these surface functions; retail inlines both (0x004eb260/0x004eb280 have no caller). The dependency
 * compiles RB_SurfaceStaticModelT2V3_Generic after them, so its 0.75f takes pool slot 0x005b9e50. */
/* Source: CoDUOMP.exe 0x0051a290..0x0051a522.
 * Name: exact same-module Mac symbol RB_SurfaceStaticModelT2V3_ARB. */
void RB_SurfaceStaticModelT2V3_ARB(renderer_surface_t *surfaceData)
{
    renderer_static_model_surface_t *surface =
        (renderer_static_model_surface_t *)surfaceData;
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    shaderStage_t *stage;
    int32_t stageIndex;

    GLimp_LogComment("--- RB_SurfaceStaticModelT2V3_ARB ---\n");
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_VERTEX_ARRAY);
    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, surface->optimized.vertexBuffer);
    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, surface->backend.arb.indexBuffer);
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_static_model_t2v3_vertex_t), (const void *)offsetof(renderer_static_model_t2v3_vertex_t, position));
    /* buffer offset of the texture coordinates */
    baseTexCoords[0] = NULL;

    for (stageIndex = 0; stageIndex < tess.activeStageCount; stageIndex++) {
        stage = tess.activeStages[stageIndex];
        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_static_model_t2v3_vertex_t));
        if (tess.activeStages[stageIndex]->rgbGen == CGEN_LIGHTING_PRECALC) {
            if (r_entFullbright->integer)
                qglColor3f(tr.identityLight, tr.identityLight, tr.identityLight);
            else
                qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
        } else {
            qglColor4ubv(tess.activeStages[stageIndex]->constantColor);
        }
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, NULL);
    }

    if (r_showtris->integer) {
        if (r_showtris->integer & 1)
            qglDepthRange(0.0, 0.10000000149011612);
        GL_State(tr.showTrisShader->stages[0]->stateBits);
        RB_BindAnimatedImage(&tr.showTrisShader->stages[0]->bundle[0]);
        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(surface->indexCount);
        } else {
            qglColor3f(tr.identityLight * 0.25f, tr.identityLight * 0.25f, tr.identityLight);
        }
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, NULL);
        qglDepthRange(0.0, 1.0);
    }

    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);
    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->indexCount;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x0051a530..0x0051a786.
 * Name: exact same-module Mac symbol RB_SurfaceStaticModelT2N3V3_ARB. */
void RB_SurfaceStaticModelT2N3V3_ARB(renderer_surface_t *surfaceData)
{
    renderer_static_model_surface_t *surface =
        (renderer_static_model_surface_t *)surfaceData;
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    shaderStage_t *stage;
    int32_t stageIndex;

    GLimp_LogComment("--- RB_SurfaceStaticModelT2N3V3_ARB ---\n");
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_NORMAL_ARRAY | GLS_CLIENT_VERTEX_ARRAY);
    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, surface->optimized.vertexBuffer);
    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, surface->backend.arb.indexBuffer);
    qglNormalPointer(GL_FLOAT, sizeof(renderer_static_model_t2n3v3_vertex_t), (const void *)offsetof(renderer_static_model_t2n3v3_vertex_t, normal));
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_static_model_t2n3v3_vertex_t), (const void *)offsetof(renderer_static_model_t2n3v3_vertex_t, position));
    /* buffer offset of the texture coordinates */
    baseTexCoords[0] = NULL;

    for (stageIndex = 0; stageIndex < tess.activeStageCount; stageIndex++) {
        stage = tess.activeStages[stageIndex];
        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_static_model_t2n3v3_vertex_t));
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, NULL);
    }

    if (r_showtris->integer) {
        if (r_showtris->integer & 1)
            qglDepthRange(0.0, 0.10000000149011612);
        GL_State(tr.showTrisShader->stages[0]->stateBits);
        RB_BindAnimatedImage(&tr.showTrisShader->stages[0]->bundle[0]);
        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(surface->indexCount);
        } else {
            qglColor3f(tr.identityLight * 0.25f, tr.identityLight * 0.25f, tr.identityLight);
        }
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, NULL);
        qglDepthRange(0.0, 1.0);
    }

    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);
    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->indexCount;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x0051a790..0x0051ac5c.
 * Name: exact same-module Mac symbol RB_SurfaceStaticModelATI. The function
 * handles both ATI surface selectors, as proved by the type-18 comparison and
 * the two qglArrayObjectATI layouts. */
void RB_SurfaceStaticModelATI(renderer_surface_t *surfaceData)
{
    renderer_static_model_surface_t *surface = (renderer_static_model_surface_t *)surfaceData;
    /* Retail 0x0051a7fd writes only element [0]; RB_SetupMultitextureATI
     * reads the other units' slots uninitialized. */
    uint32_t texCoordOffsets[R_MAX_TEXTURE_UNITS];
    int vertexStride;
    uint32_t objectBuffer;
    int stageIndex;
    shaderStage_t *stage;

    if (r_logFile->integer)
        GLimp_LogComment(va("--- RB_SurfaceStaticModelATI( %s ) ---\n", tess.shader->name));

    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    /* Retail 0x0051a7e4 passes the texcoord|vertex mask for both layouts;
     * the normal client array is never enabled here. */
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_VERTEX_ARRAY);

    if (surface->surfaceType == R_SURFACE_STATIC_MODEL_T2V3_ATI) {
        texCoordOffsets[0] = surface->backend.ati.vertexOffset;
        vertexStride = sizeof(renderer_static_model_t2v3_vertex_t);
        qglArrayObjectATI(GL_VERTEX_ARRAY, 3, GL_FLOAT, sizeof(renderer_static_model_t2v3_vertex_t), surface->optimized.atiObjectBuffer, texCoordOffsets[0] + offsetof(renderer_static_model_t2v3_vertex_t, position));
    } else {
        texCoordOffsets[0] = surface->backend.ati.vertexOffset;
        vertexStride = sizeof(renderer_static_model_t2n3v3_vertex_t);
        qglArrayObjectATI(GL_NORMAL_ARRAY, 3, GL_FLOAT, sizeof(renderer_static_model_t2n3v3_vertex_t), surface->optimized.atiObjectBuffer, texCoordOffsets[0] + offsetof(renderer_static_model_t2n3v3_vertex_t, normal));
        qglArrayObjectATI(GL_VERTEX_ARRAY, 3, GL_FLOAT, sizeof(renderer_static_model_t2n3v3_vertex_t), surface->optimized.atiObjectBuffer, surface->backend.ati.vertexOffset + offsetof(renderer_static_model_t2n3v3_vertex_t, position));
    }

    /* Retail 0x0051a8f9 reads the object buffer before each GL_State call.
     * Retail 0x0051a85f..0x0051ac15 emits the stage loop and the showtris
     * pass once for the ATI element array and once for plain elements. */
    if (glConfig.elementArrayATIAvailable) {
        /* Retail 0x0051a86e and 0x0051aa46 use the client-state entry points. */
        qglEnableClientState(GL_ELEMENT_ARRAY_ATI);
        qglArrayObjectATI(GL_ELEMENT_ARRAY_ATI, 1, GL_UNSIGNED_SHORT, 0, surface->optimized.atiObjectBuffer, surface->backend.ati.indexOffset);

        for (stageIndex = 0; stageIndex < tess.activeStageCount; stageIndex++) {
            if (surface->surfaceType == R_SURFACE_STATIC_MODEL_T2V3_ATI) {
                if (tess.activeStages[stageIndex]->rgbGen == CGEN_LIGHTING_PRECALC) {
                    if (r_entFullbright->integer != 0)
                        qglColor3f(tr.identityLight, tr.identityLight, tr.identityLight);
                    else
                        qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
                } else {
                    qglColor4ubv(tess.activeStages[stageIndex]->constantColor);
                }
            }
            stage = tess.activeStages[stageIndex];
            objectBuffer = surface->optimized.atiObjectBuffer;
            RB_SetupStageATI(stage, objectBuffer, texCoordOffsets, vertexStride);
            GL_DrawElementArrayATI(GL_TRIANGLES, surface->indexCount);
        }

        if (r_showtris->integer) {
            if (r_showtris->integer & 1)
                qglDepthRange(0.0, 0.10000000149011612);

            stage = tr.showTrisShader->stages[0];
            objectBuffer = surface->optimized.atiObjectBuffer;
            RB_SetupStageATI(stage, objectBuffer, texCoordOffsets, vertexStride);
            if (r_showtris->integer >= 5)
                RB_SetSurfaceCountColor(surface->indexCount);
            else
                qglColor3f(tr.identityLight * 0.5f, tr.identityLight * 0.75f, tr.identityLight);
            GL_DrawElementArrayATI(GL_TRIANGLES, surface->indexCount);
            qglDepthRange(0.0, 1.0);
        }

        qglDisableClientState(GL_ELEMENT_ARRAY_ATI);
    } else {
        for (stageIndex = 0; stageIndex < tess.activeStageCount; stageIndex++) {
            if (surface->surfaceType == R_SURFACE_STATIC_MODEL_T2V3_ATI) {
                if (tess.activeStages[stageIndex]->rgbGen == CGEN_LIGHTING_PRECALC) {
                    if (r_entFullbright->integer != 0)
                        qglColor3f(tr.identityLight, tr.identityLight, tr.identityLight);
                    else
                        qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
                } else {
                    qglColor4ubv(tess.activeStages[stageIndex]->constantColor);
                }
            }
            stage = tess.activeStages[stageIndex];
            objectBuffer = surface->optimized.atiObjectBuffer;
            RB_SetupStageATI(stage, objectBuffer, texCoordOffsets, vertexStride);
            GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
        }

        if (r_showtris->integer) {
            if (r_showtris->integer & 1)
                qglDepthRange(0.0, 0.10000000149011612);

            stage = tr.showTrisShader->stages[0];
            objectBuffer = surface->optimized.atiObjectBuffer;
            RB_SetupStageATI(stage, objectBuffer, texCoordOffsets, vertexStride);
            if (r_showtris->integer >= 5)
                RB_SetSurfaceCountColor(surface->indexCount);
            else
                qglColor3f(tr.identityLight * 0.5f, tr.identityLight * 0.75f, tr.identityLight);
            GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
            qglDepthRange(0.0, 1.0);
        }
    }

    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->indexCount;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x0051ac60..0x0051aec7.
 * Name: exact same-module Mac symbol RB_SurfaceStaticModelT2V3_NV. */
void RB_SurfaceStaticModelT2V3_NV(renderer_surface_t *surfaceData)
{
    renderer_static_model_surface_t *surface =
        (renderer_static_model_surface_t *)surfaceData;
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    shaderStage_t *stage;
    int32_t stageIndex;

    GLimp_LogComment("--- RB_SurfaceStaticModelT2V3_NV ---\n");
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_VERTEX_ARRAY);
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_static_model_t2v3_vertex_t), surface->optimized.vertices + offsetof(renderer_static_model_t2v3_vertex_t, position));
    baseTexCoords[0] = surface->optimized.vertices;

    for (stageIndex = 0; stageIndex < tess.activeStageCount; stageIndex++) {
        if (tess.activeStages[stageIndex]->rgbGen == CGEN_LIGHTING_PRECALC) {
            if (r_entFullbright->integer)
                qglColor3f(tr.identityLight, tr.identityLight, tr.identityLight);
            else
                qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
        } else {
            qglColor4ubv(tess.activeStages[stageIndex]->constantColor);
        }
        stage = tess.activeStages[stageIndex];
        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_static_model_t2v3_vertex_t));
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
    }

    if (r_showtris->integer) {
        if (r_showtris->integer & 1)
            qglDepthRange(0.0, 0.10000000149011612);
        stage = tr.showTrisShader->stages[0];
        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_static_model_t2v3_vertex_t));
        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(surface->indexCount);
        } else {
            qglColor3f(tr.identityLight * 0.5f, tr.identityLight * 0.75f, tr.identityLight);
        }
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->indexCount;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x0051aed0..0x0051b104.
 * Name: exact same-module Mac symbol
 * RB_SurfaceStaticModelT2N3V3_Generic. */
void RB_SurfaceStaticModelT2N3V3_Generic(renderer_surface_t *surfaceData)
{
    renderer_static_model_surface_t *surface =
        (renderer_static_model_surface_t *)surfaceData;
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    shaderStage_t *stage;
    int32_t stageIndex;

    GLimp_LogComment("--- RB_SurfaceStaticModelT2N3V3_Generic ---\n");
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_NORMAL_ARRAY | GLS_CLIENT_VERTEX_ARRAY);
    qglNormalPointer(GL_FLOAT, sizeof(renderer_static_model_t2n3v3_vertex_t), surface->optimized.vertices + offsetof(renderer_static_model_t2n3v3_vertex_t, normal));
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_static_model_t2n3v3_vertex_t), surface->optimized.vertices + offsetof(renderer_static_model_t2n3v3_vertex_t, position));
    baseTexCoords[0] = surface->optimized.vertices;

    for (stageIndex = 0; stageIndex < tess.activeStageCount; stageIndex++) {
        stage = tess.activeStages[stageIndex];
        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_static_model_t2n3v3_vertex_t));
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
    }

    if (r_showtris->integer) {
        if (r_showtris->integer & 1)
            qglDepthRange(0.0, 0.10000000149011612);
        GL_State(tr.showTrisShader->stages[0]->stateBits);
        RB_BindAnimatedImage(&tr.showTrisShader->stages[0]->bundle[0]);
        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(surface->indexCount);
        } else {
            qglColor3f(tr.identityLight * 0.25f, tr.identityLight * 0.25f, tr.identityLight);
        }
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->indexCount;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x0051b110..0x0051b377.
 * Name: exact same-module Mac symbol RB_SurfaceStaticModelT2V3_Generic. */
void RB_SurfaceStaticModelT2V3_Generic(renderer_surface_t *surfaceData)
{
    renderer_static_model_surface_t *surface =
        (renderer_static_model_surface_t *)surfaceData;
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    shaderStage_t *stage;
    int32_t stageIndex;

    GLimp_LogComment("--- RB_SurfaceStaticModelT2V3_Generic ---\n");
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_VERTEX_ARRAY);
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_static_model_t2v3_vertex_t), surface->optimized.vertices + offsetof(renderer_static_model_t2v3_vertex_t, position));
    baseTexCoords[0] = surface->optimized.vertices;

    for (stageIndex = 0; stageIndex < tess.activeStageCount; stageIndex++) {
        if (tess.activeStages[stageIndex]->rgbGen == CGEN_LIGHTING_PRECALC) {
            if (r_entFullbright->integer)
                qglColor3f(tr.identityLight, tr.identityLight, tr.identityLight);
            else
                qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
        } else {
            qglColor4ubv(tess.activeStages[stageIndex]->constantColor);
        }
        stage = tess.activeStages[stageIndex];
        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_static_model_t2v3_vertex_t));
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
    }

    if (r_showtris->integer) {
        if (r_showtris->integer & 1)
            qglDepthRange(0.0, 0.10000000149011612);
        stage = tr.showTrisShader->stages[0];
        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_static_model_t2v3_vertex_t));
        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(surface->indexCount);
        } else {
            qglColor3f(tr.identityLight * 0.5f, tr.identityLight * 0.75f, tr.identityLight);
        }
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->indexCount;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x0051b380..0x0051b5b4.
 * Name: exact same-module Mac symbol RB_SurfaceStaticModelT2N3V3_NV. */
void RB_SurfaceStaticModelT2N3V3_NV(renderer_surface_t *surfaceData)
{
    renderer_static_model_surface_t *surface =
        (renderer_static_model_surface_t *)surfaceData;
    const void *baseTexCoords[R_MAX_TEXTURE_UNITS];
    shaderStage_t *stage;
    int32_t stageIndex;

    GLimp_LogComment("--- RB_SurfaceStaticModelT2N3V3_NV ---\n");
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_NORMAL_ARRAY | GLS_CLIENT_VERTEX_ARRAY);
    qglNormalPointer(GL_FLOAT, sizeof(renderer_static_model_t2n3v3_vertex_t), surface->optimized.vertices + offsetof(renderer_static_model_t2n3v3_vertex_t, normal));
    qglVertexPointer(3, GL_FLOAT, sizeof(renderer_static_model_t2n3v3_vertex_t), surface->optimized.vertices + offsetof(renderer_static_model_t2n3v3_vertex_t, position));
    baseTexCoords[0] = surface->optimized.vertices;

    for (stageIndex = 0; stageIndex < tess.activeStageCount; stageIndex++) {
        stage = tess.activeStages[stageIndex];
        RB_SetupStage(stage, baseTexCoords, sizeof(renderer_static_model_t2n3v3_vertex_t));
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
    }

    if (r_showtris->integer) {
        if (r_showtris->integer & 1)
            qglDepthRange(0.0, 0.10000000149011612);
        GL_State(tr.showTrisShader->stages[0]->stateBits);
        RB_BindAnimatedImage(&tr.showTrisShader->stages[0]->bundle[0]);
        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(surface->indexCount);
        } else {
            qglColor3f(tr.identityLight * 0.25f, tr.identityLight * 0.25f, tr.identityLight);
        }
        GL_DrawElements(GL_TRIANGLES, surface->indexCount, GL_UNSIGNED_SHORT, surface->indices);
        qglDepthRange(0.0, 1.0);
    }

    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->indexCount;
    backEnd.pc.vertexCount += surface->vertexCount;
}
