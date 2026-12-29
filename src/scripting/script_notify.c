#ifndef SCRIPT_NOTIFY_C_DECLS
#define SCRIPT_NOTIFY_C_DECLS
#include "reference_static_assert.h"
#include "script_memory.h"
#include "script_notify.h"
#include "script_error_reporting.h"
#include "script_runtime_host.h"
#include "script_string.h"
#include "script_value.h"
#include "script_variable.h"
#include "script_vm.h"
#include "qcommon/q_memory.h"

#include <string.h>

enum {
    SCRIPT_NOTIFY_OBJECT_NAME_BASE = 65536,
    SCRIPT_NOTIFY_WAIT_KEY = 131072,
    SCRIPT_NOTIFY_STACK_KEY = 131073,
    SCRIPT_NOTIFY_VARIABLE_TYPE_MASK = 31,
    SCRIPT_NOTIFY_TIME_KEY_MASK = 0x00ffffff,
    SCRIPT_NOTIFY_MT_TAG = 1
};

REFERENCE_STATIC_ASSERT_MSG(scripting_script_notify, __LINE__, offsetof(VariableStackBuffer, pos) == 4,
               "i386 notify-frame pos offset changed");
REFERENCE_STATIC_ASSERT_MSG(scripting_script_notify, __LINE__, offsetof(VariableStackBuffer, size) == 8,
               "i386 notify-frame size offset changed");
REFERENCE_STATIC_ASSERT_MSG(scripting_script_notify, __LINE__, offsetof(VariableStackBuffer, entries) == 12,
               "i386 notify-frame header size changed");
#endif /* SCRIPT_NOTIFY_C_DECLS */

#if !defined(SCRIPT_NOTIFY_C_PIECE) || SCRIPT_NOTIFY_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0048d990..0x0048da46. */
void VM_ArchiveStack(int32_t valueCount, script_codepos_t codePos,
                                  uint16_t threadHandle,
                                  uint16_t objectHandle,
                                  VariableValue *valueBeforeArgs,
                                  uint32_t resumeTimeKey)
{
    size_t frameSize = offsetof(VariableStackBuffer, entries) +
                       (size_t)valueCount *
                           sizeof(VariableStackBufferEntry);
    VariableStackBuffer *frame = (VariableStackBuffer *)MT_Alloc(frameSize, SCRIPT_NOTIFY_MT_TAG);
    uint8_t *buf;
    uint16_t stackIndirection;
    uint16_t stackSlot;
    script_variable_node_t *stackNode;

    AddRefToObject(objectHandle);
    frame->localId = threadHandle;
    /* 0x0048d9ab loads the time before the position (EDX, EAX); the header
     * stores follow at 0x0048d9ce..0x0048d9e2. */
    frame->size = (uint16_t)valueCount;
    frame->time = resumeTimeKey;
    frame->pos = codePos;

    /* Saved entries are packed type bytes followed by 4-byte values. */
    /* 0x0048d9f3 walks the parameter itself (EBX), which LTCG passes in
     * EAX beside the count in ECX. */
    buf = (uint8_t *)frame->entries;
    /* 0x0048d9e7 stores the decremented depth before the loop; the loop
     * keeps the global in ECX and stores it again at 0x0048da0a. */
    --scrVmPub.callStackDepth;
    while (valueCount) {
        --valueCount;
        ++valueBeforeArgs;
        *buf = (uint8_t)valueBeforeArgs->type;
        if (valueBeforeArgs->type == SCRIPT_VAR_CODEPOS) {
            --scrVmPub.callStackDepth;
        }
        ++buf;
        *(coduo_script_value_payload_t *)buf = valueBeforeArgs->payload;
        buf += sizeof(coduo_script_value_payload_t);
    }

    stackIndirection = GetVariableIndexInternal(
            objectHandle, SCRIPT_NOTIFY_STACK_KEY);
    stackSlot = script_variableIndirections[stackIndirection].valueIndex;
    stackNode = &script_varNodes[stackSlot];
    stackNode->payload.valuePayload = (uintptr_t)frame;
    stackNode->packedTypeIndex |= SCRIPT_VAR_STACK;
}

/* Source: CoDUOMP.exe 0x0048da50..0x0048dc4e.
 * Name and signature: exact same-module Mac symbol
 * VM_TerminateStackInternal(unsigned short, VariableStackBuffer const *). */
void VM_TerminateStackInternal(uint16_t objectHandle,
                               VariableStackBuffer *frame)
{
    unsigned int size;
    unsigned short localId;
    unsigned char *buf;
    unsigned char type;
    VariableUnion u;

    RemoveVariable(objectHandle, SCRIPT_NOTIFY_STACK_KEY);
    RemoveRefToObject(objectHandle);

    size = frame->size;
    localId = frame->localId;
    /* 0x0048dad3 walks the packed entries backwards from their end, reading
     * each value before its type byte. */
    buf = (unsigned char *)&frame->entries[size];
    KillThread(localId);
    RemoveRefToObject(localId);

    while (size) {
        buf -= sizeof(VariableUnion);
        u = *(VariableUnion *)buf;
        --buf;
        type = *buf;
        --size;
        /* 0x0048db32: the value release falls through; the code-position
         * pair branches out. */
        if (type != SCRIPT_VAR_CODEPOS) {
            RemoveRefToValueOfType((script_variable_type_t)type, u);
        } else {
            buf -= sizeof(VariableUnion);
            u = *(VariableUnion *)buf;
            --buf;
            --size;
            KillThread(u.halves.valueOrRefCount);
            RemoveRefToObject(u.halves.valueOrRefCount);
        }
    }

    MT_Free(frame,
            offsetof(VariableStackBuffer, entries) +
                (size_t)frame->size * sizeof(frame->entries[0]));
}

/* Source: CoDUOMP.exe 0x0048dc70..0x0048dcb7.
 * Name and signature: exact same-module Mac symbol
 * VM_TerminateStack(unsigned short). */
void VM_TerminateStack(uint16_t objectHandle)
{
    uint16_t stackIndirection = FindVariableIndexInternal(
        objectHandle, SCRIPT_NOTIFY_STACK_KEY);
    uint16_t stackSlot =
        script_variableIndirections[stackIndirection].valueIndex;

    if (stackSlot != 0) {
        VariableStackBuffer *frame = (VariableStackBuffer *)
            script_varNodes[stackSlot].payload.valuePayload;
        VM_TerminateStackInternal(objectHandle, frame);
        return;
    }

    KillThread(objectHandle);
    RemoveRefToObject(objectHandle);
}

/* Source: CoDUOMP.exe 0x0048dcc0..0x0048dd69.
 * Name and signature: exact same-module Mac symbol
 * VM_CancelNotify(unsigned short, unsigned short). */
void VM_CancelNotify(uint16_t objectHandle, uint16_t waitThread)
{
    uint16_t notifyName = (uint16_t)(
        script_varNodes[waitThread].packedTypeIndex >> 8);
    uint16_t waitIndirection;
    uint16_t waitSlot;
    uint16_t waitRoot;
    uint16_t notifyIndirection;
    uint16_t notifySlot;
    uint16_t notifyBucket;

    ClearThreadNotifyName(waitThread);

    waitIndirection = FindVariableIndexInternal(
        objectHandle, SCRIPT_NOTIFY_WAIT_KEY);
    waitSlot = script_variableIndirections[waitIndirection].valueIndex;
    waitRoot = (uint16_t)
        script_varNodes[waitSlot].payload.valuePayload;

    notifyIndirection = FindVariableIndexInternal(waitRoot, notifyName);
    notifySlot = script_variableIndirections[notifyIndirection].valueIndex;
    notifyBucket = (uint16_t)
        script_varNodes[notifySlot].payload.valuePayload;

    RemoveObjectVariable(notifyBucket, waitThread);
    if (GetArraySize(notifyBucket) == 0) {
        RemoveVariable(waitRoot, notifyName);
        if (GetArraySize(waitRoot) == 0) {
            RemoveVariable(objectHandle,
                                       SCRIPT_NOTIFY_WAIT_KEY);
        }
    }
}

/* Source: CoDUOMP.exe 0x0048dd70..0x0048def2.
 * Name and signature: exact same-module Mac symbol
 * VM_Terminate(unsigned short). */
void VM_Terminate(uint16_t objectHandle)
{
    uint16_t stackIndirection = FindVariableIndexInternal(
        objectHandle, SCRIPT_NOTIFY_STACK_KEY);
    uint16_t stackSlot =
        script_variableIndirections[stackIndirection].valueIndex;
    VariableStackBuffer *frame;
    uint16_t ownerHandle;
    uint16_t pauseOwnerIndirection;
    uint16_t pauseOwnerSlot;
    uint32_t resumeTimeKey;
    uint16_t timeIndirection;
    uint16_t timeSlot;
    uint16_t timeBucket;
    if (stackSlot == 0) {
        return;
    }

    frame = (VariableStackBuffer *)
        script_varNodes[stackSlot].payload.valuePayload;
    ownerHandle = script_varNodes[objectHandle]
                               .payload.halves.parentHandle;

    pauseOwnerIndirection = FindVariableIndexInternal(
        scrVmPub.pauseArrayHandle,
        SCRIPT_NOTIFY_OBJECT_NAME_BASE + ownerHandle);
    pauseOwnerSlot = script_variableIndirections[pauseOwnerIndirection].valueIndex;
    if (pauseOwnerSlot != 0) {
        uint16_t pauseOwnerBucket = (uint16_t)
            script_varNodes[pauseOwnerSlot].payload.valuePayload;
        uint16_t pauseThreadIndirection = FindVariableIndexInternal(
            pauseOwnerBucket,
            SCRIPT_NOTIFY_OBJECT_NAME_BASE + objectHandle);
        uint16_t pauseThreadSlot =
            script_variableIndirections[pauseThreadIndirection].valueIndex;

        if (pauseThreadSlot != 0) {
            uint16_t waitObject = (uint16_t)
                script_varNodes[pauseThreadSlot]
                    .payload.valuePayload;

            VM_CancelNotify(waitObject, objectHandle);
            AddRefToObject(objectHandle);
            RemoveObjectVariable(pauseOwnerBucket,
                                             objectHandle);
            if (GetArraySize(pauseOwnerBucket) == 0) {
                RemoveObjectVariable(
                    scrVmPub.pauseArrayHandle, ownerHandle);
            }
            VM_TerminateStackInternal(objectHandle, frame);
            return;
        }
    }

    resumeTimeKey = frame->time;
    timeIndirection = FindVariableIndexInternal(
        scrVarPub.timeArrayHandle, resumeTimeKey);
    timeSlot = script_variableIndirections[timeIndirection].valueIndex;
    timeBucket = (uint16_t)
        script_varNodes[timeSlot].payload.valuePayload;

    AddRefToObject(objectHandle);
    RemoveObjectVariable(timeBucket, objectHandle);
    if (GetArraySize(timeBucket) == 0 &&
        resumeTimeKey != script_currentTimeKey) {
        RemoveVariable(scrVarPub.timeArrayHandle,
                                   resumeTimeKey);
    }
    VM_TerminateStackInternal(objectHandle, frame);
}

/* Source: CoDUOMP.exe 0x0048df00..0x0048e36d. */
void VM_Notify(uint16_t objectHandle, uint16_t notifyName,
               VariableValue *argTop)
{
    /* Locals follow coduo_lnxded 0x080ae54e: the wait slot and notify slot
     * variables are reused for their objects, one length serves the match
     * count and the old frame size, and the new count doubles as the copy
     * counter. */
    uint16_t notifyBucket;
    uint16_t waitRoot;
    uint16_t waitThread;
    VariableValue *arg;
    VariableValue *stackValue;
    VariableStackBuffer *frame;
    VariableStackBuffer *newFrame;
    unsigned char *buf;
    int len;
    int newLen;
    int bufLen;
    int newSize;
    int size;
    uint16_t parentHandle;
    uint16_t stackSlot;
    uint16_t pauseBucket;
    uint16_t child;
    unsigned char noAppend;
    VariableValue notifyValue;
    VariableValue savedValue;

    waitRoot = FindVariable(objectHandle, SCRIPT_NOTIFY_WAIT_KEY);
    if (!waitRoot) {
        return;
    }
    waitRoot = FindObject(waitRoot);

    notifyBucket = FindVariable(waitRoot, notifyName);
    if (!notifyBucket) {
        return;
    }
    notifyBucket = FindObject(notifyBucket);
    AddRefToObject(notifyBucket);

    /* 0x0048df90: the bucket's first waiter is re-read after every removal;
     * a waiter left waiting advances to its own sibling (0x0048e10a) and
     * rejoins the test at 0x0048dfc0. */
    for (;;) {
        child = FindNextSibling(notifyBucket);
next:
        if (!child) {
            break;
        }
        waitThread = (uint16_t)GetVariableName(child);
        parentHandle = GetSelf(waitThread);
        pauseBucket = FindObject(FindObjectVariable(scrVmPub.pauseArrayHandle, parentHandle));

        stackSlot = FindVariable(waitThread, SCRIPT_NOTIFY_STACK_KEY);
        if (!stackSlot) {
            ClearThreadNotifyName(waitThread);
            AddRefToObject(waitThread);
            RemoveObjectVariable(notifyBucket, waitThread);
            if (!GetArraySize(notifyBucket)) {
                RemoveVariable(waitRoot, notifyName);
                if (!GetArraySize(waitRoot)) {
                    RemoveVariable(objectHandle, SCRIPT_NOTIFY_WAIT_KEY);
                }
            }
            RemoveObjectVariable(pauseBucket, waitThread);
            if (!GetArraySize(pauseBucket)) {
                RemoveObjectVariable(scrVmPub.pauseArrayHandle, parentHandle);
            }
            AddRefToObject(parentHandle);
            KillThread(waitThread);
            RemoveRefToObject(waitThread);
            VM_Terminate(parentHandle);
            RemoveRefToObject(parentHandle);
            continue;
        }

        stackValue = GetVariableValueAddress(stackSlot);
        frame = (VariableStackBuffer *)stackValue->payload;
        if (frame->pos[-1] == 'N') {
            /* waittillmatch: compare the saved match values against the
             * notify arguments, newest argument first. */
            len = (signed char)frame->pos[0];
            buf = (unsigned char *)&frame->entries[frame->size - len];
            arg = argTop;
            while (len) {
                if (arg->type == SCRIPT_VAR_CODEPOS) {
                    goto nextWaiter;
                }
                --len;
                savedValue.type = (script_variable_type_t)*buf;
                if (savedValue.type == SCRIPT_VAR_CODEPOS) {
                    break;
                }
                ++buf;
                savedValue.u = *(VariableUnion *)buf;
                buf += sizeof(VariableUnion);
                AddRefToValueOfType(savedValue.type, savedValue.u);
                notifyValue = *arg;
                AddRefToValueOfType(notifyValue.type, notifyValue.u);
                if (!CheckEquality(&savedValue, &notifyValue)) {
                    RuntimeError(frame->pos, (signed char)frame->pos[0] - len + 2, scrVmPub.errorMessage, scrVmPubHead.errorSource);
                    scrVmPub.errorMessage = NULL;
                    scrVmPubHead.errorSource = NULL;
                    goto nextWaiter;
                }
                if (!savedValue.payload) {
                    goto nextWaiter;
                }
                --arg;
            }
            ++frame->pos;
            noAppend = 1;
        } else {
            noAppend = argTop->type == SCRIPT_VAR_CODEPOS;
        }

        ClearThreadNotifyName(waitThread);
        RemoveObjectVariable(notifyBucket, waitThread);
        if (!GetArraySize(notifyBucket)) {
            RemoveVariable(waitRoot, notifyName);
            if (!GetArraySize(waitRoot)) {
                RemoveVariable(objectHandle, SCRIPT_NOTIFY_WAIT_KEY);
            }
        }

        frame->time = script_currentTimeKey;
        GetObjectVariable(GetArray(GetVariable(scrVarPub.timeArrayHandle, script_currentTimeKey)), waitThread);

        RemoveObjectVariable(pauseBucket, waitThread);
        if (!GetArraySize(pauseBucket)) {
            RemoveObjectVariable(scrVmPub.pauseArrayHandle, parentHandle);
        }

        if (noAppend) {
            continue;
        }

        /* 0x0048e2a8: count the notify arguments above the code position and
         * append them to the saved frame. */
        len = frame->size;
        newLen = len;
        arg = argTop;
        do {
            ++newLen;
            --arg;
        } while (arg->type != SCRIPT_VAR_CODEPOS);

        bufLen = len * sizeof(VariableStackBufferEntry);
        newSize = newLen * sizeof(VariableStackBufferEntry) + offsetof(VariableStackBuffer, entries);
        size = bufLen + offsetof(VariableStackBuffer, entries);
        if (!MT_Realloc(size, newSize)) {
            newFrame = (VariableStackBuffer *)MT_Alloc(newSize, SCRIPT_NOTIFY_MT_TAG);
            newFrame->time = frame->time;
            newFrame->pos = frame->pos;
            newFrame->localId = frame->localId;
            Com_Memcpy(newFrame->entries, frame->entries, bufLen);
            MT_Free(frame, size);
            frame = newFrame;
            stackValue->payload = (uintptr_t)newFrame;
        }

        frame->size = (uint16_t)newLen;
        buf = (unsigned char *)frame->entries + bufLen;
        newLen -= len;
        do {
            ++arg;
            AddRefToValueOfType(arg->type, arg->u);
            *buf = (unsigned char)arg->type;
            ++buf;
            *(VariableUnion *)buf = arg->u;
            buf += sizeof(VariableUnion);
        } while (--newLen);
        continue;

nextWaiter:
        child = FindNextSibling(child);
        goto next;
    }

    RemoveRefToObject(notifyBucket);
}
#endif

#if !defined(SCRIPT_NOTIFY_C_PIECE) || SCRIPT_NOTIFY_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0048e8a0..0x0048e9ef. */
void ScriptNotify_StopAllWaiters(uint16_t objectHandle)
{
    uint16_t waitSlot;
    uint16_t notifySlot;
    uint16_t waiterSlot;
    uint16_t waitingThread;
    uint16_t stackSlot;

    /* 0x0048e8a2: every path returns to the WAIT lookup; the loop is not
     * rotated. */
    for (;;) {
        waitSlot = FindVariable(objectHandle, SCRIPT_NOTIFY_WAIT_KEY);
        if (!waitSlot) {
            return;
        }
        notifySlot = FindNextSibling(FindObject(waitSlot));
        if (!notifySlot) {
            return;
        }
        waiterSlot = FindNextSibling(FindObject(notifySlot));
        if (!waiterSlot) {
            return;
        }
        waitingThread = (uint16_t)GetVariableName(waiterSlot);
        AddRefToObject(waitingThread);
        stackSlot = FindVariable(waitingThread, SCRIPT_NOTIFY_STACK_KEY);
        if (stackSlot) {
            VM_TerminateStackInternal(waitingThread, (VariableStackBuffer *)GetVariableValueAddress(stackSlot)->payload);
        } else {
            KillThread(waitingThread);
            RemoveRefToObject(waitingThread);
        }
    }
}

/* Source: CoDUOMP.exe 0x0048e9f0..0x0048eb6a. */
void VM_TerminateTime(uint16_t threadList)
{
    AddRefToObject(threadList);

    for (;;) {
        uint16_t child = FindNextSibling(threadList);
        uint16_t thread;
        uint16_t stackIndirection;
        uint16_t stackSlot;
        if (child == 0) {
            break;
        }

        thread = (uint16_t)
            GetVariableName(child);
        AddRefToObject(thread);
        RemoveObjectVariable(threadList, thread);

        stackIndirection = FindVariableIndexInternal(
            thread, SCRIPT_NOTIFY_STACK_KEY);
        stackSlot = script_variableIndirections[stackIndirection].valueIndex;
        if (stackSlot != 0) {
            VariableStackBuffer *frame =
                (VariableStackBuffer *)
                    script_varNodes[stackSlot]
                        .payload.valuePayload;
            VM_TerminateStackInternal(thread, frame);
        } else {
            KillThread(thread);
            RemoveRefToObject(thread);
        }
    }

    RemoveRefToObject(threadList);
}

/* Source: CoDUOMP.exe 0x0048eb70..0x0048ef24. */
void VM_Resume(uint16_t threadList)
{
    Scr_ResetTimeout();
    AddRefToObject(threadList);

    for (;;) {
        uint16_t child = FindNextSibling(threadList);
        uint16_t objectHandle;
        uint16_t stackIndirection;
        uint16_t stackSlot;
        VariableStackBuffer *frame;
        int size;
        uint8_t *codePos;
        uint16_t threadHandle;
        unsigned char *buf;
        VariableValue *stackTop;
        uint16_t parentNode;
        if (child == 0) {
            break;
        }

        objectHandle = (uint16_t)
            GetVariableName(child);
        RemoveObjectVariable(threadList, objectHandle);

        stackIndirection = FindVariableIndexInternal(
            objectHandle, SCRIPT_NOTIFY_STACK_KEY);
        stackSlot = script_variableIndirections[stackIndirection].valueIndex;
        frame = (VariableStackBuffer *)
                script_varNodes[stackSlot].payload.valuePayload;

        RemoveVariable(objectHandle,
                                   SCRIPT_NOTIFY_STACK_KEY);

        /* 0x0048ec8d..0x0048ed08: the packed entries are read as a byte
         * stream, the depth stays in ECX across the loop and MT_Free re-reads
         * the frame size. */
        size = frame->size;
        codePos = frame->pos;
        threadHandle = frame->localId;
        buf = (unsigned char *)frame->entries;
        stackTop = &script_valueStack[0];

        while (size) {
            /* Retail VM_Resume has no value-stack limit check here. */
            ++stackTop;
            --size;
            stackTop->type = (script_variable_type_t)*buf++;
            stackTop->payload = *(coduo_script_value_payload_t *)buf;
            buf += sizeof(coduo_script_value_payload_t);

            if (stackTop->type == SCRIPT_VAR_CODEPOS) {
                script_returnStack[scrVmPub.callStackDepth] =
                    (uint8_t *)stackTop->payload;
                ++scrVmPub.callStackDepth;
            }
        }

        script_returnStack[scrVmPub.callStackDepth] = codePos;
        ++scrVmPub.callStackDepth;

        MT_Free(frame,
                offsetof(VariableStackBuffer, entries) +
                    frame->size * sizeof(frame->entries[0]));

        /* The original reads the thread node's parentHandle field (+2,
         * 0xaa6b6a) and type-checks THAT node (MOVZX word[thread*12+2] then
         * dword[parent*12+4] & 0x1f at 0x0048ed13-0x0048ed25) — i.e.
         * GetType(GetParentHandle(threadHandle)). The prior reconstruction read
         * hashOrFreeNext (+8) through the indirection table, a different
         * field and table, so the >= ARRAY branch dispatched on the wrong
         * node. */
        parentNode = GetSelf(threadHandle);
        /* 0x0048ed2a: the VM_Execute arm falls through; the dead-owner arm
         * branches out. */
        if (GetVarType(parentNode) < SCRIPT_VAR_ARRAY) {
            uint16_t result = VM_Execute(
                stackTop, codePos, threadHandle, objectHandle,
                &script_valueStack[0]);
            RemoveRefToObject(result);
            RemoveRefToValue(&script_valueStack[1]);
        } else {
            for (;;) {
                KillThread(threadHandle);
                RemoveRefToObject(threadHandle);

                /* Retail calls RemoveRefToValue from this pop loop (0x0048eea2) while the VM_Execute arm above
                 * inlines it. The unreachable goto below gives popValues an in-edge from a later block, so c2's
                 * frequency pass reaches the pop loop's header before that edge is known and gives the pop site
                 * frequency 0 (a call), without forming an irreducible loop that would halve the VM_Execute arm.
                 * It never executes. */
popValues:
                while (stackTop->type != SCRIPT_VAR_CODEPOS) {
                    RemoveRefToValue(stackTop);
                    --stackTop;
                }

                --scrVmPub.callStackDepth;
                if (stackTop == &script_valueStack[0]) {
                    break;
                    goto popValues;
                }

                /* 0x0048eeca..0x0048eed1: two separate one-entry steps. */
                --stackTop;
                threadHandle = stackTop->u.halves.valueOrRefCount;
                --stackTop;
            }
        }
    }

    RemoveRefToObject(threadList);
    ClearVariableValue(scrVarPub.tempValueHandle);
}
#endif

#if !defined(SCRIPT_NOTIFY_C_PIECE) || SCRIPT_NOTIFY_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0048f6f0..0x0048f7c0.  The Linux dedicated body
 * creates the same four roots in the same order and applies the same
 * 24-bit time-key mask. */
void Scr_InitSystem(uint32_t unused, uint32_t time)
{
    (void)unused;

    scrVarPub.timeArrayHandle = AllocObject();
    scrVmPub.pauseArrayHandle = Scr_AllocArray();
    script_levelObject = AllocObject();
    script_gameObject = AllocObject();
    script_currentTimeKey = time & SCRIPT_NOTIFY_TIME_KEY_MASK;
}

/* Source: CoDUOMP.exe 0x0048f7d0..0x0048fb35.  The Linux dedicated body
 * performs the same time-list termination, waiter cleanup, and root release. */
void Scr_ShutdownSystem(uint8_t unused)
{
    uint16_t child;
    (void)unused;

    for (child = FindNextSibling(scrVarPub.timeArrayHandle);
         child != 0; child = FindNextSibling(child)) {
        VM_TerminateTime(FindObject(child));
    }

    for (;;) {
        uint16_t pauseSlot = FindNextSibling(scrVmPub.pauseArrayHandle);
        uint16_t pauseBucket;
        uint16_t waiterSlot;
        uint16_t objectHandle;
        if (pauseSlot == 0) {
            break;
        }

        pauseBucket = FindObject(pauseSlot);
        waiterSlot = FindNextSibling(pauseBucket);
        objectHandle = (uint16_t)GetVariableValueAddress(waiterSlot)->payload;

        AddRefToObject(objectHandle);
        ScriptNotify_StopAllWaiters(objectHandle);
        RemoveRefToObject(objectHandle);
    }

    ClearObject(script_levelObject);
    RemoveRefToObject(script_levelObject);
    script_levelObject = 0;

    ClearObject(script_gameObject);
    RemoveRefToObject(script_gameObject);
    script_gameObject = 0;

    ClearObject(scrVarPub.timeArrayHandle);
    RemoveRefToObject(scrVarPub.timeArrayHandle);
    scrVarPub.timeArrayHandle = 0;

    RemoveRefToObject(scrVmPub.pauseArrayHandle);
    scrVmPub.pauseArrayHandle = 0;
}
#endif
