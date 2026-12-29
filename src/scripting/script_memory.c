#include "script_memory.h"
#include "script_runtime_host.h"

#include <string.h>

/* Retail region 1 of scr_memorytree (a C++ unit: external definitions, not COMMON), 0x009d67c8..0x00a56b0b in
 * c1-key order; the 256-byte tables and the node pool are 8-aligned. Recovery names chosen for key order
 * (script_stringPoolBase kept). */
uint8_t *script_memoryArenaLimit;
int32_t script_memoryAllocatedCount;
uint8_t script_memoryPopcountTable[256];
uint16_t script_memoryHead[17];
uint8_t *script_vectorPool;
unsigned char *script_stringPoolBase;
uint8_t script_memoryLogBits[256];
int32_t script_memoryNumBuckets;
script_memory_tree_t script_memoryNodePool;
size_t script_vectorPoolByteCount;

/* The retained allocator is one common subsystem in CoDUOMP.exe
 * 0x00480650..0x00481074. */

#define SCRIPT_MEMORY_FREE_BUCKET_TOTAL 65535

/* Source: CoDUOMP.exe 0x00480650..0x00480685. */
int MT_GetSubTreeSize(int nodeNum)
{
    if (!nodeNum) {
        return 0;
    }

    return MT_GetSubTreeSize(script_memoryNodePool.blocks[nodeNum].freeNode.right) + MT_GetSubTreeSize(script_memoryNodePool.blocks[nodeNum].freeNode.left) + 1;
}

/* Source: CoDUOMP.exe 0x00480690..0x00480748. */
void MT_DumpTree(void)
{
    int size;
    int subTreeSize;

    Com_Printf("********************************\n");
    for (size = 0; size <= SCRIPT_MEMORY_MAX_BUCKET; ++size) {
        subTreeSize = MT_GetSubTreeSize(script_memoryHead[size]);
        Com_Printf("%d subtree has %d * %d = %d free buckets\n", size, subTreeSize, 1 << size, (1 << size) * subTreeSize);
    }
    Com_Printf("********************************\n");
    Com_Printf("********************************\n");
    Com_Printf("total memory alloc buckets: %d (%d instances)\n", script_memoryNumBuckets, script_memoryAllocatedCount);
    Com_Printf("total memory free buckets: %d\n", SCRIPT_MEMORY_FREE_BUCKET_TOTAL - script_memoryNumBuckets);
    Com_Printf("********************************\n");
}

/* Source: CoDUOMP.exe 0x00480750..0x00480755, recovered from an exporter
 * gap. Name and result: exact same-module Mac symbol Scr_GetStringUsage. */
int32_t Scr_GetStringUsage(void)
{
    return script_memoryNumBuckets;
}

/* Source: CoDUOMP.exe 0x00480760..0x004807c5. */
void MT_InitBits(void)
{
    int bits;
    int temp;
    int i;

    for (i = 0; i < SCRIPT_MEMORY_LOOKUP_COUNT; ++i) {
        bits = 0;
        for (temp = i; temp; temp >>= 1) {
            if (temp & 1) {
                ++bits;
            }
        }
        script_memoryPopcountTable[i] = bits;

        for (bits = 8; i & ((1 << bits) - 1); --bits) {
        }
        script_memoryLogBits[i] = bits;

        bits = 0;
        for (temp = i; temp; temp >>= 1) {
            ++bits;
        }
        script_memoryNodePool.bitWidthTable[i] = bits;
    }
}

/* Source: CoDUOMP.exe 0x004807d0..0x00480812. */
int MT_GetScore(int num)
{
    union {
        int i;
        unsigned char b[4];
    } score;
    int low;
    int bits;
    int value;

    score.i = SCRIPT_MEMORY_BLOCK_COUNT - num;
    low = score.b[0];
    value = score.i - script_memoryPopcountTable[score.b[1]] - script_memoryPopcountTable[low];
    bits = script_memoryLogBits[low];
    if (!low) {
        bits += script_memoryLogBits[score.b[1]];
    }
    return value + (1 << bits);
}

/* Source: CoDUOMP.exe 0x00480820..0x00480953. */
void MT_AddMemoryNode(int newNode, int size)
{
    int node;
    int nodeNum;
    int newScore;
    unsigned short *parentNode;
    int level;
    int score;

    parentNode = &script_memoryHead[size];
    node = *parentNode;
    if (node) {
        newScore = MT_GetScore(newNode);
        nodeNum = 0;
        level = SCRIPT_MEMORY_BLOCK_COUNT;
        do {
            score = MT_GetScore(node);
            if (score < newScore) {
                for (;;) {
                    *parentNode = newNode;
                    script_memoryNodePool.blocks[newNode] = script_memoryNodePool.blocks[node];
                    if (!node) {
                        return;
                    }
                    level >>= 1;
                    if (node < nodeNum) {
                        parentNode = &script_memoryNodePool.blocks[newNode].freeNode.left;
                        nodeNum -= level;
                    } else {
                        parentNode = &script_memoryNodePool.blocks[newNode].freeNode.right;
                        nodeNum += level;
                    }
                    newNode = node;
                    node = *parentNode;
                }
            }
            level >>= 1;
            if (newNode < nodeNum) {
                parentNode = &script_memoryNodePool.blocks[node].freeNode.left;
                nodeNum -= level;
            } else {
                parentNode = &script_memoryNodePool.blocks[node].freeNode.right;
                nodeNum += level;
            }
            node = *parentNode;
        } while (node);
    }

    *parentNode = newNode;
    script_memoryNodePool.blocks[newNode].freeNode.left = 0;
    script_memoryNodePool.blocks[newNode].freeNode.right = 0;
}

/* Source: CoDUOMP.exe 0x00480960..0x00480aeb.  The original returns a
 * byte-sized truth value (`xor al,al` / `mov al,1`). */
unsigned char MT_RemoveMemoryNode(int oldNode, int size)
{
    script_memory_block_t tempNodeValue;
    int node;
    script_memory_block_t oldNodeValue;
    int nodeNum;
    unsigned short *parentNode;
    int prevScore;
    int level;
    int score;

    parentNode = &script_memoryHead[size];
    node = *parentNode;
    nodeNum = 0;
    level = SCRIPT_MEMORY_BLOCK_COUNT;
    while (node) {
        if (oldNode == node) {
            oldNodeValue = script_memoryNodePool.blocks[oldNode];
            for (;;) {
                if (!oldNodeValue.freeNode.left) {
                    oldNode = oldNodeValue.freeNode.right;
                    *parentNode = oldNode;
                    if (!oldNode) {
                        return 1;
                    }
                    parentNode = &script_memoryNodePool.blocks[oldNode].freeNode.right;
                } else if (!oldNodeValue.freeNode.right) {
                    oldNode = oldNodeValue.freeNode.left;
                    *parentNode = oldNode;
                    parentNode = &script_memoryNodePool.blocks[oldNode].freeNode.left;
                } else {
                    /* 0x00480a0a: the left score is complete before the right
                     * one starts. */
                    prevScore = MT_GetScore(oldNodeValue.freeNode.left);
                    score = MT_GetScore(oldNodeValue.freeNode.right);
                    if (prevScore < score) {
                        oldNode = oldNodeValue.freeNode.right;
                        *parentNode = oldNode;
                        parentNode = &script_memoryNodePool.blocks[oldNode].freeNode.right;
                    } else {
                        oldNode = oldNodeValue.freeNode.left;
                        *parentNode = oldNode;
                        parentNode = &script_memoryNodePool.blocks[oldNode].freeNode.left;
                    }
                }
                tempNodeValue = oldNodeValue;
                oldNodeValue = script_memoryNodePool.blocks[oldNode];
                script_memoryNodePool.blocks[oldNode] = tempNodeValue;
            }
        }
        if (oldNode == nodeNum) {
            return 0;
        }
        level >>= 1;
        if (oldNode < nodeNum) {
            parentNode = &script_memoryNodePool.blocks[node].freeNode.left;
            nodeNum -= level;
        } else {
            parentNode = &script_memoryNodePool.blocks[node].freeNode.right;
            nodeNum += level;
        }
        node = *parentNode;
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00480af0..0x00480c55. */
void MT_RemoveHeadMemoryNode(int size)
{
    script_memory_block_t tempNodeValue;
    int oldNode;
    script_memory_block_t oldNodeValue;
    unsigned short *parentNode;
    int prevScore;
    int score;

    parentNode = &script_memoryHead[size];
    oldNodeValue = script_memoryNodePool.blocks[*parentNode];
    for (;;) {
        if (!oldNodeValue.freeNode.left) {
            oldNode = oldNodeValue.freeNode.right;
            *parentNode = oldNode;
            if (!oldNode) {
                return;
            }
            parentNode = &script_memoryNodePool.blocks[oldNode].freeNode.right;
        } else if (!oldNodeValue.freeNode.right) {
            oldNode = oldNodeValue.freeNode.left;
            *parentNode = oldNode;
            parentNode = &script_memoryNodePool.blocks[oldNode].freeNode.left;
        } else {
            prevScore = MT_GetScore(oldNodeValue.freeNode.left);
            score = MT_GetScore(oldNodeValue.freeNode.right);
            if (prevScore < score) {
                oldNode = oldNodeValue.freeNode.right;
                *parentNode = oldNode;
                parentNode = &script_memoryNodePool.blocks[oldNode].freeNode.right;
            } else {
                oldNode = oldNodeValue.freeNode.left;
                *parentNode = oldNode;
                parentNode = &script_memoryNodePool.blocks[oldNode].freeNode.left;
            }
        }
        tempNodeValue = oldNodeValue;
        oldNodeValue = script_memoryNodePool.blocks[oldNode];
        script_memoryNodePool.blocks[oldNode] = tempNodeValue;
    }
}

/* Source: CoDUOMP.exe 0x00480c60..0x00480cf8. */
void MT_Init(void)
{
    int i;

    script_stringPoolBase = (unsigned char *)script_memoryNodePool.blocks;
    MT_InitBits();
    for (i = 0; i <= SCRIPT_MEMORY_MAX_BUCKET; ++i) {
        script_memoryHead[i] = 0;
    }

    script_memoryNodePool.blocks[0].freeNode.left = 0;
    script_memoryNodePool.blocks[0].freeNode.right = 0;
    script_memoryArenaLimit = script_vectorPool = (uint8_t *)&script_memoryNodePool.blocks[SCRIPT_MEMORY_BLOCK_COUNT];
    script_vectorPoolByteCount = 0;

    for (i = 0; i < SCRIPT_MEMORY_MAX_BUCKET; ++i) {
        MT_AddMemoryNode(1 << i, i);
    }

    script_memoryAllocatedCount = 0;
    script_memoryNumBuckets = 0;
}

/* Source: CoDUOMP.exe 0x00480d00..0x00480d66.  Retail calls it from
 * MT_GetSize (0x00480da7) and inlines it into MT_AllocIndex (0x00480e25). */
void MT_Error(const char *funcName, int numBytes)
{
    MT_DumpTree();
    Scr_TerminalError(va("%s: failed allocation of %d bytes for script usage", funcName, numBytes));
}

/* Source: CoDUOMP.exe 0x00480d70..0x00480db1.  Name and signed-int argument:
 * exact same-module Mac symbol MT_GetSize__Fi. */
int MT_GetSize(int numBytes)
{
    int numBuckets;

    if (numBytes < SCRIPT_MEMORY_MAX_ALLOCATION_SIZE) {
        numBuckets = (numBytes + SCRIPT_MEMORY_BLOCK_SIZE - 1) / SCRIPT_MEMORY_BLOCK_SIZE - 1;
        if (numBuckets <= SCRIPT_MEMORY_LOOKUP_COUNT - 1) {
            return script_memoryNodePool.bitWidthTable[numBuckets];
        }
        return script_memoryNodePool.bitWidthTable[numBuckets >> 8] + 8;
    }

    MT_Error("MT_GetSize: max allocation exceeded", numBytes);
    return 0;
}

/* Source: CoDUOMP.exe 0x00480dc0..0x00480edc. */
unsigned short MT_AllocIndex(int numBytes, int type)
{
    int nodeNum;
    int size;
    int newSize;

    size = MT_GetSize(numBytes);
    for (newSize = size; newSize <= SCRIPT_MEMORY_MAX_BUCKET; ++newSize) {
        nodeNum = script_memoryHead[newSize];
        if (nodeNum) {
            MT_RemoveHeadMemoryNode(newSize);
            while (newSize != size) {
                --newSize;
                MT_AddMemoryNode(nodeNum + (1 << newSize), newSize);
            }
            ++script_memoryAllocatedCount;
            script_memoryNumBuckets += 1 << size;
            return nodeNum;
        }
    }

    MT_Error("MT_AllocIndex", numBytes);
    return 0;
}

/* Source: CoDUOMP.exe 0x00480ee0..0x00480f86. */
void MT_FreeIndex(unsigned short nodeNum, int numBytes)
{
    int size;
    int lowBit;

    size = MT_GetSize(numBytes);
    --script_memoryAllocatedCount;
    script_memoryNumBuckets -= 1 << size;
    for (;;) {
        lowBit = 1 << size;
        if (size == SCRIPT_MEMORY_MAX_BUCKET || !MT_RemoveMemoryNode(nodeNum ^ lowBit, size)) {
            break;
        }
        nodeNum &= ~lowBit;
        ++size;
    }
    MT_AddMemoryNode(nodeNum, size);
}

/* Source: CoDUOMP.exe 0x00480f90..0x00480fa7.  The caller's tag is pushed
 * (0x0048e2cb) but LTCG drops it from the MT_AllocIndex call. */
void *MT_Alloc(int numBytes, int type)
{
    return &script_memoryNodePool.blocks[MT_AllocIndex(numBytes, type)];
}

/* Source: CoDUOMP.exe 0x00480fb0..0x00480fc5. */
void MT_Free(void *p, int numBytes)
{
    MT_FreeIndex((script_memory_block_t *)p - script_memoryNodePool.blocks, numBytes);
}

/* Source: CoDUOMP.exe 0x00480fd0..0x00481074. */
qboolean MT_Realloc(int oldNumBytes, int newNumBytes)
{
    return MT_GetSize(oldNumBytes) == MT_GetSize(newNumBytes);
}
