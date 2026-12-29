#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "../math/vector_math.h"

#include <string.h>

/* Original 0x04887b14: round-robin position used by the incremental world-VBO
 * refresh command. */
enum renderer_world_optimization_mask_e {
    R_WORLD_OPTIMIZATION_BLOCK_MASK = 0x3ff5f900
};

/* BeginShaderSurfaces 0x0050b983 compares the count signed. */
enum {
    R_MAX_SHADER_SURFACE_VERTICES = 65536
};

/* NOT_FROM_ORIGINAL_SOURCE: retail passes all seven BuildOptimizedSurface
 * arguments on the stack (ParseTriangleSoup 0x0050be54 and R_LoadSurfaces
 * 0x0050c14c push seven values). Under LTCG only a taken address keeps this
 * function cdecl; this unused static table is discarded at link time. */

/* Source: CoDUOMP.exe 0x0050b2d0..0x0050b4e4.
 * Name, five-argument source signature, and big-endian LittleFloat calls:
 * exact same-module Mac symbol LittleVertices_T2T2C4V3. Windows proves the
 * direct little-endian copies used by all maintained modern targets. */
void LittleVertices_T2T2C4V3(
    const drawVert_t *vertices, int32_t vertexCount,
    renderer_world_mesh_surface_t *surface,
    const renderer_lightmap_placement_t *lightmapPlacement,
    int32_t firstVertex)
{
    int32_t vertexIndex;
    int32_t index;

    /* 0x0050b2f2..0x0050b3d6: component copies through the reloaded surface
     * array pointers, then the plain float lightmap remap. */
    for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
        if (surface->normals != NULL) {
            surface->normals[vertexIndex][0] = vertices[vertexIndex].normal[0];
            surface->normals[vertexIndex][1] = vertices[vertexIndex].normal[1];
            surface->normals[vertexIndex][2] = vertices[vertexIndex].normal[2];
        }
        surface->texCoords[vertexIndex][0] = vertices[vertexIndex].st[0];
        surface->texCoords[vertexIndex][1] = vertices[vertexIndex].st[1];
        surface->lightmapCoords[vertexIndex][0] = vertices[vertexIndex].lightmap[0];
        surface->lightmapCoords[vertexIndex][1] = vertices[vertexIndex].lightmap[1];

        if (lightmapPlacement != NULL) {
            /* Parenthesised products: retail's base/index order for the
             * position stores at 0x0050b39c/0x0050b3a6 and the lea+fmul at
             * 0x0050b35b follow this form. */
            surface->lightmapCoords[vertexIndex][0] = (lightmapPlacement->sScale * surface->lightmapCoords[vertexIndex][0]) + lightmapPlacement->sOffset;
            surface->lightmapCoords[vertexIndex][1] = (lightmapPlacement->tScale * surface->lightmapCoords[vertexIndex][1]) + lightmapPlacement->tOffset;
        }

        surface->colors[vertexIndex][0] = vertices[vertexIndex].color[0];
        surface->colors[vertexIndex][1] = vertices[vertexIndex].color[1];
        surface->colors[vertexIndex][2] = vertices[vertexIndex].color[2];
        surface->colors[vertexIndex][3] = vertices[vertexIndex].color[3];
        surface->positions[vertexIndex][0] = vertices[vertexIndex].xyz[0];
        surface->positions[vertexIndex][1] = vertices[vertexIndex].xyz[1];
        surface->positions[vertexIndex][2] = vertices[vertexIndex].xyz[2];
        AddPointToBounds(surface->positions[vertexIndex], surface->bounds[0], surface->bounds[1]);
    }

    if (surface->tangents == NULL || surface->bitangents == NULL || surface->normals == NULL)
        return;

    tess.vertexCount = surface->vertexCount;
    tess.indexCount = surface->indexCount;
    tess.stageTangentsValid = qfalse;
    tess.stageBitangentsValid = qfalse;
    tess.requiresVertexBasis = qtrue;

    Com_Memcpy(tess.stageNormals, surface->normals, surface->vertexCount * sizeof(surface->normals[0]));
    Com_Memcpy(tess.texCoords[0], surface->texCoords, surface->vertexCount * sizeof(surface->texCoords[0]));
    Com_Memcpy(tess.xyz, surface->positions, surface->vertexCount * sizeof(surface->positions[0]));
    for (index = 0; index < surface->indexCount; ++index)
        tess.indexes[index] = surface->indices[index] - firstVertex;

    RB_CalcTangentSpace();

    Com_Memcpy(surface->tangents, tess.stageTangents, surface->vertexCount * sizeof(surface->tangents[0]));
    Com_Memcpy(surface->bitangents, tess.stageBitangents, surface->vertexCount * sizeof(surface->bitangents[0]));

    tess.vertexCount = 0;
    tess.indexCount = 0;
    tess.stageTangentsValid = qfalse;
    tess.stageBitangentsValid = qfalse;
    tess.requiresVertexBasis = qfalse;
}

/* Source: CoDUOMP.exe 0x0050b4f0..0x0050b58a.
 * Name and source-level signature: exact same-module Mac symbol
 * OptimizeVertices_T2T2C4V3_GenericOrNV. */
void OptimizeVertices_T2T2C4V3_GenericOrNV(
    const renderer_world_mesh_surface_t *surface,
    renderer_world_interleaved_vertex_t *vertices)
{
    int32_t vertexIndex;

    for (vertexIndex = 0;
         vertexIndex < surface->vertexCount; ++vertexIndex) {
        vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
        vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
        vertices[vertexIndex].lightmapCoord[0] = surface->lightmapCoords[vertexIndex][0];
        vertices[vertexIndex].lightmapCoord[1] = surface->lightmapCoords[vertexIndex][1];
        vertices[vertexIndex].color[0] = surface->colors[vertexIndex][0];
        vertices[vertexIndex].color[1] = surface->colors[vertexIndex][1];
        vertices[vertexIndex].color[2] = surface->colors[vertexIndex][2];
        vertices[vertexIndex].color[3] = surface->colors[vertexIndex][3];
        vertices[vertexIndex].position[0] = surface->positions[vertexIndex][0];
        vertices[vertexIndex].position[1] = surface->positions[vertexIndex][1];
        vertices[vertexIndex].position[2] = surface->positions[vertexIndex][2];
    }
}

/* Source: CoDUOMP.exe 0x0050b590..0x0050b64f.
 * Name and source-level signature: exact same-module Mac symbol
 * OptimizeVertices_T2T2C4V3_ATI. */
void OptimizeVertices_T2T2C4V3_ATI(
    const renderer_world_mesh_surface_t *surface,
    uint32_t objectBuffer, size_t vertexOffset)
{
    int vertexBytes;
    renderer_world_interleaved_vertex_t *vertices;
    int vertexIndex;

    vertexBytes = surface->vertexCount * sizeof(renderer_world_interleaved_vertex_t);
    vertices = ri.Hunk_AllocateTempMemory(vertexBytes);

    for (vertexIndex = 0;
         vertexIndex < surface->vertexCount; ++vertexIndex) {
        vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
        vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
        vertices[vertexIndex].lightmapCoord[0] = surface->lightmapCoords[vertexIndex][0];
        vertices[vertexIndex].lightmapCoord[1] = surface->lightmapCoords[vertexIndex][1];
        vertices[vertexIndex].color[0] = surface->colors[vertexIndex][0];
        vertices[vertexIndex].color[1] = surface->colors[vertexIndex][1];
        vertices[vertexIndex].color[2] = surface->colors[vertexIndex][2];
        vertices[vertexIndex].color[3] = surface->colors[vertexIndex][3];
        vertices[vertexIndex].position[0] = surface->positions[vertexIndex][0];
        vertices[vertexIndex].position[1] = surface->positions[vertexIndex][1];
        vertices[vertexIndex].position[2] = surface->positions[vertexIndex][2];
    }

    qglUpdateObjectBufferATI(objectBuffer, vertexOffset, vertexBytes,
                             vertices, GL_PRESERVE_ATI);
    ri.Hunk_FreeTempMemory(vertices);
}

/* Source: CoDUOMP.exe 0x0050b650..0x0050b727.
 * Name and source-level signature: exact same-module Mac symbol
 * OptimizeVertices_T2T2C4V3_ARB. */
void OptimizeVertices_T2T2C4V3_ARB(
    const renderer_world_mesh_surface_t *surface,
    uint32_t vertexBuffer, size_t vertexOffset)
{
    int vertexBytes;
    renderer_world_interleaved_vertex_t *vertices;
    int vertexIndex;

    vertexBytes = surface->vertexCount * sizeof(renderer_world_interleaved_vertex_t);
    vertices = ri.Hunk_AllocateTempMemory(vertexBytes);

    for (vertexIndex = 0;
         vertexIndex < surface->vertexCount; ++vertexIndex) {
        vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
        vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
        vertices[vertexIndex].lightmapCoord[0] = surface->lightmapCoords[vertexIndex][0];
        vertices[vertexIndex].lightmapCoord[1] = surface->lightmapCoords[vertexIndex][1];
        vertices[vertexIndex].color[0] = surface->colors[vertexIndex][0];
        vertices[vertexIndex].color[1] = surface->colors[vertexIndex][1];
        vertices[vertexIndex].color[2] = surface->colors[vertexIndex][2];
        vertices[vertexIndex].color[3] = surface->colors[vertexIndex][3];
        vertices[vertexIndex].position[0] = surface->positions[vertexIndex][0];
        vertices[vertexIndex].position[1] = surface->positions[vertexIndex][1];
        vertices[vertexIndex].position[2] = surface->positions[vertexIndex][2];
    }

    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, vertexBuffer);
    qglBufferSubDataARB(GL_ARRAY_BUFFER_ARB, vertexOffset, vertexBytes,
                        vertices);
    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    ri.Hunk_FreeTempMemory(vertices);
}

/* Source: CoDUOMP.exe 0x0050b730..0x0050b7ba.
 * Name and signature: exact same-module Mac symbol
 * R_RefreshOptimizedWorldSurfaces_ARB. */
void R_RefreshOptimizedWorldSurfaces_ARB(void)
{
    int32_t surfaceIndex;

    /* 0x0050b731 MOV EAX,tr.world; 0x0050b736 MOV ECX,[EAX+0x9c] (surfaceCount) --
     * the DLL dereferences tr.world with NO null test here, unlike the sibling
     * R_IncrementalRefreshOptimizedWorldSurfaces_ARB (0x0050b7c7 TEST EBP,EBP). A
     * prior pass added a defensive `if (tr.world == NULL) return;` this function does
     * not have; removed to match the machine code. */

    for (surfaceIndex = 0;
         surfaceIndex < tr.world->numsurfaces; ++surfaceIndex) {
        renderer_world_mesh_surface_t *surface;
        int firstVertex;
        int index;

        surface = (renderer_world_mesh_surface_t *)
            tr.world->surfaces[surfaceIndex].data;
        if (surface->surfaceType != R_SURFACE_OPTIMIZED_ARB)
            continue;

        firstVertex = surface->indices[0];
        for (index = 1; index < surface->indexCount; ++index) {
            if (firstVertex > surface->indices[index])
                firstVertex = surface->indices[index];
        }

        OptimizeVertices_T2T2C4V3_ARB(
            surface,
            tr.world->surfaces[surfaceIndex].shader->optimizedVertexStorage.glBuffer,
            firstVertex * sizeof(renderer_world_interleaved_vertex_t));
    }
}

/* Source: CoDUOMP.exe 0x0050b7c0..0x0050b846.
 * Name and signature: exact same-module Mac symbol
 * R_IncrementalRefreshOptimizedWorldSurfaces_ARB. */
void R_IncrementalRefreshOptimizedWorldSurfaces_ARB(void)
{
    int32_t previousSurfaceIndex;

    if (tr.world == NULL)
        return;

    previousSurfaceIndex = tr.worldRefreshSurfaceIndex;
    for (;;) {
        renderer_world_mesh_surface_t *surface;
        int firstVertex;
        int index;

        ++tr.worldRefreshSurfaceIndex;
        if (tr.worldRefreshSurfaceIndex == tr.world->numsurfaces)
            tr.worldRefreshSurfaceIndex = 0;
        if (tr.worldRefreshSurfaceIndex == previousSurfaceIndex)
            return;

        surface = (renderer_world_mesh_surface_t *)
            tr.world->surfaces[tr.worldRefreshSurfaceIndex].data;
        if (surface->surfaceType != R_SURFACE_OPTIMIZED_ARB)
            continue;

        firstVertex = surface->indices[0];
        for (index = 1; index < surface->indexCount; ++index) {
            if (firstVertex > surface->indices[index])
                firstVertex = surface->indices[index];
        }

        OptimizeVertices_T2T2C4V3_ARB(
            surface,
            tr.world->surfaces[tr.worldRefreshSurfaceIndex].shader->optimizedVertexStorage.glBuffer,
            firstVertex * sizeof(renderer_world_interleaved_vertex_t));
        return;
    }
}

/* Source: CoDUOMP.exe 0x0050b850..0x0050b8b5.
 * Name and signature: exact same-module Mac symbol AdjustColors. */
void AdjustColors(renderer_world_mesh_surface_t *surface,
                  const msurface_t *worldSurface)
{
    tess.vertexCount = surface->vertexCount;
    memcpy(tess.vertexColors, surface->colors,
           surface->vertexCount * sizeof(*surface->colors));
    RB_ComputeColors(worldSurface->shader->stages[0]);
    memcpy(surface->colors, tess.stageVertexColors,
           surface->vertexCount * sizeof(*surface->colors));
    tess.vertexCount = 0;
}

/* Source: CoDUOMP.exe 0x0050b8c0..0x0050b974. The nested body beginning at
 * 0x0050b90d is a continuation, not a separate source function.
 * Name and one-shader signature: exact same-module Mac symbol
 * CanOptimizeShader. */
qboolean CanOptimizeShader(const shader_t *shader)
{
    int32_t stageIndex;

    if (r_optimizeWorld->integer == 0 || r_optimize->integer == 0)
        return qfalse;
    if ((shader->flags & SHADER_FLAG_DEFAULTED) != 0)
        return qfalse;
    if ((shader->surfaceFlags & R_WORLD_OPTIMIZATION_BLOCK_MASK) != 0 ||
        shader->numUnfoggedPasses == 0)
        return qfalse;
    if (shader->sort == SHADER_SORT_PORTAL)
        return qfalse;

    for (stageIndex = 0;
         stageIndex < shader->numUnfoggedPasses; ++stageIndex) {
        const shaderStage_t *stage = shader->stages[stageIndex];
        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;
        if (stage->bundle[0].textureEnvMode == 0 ||
            stage->bundle[1].textureEnvMode == 0 ||
            stage->rgbGen != shader->stages[0]->rgbGen ||
            stage->alphaGen != shader->stages[0]->alphaGen) {
            return qfalse;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x0050b980..0x0050bb69.
 * Name and ordinary shader/count/build-record signature: exact same-module
 * Mac symbol BeginShaderSurfaces. */
void BeginShaderSurfaces(shader_t *shader, int32_t vertexCount,
                         renderer_shader_surface_build_t *build)
{
    if (vertexCount >= R_MAX_SHADER_SURFACE_VERTICES) {
        ri.Error(ERR_DROP,
                 "\x15surface with shader %s has more than 65,536 vertices\n",
                 shader->name);
        return;
    }

    build->optimized = CanOptimizeShader(shader);
    build->vertexBytes = (size_t)(
        (uint32_t)vertexCount *
        (uint32_t)sizeof(renderer_world_interleaved_vertex_t));

    if (build->optimized != qfalse) {
        shader->optimizedBackend = SHADER_BACKEND_OPTIMIZED_GENERIC;

        if (glConfig.vertexBufferObjectAvailable != qfalse) {
            shader->optimizedVertexStorage.glBuffer = R_CreateBufferARB(
                GL_ARRAY_BUFFER_ARB, build->vertexBytes, NULL,
                GL_STATIC_DRAW_ARB);
            if (shader->optimizedVertexStorage.glBuffer != 0) {
                shader->optimizedBackend = SHADER_BACKEND_OPTIMIZED_ARB;
                build->storageMode = tr.defaultStorageMode;
            }
        } else if (glConfig.vertexArrayRangeMode !=
                   R_VERTEX_ARRAY_RANGE_NONE) {
            shader->optimizedBackend = SHADER_BACKEND_OPTIMIZED_NV;
            build->storageMode = R_AllocMemoryNV(
                R_STATIC_VERTEX_MEMORY_PRIMARY, build->vertexBytes,
                &shader->optimizedVertexStorage.address);
        } else if (glConfig.vertexArrayObjectATIAvailable != qfalse) {
            build->storageMode = R_AllocMemoryATI(
                R_STATIC_VERTEX_MEMORY_SECONDARY, build->vertexBytes,
                &shader->optimizedVertexStorageOffset);
            if (build->storageMode == R_STATIC_VERTEX_MEMORY_SECONDARY ||
                build->storageMode == R_STATIC_VERTEX_MEMORY_PRIMARY) {
                shader->optimizedBackend = SHADER_BACKEND_OPTIMIZED_ATI;
                if (build->storageMode == R_STATIC_VERTEX_MEMORY_SECONDARY)
                    shader->optimizedVertexStorage = tr.staticVertexMemorySecondary.base;
                else
                    shader->optimizedVertexStorage = tr.staticVertexMemoryPrimary.base;
                build->storageMode = R_STATIC_VERTEX_MEMORY_HUNK;
            }
        }

        if (shader->optimizedBackend ==
            SHADER_BACKEND_OPTIMIZED_GENERIC) {
            build->storageMode = R_STATIC_VERTEX_MEMORY_HUNK;
            shader->optimizedVertexStorage.address =
                ri.Hunk_Alloc(build->vertexBytes);
        }
    } else {
        shader->optimizedBackend = SHADER_BACKEND_UNOPTIMIZED;
        build->storageMode = tr.defaultStorageMode;
    }

    build->shader = shader;
    build->firstVertex = 0;
}

/* Source: CoDUOMP.exe 0x0050bb70..0x0050bddb.
 * Name and seven-argument source signature: exact same-module Mac symbol
 * BuildOptimizedSurface. Input words address the full unsigned 16-bit vertex
 * range and are validated against vertexCount before applying the shared
 * vertex base. */
qboolean BuildOptimizedSurface(
    msurface_t *worldSurface,
    renderer_shader_surface_build_t *build,
    const renderer_lightmap_placement_t *lightmapPlacement,
    int32_t vertexCount, const drawVert_t *vertices,
    int32_t indexCount, const uint16_t *indices)
{
    qboolean canOptimize;
    renderer_world_mesh_surface_t *surface;
    int32_t headerBytes;
    int32_t vertexBytes;
    int32_t texCoordBytes;
    int32_t index;

    /* 0x0050bb70..0x0050bddb read the shader through worldSurface->shader at
     * every use; there is no vertex/index count validation. */
    canOptimize = CanOptimizeShader(worldSurface->shader);
    /* 0x0050bb8b..0x0050bbae: unfolded byte counts; the header/index
     * (EBX), position (EDI) and basis (ECX) counts are reused by the pointer
     * carve-up at 0x0050bbbf..0x0050bbe8. */
    headerBytes = sizeof(*surface) + indexCount * sizeof(surface->indices[0]);
    vertexBytes = vertexCount * sizeof(vec3_t);
    texCoordBytes = vertexCount * sizeof(vec2_t);
    surface = ri.Hunk_Alloc(3 * vertexBytes + texCoordBytes + texCoordBytes +
                            vertexCount * sizeof(surface->colors[0]) + vertexBytes + headerBytes);

    surface->tangents = (vec3_t *)((uint8_t *)surface + headerBytes);
    surface->bitangents = (vec3_t *)((uint8_t *)surface->tangents + vertexBytes);
    surface->normals = (vec3_t *)((uint8_t *)surface->bitangents + vertexBytes);
    surface->positions = (vec3_t *)((uint8_t *)surface + 3 * vertexBytes + headerBytes);
    surface->texCoords = (vec2_t *)((uint8_t *)surface->positions + vertexBytes);
    surface->lightmapCoords = (vec2_t *)((uint8_t *)surface->texCoords + texCoordBytes);
    surface->colors = (uint8_t (*)[4])((uint8_t *)surface->lightmapCoords + texCoordBytes);

    surface->surfaceType = (renderer_surface_type_t)worldSurface->shader->optimizedBackend;
    surface->storageMode = build->storageMode;
    surface->vertexCount = vertexCount;
    surface->indexCount = indexCount;
    /* 0x0050bc0e MOV EAX,0x48800000 (+262144.0f) / 0x0050bc1c 0xc8800000
     * (-262144.0f), stored [2],[1],[0] as a chained assignment. A prior pass
     * used +/-65536.0f (0x47800000), too small for a world reaching +/-131072.
     * Same sentinel class as R_BModelWorldBounds. */
    ClearBounds(surface->bounds[0], surface->bounds[1]);

    /* 0x0050bc2d..0x0050bc40: the error does not return. */
    if (LittleShort(indices[0]) != 0)
        ri.Error(ERR_DROP, "\x15" "First index is not 0 in triangle soup surface");

    for (index = 0; index < indexCount; ++index) {
        /* 0x0050bc54 MOVSX ECX,[EAX]: retail range-checks the destination
         * word (still zero from Hunk_Alloc) before storing it, not the source
         * index; apparently an original-source defect. Mac 0x55d20 +0x130 swaps
         * the same destination word (lhbrx 72(r20)); the signed load is LittleShort's. */
        if (LittleShort(surface->indices[index]) >= vertexCount)
            ri.Error(ERR_DROP, "\x15" "Bad index in triangle soup surface");
        surface->indices[index] = LittleShort(indices[index]) + build->firstVertex;
    }

    LittleVertices_T2T2C4V3(
        vertices, vertexCount, surface, lightmapPlacement,
        build->firstVertex);

    if (canOptimize != qfalse && worldSurface->shader->numUnfoggedPasses != 0)
        AdjustColors(surface, worldSurface);

    /* 0x0050bce0: four separate cases; Generic and NV repeat the same call. */
    switch (surface->surfaceType) {
    case R_SURFACE_OPTIMIZED_GENERIC:
        OptimizeVertices_T2T2C4V3_GenericOrNV(
            surface,
            (renderer_world_interleaved_vertex_t *)(void *)(
                worldSurface->shader->optimizedVertexStorage.address +
                build->firstVertex * sizeof(renderer_world_interleaved_vertex_t)));
        break;

    case R_SURFACE_OPTIMIZED_ARB:
        OptimizeVertices_T2T2C4V3_ARB(
            surface, worldSurface->shader->optimizedVertexStorage.glBuffer,
            build->firstVertex * sizeof(renderer_world_interleaved_vertex_t));
        break;

    case R_SURFACE_OPTIMIZED_ATI:
        OptimizeVertices_T2T2C4V3_ATI(
            surface, worldSurface->shader->optimizedVertexStorage.atiObjectBuffer,
            worldSurface->shader->optimizedVertexStorageOffset +
                build->firstVertex * sizeof(renderer_world_interleaved_vertex_t));
        break;

    case R_SURFACE_OPTIMIZED_NV:
        OptimizeVertices_T2T2C4V3_GenericOrNV(
            surface,
            (renderer_world_interleaved_vertex_t *)(void *)(
                worldSurface->shader->optimizedVertexStorage.address +
                build->firstVertex * sizeof(renderer_world_interleaved_vertex_t)));
        break;
    }

    surface->bounds[0][0] -= worldSurface->shader->boundsExpansion;
    surface->bounds[0][1] -= worldSurface->shader->boundsExpansion;
    surface->bounds[0][2] -= worldSurface->shader->boundsExpansion;
    surface->bounds[1][0] += worldSurface->shader->boundsExpansion;
    surface->bounds[1][1] += worldSurface->shader->boundsExpansion;
    surface->bounds[1][2] += worldSurface->shader->boundsExpansion;

    if (build->optimized != qfalse)
        build->firstVertex += vertexCount;

    worldSurface->data = (renderer_surface_t *)surface;
    return qtrue;
}
