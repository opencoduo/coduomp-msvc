#ifndef SCRIPT_USAGE_C_DECLS
#define SCRIPT_USAGE_C_DECLS
/* C++ in CoDUOMP.exe: Scr_GetEntryUsage has a second, pointer overload
 * (0x004868e0, entry in EAX) beside the extern "C" (type, value) form; Mac
 * also names two Scr_GetEntryUsage overloads. */
#include "script_cpp_compat.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "qcommon/q_memory.h"
#include "script_runtime_host.h"
#include "script_usage.h"
#include "script_variable.h"
#include "reference_client_crt.h"

enum {
    SCRIPT_USAGE_STACK_ENTRY_CODEPOS = SCRIPT_VAR_CODEPOS,
    SCRIPT_USAGE_STACK_ENTRY_ARRAY = SCRIPT_VAR_OBJECT,
    SCRIPT_USAGE_STACK_NODE_BITS = 0x60,
    SCRIPT_USAGE_STACK_SIGNATURE_NODE_TYPE = SCRIPT_VAR_STACK,
    SCRIPT_USAGE_PRINT_CHANNEL = 0
};

/* 0x8c-byte record: Scr_DumpScriptThreads 0x482fe0 allocates 0x10000 of them
 * and ThreadInfoCompare 0x482f90 reads posSize at +0x80. */
typedef struct ThreadDebugInfo {
    script_codepos_t pos[SCRIPT_CALL_STACK_COUNT];
    int posSize;
    float varUsage;
    float endonUsage;
} ThreadDebugInfo;

float Scr_GetObjectUsage(uint16_t object);
float Scr_GetEndonUsage(uint16_t localVars);

/* NOT_FROM_ORIGINAL_SOURCE: stack variables carry live frame pointers. */
#endif /* SCRIPT_USAGE_C_DECLS */

#if !defined(SCRIPT_USAGE_C_PIECE) || SCRIPT_USAGE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00482f90..0x00482fde. */
int32_t ThreadInfoCompare(const void *a1, const void *a2)
{
    const ThreadDebugInfo *info1 = (const ThreadDebugInfo *)a1;
    const ThreadDebugInfo *info2 = (const ThreadDebugInfo *)a2;
    script_codepos_t pos1;
    script_codepos_t pos2;
    int i;

    for (i = 0; i < info1->posSize; ++i) {
        if (i >= info2->posSize) {
            break;
        }
        pos1 = info1->pos[i];
        pos2 = info2->pos[i];
        if (pos1 != pos2) {
            return pos1 - pos2;
        }
    }

    return info1->posSize - info2->posSize;
}

/* Source: CoDUOMP.exe 0x00482fe0..0x0048334c. */
void Scr_DumpScriptThreads(void)
{
    ThreadDebugInfo *infoArray;
    int num;
    ThreadDebugInfo *pInfo;
    uint32_t id;
    script_variable_node_t *entryValue;
    VariableStackBuffer *stackBuf;
    int size;
    const uint8_t *buf;
    uint8_t type;
    script_codepos_t codePos;
    script_codepos_t threadPos;
    /* The frame holds a whole record: posSize lives in memory right after
     * pos[] (0x00483081 reloads it from [esp+0xa8] each saved frame). */
    ThreadDebugInfo info;
    int i;
    int j;
    int count;
    uint32_t classnum;
    uint16_t classObject;
    uint16_t entId;

    infoArray = (ThreadDebugInfo *)malloc(SCRIPT_VARIABLE_NODE_COUNT * sizeof(*infoArray));
    if (!infoArray) {
        SCRIPT_OUT_OF_MEMORY();
        return;
    }
    Com_Memset(infoArray, 0, SCRIPT_VARIABLE_NODE_COUNT * sizeof(*infoArray));

    num = 0;
    for (id = 1; id < SCRIPT_VARIABLE_NODE_COUNT; ++id) {
        entryValue = &script_varNodes[id];
        if ((entryValue->packedTypeIndex & SCRIPT_USAGE_STACK_NODE_BITS) &&
            (entryValue->packedTypeIndex & SCRIPT_VARIABLE_NODE_TYPE_MASK) == SCRIPT_USAGE_STACK_SIGNATURE_NODE_TYPE) {
            pInfo = &infoArray[num++];
            stackBuf = (VariableStackBuffer *)entryValue->payload.valuePayload;
            threadPos = stackBuf->pos;
            size = stackBuf->size;
            info.posSize = 0;
            /* Saved entries are packed type bytes followed by 4-byte values. */
            buf = (const uint8_t *)stackBuf->entries;
            while (size) {
                --size;
                type = *buf++;
                codePos = *(const script_codepos_t *)buf;
                buf += sizeof(codePos);
                if (type == SCRIPT_USAGE_STACK_ENTRY_CODEPOS) {
                    info.pos[info.posSize++] = codePos;
                }
            }
            info.pos[info.posSize++] = threadPos;
            pInfo->varUsage = Scr_GetThreadUsage(stackBuf, &pInfo->endonUsage);
            pInfo->posSize = info.posSize--;
            for (i = 0; i < pInfo->posSize; ++i) {
                pInfo->pos[i] = info.pos[info.posSize - i];
            }
        }
    }

    qsort(infoArray, num, sizeof(*infoArray), ThreadInfoCompare);

    Com_Printf("********************************\n");
    for (i = 0; i < num;) {
        pInfo = &infoArray[i];
        count = 0;
        info.varUsage = 0;
        info.endonUsage = 0;
        do {
            ++count;
            info.varUsage += infoArray[i].varUsage;
            info.endonUsage += infoArray[i].endonUsage;
            ++i;
        } while (i < num && !ThreadInfoCompare(pInfo, &infoArray[i]));

        Com_Printf("count: %d, var usage: %d, endon usage: %d\n", count, (int)info.varUsage, (int)info.endonUsage);
        Scr_PrintPrevCodePos(SCRIPT_USAGE_PRINT_CHANNEL, pInfo->pos[0], 0);
        for (j = 1; j < pInfo->posSize; ++j) {
            Com_Printf("called from:\n");
            Scr_PrintPrevCodePos(SCRIPT_USAGE_PRINT_CHANNEL, pInfo->pos[j], 0);
        }
    }

    free(infoArray);
    Com_Printf("********************************\n");

    for (classnum = 0; classnum < scrVarGlob.entityTypeUsageCount; ++classnum) {
        if (FindVariable(scrClassMapRoots.entityTypeClassMapRoot, classnum)) {
            classObject = FindObject(FindVariable(scrClassMapRoots.entityTypeClassMapRoot, classnum));
            info.varUsage = 0;
            count = 0;
            for (entId = FindNextSibling(classObject); entId; entId = FindNextSibling(entId)) {
                ++count;
                info.varUsage += Scr_GetObjectUsage(script_varNodes[entId].payload.halves.valueOrRefCount);
            }
            Com_Printf("ent type '%s'... count: %d, var usage: %d\n", scrVarGlob.entityTypeUsageRecords[classnum].name, count, (int)info.varUsage);
        }
    }
    Com_Printf("********************************\n");
}

void Scr_DumpScriptVariables(void)
{
}
#endif

#if !defined(SCRIPT_USAGE_C_PIECE) || SCRIPT_USAGE_C_PIECE == 2
int32_t Scr_GetNumScriptVars(void)
{
    return 0;
}
#endif

#if !defined(SCRIPT_USAGE_C_PIECE) || SCRIPT_USAGE_C_PIECE == 3
/* The type arrives in AL (0x00486891 compares the unmasked byte); the node
 * address is formed before the Scr_GetObjectUsage call and the reference
 * count read through it afterwards (0x004868a7, 0x004868bb). */
float Scr_GetEntryUsage(unsigned char type, VariableUnion value)
{
    script_variable_node_t *entryValue;

    if (type == SCRIPT_VAR_OBJECT) {
        entryValue = &script_varNodes[value.halves.valueOrRefCount];
        if ((entryValue->packedTypeIndex & SCRIPT_VARIABLE_NODE_TYPE_MASK) == SCRIPT_VAR_ARRAY) {
            /* The count converts exactly (FILD) either way; reading the
             * union's 16-bit member and the explicit cast give retail's own
             * conversion slot (0x00486890 PUSH ECX) instead of reusing the
             * parameter's. */
            return Scr_GetObjectUsage(value.halves.valueOrRefCount) / ((float)entryValue->payload.halves.valueOrRefCount + 1.0f);
        }
    }

    return 0.0f;
}

/* Source: CoDUOMP.exe 0x004868e0..0x004868f6 (entry in EAX). C++ overload:
 * the entry's own usage plus one; Scr_GetObjectUsage inlines it. */
float Scr_GetEntryUsage(script_variable_node_t *entryValue)
{
    return Scr_GetEntryUsage((unsigned char)(entryValue->packedTypeIndex & SCRIPT_VARIABLE_NODE_TYPE_MASK), entryValue->payload) + 1.0f;
}
#endif

#if !defined(SCRIPT_USAGE_C_PIECE) || SCRIPT_USAGE_C_PIECE == 4
float Scr_GetEndonUsage(uint16_t localVars)
{
    uint16_t pauseEntry =
        FindObjectVariable(scrVmPub.pauseArrayHandle, localVars);

    /* 0x00486cf4: JE to the 0.0 return; the found arm falls through. */
    if (pauseEntry) {
        return Scr_GetObjectUsage(FindObject(pauseEntry));
    }

    return 0.0f;
}

float Scr_GetObjectUsage(uint16_t object)
{
    float usage = 1.0f;
    uint16_t child;

    for (child = FindNextSibling(object);
         child != 0; child = FindNextSibling(child)) {
        usage = Scr_GetEntryUsage(&script_varNodes[child]) + usage;
    }

    return usage;
}

float Scr_GetThreadUsage(const VariableStackBuffer *stackBuf, float *endonUsage)
{
    int size;
    uint16_t localId;
    const uint8_t *buf;
    float usage;
    VariableUnion u;
    uint8_t type;

    size = stackBuf->size;
    /* Saved entries are packed type bytes followed by 4-byte values. */
    buf = (const uint8_t *)&stackBuf->entries[size];
    usage = Scr_GetObjectUsage(stackBuf->localId);
    *endonUsage = Scr_GetEndonUsage(stackBuf->localId);
    while (size) {
        buf -= sizeof(u);
        u = *(const VariableUnion *)buf;
        --buf;
        type = *buf;
        --size;
        /* 0x00486e9d: JE to the saved-frame arm; the value arm falls through. */
        if (type != SCRIPT_USAGE_STACK_ENTRY_CODEPOS) {
            usage += Scr_GetEntryUsage(type, u);
        } else {
            buf -= sizeof(u);
            u = *(const VariableUnion *)buf;
            localId = (uint16_t)u.payload;
            --buf;
            --size;
            usage += Scr_GetObjectUsage(localId);
            *endonUsage += Scr_GetEndonUsage(localId);
        }
    }

    return usage;
}
#endif
