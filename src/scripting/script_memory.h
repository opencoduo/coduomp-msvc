#ifndef SHARED_SCRIPT_MEMORY_H
#define SHARED_SCRIPT_MEMORY_H

#include "qcommon/script_runtime_types.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    SCRIPT_MEMORY_LOOKUP_COUNT = 256,
    SCRIPT_MEMORY_MAX_BUCKET = 16,
    SCRIPT_MEMORY_BUCKET_COUNT = SCRIPT_MEMORY_MAX_BUCKET + 1,
    SCRIPT_MEMORY_MAX_ALLOCATION_SIZE = 65536
};

extern unsigned char *script_stringPoolBase;
extern uint8_t *script_vectorPool;
extern uint8_t *script_memoryArenaLimit;
extern size_t script_vectorPoolByteCount;
/* One object in CoDUOMP.exe: the blocks at 0x009d6a08 end where the bit-width
 * table begins (0x00a56a08), so MT_Init's arena-end pointer lies inside it. */
typedef struct script_memory_tree_s {
    script_memory_block_t blocks[SCRIPT_MEMORY_BLOCK_COUNT];
    uint8_t bitWidthTable[SCRIPT_MEMORY_LOOKUP_COUNT];
} script_memory_tree_t;

extern script_memory_tree_t script_memoryNodePool;
extern uint8_t script_memoryPopcountTable[SCRIPT_MEMORY_LOOKUP_COUNT];
extern uint8_t script_memoryLogBits[SCRIPT_MEMORY_LOOKUP_COUNT];
extern uint16_t script_memoryHead[SCRIPT_MEMORY_BUCKET_COUNT];
extern int32_t script_memoryNumBuckets;
extern int32_t script_memoryAllocatedCount;

int32_t Scr_GetStringUsage(void);
void MT_InitBits(void);
int MT_GetSubTreeSize(int nodeNum);
void MT_DumpTree(void);
int MT_GetScore(int num);
void MT_AddMemoryNode(int newNode, int size);
unsigned char MT_RemoveMemoryNode(int oldNode, int size);
void MT_RemoveHeadMemoryNode(int size);
void MT_Init(void);
qboolean MT_Realloc(int oldNumBytes, int newNumBytes);
int MT_GetSize(int numBytes);
void MT_Error(const char *funcName, int numBytes);

/* Allocation tags are accepted but never read.  MT_AllocIndex's tag is
 * dropped by LTCG, while callers that forward a tag (SL_GetStringOfLen 0x482570,
 * MT_Alloc 0x480f90) keep it as a pushed argument.  VM_Notify's out-of-line
 * MT_Alloc call pushes its tag (0x0048e2cb); coduo_lnxded passes 1 for stack
 * frames, 2 for vectors and 5 for anim trees. */
#define MT_TYPE_DEFAULT 0
#define MT_TYPE_STACK 1
#define MT_TYPE_VECTOR 2

unsigned short MT_AllocIndex(int numBytes, int type);
void *MT_Alloc(int numBytes, int type);

void MT_FreeIndex(unsigned short nodeNum, int numBytes);
void MT_Free(void *p, int numBytes);

#ifdef __cplusplus
}
#endif

#endif
