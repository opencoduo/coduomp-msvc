#ifndef CODUOMP_FX_MEMORY_H
#define CODUOMP_FX_MEMORY_H

#include "reference_static_assert.h"
#include <stddef.h>
#include <stdint.h>

enum {
    FX_MEM_BLOCK_SIZE = 32768,
    FX_MEM_BLOCK_COUNT = 64,
    FX_MEM_BLOCK_UNUSED = -1,
    /* Element bytes of the per-class effect pools: the allocation sizes the
     * Windows factories push (0x004b016b and siblings). */
    FX_EFFECT_SIZE = 0xe0,
    FX_PARTICLE_SIZE = 0x154,
    FX_ORIENTED_PARTICLE_SIZE = 0x160,
    FX_LINE_SIZE = 0x160,
    FX_ELECTRICITY_SIZE = 0x2e4,
    FX_TAIL_SIZE = 0x170,
    FX_CYLINDER_SIZE = 0x170,
    FX_EMITTER_SIZE = 0x1a4,
    FX_QUAD_SIZE = 0x234,
    FX_LIGHT_SIZE = 0x108,
    FX_DECAL_SIZE = 0x1cc
};

/* Payload bytes of one block (everything before its free count). */
#define FX_MEM_BLOCK_PAYLOAD (FX_MEM_BLOCK_SIZE - sizeof(int32_t) - 3 * sizeof(void *))

typedef struct fx_mem_block_s fx_mem_block_t;
typedef struct fx_pool_allocator_s fx_pool_allocator_t;

/* Original 0x8000-byte fixed-pool block.  FxMem_Init and FxMem_ClaimBlock
 * walk the 64-record array with a 0x8000 stride.  Claim/free and link
 * management prove the payload at +0x0000..+0x7fef, signed free count at
 * +0x7ff0, free-list head at +0x7ff4, and intrusive links at +0x7ff8/+0x7ffc. */
struct fx_mem_block_s {
    uint8_t storage[FX_MEM_BLOCK_SIZE - sizeof(int32_t) -
                    3 * sizeof(void *)];
    int32_t freeCount;
    uint8_t *freeList;
    fx_mem_block_t *previous;
    fx_mem_block_t *next;
};

/* Original fixed-pool descriptor.  Every emitted allocator specialization
 * reads the element capacity at +0x00 and the current block head at +0x04;
 * the compiler-generated global initializers also write those two dwords. */
struct fx_pool_allocator_s {
    int32_t elementsPerBlock;
    fx_mem_block_t *blocks;
};

#ifdef __cplusplus
#define CODUOMP_FX_STATIC_ASSERT static_assert
#define CODUOMP_FX_ALIGNOF alignof
#else
#define CODUOMP_FX_STATIC_ASSERT(expression, message) REFERENCE_STATIC_ASSERT_AT(client_engine_effects_fx_memory_h, __LINE__, (expression))
#define CODUOMP_FX_ALIGNOF __alignof
#endif

/* coduomp_fx_mem_block_for_element selects a block by masking a byte offset
 * within this array. Keep that native stride invariant explicit when host
 * pointers widen and the storage payload correspondingly shrinks. */
CODUOMP_FX_STATIC_ASSERT(sizeof(fx_mem_block_t) == FX_MEM_BLOCK_SIZE,
                         "native FX block size changed");
CODUOMP_FX_STATIC_ASSERT(offsetof(fx_mem_block_t, storage) == 0,
                         "native FX block storage offset changed");

CODUOMP_FX_STATIC_ASSERT(CODUOMP_FX_ALIGNOF(fx_mem_block_t) == 0x04,
                         "i386 FX block alignment changed");
CODUOMP_FX_STATIC_ASSERT(offsetof(fx_mem_block_t, storage) == 0x0000,
                         "i386 FX block storage offset changed");
CODUOMP_FX_STATIC_ASSERT(sizeof(((fx_mem_block_t *)0)->storage) == 0x7ff0,
                         "i386 FX block storage extent changed");
CODUOMP_FX_STATIC_ASSERT(offsetof(fx_mem_block_t, freeCount) == 0x7ff0,
                         "i386 FX block free-count offset changed");
CODUOMP_FX_STATIC_ASSERT(sizeof(((fx_mem_block_t *)0)->freeCount) == 0x04,
                         "i386 FX block free-count extent changed");
CODUOMP_FX_STATIC_ASSERT(offsetof(fx_mem_block_t, freeList) == 0x7ff4,
                         "i386 FX block free-list offset changed");
CODUOMP_FX_STATIC_ASSERT(sizeof(((fx_mem_block_t *)0)->freeList) == 0x04,
                         "i386 FX block free-list extent changed");
CODUOMP_FX_STATIC_ASSERT(offsetof(fx_mem_block_t, previous) == 0x7ff8,
                         "i386 FX block previous-link offset changed");
CODUOMP_FX_STATIC_ASSERT(sizeof(((fx_mem_block_t *)0)->previous) == 0x04,
                         "i386 FX block previous-link extent changed");
CODUOMP_FX_STATIC_ASSERT(offsetof(fx_mem_block_t, next) == 0x7ffc,
                         "i386 FX block next-link offset changed");
CODUOMP_FX_STATIC_ASSERT(sizeof(((fx_mem_block_t *)0)->next) == 0x04,
                         "i386 FX block next-link extent changed");
CODUOMP_FX_STATIC_ASSERT(sizeof(fx_mem_block_t) == 0x8000,
                         "i386 FX block size changed");
CODUOMP_FX_STATIC_ASSERT(CODUOMP_FX_ALIGNOF(fx_pool_allocator_t) == 0x04,
                         "i386 FX pool descriptor alignment changed");
CODUOMP_FX_STATIC_ASSERT(offsetof(fx_pool_allocator_t, elementsPerBlock) ==
                             0x00,
                         "i386 FX pool element-capacity offset changed");
CODUOMP_FX_STATIC_ASSERT(
    sizeof(((fx_pool_allocator_t *)0)->elementsPerBlock) == 0x04,
    "i386 FX pool element-capacity extent changed");
CODUOMP_FX_STATIC_ASSERT(offsetof(fx_pool_allocator_t, blocks) == 0x04,
                         "i386 FX pool block-head offset changed");
CODUOMP_FX_STATIC_ASSERT(sizeof(((fx_pool_allocator_t *)0)->blocks) == 0x04,
                         "i386 FX pool block-head extent changed");
CODUOMP_FX_STATIC_ASSERT(sizeof(fx_pool_allocator_t) == 0x08,
                         "i386 FX pool descriptor size changed");
#undef CODUOMP_FX_ALIGNOF
#undef CODUOMP_FX_STATIC_ASSERT

/* Element sizes of the C++ classes the two pools below serve: the memset
 * lengths at 0x004a97cf (CPrimitiveTemplate, fx_template.h) and 0x004a993c
 * (the scheduled-effect record). */
#define FX_PRIMITIVE_TEMPLATE_BYTES 648
#define FX_SCHEDULED_EFFECT_BYTES 68

#ifdef __cplusplus
extern "C" {
#endif

extern fx_mem_block_t fxMemBlocks[FX_MEM_BLOCK_COUNT];
/* Peak byte extent claimed from the arena base (0x8000 for block 0). */
extern int32_t fxMemHighWaterBytes;

void FxMem_Init(void);
fx_mem_block_t *FxMem_ClaimBlock(fx_mem_block_t *previous,
                                 int32_t elementCount,
                                 size_t elementSize);
void FxMem_UnlinkBlock(fx_mem_block_t *block);
void FxMem_ReleaseBlock(fx_mem_block_t *block);
/* Mac FxMem_FreeElem__FPUcUl returns the element's block (the Mac pool
 * release keeps it, `mr r30,r3`); retail's body leaves it in EAX. */
fx_mem_block_t *FxMem_FreeElem(uint8_t *element, size_t elementSize);
/* NOT_FROM_ORIGINAL_SOURCE: portable source-level entry shared by the
 * original class-specific fixed-pool allocation template instantiations. */
void *coduomp_fx_mem_alloc_from_pool(fx_pool_allocator_t *allocator,
                                     size_t size);
/* NOT_FROM_ORIGINAL_SOURCE: portable source-level entry shared by the
 * original class-specific fixed-pool template instantiations. */
void coduomp_fx_mem_free_from_pool(fx_pool_allocator_t *allocator,
                                   void *element);

#ifdef __cplusplus
}
#endif


#ifdef __cplusplus
/* The per-class fixed pools are instances of one class template in retail:
 * each pool's constructor, Alloc and Free are emitted, in that order, in the
 * template worklist of the first unit that references them (FxPrimitives
 * 0x004a5030..0x004a5977, FxScheduler 0x004a9720..0x004a99fd between the
 * vector<int> and list<SScheduledEffect *> members, FxUtil 0x004b2370..)
 * with PromoteBlock one worklist level later (0x004a5980.., 0x004a9c40..,
 * 0x004b2c00); the bodies differ only in sizeof(T).  The descriptors are
 * defined, and dynamically constructed (0x00584f00..0x005851c8), by
 * FxPrimitives (13) and FxScheduler (2).  Neither retail nor Mac names the
 * template (Mac inlines it: CFxBoltFrame::Acquire, __dl__12CFxBoltFrameFPv);
 * the name here is the module's FxMem prefix. */
template <class T>
class FxMemPool : public fx_pool_allocator_t
{
public:
    /* Out-of-line copies have `this` in ESI and no callers (0x004a5030).
     * The element count goes through the C++ float floor overload: the Mac
     * __sinit_/FxPrimitives_cpp copies round floor's result to single
     * precision (frsp after each `bl floor`, 0x19d94..), and retail's float
     * pool holds the twelve counts in code-generation pass 3
     * (0x005b9db0..0x005b9e08), which the floor(float) -> floorf inline chain
     * gives. */
    FxMemPool()
    {
        elementsPerBlock = (int)floor((float)(sizeof(fxMemBlocks[0].storage) / sizeof(T)));
        blocks = NULL;
    }

    /* Size on the stack, RET 4 (0x004a50a2).  The promote runs inside the
     * search loop before its break, as in the Mac inlined copy
     * (CFxBoltFrame::Acquire 0x19a20..0x19a58). */
    void *Alloc(size_t size)
    {
        fx_mem_block_t *block;
        uint8_t *element;

        for (block = blocks; block; block = block->previous) {
            if (block->freeList) {
                if (block != blocks)
                    PromoteBlock(block);
                break;
            }
        }
        if (!block) {
            block = FxMem_ClaimBlock(blocks, elementsPerBlock, size);
            if (!block)
                return NULL;
            blocks = block;
        }

        element = block->freeList;
        block->freeList = *(uint8_t **)block->freeList;
        --block->freeCount;
        Com_Memset(element, 0, sizeof(T));
        return element;
    }

    /* Mac __dl__12CFxBoltFrameFPv: FxMem_FreeElem, then promote or release. */
    void Free(void *element)
    {
        fx_mem_block_t *block = FxMem_FreeElem((uint8_t *)element, sizeof(T));

        if (!blocks->freeList) {
            PromoteBlock(block);
            return;
        }
        if (block->freeCount < elementsPerBlock)
            return;
        if (block == blocks) {
            if (!block->previous || !block->previous->freeCount)
                return;
            blocks = block->previous;
        }
        FxMem_ReleaseBlock(block);
    }

    void PromoteBlock(fx_mem_block_t *block)
    {
        FxMem_UnlinkBlock(block);
        block->next = NULL;
        block->previous = blocks;
        blocks->next = block;
        blocks = block;
    }
};
#endif

#endif
