#ifndef SCRIPT_VARIABLE_C_DECLS
#define SCRIPT_VARIABLE_C_DECLS
#include "script_variable.h"
#include "script_runtime_host.h"
#include "script_string.h"
#include "script_memory.h"
#include "script_notify.h"
#include "script_value.h"
#include "script_vm.h"

#ifndef SCRIPT_VARIABLE_TYPE_MASK
#define SCRIPT_VARIABLE_TYPE_MASK 31
#endif
#ifndef SCRIPT_VARIABLE_NAME_SHIFT
#define SCRIPT_VARIABLE_NAME_SHIFT 8
#endif
enum {
    SCRIPT_VARIABLE_CHILD_COPY_OCCUPANCY_BITS = 96,
    SCRIPT_VARIABLE_OCCUPIED_MASK = 96,
    SCRIPT_VARIABLE_PRIMARY_BUCKET_BITS = 64,
    SCRIPT_VARIABLE_COLLISION_NODE_BITS = 32,
    SCRIPT_VARIABLE_HASH_MODULUS = 65535,
    SCRIPT_VARIABLE_HASH_PARENT_MULTIPLIER = 31,
    SCRIPT_VARIABLE_OBJECT_KEY_BASE = 65536,
    SCRIPT_VARIABLE_OBJECT_KEY_LIMIT = 131072,
    SCRIPT_VARIABLE_ENTITY_KEY_BIAS = 0x800000,
    SCRIPT_VARIABLE_ENTITY_KEY_MASK = 0xffffff,
    SCRIPT_VARIABLE_ENTITY_KEY_TEST_BIAS = 0x7e0000,
    SCRIPT_VARIABLE_ENTITY_KEY_TEST_LIMIT = 0xfdffff,
    SCRIPT_VARIABLE_PACKED_LOW_BYTE_MASK = 255,
    SCRIPT_CLASS_FIELD_STRING_TYPE = 15,
    SCRIPT_ENTITY_NUM_MASK = 65535
};

#endif /* SCRIPT_VARIABLE_C_DECLS */

#if !defined(SCRIPT_VARIABLE_C_PIECE) || SCRIPT_VARIABLE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00483360..0x004833c5. */
void InitVariables(void)
{
    uint16_t previous = 0;
    uint32_t index;

    for (index = 1; index < SCRIPT_VARIABLE_NODE_COUNT;
         ++index) {
        script_variable_node_t *node = &script_varNodes[index];

        node->packedTypeIndex = 0;
        script_varNodes[previous].hashOrFreeNext = (uint16_t)index;
        node->payload.halves.valueOrRefCount = previous;
        script_variableIndirections[index].valueIndex =
            (uint16_t)index;
        previous = (uint16_t)index;
    }

    script_varNodes[0].packedTypeIndex = 0;
    script_varNodes[previous].hashOrFreeNext = 0;
    script_variableIndirections[0].valueIndex = 0;
    script_varNodes[0].payload.halves.valueOrRefCount = previous;
}

/* Source: CoDUOMP.exe 0x004833d0..0x00483437. */
void Var_Init(void)
{
    SL_Init();
    InitVariables();
    scrClassMapRoots.classMapRoot = AllocObject();
    scrClassMapRoots.entityTypeClassMapRoot = AllocObject();
}

#endif

#if !defined(SCRIPT_VARIABLE_C_PIECE) || SCRIPT_VARIABLE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00483450..0x00483465.
 * Name and argument: exact same-module Mac symbol GetVariableKeyObject. */
uint32_t GetVariableKeyObject(uint16_t handle)
{
    return (script_varNodes[handle].packedTypeIndex >>
            SCRIPT_VARIABLE_NAME_SHIFT) -
           SCRIPT_VARIABLE_OBJECT_KEY_BASE;
}

/* Source: CoDUOMP.exe 0x00483470..0x00483480.
 * Name and argument: exact same-module Mac symbol GetEntityType. */
uint32_t GetEntityType(uint16_t handle)
{
    return script_varNodes[handle].packedTypeIndex >>
           SCRIPT_VARIABLE_NAME_SHIFT;
}

/* Source: CoDUOMP.exe 0x00483490..0x00483537.
 * This low-level entry returns an indirection-table index; zero means that
 * no child with the requested name exists. */
uint16_t FindVariableIndexInternal(uint16_t parentId, uint32_t name)
{
    uint16_t index;
    Variable *entry;
    script_variable_node_t *entryValue;
    Variable *newEntry;
    script_variable_node_t *newEntryValue;

    index = (parentId * SCRIPT_VARIABLE_HASH_PARENT_MULTIPLIER + name) % SCRIPT_VARIABLE_HASH_MODULUS + 1;
    entry = &script_variableIndirections[index];
    entryValue = &script_varNodes[entry->valueIndex];
    if ((entryValue->packedTypeIndex & SCRIPT_VARIABLE_OCCUPIED_MASK) != SCRIPT_VARIABLE_PRIMARY_BUCKET_BITS) {
        return 0;
    }
    if (entryValue->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT == name) {
        return index;
    }

    /* 0x004834e6..0x004834fa: each chain entry's value is loaded before the
     * loop test against the bucket entry. */
    index = entryValue->hashOrFreeNext;
    newEntry = &script_variableIndirections[index];
    newEntryValue = &script_varNodes[newEntry->valueIndex];
    while (newEntry != entry) {
        if (newEntryValue->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT == name) {
            return index;
        }
        index = newEntryValue->hashOrFreeNext;
        newEntry = &script_variableIndirections[index];
        newEntryValue = &script_varNodes[newEntry->valueIndex];
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00483540..0x00483855. */
uint16_t GetVariableIndexInternal(uint16_t parent,
                                  uint32_t name)
{
    /* 0x00483540: coduo_lnxded statement form; the tail links `id` through
     * `newEntry`, which the bucket paths set to the found index/entry. */
    uint16_t index;
    Variable *entry;
    script_variable_node_t *entryValue;
    uint16_t id;
    Variable *newEntry;
    script_variable_node_t *newEntryValue;
    uint16_t prev;
    uint16_t next;
    uint16_t siblingId;
    uint16_t prevValueIndex;
    uint16_t valueIndex;
    uint16_t nextSibling;
    Variable *nextSiblingEntry;
    script_variable_node_t *parentValue;

    index = (uint16_t)((parent * SCRIPT_VARIABLE_HASH_PARENT_MULTIPLIER + name) % SCRIPT_VARIABLE_HASH_MODULUS + 1);
    entry = &script_variableIndirections[index];
    entryValue = &script_varNodes[entry->valueIndex];

    if ((entryValue->packedTypeIndex & SCRIPT_VARIABLE_OCCUPIED_MASK) == SCRIPT_VARIABLE_PRIMARY_BUCKET_BITS) {
        if (entryValue->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT == name) {
            return index;
        }

        id = entryValue->hashOrFreeNext;
        newEntry = &script_variableIndirections[id];
        newEntryValue = &script_varNodes[newEntry->valueIndex];
        while (newEntry != entry) {
            if (newEntryValue->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT == name) {
                return id;
            }
            id = newEntryValue->hashOrFreeNext;
            newEntry = &script_variableIndirections[id];
            newEntryValue = &script_varNodes[newEntry->valueIndex];
        }

        id = script_varNodes[0].hashOrFreeNext;
        if (!id) {
            Scr_TerminalError("exceeded maximum number of script variables");
        }
        newEntry = &script_variableIndirections[id];
        newEntryValue = &script_varNodes[newEntry->valueIndex];
        script_varNodes[0].hashOrFreeNext = newEntryValue->hashOrFreeNext;
        script_varNodes[script_variableIndirections[script_varNodes[0].hashOrFreeNext].valueIndex].payload.halves.valueOrRefCount = 0;
        newEntryValue->packedTypeIndex = SCRIPT_VARIABLE_COLLISION_NODE_BITS;
        newEntryValue->hashOrFreeNext = entryValue->hashOrFreeNext;
        entryValue->hashOrFreeNext = id;
    } else {
        if ((entryValue->packedTypeIndex & SCRIPT_VARIABLE_OCCUPIED_MASK) == 0) {
            prev = script_varNodes[entry->valueIndex].payload.halves.valueOrRefCount;
            next = entryValue->hashOrFreeNext;
            script_varNodes[script_variableIndirections[prev].valueIndex].hashOrFreeNext = next;
            script_varNodes[script_variableIndirections[next].valueIndex].payload.halves.valueOrRefCount = prev;
            newEntryValue = &script_varNodes[entry->valueIndex];
        } else {
            id = script_varNodes[0].hashOrFreeNext;
            if (!id) {
                Scr_TerminalError("exceeded maximum number of script variables");
            }
            newEntry = &script_variableIndirections[id];
            newEntryValue = &script_varNodes[newEntry->valueIndex];
            next = newEntryValue->hashOrFreeNext;
            script_varNodes[0].hashOrFreeNext = next;
            script_varNodes[script_variableIndirections[next].valueIndex].payload.halves.valueOrRefCount = 0;

            siblingId = entryValue->nextSibling;
            script_varNodes[script_variableIndirections[entry->previousSibling].valueIndex].nextSibling = id;
            script_variableIndirections[siblingId].previousSibling = id;

            if ((entryValue->packedTypeIndex & SCRIPT_VARIABLE_OCCUPIED_MASK) == SCRIPT_VARIABLE_COLLISION_NODE_BITS) {
                siblingId = entryValue->hashOrFreeNext;
                prevValueIndex = script_variableIndirections[siblingId].valueIndex;
                while (script_varNodes[prevValueIndex].hashOrFreeNext != index) {
                    prevValueIndex = script_variableIndirections[script_varNodes[prevValueIndex].hashOrFreeNext].valueIndex;
                }
                script_varNodes[prevValueIndex].hashOrFreeNext = id;
            } else {
                entryValue->hashOrFreeNext = id;
            }

            newEntry->previousSibling = entry->previousSibling;
            valueIndex = newEntry->valueIndex;
            newEntry->valueIndex = entry->valueIndex;
            entry->valueIndex = valueIndex;
        }

        id = index;
        newEntry = entry;
        newEntryValue->packedTypeIndex = SCRIPT_VARIABLE_PRIMARY_BUCKET_BITS;
        newEntryValue->hashOrFreeNext = index;
    }

    parentValue = &script_varNodes[parent];
    nextSibling = parentValue->nextSibling;
    nextSiblingEntry = &script_variableIndirections[nextSibling];
    newEntryValue->nextSibling = nextSibling;
    nextSiblingEntry->previousSibling = id;
    newEntry->previousSibling = parentValue->hashOrFreeNext;
    parentValue->nextSibling = id;

    newEntryValue->packedTypeIndex = newEntryValue->packedTypeIndex & SCRIPT_VARIABLE_PACKED_LOW_BYTE_MASK;
    newEntryValue->packedTypeIndex |= name << SCRIPT_VARIABLE_NAME_SHIFT;

    if ((parentValue->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) == SCRIPT_VAR_ARRAY) {
        ++parentValue->payload.halves.parentHandle;
        if (name < SCRIPT_VARIABLE_OBJECT_KEY_BASE) {
            SL_AddRefToString((uint16_t)name);
        } else if (name < SCRIPT_VARIABLE_OBJECT_KEY_LIMIT) {
            AddRefToObject((uint16_t)name);
        }
    }

    return id;
}

/* Source: CoDUOMP.exe 0x00483860..0x004839c7. */
void MakeVariableExternal(
    Variable *slot,
    script_variable_node_t *parentNode)
{
    uint16_t indirection =
        (uint16_t)(slot - script_variableIndirections);
    uint16_t nodeIndex = slot->valueIndex;
    script_variable_node_t *node = &script_varNodes[nodeIndex];

    if ((parentNode->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) ==
        SCRIPT_VAR_ARRAY) {
        uint32_t name;

        --parentNode->payload.halves.parentHandle;
        /* 0x0048388c reads the name through the node pointer. */
        name = node->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT;

        if (name < SCRIPT_VARIABLE_OBJECT_KEY_BASE) {
            SL_RemoveRefToString((uint16_t)name);
        } else if (name < SCRIPT_VARIABLE_OBJECT_KEY_LIMIT) {
            RemoveRefToObject((uint16_t)name);
        }
    }

    if ((node->packedTypeIndex & SCRIPT_VARIABLE_OCCUPIED_MASK) ==
        SCRIPT_VARIABLE_PRIMARY_BUCKET_BITS) {
        uint16_t replacementIndirection = node->hashOrFreeNext;
        Variable *replacementSlot =
            &script_variableIndirections[replacementIndirection];
        script_variable_node_t *replacementNode =
            &script_varNodes[replacementSlot->valueIndex];

        if (replacementSlot != slot) {
            Variable removedSlot;
            uint16_t removedPrevious;
            uint16_t removedNext;
            uint16_t replacementPrevious;

            /* The original clears only the collision bit (AND ~0x20 at
             * 0x004838ee) before setting the primary-bucket bit, not the whole
             * occupancy mask; identical result for a promoted chain node but
             * this matches the machine code. */
            replacementNode->packedTypeIndex &=
                ~(uint32_t)SCRIPT_VARIABLE_COLLISION_NODE_BITS;
            replacementNode->packedTypeIndex |=
                SCRIPT_VARIABLE_PRIMARY_BUCKET_BITS;

            removedPrevious = slot->previousSibling;
            removedNext = node->nextSibling;
            replacementPrevious = replacementSlot->previousSibling;

            script_variableIndirections[replacementNode->nextSibling]
                .previousSibling = indirection;
            script_varNodes[
                script_variableIndirections[replacementPrevious]
                    .valueIndex]
                .nextSibling = indirection;
            script_variableIndirections[removedNext].previousSibling =
                replacementIndirection;
            script_varNodes[
                script_variableIndirections[removedPrevious].valueIndex]
                .nextSibling = replacementIndirection;

            removedSlot = *slot;
            *slot = *replacementSlot;
            *replacementSlot = removedSlot;
            indirection = replacementIndirection;
        }
    } else {
        Variable *previousSlot;
        Variable *chainSlot = slot;
        script_variable_node_t *chainNode = node;

        do {
            previousSlot = chainSlot;
            chainSlot = &script_variableIndirections[chainNode->hashOrFreeNext];
            chainNode = &script_varNodes[chainSlot->valueIndex];
        } while (chainSlot != slot);

        script_varNodes[previousSlot->valueIndex].hashOrFreeNext =
            node->hashOrFreeNext;
    }

    /* The original is a bare OR 0x60 (0x0048395f) with no preceding clear;
     * (x & ~0x60) | 0x60 == x | 0x60 for all x, so drop the redundant AND to
     * match the machine code. */
    node->packedTypeIndex |= SCRIPT_VARIABLE_OCCUPIED_MASK;
    node->hashOrFreeNext = indirection;
}

/* Source: CoDUOMP.exe 0x004839d0..0x00483a6c. */
void ClearObjectInternal(uint16_t object)
{
    script_variable_node_t *objectNode =
        &script_varNodes[object];
    Variable *slot =
        &script_variableIndirections[objectNode->nextSibling];
    uint16_t child = slot->valueIndex;

    while (child != object) {
        MakeVariableExternal(slot, objectNode);
        slot = &script_variableIndirections[
            script_varNodes[child].nextSibling];
        child = slot->valueIndex;
    }

    child = script_variableIndirections[objectNode->nextSibling].valueIndex;
    while (child != object) {
        script_variable_node_t *childNode = &script_varNodes[child];

        child = script_variableIndirections[childNode->nextSibling].valueIndex;
        FreeValueInternal(childNode);
    }
}

/* Source: CoDUOMP.exe 0x00483a70..0x00483a90. */
void ClearObject(uint16_t object)
{
    AddRefToObject(object);
    ClearObjectInternal(object);
    RemoveRefToObject(object);
}

/* Source: CoDUOMP.exe 0x00483aa0..0x00483ab0. */
uint16_t GetThreadNotifyName(uint16_t thread)
{
    return (uint16_t)GetVariableName(thread);
}

/* Source: CoDUOMP.exe 0x00483ac0..0x00483ae8. */
void SetThreadNotifyName(uint16_t thread, uint16_t name)
{
    SL_AddRefToString(name);
    script_varNodes[thread].packedTypeIndex |=
        (uint32_t)name << SCRIPT_VARIABLE_NAME_SHIFT;
}

/* Source: CoDUOMP.exe 0x00483af0..0x00483b50. */
void ClearThreadNotifyName(uint16_t thread)
{
    SL_RemoveRefToString((uint16_t)(script_varNodes[thread].packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT));
    script_varNodes[thread].packedTypeIndex &= 0xff;
}

/* Source: CoDUOMP.exe 0x00483b60..0x00483e46. */
void KillThread(uint16_t objectHandle)
{
    uint16_t parentHandle;
    uint16_t pauseSlot;
    AddRefToObject(objectHandle);
    ClearObjectInternal(objectHandle);
    RemoveRefToObject(
        GetSelf(objectHandle));
    parentHandle = GetSelf(objectHandle);

    pauseSlot = FindObjectVariable(
        scrVmPub.pauseArrayHandle, objectHandle);
    if (pauseSlot != 0) {
        uint16_t pauseBucket =
            FindObject(pauseSlot);

        for (;;) {
            uint16_t child =
                FindNextSibling(pauseBucket);
            uint16_t waitingThread;
            uint16_t waitingSlot;
            uint16_t waitObject;
            if (child == 0) {
                break;
            }

            waitingThread = (uint16_t)
                GetVariableName(child);
            waitingSlot = FindObjectVariable(pauseBucket,
                                               waitingThread);
            waitObject = (uint16_t)
                GetVariableValueAddress(waitingSlot)->payload;

            VM_CancelNotify(waitObject, waitingThread);
            /* The original clears only the low nibble (AND ~0xf at 0x00483ca4 /
             * 0x00483dfb) before setting DEAD_THREAD, not the full 0x1f type mask. */
            script_varNodes[waitingThread].packedTypeIndex &= 0xfffffff0u;
            script_varNodes[waitingThread].packedTypeIndex |= SCRIPT_VAR_DEAD_THREAD;
            RemoveObjectVariable(pauseBucket,
                                             waitingThread);
            RemoveRefToObject(objectHandle);
        }

        RemoveObjectVariable(scrVmPub.pauseArrayHandle,
                                         objectHandle);
    }

    /* 0x00483d49 tests the 16-bit name. */
    if ((uint16_t)GetVariableName(objectHandle) != 0) {
        uint16_t parentPauseSlot =
            FindObjectVariable(scrVmPub.pauseArrayHandle,
                                           parentHandle);
        uint16_t parentPauseBucket =
            FindObject(parentPauseSlot);
        uint16_t waitingSlot =
            FindObjectVariable(parentPauseBucket,
                                           objectHandle);
        uint16_t waitObject = (uint16_t)
            GetVariableValueAddress(waitingSlot)->payload;

        VM_CancelNotify(waitObject, objectHandle);
        /* 0x00483daa looks the parent's pause bucket up again after
         * cancelling the notify. */
        parentPauseBucket = FindObject(
            FindObjectVariable(scrVmPub.pauseArrayHandle, parentHandle));
        RemoveObjectVariable(parentPauseBucket,
                                         objectHandle);
        if (GetArraySize(parentPauseBucket) == 0) {
            RemoveObjectVariable(scrVmPub.pauseArrayHandle,
                                             parentHandle);
        }
    }

    script_varNodes[objectHandle].packedTypeIndex &= 0xfffffff0u;
    script_varNodes[objectHandle].packedTypeIndex |= SCRIPT_VAR_DEAD_THREAD;
    RemoveRefToObject(objectHandle);
}

/* Source: CoDUOMP.exe 0x00483e50..0x00483eb8. */
script_variable_node_t *AllocVariable(void)
{
    uint16_t freeIndirection = script_varNodes[0].hashOrFreeNext;
    Variable *slot;
    uint16_t nodeIndex;
    script_variable_node_t *node;
    uint16_t nextIndirection;
    uint16_t nextNode;

    if (freeIndirection == 0) {
        Scr_TerminalError("exceeded maximum number of script variables");
    }

    slot = &script_variableIndirections[freeIndirection];
    nodeIndex = slot->valueIndex;
    node = &script_varNodes[nodeIndex];
    nextIndirection = node->hashOrFreeNext;

    script_varNodes[0].hashOrFreeNext = nextIndirection;
    nextNode = script_variableIndirections[nextIndirection].valueIndex;
    script_varNodes[nextNode].payload.halves.valueOrRefCount = 0;

    node->hashOrFreeNext = freeIndirection;
    node->nextSibling = freeIndirection;
    slot->previousSibling = freeIndirection;
    return node;
}

/* Source: CoDUOMP.exe 0x00483ec0..0x00483f3e. */
void FreeVariable(uint16_t handle)
{
    script_variable_node_t *node = &script_varNodes[handle];
    uint16_t selfIndirection = node->hashOrFreeNext;
    uint16_t previousSibling =
        script_variableIndirections[selfIndirection].previousSibling;
    uint16_t nextSibling = node->nextSibling;

    script_variableIndirections[nextSibling].previousSibling =
        previousSibling;
    script_varNodes[script_variableIndirections[previousSibling].valueIndex].nextSibling = nextSibling;

    node->packedTypeIndex &=
        ~(uint32_t)SCRIPT_VARIABLE_OCCUPIED_MASK;
    /* 0x00483f0b and 0x00483f1b read the free-list head twice: the store to
     * node->payload may alias variable 0. */
    node->hashOrFreeNext = script_varNodes[0].hashOrFreeNext;
    node->payload.halves.valueOrRefCount = 0;

    script_varNodes[script_variableIndirections[script_varNodes[0].hashOrFreeNext].valueIndex].payload.halves.valueOrRefCount = selfIndirection;
    script_varNodes[0].hashOrFreeNext = selfIndirection;
}

/* Source: CoDUOMP.exe 0x00483f40..0x00483f63. */
uint16_t AllocValue(void)
{
    script_variable_node_t *node = AllocVariable();

    node->packedTypeIndex = SCRIPT_VARIABLE_OCCUPIED_MASK;
    return (uint16_t)(node - script_varNodes);
}

/* Source: CoDUOMP.exe 0x00483f70..0x00483f98. */
uint16_t AllocObject(void)
{
    script_variable_node_t *node = AllocVariable();

    node->packedTypeIndex =
        SCRIPT_VARIABLE_OCCUPIED_MASK | SCRIPT_VAR_STRUCT;
    node->payload.halves.valueOrRefCount = 0;
    return (uint16_t)(node - script_varNodes);
}

/* Source: CoDUOMP.exe 0x00483fa0..0x00483fd7. */
uint16_t AllocEntity(int32_t classNum, uint16_t entityNum)
{
    script_variable_node_t *node = AllocVariable();

    /* 0x00483fa8..0x00483fbc: writing the type word first in source gives
     * retail's store schedule (entity number, refcount, type word). */
    node->packedTypeIndex =
        ((uint32_t)classNum << SCRIPT_VARIABLE_NAME_SHIFT) |
        SCRIPT_VARIABLE_OCCUPIED_MASK | SCRIPT_VAR_ENTITY;
    node->payload.halves.parentHandle = entityNum;
    node->payload.halves.valueOrRefCount = 0;
    return (uint16_t)(node - script_varNodes);
}

/* Source: CoDUOMP.exe 0x00483fe0..0x0048400e. */
uint16_t Scr_AllocArray(void)
{
    script_variable_node_t *node = AllocVariable();

    node->packedTypeIndex =
        SCRIPT_VARIABLE_OCCUPIED_MASK | SCRIPT_VAR_ARRAY;
    node->payload.halves.valueOrRefCount = 0;
    node->payload.halves.parentHandle = 0;
    return (uint16_t)(node - script_varNodes);
}

/* Source: CoDUOMP.exe 0x00484010..0x00484041. */
uint16_t AllocThread(uint16_t parent)
{
    script_variable_node_t *node = AllocVariable();

    /* Mac AllocThread order (type word, refcount, parent).  Retail's inlined
     * copies keep it where the parent is a local (VM_Execute's call opcodes,
     * 0x00489f7a..0x0048ab17) and store the parent first where it is a
     * parameter register (ENDON 0x0048c257, VM_ExecuteThread 0x0048f1f6) and
     * in this standalone body. */
    node->packedTypeIndex =
        SCRIPT_VARIABLE_OCCUPIED_MASK | SCRIPT_VAR_THREAD;
    node->payload.halves.valueOrRefCount = 0;
    node->payload.halves.parentHandle = parent;
    return (uint16_t)(node - script_varNodes);
}

/* Source: CoDUOMP.exe 0x00484050..0x0048405e. */
uint16_t GetSelf(uint16_t object)
{
    return script_varNodes[object].payload.halves.parentHandle;
}

/* Source: CoDUOMP.exe 0x00484060..0x004840ac. */
void FreeValueInternal(script_variable_node_t *node)
{
    /* 0x00484066 loads the payload dword once and the switch lays out the
     * object, string and vector cases in RemoveRefToValueOfType's order. */
    RemoveRefToValueOfType((script_variable_type_t)(node->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK), node->payload);
    FreeVariable((uint16_t)(node - script_varNodes));
}

/* Source: CoDUOMP.exe 0x004840d0..0x004840e1.
 * Name and argument: exact same-module Mac symbol FreeValue(uint16_t). */
void FreeValue(uint16_t handle)
{
    FreeValueInternal(&script_varNodes[handle]);
}

/* Source: CoDUOMP.exe 0x004840f0..0x004840fe.
 * Name and argument: exact same-module Mac symbol AddRefToObject. */
void AddRefToObject(uint16_t object)
{
    ++script_varNodes[object].payload.halves.valueOrRefCount;
}

/* Source: CoDUOMP.exe 0x00484100..0x00484142. */
void RemoveRefToObject(uint16_t object)
{
    script_variable_node_t *node = &script_varNodes[object];

    if (node->payload.halves.valueOrRefCount != 0) {
        --node->payload.halves.valueOrRefCount;
        return;
    }

    ClearObject(object);
    FreeVariable(object);
}

/* Source: CoDUOMP.exe 0x00484150..0x0048416a.  The original addresses the
 * vector payload first and clears its reference word through that payload. */
float *AllocVector(void)
{
    float *vectorValue = ((script_vector_storage_t *)MT_Alloc(sizeof(script_vector_storage_t), MT_TYPE_VECTOR))->value;

    SCRIPT_VECTOR_STORAGE_FROM_VALUE(vectorValue)->refCount = 0;
    return vectorValue;
}

/* Source: CoDUOMP.exe 0x00484170..0x0048419a. Name and signature: exact Mac
 * overload AllocVector(const float *). */
float *AllocVectorCopy(const vec3_t value)
{
    float *copy = AllocVector();

    copy[0] = value[0];
    copy[1] = value[1];
    copy[2] = value[2];
    return copy;
}

/* Source: CoDUOMP.exe 0x004841a0..0x004841b6. */
void AddRefToVector(const float *vectorValue)
{
    if ((const uint8_t *)vectorValue - script_vectorPool >= script_vectorPoolByteCount) {
        ++SCRIPT_VECTOR_STORAGE_FROM_VALUE(vectorValue)->refCount;
    }
}

/* Source: CoDUOMP.exe 0x004841c0..0x004841f8. */
void RemoveRefToVector(const float *vectorValue)
{
    if ((const uint8_t *)vectorValue - script_vectorPool < script_vectorPoolByteCount) {
        return;
    }

    if (SCRIPT_VECTOR_STORAGE_FROM_VALUE(vectorValue)->refCount) {
        --SCRIPT_VECTOR_STORAGE_FROM_VALUE(vectorValue)->refCount;
        return;
    }

    MT_Free(SCRIPT_VECTOR_STORAGE_FROM_VALUE(vectorValue), sizeof(script_vector_storage_t));
}

/* Source: CoDUOMP.exe 0x00484200..0x0048424b and the equivalent Linux
 * value-reference dispatcher. The original C++ overload takes a
 * VariableUnion by value; the C suffix only disambiguates that overload. */
void AddRefToValueOfType(script_variable_type_t type, VariableUnion value)
{
    switch (type) {
    case SCRIPT_VAR_OBJECT:
        AddRefToObject((uint16_t)value.payload);
        break;
    case SCRIPT_VAR_STRING:
    case SCRIPT_VAR_LOCALIZED_STRING:
        SL_AddRefToString((uint16_t)value.payload);
        break;
    case SCRIPT_VAR_VECTOR:
        AddRefToVector((const float *)value.payload);
        break;
    default:
        break;
    }
}

/* Source: CoDUOMP.exe 0x00484270..0x00484295 and the equivalent Linux
 * value-reference dispatcher. */
void RemoveRefToValueOfType(script_variable_type_t type, VariableUnion value)
{
    switch (type) {
    case SCRIPT_VAR_OBJECT:
        RemoveRefToObject((uint16_t)value.payload);
        break;
    case SCRIPT_VAR_STRING:
    case SCRIPT_VAR_LOCALIZED_STRING:
        SL_RemoveRefToString((uint16_t)value.payload);
        break;
    case SCRIPT_VAR_VECTOR:
        RemoveRefToVector((const float *)value.payload);
        break;
    default:
        break;
    }
}

/* Source: CoDUOMP.exe 0x004842c0..0x004842cf.
 * Exact same-module Mac signature: IsValidArrayIndex(unsigned int). */
qboolean IsValidArrayIndex(uint32_t name)
{
    return name + SCRIPT_VARIABLE_ENTITY_KEY_TEST_BIAS <=
                   SCRIPT_VARIABLE_ENTITY_KEY_TEST_LIMIT
               ? qtrue
               : qfalse;
}

/* Source: CoDUOMP.exe 0x004842d0..0x004842da.
 * Exact same-module Mac signature: GetInternalVariableIndex(unsigned int). */
uint32_t GetInternalVariableIndex(uint32_t name)
{
    return (name - SCRIPT_VARIABLE_ENTITY_KEY_BIAS) &
           SCRIPT_VARIABLE_ENTITY_KEY_MASK;
}

/* Source: CoDUOMP.exe 0x004842e0..0x004842f7.
 * Exact same-module
 * Mac signature: FindArrayVariableIndex(unsigned short, unsigned int). */
uint16_t FindArrayVariableIndex(uint16_t parent, uint32_t name)
{
    return FindVariableIndexInternal(
        parent, GetInternalVariableIndex(name));
}

/* Source: CoDUOMP.exe 0x00484300..0x00484322. */
uint16_t FindArrayVariable(uint16_t parent, int32_t name)
{
    uint16_t indirection =
        FindArrayVariableIndex(parent, name);
    return script_variableIndirections[indirection].valueIndex;
}

/* Source: CoDUOMP.exe 0x00484330..0x00484348. */
uint16_t FindVariable(uint16_t parent, uint32_t name)
{
    uint16_t indirection =
        FindVariableIndexInternal(parent, name);
    return script_variableIndirections[indirection].valueIndex;
}

/* Source: CoDUOMP.exe 0x00484350..0x00484370. */
uint16_t FindObjectVariable(uint16_t parent, uint16_t object)
{
    uint16_t indirection = FindVariableIndexInternal(
        parent, SCRIPT_VARIABLE_OBJECT_KEY_BASE + object);
    return script_variableIndirections[indirection].valueIndex;
}

/* Source: CoDUOMP.exe 0x00484380..0x00484394.
 * Exact same-module
 * Mac signature: GetArrayVariableIndex(unsigned short, unsigned int). */
uint16_t GetArrayVariableIndex(uint16_t parent, uint32_t name)
{
    return GetVariableIndexInternal(
        parent, GetInternalVariableIndex(name));
}

/* Source: CoDUOMP.exe 0x004843a0..0x004844ba. */
uint16_t GetVariableField(uint16_t parent, uint16_t name)
{
    uint16_t index = FindVariableIndexInternal(parent, name);
    script_variable_node_t *parentNode;
    unsigned int parentType;
    uint16_t classRoot;
    uint16_t builtinField;
    uint16_t entityNum;
    script_variable_node_t *tempNode;

    /* 0x004843b4 tests the indirection index before reading its value. */
    if (index != 0) {
        return script_variableIndirections[index].valueIndex;
    }

    parentNode = &script_varNodes[parent];
    parentType = parentNode->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK;
    if (parentType < SCRIPT_VAR_DEAD_THREAD) {
        if (parentType != SCRIPT_VAR_ENTITY) {
            return GetVariable(parent, name);
        }

        classRoot = scrVarGlob.entityTypeUsageRecords[
                                 parentNode->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT]
                                 .classnum;
        builtinField = FindArrayVariable(classRoot, name);
        if (builtinField == 0) {
            return GetVariable(parent, name);
        }

        /* 0x0048445a reads the entity number before clearing the temp. */
        entityNum = parentNode->payload.halves.parentHandle;
        ClearVariableValue(scrVarPub.tempValueHandle);
        tempNode = &script_varNodes[scrVarPub.tempValueHandle];
        /* The original masks with 0xffffff08 (AND EDX,0xffffff08 at 0x0048446e) —
         * clearing the low byte except bit 3 — then ORs 0x8 (0x00484485). Match the
         * literal mask rather than ~0xff; the subsequent OR makes the result equal
         * but the machine code keeps bit 3 in the mask itself. */
        tempNode->packedTypeIndex |=
            (parentNode->packedTypeIndex & 0xffffff08u) | SCRIPT_VAR_KEY_VALUE;
        tempNode->payload.halves.valueOrRefCount = entityNum;
        tempNode->payload.halves.parentHandle =
            script_varNodes[builtinField].payload.halves.parentHandle;
        return scrVarPub.tempValueHandle;
    }

    ClearVariableValue(scrVarPub.tempValueHandle);
    return scrVarPub.tempValueHandle;
}

/* Source: CoDUOMP.exe 0x004844c0..0x00484540. */
void ClearVariableField(uint16_t parent, uint16_t name)
{
    script_variable_node_t *parentNode;
    unsigned int parentType;
    uint16_t classRoot;

    if (FindVariableIndexInternal(parent, name) != 0) {
        RemoveVariable(parent, name);
        return;
    }

    parentNode = &script_varNodes[parent];
    parentType = parentNode->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK;
    if (parentType >= SCRIPT_VAR_DEAD_THREAD ||
        parentType != SCRIPT_VAR_ENTITY) {
        return;
    }

    classRoot = scrVarGlob.entityTypeUsageRecords[
                             parentNode->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT]
                             .classnum;
    if (FindArrayVariable(classRoot, name) != 0) {
        Scr_Error("cannot set entity builtin key/value to undefined");
    }
}

/* Source: CoDUOMP.exe 0x00484550..0x0048456f.
 * Name: exact same-module Mac overload GetArrayVariable__FUsi. The descriptive
 * maintained C name distinguishes it from the unsigned-key overload below. */
uint16_t GetArrayVariable(uint16_t parent, int32_t name)
{
    return script_variableIndirections[GetVariableIndexInternal(parent, GetInternalVariableIndex(name))].valueIndex;
}

/* Source: CoDUOMP.exe 0x00484570..0x0048458f.
 * Name: exact same-module Mac overload GetArrayVariable__FUsUi. MSVC emits
 * the same normalization sequence as the signed-key overload. */
uint16_t GetArrayVariableUnsigned(uint16_t parent, uint32_t name)
{
    return script_variableIndirections[GetVariableIndexInternal(parent, (name - SCRIPT_VARIABLE_ENTITY_KEY_BIAS) & SCRIPT_VARIABLE_ENTITY_KEY_MASK)].valueIndex;
}

/* Source: CoDUOMP.exe 0x00484590..0x004845a5. */
uint16_t GetVariable(uint16_t parent, uint32_t name)
{
    return script_variableIndirections[GetVariableIndexInternal(parent, name)].valueIndex;
}

/* Source: CoDUOMP.exe 0x004845b0..0x004845cd. */
uint16_t GetObjectVariable(uint16_t parent,
                           uint16_t object)
{
    return script_variableIndirections[GetVariableIndexInternal(parent, SCRIPT_VARIABLE_OBJECT_KEY_BASE + object)].valueIndex;
}

/* Source: CoDUOMP.exe 0x004845d0..0x00484613. */
void RemoveVariable(uint16_t parent, uint32_t name)
{
    uint16_t indirection =
        FindVariableIndexInternal(parent, name);
    Variable *slot = &script_variableIndirections[indirection];
    /* 0x004845ec forms the child node before MakeVariableExternal. */
    script_variable_node_t *childNode = &script_varNodes[slot->valueIndex];

    MakeVariableExternal(slot, &script_varNodes[parent]);
    FreeValueInternal(childNode);
}

/* Source: CoDUOMP.exe 0x00484620..0x0048466b. */
void RemoveObjectVariable(uint16_t parent,
                          uint16_t object)
{
    RemoveVariable(
        parent, SCRIPT_VARIABLE_OBJECT_KEY_BASE + object);
}

/* Source: CoDUOMP.exe 0x00484670..0x004846c3. */
void SafeRemoveArrayVariable(uint16_t parent,
                             uint32_t entityNum)
{
    Variable *slot;
    script_variable_node_t *childNode;

    uint32_t name =
        (entityNum - SCRIPT_VARIABLE_ENTITY_KEY_BIAS) &
        SCRIPT_VARIABLE_ENTITY_KEY_MASK;
    uint16_t indirection =
        FindVariableIndexInternal(parent, name);
    if (indirection == 0) {
        return;
    }

    slot = &script_variableIndirections[indirection];
    childNode = &script_varNodes[slot->valueIndex];
    MakeVariableExternal(slot, &script_varNodes[parent]);
    FreeValueInternal(childNode);
}

/* Source: CoDUOMP.exe 0x004846d0..0x0048471d. */
void RemoveArrayVariable(uint16_t parent,
                         uint32_t entityNum)
{
    uint32_t name =
        (entityNum - SCRIPT_VARIABLE_ENTITY_KEY_BIAS) &
        SCRIPT_VARIABLE_ENTITY_KEY_MASK;
    RemoveVariable(parent, name);
}

/* Source: CoDUOMP.exe 0x00484720..0x00484769. */
void SafeRemoveVariable(uint16_t parent,
                        uint32_t name)
{
    Variable *slot;
    script_variable_node_t *childNode;

    uint16_t indirection =
        FindVariableIndexInternal(parent, name);
    if (indirection == 0) {
        return;
    }

    slot = &script_variableIndirections[indirection];
    childNode = &script_varNodes[slot->valueIndex];
    MakeVariableExternal(slot, &script_varNodes[parent]);
    FreeValueInternal(childNode);
}

/* Source: CoDUOMP.exe 0x00484770..0x00484899. */
void CopyArray(uint16_t source, uint16_t dest)
{
    /* 0x004847a0..0x0048487b index the child node directly (esi = child * 12)
     * instead of holding a node pointer. */
    uint16_t child =
        script_variableIndirections[
            script_varNodes[source].nextSibling]
            .valueIndex;

    while (child != source) {
        unsigned int childType =
            script_varNodes[child].packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK;
        /* 0x004847c9 forms the indirection entry address before reading its
         * value index (`lea eax,[eax*4+...]`, `movzx eax,word [eax]`). */
        Variable *destEntry =
            &script_variableIndirections[GetVariableIndexInternal(
                dest, script_varNodes[child].packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT)];
        script_variable_node_t *destNode =
            &script_varNodes[destEntry->valueIndex];

        destNode->packedTypeIndex |= childType;
        /* 0x004847e7 lays out the plain-value copy first. */
        if (childType != SCRIPT_VAR_OBJECT) {
            destNode->payload.valuePayload =
                script_varNodes[child].payload.valuePayload;
            AddRefToValueOfType((script_variable_type_t)childType, script_varNodes[child].payload);
        } else if (GetVarType(script_varNodes[child].payload.halves.valueOrRefCount) ==
                   SCRIPT_VAR_ARRAY) {
            uint16_t newArray = Scr_AllocArray();

            destNode->payload.halves.valueOrRefCount = newArray;
            CopyArray(script_varNodes[child].payload.halves.valueOrRefCount, newArray);
        } else {
            destNode->payload.halves.valueOrRefCount =
                script_varNodes[child].payload.halves.valueOrRefCount;
            AddRefToObject(script_varNodes[child].payload.halves.valueOrRefCount);
        }

        child = script_variableIndirections[script_varNodes[child].nextSibling]
                    .valueIndex;
    }
}

/* Source: CoDUOMP.exe 0x004848a0..0x004848fb. */
void SetVariableValue(uint16_t handle,
                      const VariableValue *value)
{
    script_variable_node_t *node = &script_varNodes[handle];
    VariableValue oldValue;

    oldValue.payload = node->payload.valuePayload;
    oldValue.type = (script_variable_type_t)(
        node->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK);

    RemoveRefToValue(&oldValue);
    node->packedTypeIndex &= ~(uint32_t)SCRIPT_VARIABLE_TYPE_MASK;
    node->packedTypeIndex |= (uint32_t)value->type;
    node->payload.valuePayload = value->payload;
}

/* Source: CoDUOMP.exe 0x00484920..0x00484937. */
void SetNewVariableValue(uint16_t handle,
                         const VariableValue *value)
{
    script_variable_node_t *node = &script_varNodes[handle];

    node->packedTypeIndex |= (uint32_t)value->type;
    node->payload.valuePayload = value->payload;
}

/* Source: CoDUOMP.exe 0x00484940..0x0048494d. */
VariableValue *GetVariableValueAddress(uint16_t handle)
{
    /* VariableValue's alias-capable declaration makes this canonical prefix
     * view valid when native optimization performs type-based alias analysis. */
    return (VariableValue *)&script_varNodes[handle];
}

/* Source: CoDUOMP.exe 0x00484950..0x004849a7. */
void ClearVariableValue(uint16_t handle)
{
    script_variable_node_t *node = &script_varNodes[handle];
    VariableValue oldValue;

    oldValue.payload = node->payload.valuePayload;
    oldValue.type = (script_variable_type_t)(
        node->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK);

    RemoveRefToValue(&oldValue);
    node->packedTypeIndex &= SCRIPT_VARIABLE_CHILD_COPY_OCCUPANCY_BITS;
}

/* Source: CoDUOMP.exe 0x004849d0..0x00484a45. */
void SetVariableFieldValue(uint16_t handle,
                           VariableValue *value)
{
    script_variable_node_t *node = &script_varNodes[handle];
    uint32_t packedTypeIndex = node->packedTypeIndex;

    /* 0x004849f0 dispatches the field case and the released old value
     * through one jump table before storing the new value. */
    switch (packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) {
    case SCRIPT_VAR_KEY_VALUE:
        ScriptRuntime_SetObjectFieldValue(
            (int32_t)(packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT),
            node->payload.halves.valueOrRefCount,
            node->payload.halves.parentHandle, value);
        return;
    case SCRIPT_VAR_OBJECT:
        RemoveRefToObject(node->payload.halves.valueOrRefCount);
        break;
    case SCRIPT_VAR_STRING:
    case SCRIPT_VAR_LOCALIZED_STRING:
        SL_RemoveRefToString(node->payload.halves.valueOrRefCount);
        break;
    case SCRIPT_VAR_VECTOR:
        RemoveRefToVector((const float *)node->payload.valuePayload);
        break;
    default:
        break;
    }

    node->packedTypeIndex &= ~(uint32_t)SCRIPT_VARIABLE_TYPE_MASK;
    node->packedTypeIndex |= (uint32_t)value->type;
    node->payload.valuePayload = value->payload;
}

/* Source: CoDUOMP.exe 0x00484a70..0x00484a8e. */
void GetVariableValue(uint16_t handle, VariableValue *value)
{
    script_variable_node_t *node = &script_varNodes[handle];

    value->type = (script_variable_type_t)(
        node->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK);
    value->payload = node->payload.valuePayload;
}

/* Source: CoDUOMP.exe 0x00484a90..0x00484b63. */
void GetVariableFieldValue(uint16_t handle,
                           VariableValue *value)
{
    script_variable_node_t *node = &script_varNodes[handle];
    uint32_t packedTypeIndex = node->packedTypeIndex;
    script_variable_type_t type =
        (script_variable_type_t)(packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK);

    /* 0x00484aa8..0x00484b5b: one jump table over types 1..8 holds the
     * key/value field read and the inlined reference dispatch; the reference
     * is taken before the value is copied out of the node. The packed word is
     * loaded once (ESI) for both the type and the field name. */
    switch (type) {
    case SCRIPT_VAR_KEY_VALUE:
        ScriptRuntime_GetObjectFieldValue(
            (int32_t)(packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT),
            node->payload.halves.valueOrRefCount,
            node->payload.halves.parentHandle, value);

        if (value->type == SCRIPT_VAR_OBJECT &&
            GetVarType((uint16_t)value->payload) ==
                SCRIPT_VAR_ARRAY) {
            /* coduo_lnxded 0x080a7893 reuses the handle parameter for the
             * copied array; that reuse keeps the handle on the stack in the
             * Windows register ABI (0x00484a90). */
            handle = (uint16_t)value->payload;
            RemoveRefToObject(handle);
            /* 0x00484b02 stores only the low word of the payload. */
            value->u.halves.valueOrRefCount = Scr_AllocArray();
            CopyArray(handle, value->u.halves.valueOrRefCount);
        }
        return;
    case SCRIPT_VAR_OBJECT:
        AddRefToObject(node->payload.halves.valueOrRefCount);
        break;
    case SCRIPT_VAR_STRING:
    case SCRIPT_VAR_LOCALIZED_STRING:
        SL_AddRefToString(node->payload.halves.valueOrRefCount);
        break;
    case SCRIPT_VAR_VECTOR:
        AddRefToVector((const float *)node->payload.valuePayload);
        break;
    default:
        break;
    }

    value->type = type;
    value->payload = node->payload.valuePayload;
}

#endif

#if !defined(SCRIPT_VARIABLE_C_PIECE) || SCRIPT_VARIABLE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00484c40..0x00484c4e. */
unsigned int GetArraySize(uint16_t handle)
{
    return script_varNodes[handle].payload.halves.parentHandle;
}

/* Source: CoDUOMP.exe 0x00484c50..0x00484c7d. */
uint16_t FindNextSibling(uint16_t handle)
{
    uint16_t nextSibling = script_varNodes[handle].nextSibling;

    /* 0x00484c66 re-extends the 16-bit sibling id for GetVarType's
     * parameter.  Reading the indirection twice (one CSE'd load) rather than
     * through a named id local gives retail's register choice where this is
     * inlined into sibling loops (CopyEntity 0x00486090). */
    if (GetVarType(script_variableIndirections[nextSibling].valueIndex) >= SCRIPT_VAR_THREAD) {
        return 0;
    }
    return script_variableIndirections[nextSibling].valueIndex;
}

/* Source: CoDUOMP.exe 0x00484c80..0x00484c90. */
uint32_t GetVariableName(uint16_t handle)
{
    return script_varNodes[handle].packedTypeIndex >>
           SCRIPT_VARIABLE_NAME_SHIFT;
}

/* Source: CoDUOMP.exe 0x00484ca0..0x00484cee. */
uint16_t GetObject(uint16_t handle)
{
    script_variable_node_t *node = &script_varNodes[handle];

    if ((node->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) ==
        SCRIPT_VAR_UNDEFINED) {
        node->packedTypeIndex |= SCRIPT_VAR_OBJECT;
        node->payload.halves.valueOrRefCount =
            AllocObject();
    }

    return node->payload.halves.valueOrRefCount;
}

/* Source: CoDUOMP.exe 0x00484cf0..0x00484d44. */
uint16_t GetArray(uint16_t handle)
{
    script_variable_node_t *node = &script_varNodes[handle];

    if ((node->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) ==
        SCRIPT_VAR_UNDEFINED) {
        node->packedTypeIndex |= SCRIPT_VAR_OBJECT;
        node->payload.halves.valueOrRefCount =
            Scr_AllocArray();
    }

    return node->payload.halves.valueOrRefCount;
}

/* Source: CoDUOMP.exe 0x00484d50..0x00484d5e. */
uint16_t FindObject(uint16_t handle)
{
    return script_varNodes[handle]
        .payload.halves.valueOrRefCount;
}

/* Source: CoDUOMP.exe 0x00484d60..0x00484d77. */
qboolean IsFieldObject(uint16_t handle)
{
    script_variable_node_t *entryValue = &script_varNodes[handle];

    return (entryValue->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) < SCRIPT_VAR_ARRAY;
}

/* Source: CoDUOMP.exe 0x00484d80..0x00484d99. */
qboolean Scr_IsThreadAlive(uint16_t handle)
{
    return (script_varNodes[handle].packedTypeIndex &
            SCRIPT_VARIABLE_TYPE_MASK) == SCRIPT_VAR_THREAD
               ? qtrue
               : qfalse;
}

#endif

#if !defined(SCRIPT_VARIABLE_C_PIECE) || SCRIPT_VARIABLE_C_PIECE == 4
/* Source: CoDUOMP.exe 0x00484e70..0x00484e80. */
/* Unsigned: inlined relational tests compare it unsigned (FindNextSibling
 * 0x00484c79 sbb, VM_Resume 0x0048ed2a jae). */
unsigned int GetVarType(uint16_t handle)
{
    return script_varNodes[handle].packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK;
}

/* Source: CoDUOMP.exe 0x00484e90..0x00484f44. */
void Scr_FreeEntityNum(int32_t entityNum, int32_t classNum)
{
    uint16_t classMapSlot;
    uint16_t classMap;
    uint16_t entitySlot;
    uint16_t entityObject;
    script_variable_node_t *entryValue;

    if (scrVarPub.runtimeActive == qfalse) {
        return;
    }

    classMapSlot = FindVariable(scrClassMapRoots.entityTypeClassMapRoot, (uint32_t)classNum);
    classMap = FindObject(classMapSlot);
    entitySlot = FindArrayVariable(classMap, entityNum);
    if (entitySlot == 0) {
        return;
    }

    entityObject = FindObject(entitySlot);
    /* 0x00484f02..0x00484f1c: the type change goes through one node pointer
     * and is stored before the inlined reference increment. */
    entryValue = &script_varNodes[entityObject];
    entryValue->packedTypeIndex &= ~(uint32_t)SCRIPT_VARIABLE_TYPE_MASK;
    entryValue->packedTypeIndex |= SCRIPT_VAR_DEAD_ENTITY;

    AddRefToObject(entityObject);
    ScriptNotify_StopAllWaiters(entityObject);
    ClearObjectInternal(entityObject);
    RemoveRefToObject(entityObject);
    RemoveArrayVariable(classMap, entityNum);
}

/* Source: CoDUOMP.exe 0x00484f50..0x00485060. */
void Scr_SetClassMap(script_class_map_entry_t *records, uint32_t count)
{
    uint32_t index;

    scrVarGlob.entityTypeUsageRecords = records;
    scrVarGlob.entityTypeUsageCount = count;

    for (index = 0; index < count; ++index) {
        uint16_t classFieldSlot;

        uint16_t entityMapSlot =
            GetVariable(scrClassMapRoots.entityTypeClassMapRoot,
                        index);
        GetArray(entityMapSlot);

        classFieldSlot = GetVariable(scrClassMapRoots.classMapRoot, index);
        records[index].classnum =
            GetArray(classFieldSlot);
    }
}

/* Source: CoDUOMP.exe 0x00485070..0x00485138. */
void Scr_RemoveClassMap(void)
{
    uint32_t index;

    if (scrVarPub.runtimeActive == qfalse) {
        return;
    }

    for (index = 0; index < scrVarGlob.entityTypeUsageCount; ++index) {
        SafeRemoveVariable(scrClassMapRoots.classMapRoot, index);
        SafeRemoveVariable(scrClassMapRoots.entityTypeClassMapRoot,
                                           index);
    }
}

/* Source: CoDUOMP.exe 0x00485140..0x0048524e. */
void Scr_AddClassField(uint16_t classRoot, const char *name,
                       uint16_t offset)
{
    uint16_t tempHash = SL_FindCanonicalString(name);
    uint16_t string;
    uint16_t field;
    script_variable_node_t *entryValue;
    /* 0x0048516a and 0x004851f6 form the node pointer (LEA) and store
     * through it. */
    if (tempHash != 0) {
        entryValue = &script_varNodes[GetArrayVariableUnsigned(classRoot, tempHash)];
        entryValue->packedTypeIndex &= ~(uint32_t)SCRIPT_VARIABLE_TYPE_MASK;
        entryValue->packedTypeIndex |= SCRIPT_VAR_INT;
        entryValue->payload.halves.parentHandle = offset;
    }

    string = SL_GetString_(name, 0, SCRIPT_CLASS_FIELD_STRING_TYPE);
    field = GetVariable(classRoot, string);
    SL_RemoveRefToString(string);
    entryValue = &script_varNodes[field];
    entryValue->packedTypeIndex &= ~(uint32_t)SCRIPT_VARIABLE_TYPE_MASK;
    entryValue->packedTypeIndex |= SCRIPT_VAR_INT;
    entryValue->payload.halves.parentHandle = offset;
}

/* Source: CoDUOMP.exe 0x00485250..0x0048529a. */
int Scr_GetOffset(uint16_t classRoot, const char *name)
{
    uint16_t field = FindVariable(classRoot, SL_ConvertFromString(name));

    if (field) {
        return script_varNodes[field].payload.halves.parentHandle;
    }
    return -1;
}

/* Source: CoDUOMP.exe 0x004852a0..0x004852f6. */
uint16_t FindEntityId(int32_t entityNum, int32_t classNum)
{
    uint16_t classMapSlot =
        FindVariable(scrClassMapRoots.entityTypeClassMapRoot,
                                 (uint32_t)classNum);
    uint16_t classMap = FindObject(classMapSlot);
    uint16_t entitySlot =
        FindArrayVariable(classMap, entityNum);

    if (entitySlot == 0) {
        return 0;
    }

    return script_varNodes[entitySlot]
        .payload.halves.valueOrRefCount;
}

/* Source: CoDUOMP.exe 0x00485300..0x004853b3. */
uint16_t Scr_GetEntityId(int32_t entityNum, int32_t classNum)
{
    /* Locals, the nested lookup and the node-pointer reload after
     * AllocEntity follow coduo_lnxded 0x080a80e8. */
    uint16_t classMap;
    uint16_t entitySlot;
    uint16_t entityObject;
    script_variable_node_t *entityValue;

    classMap = FindObject(FindVariable(scrClassMapRoots.entityTypeClassMapRoot, (uint32_t)classNum));
    entitySlot = GetArrayVariable(classMap, entityNum);
    entityValue = &script_varNodes[entitySlot];
    if (entityValue->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) {
        return entityValue->payload.halves.valueOrRefCount;
    }

    entityObject = AllocEntity(classNum, (uint16_t)(entityNum & SCRIPT_ENTITY_NUM_MASK));
    entityValue = &script_varNodes[entitySlot];
    entityValue->packedTypeIndex |= SCRIPT_VAR_OBJECT;
    entityValue->payload.halves.valueOrRefCount = entityObject;
    return entityObject;
}
#endif

#if !defined(SCRIPT_VARIABLE_C_PIECE) || SCRIPT_VARIABLE_C_PIECE == 5
/* Source: CoDUOMP.exe 0x00485ff0..0x00486028.
 * The complete body is the source operation used by
 * SCRIPT_OP_NEW_ARRAY: install a newly allocated array object into a value. */
void GetEmptyArray(VariableValue *value)
{
    value->type = SCRIPT_VAR_OBJECT;
    value->u.halves.valueOrRefCount = Scr_AllocArray();
}

/* Source: CoDUOMP.exe 0x00486030..0x0048607d.
 * Name and signature: same-module Mac symbol SetEmptyArray(unsigned short). */
void SetEmptyArray(uint16_t handle)
{
    script_variable_node_t *entryValue = &script_varNodes[handle];

    entryValue->packedTypeIndex |= SCRIPT_VAR_OBJECT;
    entryValue->payload.halves.valueOrRefCount = Scr_AllocArray();
}

/* Source: CoDUOMP.exe 0x00486080..0x0048608e.
 * Name and signature: same-module Mac symbol GetEntnum(unsigned short).
 * This separately retained accessor reads the same parent/entnum word as
 * GetSelf. */
unsigned int GetEntnum(uint16_t handle)
{
    return script_varNodes[handle].payload.halves.parentHandle;
}

/* Source: CoDUOMP.exe 0x00486090..0x0048615e. */
void CopyEntity(uint16_t source, uint16_t dest)
{
    uint16_t child = FindNextSibling(source);

    while (child != 0) {
        script_variable_node_t *sourceNode =
            &script_varNodes[child];
        uint32_t sourceName =
            sourceNode->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT;

        if (sourceName != SCRIPT_VARIABLE_OBJECT_KEY_LIMIT) {
            uint16_t destIndirection =
                GetVariableIndexInternal(dest, sourceName);
            script_variable_node_t *destNode =
                &script_varNodes[
                    script_variableIndirections[destIndirection]
                        .valueIndex];
            uint32_t copiedPackedType =
                sourceNode->packedTypeIndex &
                ~(uint32_t)SCRIPT_VARIABLE_CHILD_COPY_OCCUPANCY_BITS;
            script_variable_type_t copiedType =
                (script_variable_type_t)(
                    copiedPackedType & SCRIPT_VARIABLE_TYPE_MASK);
            VariableUnion value;

            destNode->packedTypeIndex |= copiedPackedType;
            /* 0x0048611a loads the source value once, after the type store,
             * for the store and the AddRefToValueOfType argument. */
            value = sourceNode->payload;
            destNode->payload = value;
            AddRefToValueOfType(copiedType, value);
        }

        child = FindNextSibling(child);
    }
}

/* Source: CoDUOMP.exe 0x00486160..0x004861c0. */
void Scr_CopyEntityNum(int32_t sourceEntityNum, int32_t destEntityNum,
                       int32_t classNum)
{
    uint16_t source = FindEntityId(sourceEntityNum, classNum);
    uint16_t dest;

    if (source == 0 || FindNextSibling(source) == 0) {
        return;
    }

    dest = Scr_GetEntityId(destEntityNum, classNum);
    CopyEntity(source, dest);
}
#endif
