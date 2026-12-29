#ifndef RENDERER_VBO_C_DECLS
#define RENDERER_VBO_C_DECLS
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "renderer_cvars.h"
#include "qcommon/hunk.h"
#include "../platform/crt_boundary.h"

#include <string.h>

enum {
    R_DEFAULT_NV_AGP_MEMORY_BYTES = 13 * 1024 * 1024
};

/* 0x005b9bbc = float32 0x35800000 = 2^-20. */
#define R_BYTES_TO_MEGABYTES (1.0f / (1024 * 1024))
#endif /* RENDERER_VBO_C_DECLS */

#if !defined(RENDERER_VBO_C_PIECE) || RENDERER_VBO_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004c39e0..0x004c3b0b.
 * Name and source-level renderer helper calls: exact same-module Mac symbol
 * R_VboRefresh_f and its call graph. The command is registered as
 * "r_vbo_refresh" at 0x004c4dc2..0x004c4dd7 and its usage string proves the
 * seven accepted component names. */
void R_VboRefresh_f(void)
{
    int32_t argumentCount;
    int32_t argumentIndex;
    const char *argument;

    if (tr.world == NULL || !glConfig.vertexBufferObjectAvailable)
        return;

    argumentCount = Cmd_Argc();
    for (argumentIndex = 1; argumentIndex < argumentCount;
         ++argumentIndex) {
        argument = Cmd_Argv(argumentIndex);

        if (coduo_crt_stricmp(argument, "world") == 0) {
            R_RefreshOptimizedWorldSurfaces_ARB();
        } else if (coduo_crt_stricmp(argument, "smodels") == 0) {
            R_RefreshStaticModels_ARB(R_VBO_REFRESH_ALL);
        } else if (coduo_crt_stricmp(argument, "sverts") == 0) {
            R_RefreshStaticModels_ARB(R_VBO_REFRESH_VERTICES);
        } else if (coduo_crt_stricmp(argument, "sindexes") == 0) {
            R_RefreshStaticModels_ARB(R_VBO_REFRESH_INDEXES);
        } else if (coduo_crt_stricmp(argument, "xmodels") == 0) {
            R_RefreshXModels_ARB(R_VBO_REFRESH_ALL);
        } else if (coduo_crt_stricmp(argument, "xverts") == 0) {
            R_RefreshXModels_ARB(R_VBO_REFRESH_VERTICES);
        } else if (coduo_crt_stricmp(argument, "xindexes") == 0) {
            R_RefreshXModels_ARB(R_VBO_REFRESH_INDEXES);
        } else {
            break;
        }
    }

    if (argumentCount == 1 || argumentIndex < argumentCount)
        ri.Printf(R_PRINT_ALL,
                  "usage: r_vbo_refresh [list], where list is one or more "
                  "of world, smodels, sverts, sindexes, xmodels, xverts, and "
                  "xindexes\n");
}
#endif

#if !defined(RENDERER_VBO_C_PIECE) || RENDERER_VBO_C_PIECE == 2
/* Order-chosen placeholder: retail region-2 word 0x0389fea0 is unreferenced (CoD 1 has the same
 * word at 0x0146019c); it lies between the tr_backend and tr_vbo users, and this unit (piece 2 only) is the owner
 * that reproduces retail's region-2 layout. No source name is known. */
static int32_t r_vboUnused = 0;

/* Source: CoDUOMP.exe 0x004c8820..0x004c888c.
 *
 * Name: same-module Mac symbol R_CreateBufferARB.
 *
 * The original does not call glGenBuffersARB: legacy ARB buffer objects are
 * created by binding a previously unused nonzero name. Choosing a name above
 * both renderer serials prevents a front-end allocation from reusing a name
 * still represented by the render command currently executing. */
uint32_t R_CreateBufferARB(uint32_t target, size_t size, const void *data,
                           uint32_t usage)
{
    uint32_t serial = (uint32_t)tr.dynamicBufferFrameSerial;
    uint32_t buffer;
    uint32_t error;

    if ((int32_t)serial < tr.dynamicBufferMaxFrameSerial)
        serial = (uint32_t)tr.dynamicBufferMaxFrameSerial;
    /* INC EAX at 0x004c8832 has defined modulo-2^32 behavior. */
    serial += 1u;
    tr.dynamicBufferFrameSerial = (int32_t)serial;

    buffer = serial;
    qglBindBufferARB(target, buffer);
    (void)qglGetError();
    qglBufferDataARB(target, size, data, usage);
    error = qglGetError();
    qglBindBufferARB(target, 0);

    if (error != GL_NO_ERROR) {
        qglDeleteBuffersARB(1, &buffer);
        return 0;
    }

    return buffer;
}

/* Source: CoDUOMP.exe 0x004c8890..0x004c8992.
 *
 * Name: same-module Mac symbol R_DeleteBuffersARB.
 *
 * Buffer names form the dense interval [1, max(serials)]. The pointer resets
 * match the exact fixed-function array descriptors installed by the original
 * before it deletes that interval. */
void R_DeleteBuffersARB(void)
{
    int32_t textureUnit;
    int32_t lastBuffer;
    uint32_t buffer;

    if (glConfig.vertexBufferObjectAvailable == qfalse)
        return;

    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);

    for (textureUnit = glConfig.maxActiveTextures - 1;
         textureUnit >= 0;
         --textureUnit) {
        GL_SelectTexture(textureUnit);
        qglTexCoordPointer(2, GL_FLOAT, 0, NULL);
    }

    qglNormalPointer(GL_FLOAT, 0, NULL);
    qglColorPointer(4, GL_UNSIGNED_BYTE, 0, NULL);
    qglVertexPointer(3, GL_FLOAT, 0, NULL);

    lastBuffer = tr.dynamicBufferFrameSerial > tr.dynamicBufferMaxFrameSerial
        ? tr.dynamicBufferFrameSerial : tr.dynamicBufferMaxFrameSerial;

    for (buffer = 1;
         (int32_t)buffer <= lastBuffer;
         ++buffer) {
        qglDeleteBuffersARB(1, &buffer);
    }

    tr.dynamicBufferFrameSerial = 0;
    tr.dynamicBufferMaxFrameSerial = 0;
}

/* Source: CoDUOMP.exe 0x004c89a0..0x004c8a16.
 * its body is
 * also inlined byte-for-byte into R_OptimizeRigidXSurfaceNV at 0x0049f918.
 * Name and source-level boundary: same-module Mac R_AllocMemoryNV and its call
 * graph. The strict-less-than pool test is intentional: an allocation ending
 * exactly at either limit falls through to the next source. */
renderer_static_vertex_memory_source_t R_AllocMemoryNV(
    renderer_static_vertex_memory_source_t firstSource, int size,
    uint8_t **memory)
{
    size = (size + R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1) &
           ~(R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1);

    /* A failed primary request falls through to the secondary pool; any
     * other first source goes straight to the hunk. This control shape is
     * what LTCG inlines into the static-model and XSurface optimizers. */
    if (firstSource == R_STATIC_VERTEX_MEMORY_PRIMARY) {
        if (tr.staticVertexMemoryPrimary.used + size <
            tr.staticVertexMemoryPrimary.limit) {
            *memory = tr.staticVertexMemoryPrimary.base.address +
                      tr.staticVertexMemoryPrimary.used;
            tr.staticVertexMemoryPrimary.used += size;
            return R_STATIC_VERTEX_MEMORY_PRIMARY;
        }
    } else if (firstSource != R_STATIC_VERTEX_MEMORY_SECONDARY) {
        goto hunk;
    }

    if (tr.staticVertexMemorySecondary.used + size <
        tr.staticVertexMemorySecondary.limit) {
        *memory = tr.staticVertexMemorySecondary.base.address +
                  tr.staticVertexMemorySecondary.used;
        tr.staticVertexMemorySecondary.used += size;
        return R_STATIC_VERTEX_MEMORY_SECONDARY;
    }

hunk:
    *memory = Hunk_AllocInternal(size);
    return R_STATIC_VERTEX_MEMORY_HUNK;
}

/* Source: CoDUOMP.exe 0x004c8a20..0x004c8a8d.
 * its body is
 * also inlined into R_OptimizeRigidXSurfaceATI at 0x0049fa41. Name and source-level
 * boundary: same-module Mac R_AllocMemoryATI and its call graph. Unlike the NV
 * allocator, ATI accepts an allocation ending exactly at the pool limit and
 * has no hunk fallback. */
renderer_static_vertex_memory_source_t R_AllocMemoryATI(
    renderer_static_vertex_memory_source_t firstSource, int size,
    size_t *offset)
{
    size = (size + R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1) &
           ~(R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1);

    /* As in R_AllocMemoryNV, a failed primary request falls through to the
     * secondary pool and any other first source fails immediately. */
    if (firstSource == R_STATIC_VERTEX_MEMORY_PRIMARY) {
        if (tr.staticVertexMemoryPrimary.used + size <=
            tr.staticVertexMemoryPrimary.limit) {
            *offset = tr.staticVertexMemoryPrimary.used;
            tr.staticVertexMemoryPrimary.used += size;
            return R_STATIC_VERTEX_MEMORY_PRIMARY;
        }
    } else if (firstSource != R_STATIC_VERTEX_MEMORY_SECONDARY) {
        return R_STATIC_VERTEX_MEMORY_NONE;
    }

    if (tr.staticVertexMemorySecondary.used + size <=
        tr.staticVertexMemorySecondary.limit) {
        *offset = tr.staticVertexMemorySecondary.used;
        tr.staticVertexMemorySecondary.used += size;
        return R_STATIC_VERTEX_MEMORY_SECONDARY;
    }

    return R_STATIC_VERTEX_MEMORY_NONE;
}

/* Source: CoDUOMP.exe 0x004c8a90..0x004c8f12.
 *
 * Name and source-level boundary: same-module Mac symbol R_InitAllocators.
 *
 * The legacy messages intentionally receive each cvar float promoted to
 * double even though their original format strings use "%i". That mismatch
 * is present in the executable and is retained rather than silently repaired. */
void R_InitAllocators(void)
{
    float agpMegabytes;
    float videoMegabytes;
    float backendMegabytes;
    qboolean secondaryWasPreallocated = qfalse;

    tr.defaultStorageMode = R_STATIC_VERTEX_MEMORY_HUNK;
    tr.stageIteratorFunc = RB_StageIteratorGeneric;

    if (r_optimize->integer == 0)
        return;

    /* 0x004c8ac6..0x004c8ae8: one zero register per pool (ECX secondary,
     * EDX primary), two inlined 12-byte memsets interleaved. */
    memset(&tr.staticVertexMemorySecondary, 0, sizeof(tr.staticVertexMemorySecondary));
    memset(&tr.staticVertexMemoryPrimary, 0, sizeof(tr.staticVertexMemoryPrimary));

    if (r_mem_manual->integer != 0) {
        agpMegabytes = r_mem_agp->value;
        videoMegabytes = r_mem_video->value;
        backendMegabytes = r_mem_backend->value;

        /* 0x004c8b19..0x004c8bc5: only the manual sizes reach the backend
         * clamp; every automatic path continues past it. */
        if (backendMegabytes < 1.0f)
            backendMegabytes = 1.0f;
        else if (backendMegabytes > 32.0f)
            backendMegabytes = 32.0f;
    } else {
        /* 0x004c8bca: each automatic arm assigns the backend size; MSVC
         * hoists the three stores into one, and the extra references order
         * the frame slots agp, backend, video. */
        if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE) {
            agpMegabytes = 13.0f;
            backendMegabytes = 1.0f;
            tr.staticVertexMemorySecondary.limit =
                R_DEFAULT_NV_AGP_MEMORY_BYTES;
            tr.staticVertexMemorySecondary.base.address = qwglAllocateMemoryNV(
                (int32_t)R_DEFAULT_NV_AGP_MEMORY_BYTES,
                0.0f, 0.0f, 0.5f);

            if (tr.staticVertexMemorySecondary.base.address != NULL) {
                secondaryWasPreallocated = qtrue;
            } else {
                ri.Printf(
                    R_PRINT_ALL,
                    "^3No AGP memory available for video card to use with "
                    "NV_vertex_array_range.\n"
                    "^3This is usually because the motherboard has no AGP "
                    "drivers installed,\n"
                    "^3forcing the video card to use PCI mode.\n");
                agpMegabytes = 0.0f;
                videoMegabytes = 13.0f;
                /* 0x004c8c2d: retail stores the backend size again here. */
                backendMegabytes = 1.0f;
                tr.staticVertexMemorySecondary.limit = 0;
            }
        } else {
            agpMegabytes = 1.0f;
            videoMegabytes = 12.0f;
            backendMegabytes = 1.0f;
        }
    }

    if (!secondaryWasPreallocated && videoMegabytes > 0.0f) {
        const uint32_t negativeBytes = (uint32_t)(int32_t)(
            videoMegabytes * -1048576.0f);
        const uint32_t alignedBytes =
            (31U - negativeBytes) & ~(uint32_t)31U;

        tr.staticVertexMemoryPrimary.limit = alignedBytes;

        if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE) {
            tr.staticVertexMemoryPrimary.base.address = qwglAllocateMemoryNV(
                (int32_t)alignedBytes, 0.0f, 0.0f, 1.0f);
            if (tr.staticVertexMemoryPrimary.base.address != NULL) {
                ri.Printf(R_PRINT_ALL,
                          "Allocated %i MB of video memory for vertex data\n",
                          (double)videoMegabytes);
                tr.staticVertexMemoryPrimary.used = 0;
            } else {
                ri.Printf(
                    R_PRINT_WARNING,
                    "Failed to allocate %i MB of video memory for vertex data\n",
                    (double)videoMegabytes);
                tr.staticVertexMemoryPrimary.limit = 0;
            }
        } else if (glConfig.vertexArrayObjectATIAvailable) {
            tr.staticVertexMemoryPrimary.base.atiObjectBuffer =
                qglNewObjectBufferATI((int32_t)alignedBytes, NULL,
                                      GL_STATIC_ATI);
            if (tr.staticVertexMemoryPrimary.base.atiObjectBuffer != 0) {
                ri.Printf(R_PRINT_ALL,
                          "Allocated %i MB of static buffers\n",
                          (double)videoMegabytes);
                tr.staticVertexMemoryPrimary.used = 0;
            } else {
                ri.Printf(R_PRINT_WARNING,
                          "Failed to allocate %i MB of static buffers\n",
                          (double)videoMegabytes);
                tr.staticVertexMemoryPrimary.limit = 0;
            }
        } else {
            tr.staticVertexMemoryPrimary.limit = 0;
        }
    }

    if (agpMegabytes > 0.0f) {
        const uint32_t negativeBytes = (uint32_t)(int32_t)(
            agpMegabytes * -1048576.0f);
        const uint32_t alignedBytes =
            (31U - negativeBytes) & ~(uint32_t)31U;

        tr.staticVertexMemorySecondary.limit = alignedBytes;

        if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE) {
            if (tr.staticVertexMemorySecondary.base.address == NULL) {
                tr.staticVertexMemorySecondary.base.address = qwglAllocateMemoryNV(
                    (int32_t)alignedBytes, 0.0f, 0.0f, 0.5f);
            }

            if (tr.staticVertexMemorySecondary.base.address != NULL) {
                ri.Printf(R_PRINT_ALL,
                          "Allocated %i MB of AGP memory for vertex data\n",
                          (double)agpMegabytes);
                tr.staticVertexMemorySecondary.used = 0;
            } else {
                ri.Printf(
                    R_PRINT_WARNING,
                    "Failed to allocate %i MB of AGP memory for vertex data\n",
                    (double)agpMegabytes);
                tr.staticVertexMemorySecondary.limit = 0;
            }
        } else if (glConfig.vertexArrayObjectATIAvailable) {
            tr.staticVertexMemorySecondary.base.atiObjectBuffer =
                qglNewObjectBufferATI((int32_t)alignedBytes, NULL,
                                      GL_DYNAMIC_ATI);
            if (tr.staticVertexMemorySecondary.base.atiObjectBuffer != 0) {
                ri.Printf(R_PRINT_ALL,
                          "Allocated %i MB of dynamic buffers\n",
                          (double)agpMegabytes);
                tr.staticVertexMemorySecondary.used = 0;
            } else {
                ri.Printf(R_PRINT_WARNING,
                          "Failed to allocate %i MB of dynamic buffers\n",
                          (double)agpMegabytes);
                tr.staticVertexMemorySecondary.limit = 0;
            }
        } else {
            tr.staticVertexMemorySecondary.limit = 0;
        }
    }

    if (glConfig.vertexBufferObjectAvailable) {
        uint32_t negativeBytes;
        uint32_t alignedBytes;

        backEnd.dynamicBuffer.storage.glBuffer = 0;
        backEnd.dynamicBuffer.currentOffset = 0;
        backEnd.dynamicBuffer.capacity = 0;

        if (r_optimizeBackend->integer == 0)
            return;

        tr.stageIteratorFunc = RB_StageIteratorGenericARB;
        if (tr.vboStreamDraw)
            return;

        negativeBytes = (uint32_t)(int32_t)(
            backendMegabytes * -1048576.0f);
        alignedBytes =
            (31U - negativeBytes) & ~(uint32_t)31U;
        backEnd.dynamicBuffer.capacity = (int32_t)alignedBytes;

        if (backEnd.dynamicBuffer.capacity < 0) {
            backEnd.dynamicBuffer.capacity = 0;
            return;
        }
        if (backEnd.dynamicBuffer.capacity <= 0)
            return;

        backEnd.dynamicBuffer.storage.glBuffer = R_CreateBufferARB(
            GL_ARRAY_BUFFER_ARB, (size_t)backEnd.dynamicBuffer.capacity,
            NULL, GL_DYNAMIC_DRAW_ARB);
        return;
    }

    {
        const uint32_t negativeBytes = (uint32_t)(int32_t)(
            backendMegabytes * -1048576.0f);
        const uint32_t alignedBytes =
            (31U - negativeBytes) & ~(uint32_t)31U;
        backEnd.dynamicBuffer.capacity = (int32_t)alignedBytes;
    }
    backEnd.dynamicBuffer.currentOffset = 0;

    /* 0x004c8e45/0x004c8e50: two separate tests, both reaching the ARB
     * path's shared capacity-reset return at 0x004c8dec. */
    if (backEnd.dynamicBuffer.capacity < 0) {
        backEnd.dynamicBuffer.capacity = 0;
        return;
    }
    if (r_optimizeBackend->integer == 0) {
        backEnd.dynamicBuffer.capacity = 0;
        return;
    }
    if (backEnd.dynamicBuffer.capacity <= 0)
        return;

    if (tr.staticVertexMemorySecondary.limit != 0) {
        /* Signed limit test; the storage dword is copied whatever the
         * backend (0x004c8e64..0x004c8e80). */
        if (backEnd.dynamicBuffer.capacity > tr.staticVertexMemorySecondary.limit)
            backEnd.dynamicBuffer.capacity = tr.staticVertexMemorySecondary.limit;

        tr.staticVertexMemorySecondary.used = backEnd.dynamicBuffer.capacity;
        backEnd.dynamicBuffer.storage.address = tr.staticVertexMemorySecondary.base.address;

        if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE &&
            glConfig.fenceNVAvailable) {
            tr.defaultStorageMode = R_STATIC_VERTEX_MEMORY_SECONDARY;
            tr.stageIteratorFunc = RB_StageIteratorGenericNV;
            return;
        }
    } else if (tr.staticVertexMemoryPrimary.limit != 0) {
        /* Signed limit test; the storage dword is copied whatever the
         * backend (0x004c8eb4..0x004c8ed0). */
        if (backEnd.dynamicBuffer.capacity > tr.staticVertexMemoryPrimary.limit)
            backEnd.dynamicBuffer.capacity = tr.staticVertexMemoryPrimary.limit;

        /* 0x004c8ebf: the base is loaded (ECX) before the used store. */
        backEnd.dynamicBuffer.storage.address = tr.staticVertexMemoryPrimary.base.address;
        tr.staticVertexMemoryPrimary.used = backEnd.dynamicBuffer.capacity;

        if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE &&
            glConfig.fenceNVAvailable) {
            tr.defaultStorageMode = R_STATIC_VERTEX_MEMORY_PRIMARY;
            tr.stageIteratorFunc = RB_StageIteratorGenericNV;
            return;
        }
    } else {
        return;
    }

    if (glConfig.vertexArrayObjectATIAvailable)
        tr.stageIteratorFunc = RB_StageIteratorGenericATI;
}

/* Source: CoDUOMP.exe 0x004c8f20..0x004c9077.
 * Name and source-level boundary: same-module Mac symbol
 * R_ShutdownAllocators. */
void R_ShutdownAllocators(void)
{
    if (glState.currentStorageMode != R_STATIC_VERTEX_MEMORY_HUNK) {
        if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE) {
            if (glConfig.vertexArrayRangeMode == R_VERTEX_ARRAY_RANGE_NV)
                qglDisableClientState(GL_VERTEX_ARRAY_RANGE_NV);
            else
                qglDisableClientState(
                    GL_VERTEX_ARRAY_RANGE_WITHOUT_FLUSH_NV);

            qglVertexPointer(tess.vertexComponentCount, GL_FLOAT, 0, tess.xyz);
            qglNormalPointer(GL_FLOAT, 0, tess.stageNormals);
            qglTexCoordPointer(2, GL_FLOAT, 0, tess.activeTexCoords[0]);
            qglColorPointer(4, GL_UNSIGNED_BYTE, 0,
                            tess.stageVertexColors);
        } else if (glConfig.vertexArrayObjectATIAvailable) {
            qglVertexPointer(tess.vertexComponentCount, GL_FLOAT, 0, tess.xyz);
            qglNormalPointer(GL_FLOAT, (int32_t)sizeof(vec3_t),
                             tess.stageNormals);
            qglTexCoordPointer(2, GL_FLOAT, 0, tess.activeTexCoords[0]);
        }

        glState.currentStorageMode = R_STATIC_VERTEX_MEMORY_HUNK;
    }

    if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE) {
        if (tr.staticVertexMemorySecondary.base.address != NULL) {
            qwglFreeMemoryNV(tr.staticVertexMemorySecondary.base.address);
            tr.staticVertexMemorySecondary.base.address = NULL;
            tr.staticVertexMemorySecondary.limit = 0;
        }

        if (tr.staticVertexMemoryPrimary.base.address != NULL) {
            qwglFreeMemoryNV(tr.staticVertexMemoryPrimary.base.address);
            tr.staticVertexMemoryPrimary.base.address = NULL;
            tr.staticVertexMemoryPrimary.limit = 0;
        }
        return;
    }

    if (glConfig.vertexArrayObjectATIAvailable) {
        if (tr.staticVertexMemorySecondary.base.atiObjectBuffer != 0) {
            qglFreeObjectBufferATI(
                tr.staticVertexMemorySecondary.base.atiObjectBuffer);
            tr.staticVertexMemorySecondary.base.atiObjectBuffer = 0;
            tr.staticVertexMemorySecondary.limit = 0;
        }

        if (tr.staticVertexMemoryPrimary.base.atiObjectBuffer != 0) {
            qglFreeObjectBufferATI(
                tr.staticVertexMemoryPrimary.base.atiObjectBuffer);
            tr.staticVertexMemoryPrimary.base.atiObjectBuffer = 0;
            tr.staticVertexMemoryPrimary.limit = 0;
        }
    }
}

/* Source: CoDUOMP.exe 0x004c9080..0x004c9133, repaired from the executable
 * gap after R_ShutdownAllocators.
 * Name: the R_Register command binding for "r_meminfo" and the same-module
 * Mac symbol R_MemInfo_f. */
void R_MemInfo_f(void)
{
    ri.Printf(R_PRINT_ALL, "AGP:   %.2f / %.2f MB (%.1f%%)\n",
              tr.staticVertexMemorySecondary.used * R_BYTES_TO_MEGABYTES,
              tr.staticVertexMemorySecondary.limit * R_BYTES_TO_MEGABYTES,
              tr.staticVertexMemorySecondary.limit
                  ? tr.staticVertexMemorySecondary.used * 100.0f /
                        tr.staticVertexMemorySecondary.limit
                  : 0.0f);
    ri.Printf(R_PRINT_ALL, "Video: %.2f / %.2f MB (%.1f%%)\n",
              tr.staticVertexMemoryPrimary.used * R_BYTES_TO_MEGABYTES,
              tr.staticVertexMemoryPrimary.limit * R_BYTES_TO_MEGABYTES,
              tr.staticVertexMemoryPrimary.limit
                  ? tr.staticVertexMemoryPrimary.used * 100.0f /
                        tr.staticVertexMemoryPrimary.limit
                  : 0.0f);
}
#endif

#if !defined(RENDERER_VBO_C_PIECE) || RENDERER_VBO_C_PIECE == 3
/* Source: CoDUOMP.exe 0x004eb860..0x004eb8a5.
 * Name: exact same-module Mac symbol RB_SelectStorageATI. Static ATI object
 * buffers install their own array objects; only the dynamic tessellation
 * storage needs the client-array pointers restored here. */
void RB_SelectStorageATI(renderer_static_vertex_memory_source_t storageMode)
{
    if (storageMode != R_STATIC_VERTEX_MEMORY_HUNK)
        return;

    qglVertexPointer(tess.vertexComponentCount, GL_FLOAT, 0, tess.xyz);
    qglNormalPointer(GL_FLOAT, (int32_t)sizeof(tess.stageNormals[0]),
                     tess.stageNormals);
    qglTexCoordPointer(2, GL_FLOAT, 0, tess.activeTexCoords[0]);
}

/* Source: CoDUOMP.exe 0x004eb8b0..0x004eb8e8. Name: exact same-module Mac
 * symbol RB_SelectStorage. */
void RB_SelectStorage(renderer_static_vertex_memory_source_t storageMode)
{
    if (storageMode == glState.currentStorageMode) {
        return;
    }

    if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE) {
        RB_SelectStorageNV(storageMode);
    } else if (glConfig.vertexArrayObjectATIAvailable != qfalse) {
        RB_SelectStorageATI(storageMode);
    }

    glState.currentStorageMode = storageMode;
}
#endif

#if !defined(RENDERER_VBO_C_PIECE) || RENDERER_VBO_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0051d5d0..0x0051d62e.
 * Name: exact same-module Mac symbol RB_FinishFenceNV. Each real allocation
 * carries a fence whose name is its monotonically increasing reclaim sequence;
 * wrap-padding records use a negative offset and therefore need no GL wait. */
void RB_FinishFenceNV(void)
{
    int index;

    index = backEnd.dynamicBuffer.reclaimSequence &
        (R_DYNAMIC_BUFFER_ALLOCATION_COUNT - 1);
    if (backEnd.dynamicBuffer.allocations[index].offset >= 0)
        qglFinishFenceNV(backEnd.dynamicBuffer.reclaimSequence);

    backEnd.dynamicBuffer.freeBytes +=
        backEnd.dynamicBuffer.allocations[index].size;
    ++backEnd.dynamicBuffer.reclaimSequence;
}

/* Source: CoDUOMP.exe 0x0051d630..0x0051d6ef.
 * Name: exact same-module Mac symbol RB_SelectStorageNV. Windows machine code
 * proves the extension enable/disable direction, the primary/secondary range
 * selection, and the four dynamic-array pointers below. */
void RB_SelectStorageNV(renderer_static_vertex_memory_source_t storageMode)
{
    if (glState.currentStorageMode == R_STATIC_VERTEX_MEMORY_HUNK) {
        qglEnableClientState(GL_VERTEX_ARRAY_RANGE_NV);
    } else if (storageMode == R_STATIC_VERTEX_MEMORY_HUNK) {
        if (glConfig.vertexArrayRangeMode == R_VERTEX_ARRAY_RANGE_NV)
            qglDisableClientState(GL_VERTEX_ARRAY_RANGE_NV);
        else
            qglDisableClientState(GL_VERTEX_ARRAY_RANGE_WITHOUT_FLUSH_NV);
    }

    if (storageMode == R_STATIC_VERTEX_MEMORY_PRIMARY) {
        qglVertexArrayRangeNV(tr.staticVertexMemoryPrimary.limit,
                              tr.staticVertexMemoryPrimary.base.address);
    } else if (storageMode == R_STATIC_VERTEX_MEMORY_SECONDARY) {
        qglVertexArrayRangeNV(tr.staticVertexMemorySecondary.limit,
                              tr.staticVertexMemorySecondary.base.address);
    } else {
        qglVertexPointer(tess.vertexComponentCount, GL_FLOAT, 0, tess.xyz);
        qglNormalPointer(GL_FLOAT, 0, tess.stageNormals);
        qglTexCoordPointer(2, GL_FLOAT, 0, tess.activeTexCoords[0]);
        qglColorPointer(4, GL_UNSIGNED_BYTE, 0, tess.stageVertexColors);
    }
}

/* Source: CoDUOMP.exe 0x0051d6f0..0x0051d7e7.
 * Name: exact same-module Mac symbol RB_GetBuffersNV. Windows LTCG carries
 * size in EAX; the maintained interface uses an ordinary portable argument.
 * The allocator rounds to the original 32-byte boundary and records unused
 * bytes at the end of the circular buffer as a fence-free padding entry. */
uint8_t *RB_GetBuffersNV(int32_t size)
{
    int32_t alignedSize = (size + R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1) & ~(R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1);
    uint32_t sequence = ++backEnd.dynamicBuffer.allocationSequence;
    uint32_t allocationIndex = sequence & (R_DYNAMIC_BUFFER_ALLOCATION_COUNT - 1);

    if (sequence == backEnd.dynamicBuffer.reclaimSequence + R_DYNAMIC_BUFFER_ALLOCATION_COUNT)
        RB_FinishFenceNV();

    if (backEnd.dynamicBuffer.currentOffset + alignedSize > backEnd.dynamicBuffer.capacity) {
        int32_t trailingBytes = backEnd.dynamicBuffer.capacity - backEnd.dynamicBuffer.currentOffset;

        if (trailingBytes != 0) {
            backEnd.dynamicBuffer.allocations[allocationIndex].offset = -1;
            backEnd.dynamicBuffer.allocations[allocationIndex].size = trailingBytes;
            backEnd.dynamicBuffer.freeBytes -= trailingBytes;

            sequence = ++backEnd.dynamicBuffer.allocationSequence;
            allocationIndex = sequence & (R_DYNAMIC_BUFFER_ALLOCATION_COUNT - 1);
            if (sequence == backEnd.dynamicBuffer.reclaimSequence + R_DYNAMIC_BUFFER_ALLOCATION_COUNT)
                RB_FinishFenceNV();
        }

        backEnd.dynamicBuffer.currentOffset = 0;
    }

    /* 0x0051d782..0x0051d790: this call pushes the reclaim sequence that the
     * parameterless callee ignores, and it is not inlined. */
    while (alignedSize > backEnd.dynamicBuffer.freeBytes)
        RB_FinishFenceNV(backEnd.dynamicBuffer.reclaimSequence);

    backEnd.dynamicBuffer.allocations[allocationIndex].offset = backEnd.dynamicBuffer.currentOffset;
    backEnd.dynamicBuffer.allocations[allocationIndex].size = alignedSize;
    backEnd.dynamicBuffer.freeBytes -= alignedSize;
    backEnd.dynamicBuffer.currentOffset += alignedSize;

    return backEnd.dynamicBuffer.storage.address + backEnd.dynamicBuffer.allocations[allocationIndex].offset;
}

/* Source: CoDUOMP.exe 0x0051d7f0..0x0051d801, also inlined at the end of
 * RB_SingleStageGenericNV (0x0051e167..0x0051e178). No corresponding Mac
 * traceback symbol survived; the role is completely proved by the GL call
 * and the shared allocation-sequence operand. */
void RB_SetFenceNV(void)
{
    qglSetFenceNV(backEnd.dynamicBuffer.allocationSequence,
                  GL_ALL_COMPLETED_NV);
}
#endif
