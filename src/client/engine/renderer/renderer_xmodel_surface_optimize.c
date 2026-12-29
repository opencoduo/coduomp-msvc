#include "../animation/dobj.h"
#include "gl_api.h"
#include "gl_state.h"
#include "renderer_vbo.h"

#include <stdint.h>
#include <string.h>

enum {
    XMODEL_NO_SINGLE_BONE = -1,
    XMODEL_GPU_BUFFER_ALIGNMENT = 32,
    XSURFACE_REFRESH_VERTICES = 1,
    XSURFACE_REFRESH_INDICES = 2
};

void XSurfaceOptimize(XSurface *surface, void *(*alloc)(size_t size));

/* Source: CoDUOMP.exe 0x0049f570..0x0049f7c6.
 * Name: same-module Mac symbol XSurfaceRefresh_ARB.  The caller-supplied low
 * two flag bits independently select vertex and index refresh.  Each selected
 * buffer is rebound, orphaned with a null data upload, filled with current
 * surface data, and finally unbound. */
void XSurfaceRefresh_ARB(XSurface *surface, uint32_t refreshFlags)
{
    XSurfaceARBVert vertices[XMODEL_MAX_VERTICES];
    XSurfaceOptimizedDataARB *optimized = surface->optimizedDataARB;
    int32_t vertexIndex;
    uint32_t indexBytes;
    uint32_t vertexBytes;
    XSurfaceTexCoord *texCoords;
    XSurfaceVertexData vertexData;

    if (optimized == NULL) {
        return;
    }

    /* 0x0049f58e..0x0049f714: both upload sizes precede the component
     * copies; both source cursors are read once before the unrolled copy
     * (0x0049f595, 0x0049f5a2) and advance with the vertex index.  The rigid
     * cursor advances through a local copy of the vertex-data union: retail
     * bumps it once per unrolled copy (`add eax,0x18` x4, 0x0049f628..
     * 0x0049f6b0) while the texcoord and destination cursors fold into one
     * add per iteration; a plain pointer local folds all three. */
    indexBytes = (surface->triangleCount * sizeof(surface->triangles[0]) + (XMODEL_GPU_BUFFER_ALIGNMENT - 1)) & ~(XMODEL_GPU_BUFFER_ALIGNMENT - 1);
    vertexBytes = surface->vertexCount * sizeof(vertices[0]);
    vertexData = surface->vertexData;
    texCoords = surface->texCoords;

    for (vertexIndex = 0; vertexIndex < surface->vertexCount; ++vertexIndex, ++texCoords, ++vertexData.rigidVertices) {
        vertices[vertexIndex].texCoord[0] = (*texCoords)[0];
        vertices[vertexIndex].texCoord[1] = (*texCoords)[1];
        vertices[vertexIndex].rigidVertex.normal[0] = vertexData.rigidVertices->normal[0];
        vertices[vertexIndex].rigidVertex.normal[1] = vertexData.rigidVertices->normal[1];
        vertices[vertexIndex].rigidVertex.normal[2] = vertexData.rigidVertices->normal[2];
        vertices[vertexIndex].rigidVertex.position[0] = vertexData.rigidVertices->position[0];
        vertices[vertexIndex].rigidVertex.position[1] = vertexData.rigidVertices->position[1];
        vertices[vertexIndex].rigidVertex.position[2] = vertexData.rigidVertices->position[2];
    }

    if ((refreshFlags & XSURFACE_REFRESH_INDICES) != 0U) {
        qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB,
                         optimized->indexBuffer);
        qglBufferDataARB(GL_ELEMENT_ARRAY_BUFFER_ARB, indexBytes, NULL,
                         GL_STATIC_DRAW_ARB);
        qglBufferDataARB(GL_ELEMENT_ARRAY_BUFFER_ARB, indexBytes,
                         surface->triangles, GL_STATIC_DRAW_ARB);
        qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);
    }

    if ((refreshFlags & XSURFACE_REFRESH_VERTICES) != 0U) {
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, optimized->vertexBuffer);
        qglBufferDataARB(GL_ARRAY_BUFFER_ARB, vertexBytes, NULL,
                         GL_STATIC_DRAW_ARB);
        qglBufferDataARB(GL_ARRAY_BUFFER_ARB, vertexBytes, vertices,
                         GL_STATIC_DRAW_ARB);
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    }
}

/* Source: CoDUOMP.exe 0x0049f7d0..0x0049f7fb, exporter-gap recovery.
 * Role-derived name: the Windows compiler emits this unreferenced wrapper
 * immediately after XSurfaceRefresh_ARB.  Its two live renderer callers inline
 * the same xmodel-surfaces traversal, while the Mac build does not retain a
 * corresponding standalone symbol. */
void XModelSurfsRefresh_ARB(XModelSurfsData *surfs,
                            uint32_t refreshFlags)
{
    XSurface **surfaces = surfs->surfaces;
    int surfaceCount = surfs->surfaceCount;
    int surfaceIndex;

    for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
        XSurfaceRefresh_ARB(surfaces[surfaceIndex], refreshFlags);
}

/* Source: CoDUOMP.exe 0x0049f800..0x0049f8fa.
 * Name: same-module Mac symbol R_OptimizeRigidXSurfaceARB.  The 2 MiB local
 * vertex staging area, 32-byte interleaved stride, aligned index byte count,
 * GL targets/usages, failure cleanup, and two-handle result layout are all
 * direct machine-code facts. */
void R_OptimizeRigidXSurfaceARB(XSurface *surface,
                                void *(*alloc)(size_t size))
{
    XSurfaceARBVert vertices[XMODEL_MAX_VERTICES];
    int vertexIndex;
    int indexBytes;
    int vertexBytes;
    uint32_t indexBuffer;
    uint32_t vertexBuffer;
    XSurfaceTexCoord *texCoords;
    XSurfaceRigidVert *rigidVertices;
    XSurfaceOptimizedDataARB *optimized;

    if (surface->optimizedDataARB != NULL) {
        return;
    }

    indexBytes = (surface->triangleCount * sizeof(surface->triangles[0]) +
                  (XMODEL_GPU_BUFFER_ALIGNMENT - 1)) &
                 ~(XMODEL_GPU_BUFFER_ALIGNMENT - 1);
    vertexBytes = surface->vertexCount * sizeof(vertices[0]);

    rigidVertices = surface->vertexData.rigidVertices;
    texCoords = surface->texCoords;
    for (vertexIndex = 0; vertexIndex < surface->vertexCount;
         ++rigidVertices, ++texCoords, ++vertexIndex) {
        vertices[vertexIndex].texCoord[0] = (*texCoords)[0];
        vertices[vertexIndex].texCoord[1] = (*texCoords)[1];
        vertices[vertexIndex].rigidVertex.normal[0] = rigidVertices->normal[0];
        vertices[vertexIndex].rigidVertex.normal[1] = rigidVertices->normal[1];
        vertices[vertexIndex].rigidVertex.normal[2] = rigidVertices->normal[2];
        vertices[vertexIndex].rigidVertex.position[0] = rigidVertices->position[0];
        vertices[vertexIndex].rigidVertex.position[1] = rigidVertices->position[1];
        vertices[vertexIndex].rigidVertex.position[2] = rigidVertices->position[2];
    }

    indexBuffer = R_CreateBufferARB(
        GL_ELEMENT_ARRAY_BUFFER_ARB, indexBytes, surface->triangles,
        GL_STATIC_DRAW_ARB);
    if (indexBuffer == 0) {
        return;
    }

    vertexBuffer = R_CreateBufferARB(
        GL_ARRAY_BUFFER_ARB, vertexBytes, vertices, GL_STATIC_DRAW_ARB);
    if (vertexBuffer == 0) {
        qglDeleteBuffersARB(1, &indexBuffer);
        return;
    }

    optimized = alloc(sizeof(*optimized));
    optimized->indexBuffer = indexBuffer;
    optimized->vertexBuffer = vertexBuffer;
    surface->optimizedDataARB = optimized;
}

/* Source: CoDUOMP.exe 0x0049f900..0x0049fa0d.
 * Name: same-module Mac symbol R_OptimizeRigidXSurfaceNV.  The source first
 * reserves an aligned interleaved-vertex range from either renderer static
 * pool, falling back to Hunk_AllocAlignInternal, then records the selected source and
 * copies each 8-byte texcoord plus 24-byte rigid vertex into a 32-byte slot.
 * Retail reloads interleavedVertices before every store (0x0049f9a5..). */
void R_OptimizeRigidXSurfaceNV(XSurface *surface,
                               void *(*alloc)(size_t size))
{
    XSurfaceOptimizedDataNV *optimized;
    int vertexIndex;
    XSurfaceTexCoord *texCoords;
    XSurfaceRigidVert *rigidVertices;

    if (surface->optimizedDataNV != NULL) {
        return;
    }

    optimized = alloc(sizeof(*optimized));
    optimized->memorySource = R_AllocMemoryNV(
        R_STATIC_VERTEX_MEMORY_PRIMARY,
        surface->vertexCount * sizeof(XSurfaceARBVert),
        &optimized->interleavedVertices);

    rigidVertices = surface->vertexData.rigidVertices;
    texCoords = surface->texCoords;
    for (vertexIndex = 0; vertexIndex < surface->vertexCount;
         ++rigidVertices, ++texCoords, ++vertexIndex) {
        ((XSurfaceARBVert *)optimized->interleavedVertices)[vertexIndex].texCoord[0] = (*texCoords)[0];
        ((XSurfaceARBVert *)optimized->interleavedVertices)[vertexIndex].texCoord[1] = (*texCoords)[1];
        ((XSurfaceARBVert *)optimized->interleavedVertices)[vertexIndex].rigidVertex.normal[0] = rigidVertices->normal[0];
        ((XSurfaceARBVert *)optimized->interleavedVertices)[vertexIndex].rigidVertex.normal[1] = rigidVertices->normal[1];
        ((XSurfaceARBVert *)optimized->interleavedVertices)[vertexIndex].rigidVertex.normal[2] = rigidVertices->normal[2];
        ((XSurfaceARBVert *)optimized->interleavedVertices)[vertexIndex].rigidVertex.position[0] = rigidVertices->position[0];
        ((XSurfaceARBVert *)optimized->interleavedVertices)[vertexIndex].rigidVertex.position[1] = rigidVertices->position[1];
        ((XSurfaceARBVert *)optimized->interleavedVertices)[vertexIndex].rigidVertex.position[2] = rigidVertices->position[2];
    }

    surface->optimizedDataNV = optimized;
}

/* Source: CoDUOMP.exe 0x0049fa10..0x0049fb76.
 * Name: same-module Mac symbol R_OptimizeRigidXSurfaceATI.  This backend
 * reserves a combined aligned range in one of the renderer's two ATI object
 * buffers, optionally uploads the aligned triangle block, then uploads the
 * same 32-byte interleaved rigid vertices used by the ARB/NV paths. */
void R_OptimizeRigidXSurfaceATI(XSurface *surface,
                                void *(*alloc)(size_t size))
{
    XSurfaceARBVert vertices[XMODEL_MAX_VERTICES];
    int indexBytes;
    int vertexBytes;
    size_t indexOffset;
    renderer_static_vertex_memory_source_t memorySource;
    XSurfaceOptimizedDataATI *optimized;
    int vertexIndex;
    XSurfaceTexCoord *texCoords;
    XSurfaceRigidVert *rigidVertices;

    if (surface->optimizedDataATI != NULL) {
        return;
    }

    if (glConfig.elementArrayATIAvailable) {
        indexBytes = (surface->triangleCount * sizeof(surface->triangles[0]) +
                      (XMODEL_GPU_BUFFER_ALIGNMENT - 1)) &
                     ~(XMODEL_GPU_BUFFER_ALIGNMENT - 1);
    } else {
        indexBytes = 0;
    }
    vertexBytes = surface->vertexCount * sizeof(vertices[0]);

    memorySource = R_AllocMemoryATI(R_STATIC_VERTEX_MEMORY_PRIMARY,
                                    vertexBytes + indexBytes, &indexOffset);
    if (memorySource == R_STATIC_VERTEX_MEMORY_NONE) {
        return;
    }

    optimized = alloc(sizeof(*optimized));
    optimized->memorySource = R_STATIC_VERTEX_MEMORY_HUNK;
    if (memorySource == R_STATIC_VERTEX_MEMORY_PRIMARY)
        optimized->objectBuffer = tr.staticVertexMemoryPrimary.base.atiObjectBuffer;
    else
        optimized->objectBuffer = tr.staticVertexMemorySecondary.base.atiObjectBuffer;
    optimized->indexOffset = indexOffset;
    optimized->vertexOffset = indexOffset + indexBytes;

    rigidVertices = surface->vertexData.rigidVertices;
    texCoords = surface->texCoords;
    for (vertexIndex = 0; vertexIndex < surface->vertexCount;
         ++rigidVertices, ++texCoords, ++vertexIndex) {
        vertices[vertexIndex].texCoord[0] = (*texCoords)[0];
        vertices[vertexIndex].texCoord[1] = (*texCoords)[1];
        vertices[vertexIndex].rigidVertex.normal[0] = rigidVertices->normal[0];
        vertices[vertexIndex].rigidVertex.normal[1] = rigidVertices->normal[1];
        vertices[vertexIndex].rigidVertex.normal[2] = rigidVertices->normal[2];
        vertices[vertexIndex].rigidVertex.position[0] = rigidVertices->position[0];
        vertices[vertexIndex].rigidVertex.position[1] = rigidVertices->position[1];
        vertices[vertexIndex].rigidVertex.position[2] = rigidVertices->position[2];
    }

    if (indexBytes) {
        qglUpdateObjectBufferATI(optimized->objectBuffer, optimized->indexOffset,
                                 indexBytes, surface->triangles, GL_PRESERVE_ATI);
    }
    qglUpdateObjectBufferATI(optimized->objectBuffer, optimized->vertexOffset,
                             vertexBytes, vertices, GL_PRESERVE_ATI);
    surface->optimizedDataATI = optimized;
}

/* Source: CoDUOMP.exe 0x0049fb80..0x0049fbf0.
 * Name: same-module Mac symbol XModelOptimize. Retail reads the surface count
 * and array once and inlines XSurfaceOptimize. */
void XModelOptimize(XModelSurfsData *surfs,
                    void *(*alloc)(size_t size))
{
    int surfaceCount = surfs->surfaceCount;
    XSurface **surfaces = surfs->surfaces;
    int surfaceIndex;

    for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
        XSurfaceOptimize(surfaces[surfaceIndex], alloc);
}

/* Source: CoDUOMP.exe 0x0049fbf0..0x0049fc3a, exporter-gap recovery.
 * Name: same-module Mac symbol XSurfaceOptimize. */
void XSurfaceOptimize(XSurface *surface,
                      void *(*alloc)(size_t size))
{
    if (surface->boneIndex == XMODEL_NO_SINGLE_BONE) {
        return;
    }
    if (glConfig.vertexBufferObjectAvailable != qfalse) {
        R_OptimizeRigidXSurfaceARB(surface, alloc);
    } else if (glConfig.vertexArrayRangeMode !=
               R_VERTEX_ARRAY_RANGE_NONE) {
        R_OptimizeRigidXSurfaceNV(surface, alloc);
    } else if (glConfig.vertexArrayObjectATIAvailable != qfalse) {
        R_OptimizeRigidXSurfaceATI(surface, alloc);
    }
}

