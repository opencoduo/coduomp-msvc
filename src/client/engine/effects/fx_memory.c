#ifndef FX_MEMORY_C_DECLS
#define FX_MEMORY_C_DECLS
#include "scripting/script_cpp_compat.h"
#include "../q_shared.h"
/* NOT_FROM_ORIGINAL_SOURCE: as in fx_primitives.cpp, keep __alignof the
 * compiler keyword under VC7.1. */
#undef __alignof
#include "fx_memory.h"
#include "fx_archive.h"
#include "fx_bolt.h"
#include "qcommon/q_memory.h"

#include <math.h>

/* The block holding an element: its byte offset from the arena base rounded
 * down to the block size (0x004a0740). */
#define FX_MEM_BLOCK_FOR_ELEMENT(element) \
    ((fx_mem_block_t *)((char *)fxMemBlocks + (((char *)(element) - (char *)fxMemBlocks) & ~(FX_MEM_BLOCK_SIZE - 1))))

#endif /* FX_MEMORY_C_DECLS */

/* FxMemMgr.  The per-class pools are FxMemPool<T> instances (fx_memory.h),
 * emitted in the template worklists of the units that define and use them. */
#if !defined(FX_MEMORY_C_PIECE) || FX_MEMORY_C_PIECE == 1
/*
 * Effect fixed-pool memory (same-module Mac unit FxMemMgr.cpp). Retail
 * compiles these bodies as LTCG code with register arguments.  Retail runs
 * FxMem_Init from a C++ static initializer (0x00584ed0), so this unit is
 * compiled as C++ (units.mk) with C linkage kept by fx_memory.h.
 */

/* Original storage at 0x00b8d548: 64 contiguous 32-KiB effect blocks. */
fx_mem_block_t fxMemBlocks[FX_MEM_BLOCK_COUNT];
/* Explicit zero: region 2 0x0389fe78, after xmodel's explicit-zero pair. */
int32_t fxMemHighWaterBytes = 0;

/* Source: CoDUOMP.exe 0x004a05e0..0x004a0606 (the out-of-line constructor,
 * `this` on the stack, RET 4) and its dynamic initializer 0x00584ed0, which
 * both run the FxMem_Init loop inline before the FxPrimitives pool
 * descriptors are constructed.  Neither the retail nor the Mac symbols name the class. */
class CFxMemArena
{
public:
    CFxMemArena();
};

static CFxMemArena fxMemArena;

/* Source: CoDUOMP.exe 0x004a05b0..0x004a05d2.
 * Name: same-module Mac symbol FxMem_Init. */
void FxMem_Init(void)
{
    uint32_t i; /* retail walks an unsigned byte offset (JB at 0x004a05d0) */

    for (i = 0; i < FX_MEM_BLOCK_COUNT; i++)
        fxMemBlocks[i].freeCount = FX_MEM_BLOCK_UNUSED;
}

CFxMemArena::CFxMemArena()
{
    FxMem_Init();
}

/* Source: CoDUOMP.exe 0x004a0610..0x004a06a8.
 * Name: same-module Mac symbol FxMem_ClaimBlock. */
fx_mem_block_t *FxMem_ClaimBlock(fx_mem_block_t *previous, int32_t elementCount, size_t elementSize)
{
    fx_mem_block_t *block;
    uint32_t offset;
    int i;

    /* Retail claims the block inside the search loop; only the exhausted
     * search falls through to the diagnostic (0x004a063d). The search walks
     * an unsigned byte offset into the arena (JB at 0x004a063b) and tests
     * each block through it, while a separate block pointer advances in
     * step (0x004a0630); the high-water mark is the end of the claimed
     * block. */
    block = fxMemBlocks;
    for (offset = 0; offset < sizeof(fxMemBlocks); offset += sizeof(fx_mem_block_t), block++) {
        if (((fx_mem_block_t *)((char *)fxMemBlocks + offset))->freeCount < 0) {
            if (fxMemHighWaterBytes < (int)(offset + sizeof(fx_mem_block_t)))
                fxMemHighWaterBytes = offset + sizeof(fx_mem_block_t);

            block->freeCount = elementCount;
            for (i = 0; i < elementCount - 1; i++)
                *(uint8_t **)&block->storage[i * elementSize] = &block->storage[(i + 1) * elementSize];
            *(uint8_t **)&block->storage[i * elementSize] = NULL;
            block->freeList = block->storage;

            if (previous)
                previous->next = block;
            block->previous = previous;
            block->next = NULL;
            return block;
        }
    }
    Com_DPrintf("^1Out of effects memory!\n");
    return NULL;
}

/* Source: CoDUOMP.exe 0x004a06b0..0x004a06ec.
 * Name: same-module Mac symbol FxMem_UnlinkBlock. */
void FxMem_UnlinkBlock(fx_mem_block_t *block)
{
    if (block->next)
        block->next->previous = block->previous;
    if (block->previous)
        block->previous->next = block->next;
    block->next = NULL;
    block->previous = NULL;
}

/* Source: CoDUOMP.exe 0x004a06f0..0x004a0736.
 * Name: same-module Mac symbol FxMem_ReleaseBlock. */
void FxMem_ReleaseBlock(fx_mem_block_t *block)
{
    FxMem_UnlinkBlock(block);
    block->freeCount = FX_MEM_BLOCK_UNUSED;
}

/* Source: CoDUOMP.exe 0x004a0740..0x004a0765.
 * Name: same-module Mac symbol FxMem_FreeElem. The size is not used. */
fx_mem_block_t *FxMem_FreeElem(uint8_t *element, size_t elementSize)
{
    fx_mem_block_t *block = FX_MEM_BLOCK_FOR_ELEMENT(element);

    *(uint8_t **)element = block->freeList;
    block->freeList = element;
    ++block->freeCount;
    return block;
}
#endif
