#ifndef SCRIPT_THREAD_C_DECLS
#define SCRIPT_THREAD_C_DECLS
#include "script_notify.h"
#include "script_error_reporting.h"
#include "script_runtime_host.h"
#include "script_thread.h"
#include "script_value.h"
#include "script_variable.h"
#include "script_vm.h"
#endif /* SCRIPT_THREAD_C_DECLS */

#if !defined(SCRIPT_THREAD_C_PIECE) || SCRIPT_THREAD_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0048e370..0x0048e5c2. */
void Scr_NotifyId(uint16_t objectHandle, uint16_t notifyName,
                  uint32_t paramCount)
{
    VariableValue *stackBase;
    uint32_t savedDepth;
    script_variable_type_t savedType;
    while (script_vmParamNum != 0) {
        RemoveRefToValue(scrVmPub.valueStackTop);
        scrVmPub.valueStackTop--;
        script_vmParamNum--;
    }

    stackBase = &scrVmPub.valueStackTop[-(int32_t)paramCount];
    savedDepth = scrVmPubPost.valueStackDepth - paramCount;
    savedType = stackBase->type;

    stackBase->type = SCRIPT_VAR_CODEPOS;
    scrVmPubPost.valueStackDepth = 0;
    VM_Notify(objectHandle, notifyName, scrVmPub.valueStackTop);
    stackBase->type = savedType;

    while (scrVmPub.valueStackTop != stackBase) {
        RemoveRefToValue(scrVmPub.valueStackTop);
        scrVmPub.valueStackTop--;
    }

    scrVmPubPost.valueStackDepth = savedDepth;
}

/* Source: CoDUOMP.exe 0x0048e600..0x0048e862. */
void Scr_NotifyNum(int32_t entityNum, int32_t classNum,
                   uint16_t notifyName, uint32_t paramCount)
{
    VariableValue *stackBase;
    uint32_t savedDepth;
    uint16_t objectHandle;
    while (script_vmParamNum != 0) {
        RemoveRefToValue(scrVmPub.valueStackTop);
        scrVmPub.valueStackTop--;
        script_vmParamNum--;
    }

    stackBase = &scrVmPub.valueStackTop[-(int32_t)paramCount];
    savedDepth = scrVmPubPost.valueStackDepth - paramCount;
    objectHandle = FindEntityId(entityNum, classNum);

    if (objectHandle != 0) {
        script_variable_type_t savedType = stackBase->type;

        stackBase->type = SCRIPT_VAR_CODEPOS;
        scrVmPubPost.valueStackDepth = 0;
        VM_Notify(objectHandle, notifyName, scrVmPub.valueStackTop);
        stackBase->type = savedType;
    }

    while (scrVmPub.valueStackTop != stackBase) {
        RemoveRefToValue(scrVmPub.valueStackTop);
        scrVmPub.valueStackTop--;
    }

    scrVmPubPost.valueStackDepth = savedDepth;
}
#endif

#if !defined(SCRIPT_THREAD_C_PIECE) || SCRIPT_THREAD_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0048f0b0..0x0048f3a2. */
uint16_t VM_ExecuteThread(uint16_t parent, script_codepos_t codePos,
                          uint32_t paramCount)
{
    VariableValue *stackBase;
    uint32_t savedDepth;
    uint16_t thread;
    uint32_t valuesToRelease;
    while (script_vmParamNum != 0) {
        RemoveRefToValue(scrVmPub.valueStackTop);
        scrVmPub.valueStackTop--;
        script_vmParamNum--;
    }

    stackBase = &scrVmPub.valueStackTop[-(int32_t)paramCount];
    savedDepth = scrVmPubPost.valueStackDepth - paramCount;

    AddRefToObject(parent);
    thread = AllocThread(parent);

    if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
        script_variable_type_t savedType;
        script_returnStack[scrVmPub.callStackDepth] = codePos;
        scrVmPub.callStackDepth++;

        savedType = stackBase->type;
        stackBase->type = SCRIPT_VAR_CODEPOS;
        scrVmPubPost.valueStackDepth = 0;

        thread = VM_Execute(scrVmPub.valueStackTop, codePos, thread,
                            thread, stackBase);

        stackBase->type = savedType;
        scrVmPub.valueStackTop = stackBase + 1;
        scrVmPubPost.valueStackDepth = savedDepth + 1;
        ClearVariableValue(scrVarPub.tempValueHandle);
        return thread;
    }

    KillThread(thread);
    scrVmPubPost.valueStackDepth = savedDepth + 1;
    valuesToRelease = savedDepth;
    while (valuesToRelease != 0) {
        RemoveRefToValue(scrVmPub.valueStackTop);
        scrVmPub.valueStackTop--;
        valuesToRelease--;
    }

    /* Retail 0x0048f370..0x0048f382 advances the value stack without a
     * limit check. */
    ++scrVmPub.valueStackTop;
    scrVmPub.valueStackTop->type = SCRIPT_VAR_UNDEFINED;
    RuntimeError(
        codePos, 0,
        "script stack overflow (too many embedded function calls)",
        NULL);
    return thread;
}

/* Source: CoDUOMP.exe 0x0048f3e0..0x0048f467. */
uint16_t Scr_ExecThread(uint32_t codeOffset, uint32_t paramCount)
{
    uint16_t thread;
    if (scrVmPub.callStackDepth == 0) {
        Scr_ResetTimeout();
    }

    thread = VM_ExecuteThread(script_levelObject, script_codeBase + codeOffset, paramCount);

    RemoveRefToValue(scrVmPub.valueStackTop);
    scrVmPub.valueStackTop->type = SCRIPT_VAR_UNDEFINED;
    scrVmPub.valueStackTop--;
    scrVmPubPost.valueStackDepth--;
    return thread;
}

/* Source: CoDUOMP.exe 0x0048f490..0x0048f521. */
uint16_t Scr_ExecEntThreadNum(int32_t entityNum, int32_t classNum,
                              uint32_t codeOffset, uint32_t paramCount)
{
    uint16_t thread;
    if (scrVmPub.callStackDepth == 0) {
        Scr_ResetTimeout();
    }

    thread = VM_ExecuteThread(Scr_GetEntityId(entityNum, classNum), script_codeBase + codeOffset, paramCount);

    RemoveRefToValue(scrVmPub.valueStackTop);
    scrVmPub.valueStackTop->type = SCRIPT_VAR_UNDEFINED;
    scrVmPub.valueStackTop--;
    scrVmPubPost.valueStackDepth--;
    return thread;
}

/* Source: CoDUOMP.exe 0x0048f540..0x0048f5b5. */
void Scr_AddExecThread(uint32_t codeOffset, uint32_t paramCount)
{
    uint16_t thread;
    if (scrVmPub.callStackDepth == 0) {
        Scr_ResetTimeout();
    }

    thread = VM_ExecuteThread(script_levelObject, script_codeBase + codeOffset, paramCount);
    RemoveRefToObject(thread);
}

/* Source: CoDUOMP.exe 0x0048f5c0..0x0048f63f. */
void Scr_AddExecEntThreadNum(int32_t entityNum, int32_t classNum,
                             uint32_t codeOffset, uint32_t paramCount)
{
    uint16_t thread;
    if (scrVmPub.callStackDepth == 0) {
        Scr_ResetTimeout();
    }

    thread = VM_ExecuteThread(Scr_GetEntityId(entityNum, classNum), script_codeBase + codeOffset, paramCount);
    RemoveRefToObject(thread);
}

/* Source: CoDUOMP.exe 0x0048f640..0x0048f682. */
void Scr_FreeThread(uint16_t thread)
{
    RemoveRefToObject(thread);
}

/* Source: CoDUOMP.exe 0x0048f690..0x0048f6e4. */
void VM_SetTime(void)
{
    uint16_t timeSlot;
    uint16_t threadList;
    if (scrVarPub.timeArrayHandle == 0) {
        return;
    }

    timeSlot = FindVariable(
        scrVarPub.timeArrayHandle, script_currentTimeKey);
    if (timeSlot == 0) {
        return;
    }

    threadList = FindObject(timeSlot);
    VM_Resume(threadList);
    SafeRemoveVariable(scrVarPub.timeArrayHandle,
                                       script_currentTimeKey);
}
#endif
