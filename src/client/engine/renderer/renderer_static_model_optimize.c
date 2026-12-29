#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"

#include <string.h>

enum renderer_static_model_surface_flag_mask_e {
    R_SMODEL_T2V3_SURFACE_FLAGS_MASK = 0x3ff5fd00,
    R_SMODEL_T2N3V3_SURFACE_FLAGS_MASK = 0x3ff7fc00
};

enum {
    R_STATIC_MODEL_VERTEX_STAGING_COUNT = UINT16_MAX + 1U
};

/* NOT_FROM_ORIGINAL_SOURCE: readable carrier for the mutually exclusive
 * 20-byte and 32-byte interleaved scratch forms in the optimized paths. */
typedef union renderer_static_model_vertex_staging_u {
    renderer_static_model_t2v3_vertex_t
        t2v3[R_STATIC_MODEL_VERTEX_STAGING_COUNT];
    renderer_static_model_t2n3v3_vertex_t
        t2n3v3[R_STATIC_MODEL_VERTEX_STAGING_COUNT];
} renderer_static_model_vertex_staging_t;

/* Source: CoDUOMP.exe 0x00518520..0x0051867d.
 * Name and Hunk_AllocInternal source boundary: exact same-module Mac symbol
 * R_OptimizeSModelSurfGeneric. Both binaries prove the two shader-surface
 * masks, surface type selectors, interleaved strides, and component order. */
void R_OptimizeSModelSurfGeneric(renderer_static_model_surface_t *surface)
{
    int32_t vertexIndex;
    size_t vertexBytes;

    /* 0x00518520..0x00518679: each component is stored through the reloaded
     * surface->optimized.vertices pointer. */
    if ((surface->shader->surfaceFlags & R_SMODEL_T2V3_SURFACE_FLAGS_MASK) == 0) {
        vertexBytes = surface->vertexCount * sizeof(renderer_static_model_t2v3_vertex_t);
        surface->storageSource = R_STATIC_VERTEX_MEMORY_HUNK;
        surface->surfaceType = R_SURFACE_STATIC_MODEL_T2V3_GENERIC;
        surface->optimized.vertices = ri.Hunk_Alloc(vertexBytes);
        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
        }
    } else if ((surface->shader->surfaceFlags & R_SMODEL_T2N3V3_SURFACE_FLAGS_MASK) == 0) {
        vertexBytes = surface->vertexCount * sizeof(renderer_static_model_t2n3v3_vertex_t);
        surface->storageSource = R_STATIC_VERTEX_MEMORY_HUNK;
        surface->surfaceType = R_SURFACE_STATIC_MODEL_T2N3V3_GENERIC;
        surface->optimized.vertices = ri.Hunk_Alloc(vertexBytes);
        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].normal[0] = surface->normals[vertexIndex][0];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].normal[1] = surface->normals[vertexIndex][1];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].normal[2] = surface->normals[vertexIndex][2];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
        }
    }
}

/* Source: CoDUOMP.exe 0x00518680..0x0051888d.
 * Name and R_AllocMemoryNV source boundary: exact same-module Mac symbol
 * R_OptimizeSModelSurfNV. Windows LTCG inlines the allocator but preserves
 * its primary/secondary/hunk selection and strict pool-limit comparisons. */
void R_OptimizeSModelSurfNV(renderer_static_model_surface_t *surface)
{
    int32_t vertexIndex;

    /* 0x00518680..0x0051888b: as in the generic path, each component is
     * stored through the reloaded surface->optimized.vertices pointer. */
    if ((surface->shader->surfaceFlags & R_SMODEL_T2V3_SURFACE_FLAGS_MASK) == 0) {
        surface->surfaceType = R_SURFACE_STATIC_MODEL_T2V3_NV;
        surface->storageSource = R_AllocMemoryNV(R_STATIC_VERTEX_MEMORY_PRIMARY, surface->vertexCount * sizeof(renderer_static_model_t2v3_vertex_t), &surface->optimized.vertices);
        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
            ((renderer_static_model_t2v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
        }
    } else if ((surface->shader->surfaceFlags & R_SMODEL_T2N3V3_SURFACE_FLAGS_MASK) == 0) {
        surface->surfaceType = R_SURFACE_STATIC_MODEL_T2N3V3_NV;
        surface->storageSource = R_AllocMemoryNV(R_STATIC_VERTEX_MEMORY_PRIMARY, surface->vertexCount * sizeof(renderer_static_model_t2n3v3_vertex_t), &surface->optimized.vertices);
        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].normal[0] = surface->normals[vertexIndex][0];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].normal[1] = surface->normals[vertexIndex][1];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].normal[2] = surface->normals[vertexIndex][2];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
            ((renderer_static_model_t2n3v3_vertex_t *)surface->optimized.vertices)[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
        }
    }
}

/* Source: CoDUOMP.exe 0x00518890..0x00518a89.
 * Exact same-module Mac symbol R_OptimizeSModelSurfATI. Windows proves that
 * the optional ATI element-array payload precedes the interleaved vertices in
 * the selected shared object buffer and that successful ATI allocations are
 * rewritten to storage mode 3 after the object-buffer name is selected. */
qboolean R_OptimizeSModelSurfATI(renderer_static_model_surface_t *surface)
{
    const uint32_t surfaceFlags = surface->shader->surfaceFlags;
    const size_t alignedIndexBytes =
        ((size_t)surface->indexCount * sizeof(*surface->indices) +
         (R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1U)) & ~(size_t)(R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1U);
    size_t vertexBytes;
    size_t allocationBytes;
    size_t allocationOffset;
    int32_t vertexIndex;

    if ((surfaceFlags & R_SMODEL_T2V3_SURFACE_FLAGS_MASK) == 0) {
        surface->surfaceType = R_SURFACE_STATIC_MODEL_T2V3_ATI;
        vertexBytes = (size_t)surface->vertexCount *
                      sizeof(renderer_static_model_t2v3_vertex_t);
    } else if ((surfaceFlags & R_SMODEL_T2N3V3_SURFACE_FLAGS_MASK) == 0) {
        surface->surfaceType = R_SURFACE_STATIC_MODEL_T2N3V3_ATI;
        vertexBytes = (size_t)surface->vertexCount *
                      sizeof(renderer_static_model_t2n3v3_vertex_t);
    } else {
        return qfalse;
    }

    /* 0x005188de..0x005188ee: the plain size is stored first and replaced
     * by the combined size only when ATI element arrays exist. */
    allocationBytes = vertexBytes;
    if (glConfig.elementArrayATIAvailable)
        allocationBytes = vertexBytes + alignedIndexBytes;
    /* 0x00518936: allocationOffset is not initialized; the failure path
     * loads the untouched local before returning. */
    surface->storageSource = R_AllocMemoryATI(
        R_STATIC_VERTEX_MEMORY_PRIMARY, allocationBytes,
        &allocationOffset);
    if (surface->storageSource == R_STATIC_VERTEX_MEMORY_NONE)
        return qfalse;

    if (surface->storageSource == R_STATIC_VERTEX_MEMORY_PRIMARY)
        surface->optimized.atiObjectBuffer = tr.staticVertexMemoryPrimary.base.atiObjectBuffer;
    else
        surface->optimized.atiObjectBuffer = tr.staticVertexMemorySecondary.base.atiObjectBuffer;
    surface->storageSource = R_STATIC_VERTEX_MEMORY_HUNK;

    if (glConfig.elementArrayATIAvailable) {
        surface->backend.ati.vertexOffset =
            (uint32_t)(allocationOffset + alignedIndexBytes);
        surface->backend.ati.indexOffset = (uint32_t)allocationOffset;
        qglUpdateObjectBufferATI(
            surface->optimized.atiObjectBuffer,
            surface->backend.ati.indexOffset,
            (int32_t)((size_t)surface->indexCount *
                      sizeof(*surface->indices)),
            surface->indices, GL_PRESERVE_ATI);
    } else {
        surface->backend.ati.indexOffset = 0;
        surface->backend.ati.vertexOffset = (uint32_t)allocationOffset;
    }

    /* 0x005189a5..0x00518a5b: each arm fills its own block-scoped staging
     * array (both share one frame slot) and forms its pointer before the
     * merged upload call. */
    if (surface->surfaceType == R_SURFACE_STATIC_MODEL_T2V3_ATI) {
        renderer_static_model_t2v3_vertex_t vertices[R_STATIC_MODEL_VERTEX_STAGING_COUNT];

        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
            vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
            vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
            vertices[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
            vertices[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
            vertices[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
        }
        qglUpdateObjectBufferATI(
            surface->optimized.atiObjectBuffer,
            surface->backend.ati.vertexOffset, (int32_t)vertexBytes,
            vertices, GL_PRESERVE_ATI);
    } else {
        renderer_static_model_t2n3v3_vertex_t vertices[R_STATIC_MODEL_VERTEX_STAGING_COUNT];

        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
            vertices[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
            vertices[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
            vertices[vertexIndex].normal[0] = surface->normals[vertexIndex][0];
            vertices[vertexIndex].normal[1] = surface->normals[vertexIndex][1];
            vertices[vertexIndex].normal[2] = surface->normals[vertexIndex][2];
            vertices[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
            vertices[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
            vertices[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
        }
        qglUpdateObjectBufferATI(
            surface->optimized.atiObjectBuffer,
            surface->backend.ati.vertexOffset, (int32_t)vertexBytes,
            vertices, GL_PRESERVE_ATI);
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00518a90..0x00518c16.
 * Exact same-module Mac symbol R_OptimizeSModelSurfARB. The original creates
 * the aligned index buffer first, deletes it if vertex-buffer creation fails,
 * and leaves storageSource unchanged on both success and failure. */
qboolean R_OptimizeSModelSurfARB(renderer_static_model_surface_t *surface)
{
    renderer_static_model_vertex_staging_t staging;
    const size_t alignedIndexBytes =
        ((size_t)surface->indexCount * sizeof(*surface->indices) +
         (R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1U)) & ~(size_t)(R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1U);
    const uint32_t surfaceFlags = surface->shader->surfaceFlags;
    size_t vertexBytes;
    int32_t vertexIndex;

    if ((surfaceFlags & R_SMODEL_T2V3_SURFACE_FLAGS_MASK) == 0) {
        surface->surfaceType = R_SURFACE_STATIC_MODEL_T2V3_ARB;
        vertexBytes = (size_t)surface->vertexCount *
                      sizeof(staging.t2v3[0]);
    } else if ((surfaceFlags & R_SMODEL_T2N3V3_SURFACE_FLAGS_MASK) == 0) {
        surface->surfaceType = R_SURFACE_STATIC_MODEL_T2N3V3_ARB;
        vertexBytes = (size_t)surface->vertexCount *
                      sizeof(staging.t2n3v3[0]);
    } else {
        return qfalse;
    }

    surface->backend.arb.indexBuffer = R_CreateBufferARB(
        GL_ELEMENT_ARRAY_BUFFER_ARB, alignedIndexBytes,
        surface->indices, GL_STATIC_DRAW_ARB);
    if (surface->backend.arb.indexBuffer == 0)
        return qfalse;

    if (surface->surfaceType == R_SURFACE_STATIC_MODEL_T2V3_ARB) {
        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
            staging.t2v3[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
            staging.t2v3[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
            staging.t2v3[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
            staging.t2v3[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
            staging.t2v3[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
        }
        surface->optimized.vertexBuffer = R_CreateBufferARB(
            GL_ARRAY_BUFFER_ARB, vertexBytes, &staging,
            GL_STATIC_DRAW_ARB);
    } else {
        for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex) {
            staging.t2n3v3[vertexIndex].texCoord[0] = surface->texCoords[vertexIndex][0];
            staging.t2n3v3[vertexIndex].texCoord[1] = surface->texCoords[vertexIndex][1];
            staging.t2n3v3[vertexIndex].normal[0] = surface->normals[vertexIndex][0];
            staging.t2n3v3[vertexIndex].normal[1] = surface->normals[vertexIndex][1];
            staging.t2n3v3[vertexIndex].normal[2] = surface->normals[vertexIndex][2];
            staging.t2n3v3[vertexIndex].position[0] = surface->vertices[vertexIndex][0];
            staging.t2n3v3[vertexIndex].position[1] = surface->vertices[vertexIndex][1];
            staging.t2n3v3[vertexIndex].position[2] = surface->vertices[vertexIndex][2];
        }
        surface->optimized.vertexBuffer = R_CreateBufferARB(
            GL_ARRAY_BUFFER_ARB, vertexBytes, &staging,
            GL_STATIC_DRAW_ARB);
    }

    if (surface->optimized.vertexBuffer == 0) {
        qglDeleteBuffersARB(1, &surface->backend.arb.indexBuffer);
        return qfalse;
    }

    return qtrue;
}
