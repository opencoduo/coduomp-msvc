/* C++ in CoDUOMP.exe: VM_Execute 0x00488e70 keeps a C++ EH frame (handler
 * 0x00584dc0, try state at [ebp-0x10]) around its opcode loop, and the
 * inlined Scr_Error/ScriptRuntime_RaiseError paths throw ScriptErrorClass
 * through _CxxThrowException (0x00580193). The catch is empty and typed
 * (FuncInfo catch type .?AVScriptErrorClass@@ 0x005cf110); the error
 * recovery runs after it and re-enters the try. */
#include "script_cpp_compat.h"
#include "compat/coduo_compiler.h"
#include "script_value.h"
#include "script_runtime_host.h"
#include "script_memory.h"
#include "script_string.h"
#include "script_variable.h"
#include "script_error_reporting.h"
#include "script_notify.h"
#include "script_compile_developer.h"
#include "script_runtime_state.h"
#include "script_vm.h"
#include "qcommon/q_cpu.h"
#include "math/q_math.h"

/* Retail region 1 of scr_vm (C++ external definitions), 0x00b66b68..0x00b6acdb in c1-key order; scrVmPub,
 * scrVmPubHead, script_currentTimeKey and script_valueStack keep their names, the others are recovery names
 * chosen for key order. */
VariableValue *script_stackTop;
uint32_t script_currentTimeKey;
VariableValue script_valueStack[SCRIPT_VALUE_STACK_COUNT];
uint16_t script_gameObject;
uint8_t *script_vmFrameBackup[32];
uint32_t script_vmParamNum;
script_codepos_t script_returnStack[SCRIPT_CALL_STACK_COUNT];
scrVmPubHead_t scrVmPubHead;
uint16_t script_levelObject;
scrVmPub_t scrVmPub;
uint16_t script_animObject;
scrVmPubTail_t scrVmPubPost;

enum {
    SCRIPT_OPCODE_END = 0x00,
    SCRIPT_OPCODE_RETURN_VALUE = 0x01,
    SCRIPT_OPCODE_GET_UNDEFINED = 0x02,
    SCRIPT_OPCODE_GET_INTEGER = 0x03,
    SCRIPT_OPCODE_GET_FLOAT = 0x04,
    SCRIPT_OPCODE_GET_STRING = 0x05,
    SCRIPT_OPCODE_GET_ISTRING = 0x06,
    SCRIPT_OPCODE_GET_SELF_OBJECT = 0x07,
    SCRIPT_OPCODE_GET_LEVEL_OBJECT = 0x08,
    SCRIPT_OPCODE_GET_GAME_OBJECT = 0x09,
    SCRIPT_OPCODE_GET_SELF = 0x0a,
    SCRIPT_OPCODE_GET_LEVEL = 0x0b,
    SCRIPT_OPCODE_GET_ANIM = 0x0c,
    SCRIPT_OPCODE_GET_GAME = 0x0d,
    SCRIPT_OPCODE_GET_ANIMATION = 0x0e,
    SCRIPT_OPCODE_SET_ANIM_OBJECT = 0x0f,
    SCRIPT_OPCODE_FUNCTION_REFERENCE = 0x10,
    SCRIPT_OPCODE_GET_LOCAL = 0x11,
    SCRIPT_OPCODE_SET_LOCAL_REF = 0x12,
    SCRIPT_OPCODE_CLEAR_LOCAL = 0x13,
    SCRIPT_OPCODE_EVAL_INDEX = 0x14,
    SCRIPT_OPCODE_SET_INDEXED_REF = 0x15,
    SCRIPT_OPCODE_CLEAR_INDEXED = 0x16,
    SCRIPT_OPCODE_NEW_ARRAY = 0x17,
    SCRIPT_OPCODE_GET_FIELD = 0x18,
    SCRIPT_OPCODE_SET_FIELD_REF = 0x19,
    SCRIPT_OPCODE_CLEAR_FIELD = 0x1a,
    SCRIPT_OPCODE_STORE_TEMP = 0x1b,
    SCRIPT_OPCODE_SET_LOCAL = 0x1c,
    SCRIPT_OPCODE_SET_LOCAL_AND_CLEAR = 0x1d,
    SCRIPT_OPCODE_WAITTILL_END = 0x1e,
    SCRIPT_OPCODE_FUNCTION_PARAMETERS_DONE = 0x1f,
    SCRIPT_OPCODE_STORE_REF = 0x20,
    SCRIPT_OPCODE_BUILTIN_FUNCTION = 0x21,
    SCRIPT_OPCODE_BUILTIN_METHOD = 0x22,
    SCRIPT_OPCODE_WAIT = 0x23,
    SCRIPT_OPCODE_PRE_FUNCTION_CALL = 0x24,
    SCRIPT_OPCODE_SCRIPT_FUNCTION = 0x25,
    SCRIPT_OPCODE_SCRIPT_FUNCTION_POINTER = 0x26,
    SCRIPT_OPCODE_SCRIPT_METHOD = 0x27,
    SCRIPT_OPCODE_SCRIPT_METHOD_POINTER = 0x28,
    SCRIPT_OPCODE_SCRIPT_THREAD = 0x29,
    SCRIPT_OPCODE_SCRIPT_THREAD_POINTER = 0x2a,
    SCRIPT_OPCODE_SCRIPT_METHOD_THREAD = 0x2b,
    SCRIPT_OPCODE_SCRIPT_METHOD_THREAD_POINTER = 0x2c,
    SCRIPT_OPCODE_DROP_TOP = 0x2d,
    SCRIPT_OPCODE_CAST_OBJECT = 0x2e,
    SCRIPT_OPCODE_CAST_BOOL = 0x2f,
    SCRIPT_OPCODE_CAST_INT = 0x30,
    SCRIPT_OPCODE_CAST_FLOAT = 0x31,
    SCRIPT_OPCODE_CAST_STRING = 0x32,
    SCRIPT_OPCODE_BOOL_NOT = 0x33,
    SCRIPT_OPCODE_BIT_NOT = 0x34,
    SCRIPT_OPCODE_JUMP_ON_FALSE = 0x35,
    SCRIPT_OPCODE_JUMP_ON_TRUE_BACK = 0x36,
    SCRIPT_OPCODE_BOOL_AND = 0x37,
    SCRIPT_OPCODE_BOOL_OR = 0x38,
    SCRIPT_OPCODE_JUMP_FORWARD = 0x39,
    SCRIPT_OPCODE_JUMP_BACK = 0x3a,
    SCRIPT_OPCODE_INC = 0x3b,
    SCRIPT_OPCODE_DEC = 0x3c,
    SCRIPT_OPCODE_BIT_OR = 0x3d,
    SCRIPT_OPCODE_BIT_EX_OR = 0x3e,
    SCRIPT_OPCODE_BIT_AND = 0x3f,
    SCRIPT_OPCODE_EQUALITY = 0x40,
    SCRIPT_OPCODE_INEQUALITY = 0x41,
    SCRIPT_OPCODE_LESS = 0x42,
    SCRIPT_OPCODE_GREATER = 0x43,
    SCRIPT_OPCODE_LESS_EQUAL = 0x44,
    SCRIPT_OPCODE_GREATER_EQUAL = 0x45,
    SCRIPT_OPCODE_SHIFT_LEFT = 0x46,
    SCRIPT_OPCODE_SHIFT_RIGHT = 0x47,
    SCRIPT_OPCODE_PLUS = 0x48,
    SCRIPT_OPCODE_MINUS = 0x49,
    SCRIPT_OPCODE_MULTIPLY = 0x4a,
    SCRIPT_OPCODE_DIVIDE = 0x4b,
    SCRIPT_OPCODE_MOD = 0x4c,
    SCRIPT_OPCODE_SIZE = 0x4d,
    SCRIPT_OPCODE_WAITTILLMATCH = 0x4e,
    SCRIPT_OPCODE_WAITTILL = 0x4f,
    SCRIPT_OPCODE_NOTIFY = 0x50,
    SCRIPT_OPCODE_ENDON = 0x51,
    SCRIPT_OPCODE_PUSH_CODEPOS = 0x52,
    SCRIPT_OPCODE_SWITCH_JUMP = 0x53,
    SCRIPT_OPCODE_SWITCH_TABLE = 0x54,
    SCRIPT_OPCODE_VECTOR_FROM_LIST = 0x55,
    SCRIPT_OPCODE_NOP = 0x56,
    SCRIPT_OPCODE_DEVELOPER_COMMAND = 0x57,
    SCRIPT_OPCODE_DEFERRED_DEVELOPER_CHECK = 0x58
};

enum {
    SCRIPT_VM_TIME_MASK = 0x00ffffff,
    /* Object variable holding an object's notify-name array (VM_Notify). */
    SCRIPT_VM_NOTIFY_LIST_KEY = 131072,
    /* Scr_PrintPrevCodePos console channel and source-position offset. */
    SCRIPT_VM_PRINT_CHANNEL = 0,
    SCRIPT_VM_PRINT_SOURCE_POS_OFFSET = 0,
    /* errorParameterIndex -1 names the method's self object. */
    SCRIPT_VM_ERROR_PARAMETER_SELF = -1
};

#define SCRIPT_VM_MAX_WAIT_SECONDS 16777.0f
#define SCRIPT_VM_MSEC_PER_SECOND 1000.0f
#define SCRIPT_VM_FLOAT_EQUALITY_EPSILON 0.000001f

/* Source: CoDUOMP.exe 0x00488e70..0x0048d4ef (jump and byte tables to
 * 0x0048d98b). Every Scr_Error/ScriptRuntime_RaiseError is inlined; retail
 * relies on them not returning, so most error paths fall into the next case
 * as written here
 * Statement shape follows the Mac body (VM_Execute 0xc7130): every value
 * release is RemoveRefToValue(VariableValue *) (30 sites), thread_end follows
 * the END case, the four thread opcodes are separate copies, and the error
 * recovery cases keep the Mac/retail order.  These set LTCG's inline walk:
 * retail calls RemoveRefToValue at thread_end (0x0048b2e8) and in recovery. */
uint16_t VM_Execute(VariableValue *stackTop, script_codepos_t codePos, uint16_t localId, uint16_t startLocalId, VariableValue *stackBase)
{
    char opcode;
    uint16_t objectId;
    int id;
    int devCount;
    VariableValue *marker;
    VariableValue tempValue;
    script_codepos_t tempCodePos;
    uint32_t count;
    uint32_t caseValue;
    uint16_t stringValue;
    uint16_t threadId;
    float waitTime;
    float *vector;

    devCount = 0;

    for (;;) {
        try {
loop:
            opcode = *codePos++;
interrupt_return:
            switch (opcode) {
            case SCRIPT_OPCODE_END:
                KillThread(localId);
                while (stackTop->type != SCRIPT_VAR_CODEPOS) {
                    RemoveRefToValue(stackTop);
                    stackTop--;
                }
                scrVmPub.callStackDepth--;
                if (stackTop == stackBase) {
                    ++stackBase;
                    stackBase->type = SCRIPT_VAR_UNDEFINED;
                    return localId;
                }
                RemoveRefToObject(localId);
                codePos = (script_codepos_t)stackTop->payload;
                stackTop--;
                localId = stackTop->u.halves.valueOrRefCount;
                stackTop->type = SCRIPT_VAR_UNDEFINED;
                if (IsFieldObject(GetSelf(localId))) {
                    goto loop;
                }
                /* Mac 0xc7260: thread_end follows END.  MSVC lays the block out
                 * after JUMP_BACK (0x0048b2c2; END jumps to it at 0x004890a0) and,
                 * reached only by fallthrough and gotos, its release is a call. */
thread_end:
                for (;;) {
                    KillThread(localId);
                    while (stackTop->type != SCRIPT_VAR_CODEPOS) {
                        RemoveRefToValue(stackTop);
                        stackTop--;
                    }
                    scrVmPub.callStackDepth--;
                    if (stackTop == stackBase) {
                        ++stackBase;
                        stackBase->type = SCRIPT_VAR_UNDEFINED;
                        return localId;
                    }
                    RemoveRefToObject(localId);
                    codePos = (script_codepos_t)stackTop->payload;
                    stackTop--;
                    localId = stackTop->u.halves.valueOrRefCount;
                    stackTop->type = SCRIPT_VAR_UNDEFINED;
                }

            case SCRIPT_OPCODE_RETURN_VALUE:
                KillThread(localId);
                tempValue = *stackTop;
                stackTop--;
                while (stackTop->type != SCRIPT_VAR_CODEPOS) {
                    RemoveRefToValue(stackTop);
                    stackTop--;
                }
                scrVmPub.callStackDepth--;
                if (stackTop == stackBase) {
                    ++stackBase;
                    *stackBase = tempValue;
                    return localId;
                }
                RemoveRefToObject(localId);
                codePos = (script_codepos_t)stackTop->payload;
                stackTop--;
                localId = stackTop->u.halves.valueOrRefCount;
                *stackTop = tempValue;
                if (IsFieldObject(GetSelf(localId))) {
                    goto loop;
                }
                goto thread_end;

            case SCRIPT_OPCODE_GET_UNDEFINED:
                stackTop++;
                stackTop->type = SCRIPT_VAR_UNDEFINED;
                goto loop;

            case SCRIPT_OPCODE_GET_INTEGER:
                stackTop++;
                stackTop->type = SCRIPT_VAR_INT;
                stackTop->payload = *(int *)codePos;
                codePos += sizeof(int);
                goto loop;

            case SCRIPT_OPCODE_GET_FLOAT:
                stackTop++;
                stackTop->type = SCRIPT_VAR_FLOAT;
                stackTop->payload = *(int *)codePos;
                codePos += sizeof(float);
                goto loop;

            case SCRIPT_OPCODE_GET_STRING:
                stackTop++;
                stackTop->type = SCRIPT_VAR_STRING;
                stackTop->u.halves.valueOrRefCount = *(unsigned short *)codePos;
                SL_AddRefToString(stackTop->u.halves.valueOrRefCount);
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_GET_ISTRING:
                stackTop++;
                stackTop->type = SCRIPT_VAR_LOCALIZED_STRING;
                stackTop->u.halves.valueOrRefCount = *(unsigned short *)codePos;
                SL_AddRefToString(stackTop->u.halves.valueOrRefCount);
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_GET_SELF_OBJECT:
                objectId = GetSelf(localId);
                goto loop;

            case SCRIPT_OPCODE_GET_LEVEL_OBJECT:
                objectId = script_levelObject;
                goto loop;

            case SCRIPT_OPCODE_GET_GAME_OBJECT:
                objectId = script_gameObject;
                goto loop;

            case SCRIPT_OPCODE_GET_SELF:
                stackTop++;
                stackTop->type = SCRIPT_VAR_OBJECT;
                stackTop->u.halves.valueOrRefCount = GetSelf(localId);
                AddRefToObject(stackTop->u.halves.valueOrRefCount);
                goto loop;

            case SCRIPT_OPCODE_GET_LEVEL:
                stackTop++;
                stackTop->type = SCRIPT_VAR_OBJECT;
                stackTop->u.halves.valueOrRefCount = script_levelObject;
                /* Mac 0xc7440 reloads the global for the reference. */
                AddRefToObject(script_levelObject);
                goto loop;

            case SCRIPT_OPCODE_GET_ANIM:
                stackTop++;
                GetVariableValue(script_animObject, stackTop);
                AddRefToValue(stackTop);
                goto loop;

            case SCRIPT_OPCODE_GET_GAME:
                stackTop++;
                stackTop->type = SCRIPT_VAR_OBJECT;
                stackTop->u.halves.valueOrRefCount = script_gameObject;
                /* Mac 0xc7490 reloads the global for the reference. */
                AddRefToObject(script_gameObject);
                goto loop;

            case SCRIPT_OPCODE_GET_ANIMATION:
                stackTop++;
                stackTop->type = SCRIPT_VAR_ANIMATION;
                stackTop->payload = *(int *)codePos;
                codePos += sizeof(int);
                goto loop;

            case SCRIPT_OPCODE_SET_ANIM_OBJECT:
                objectId = script_animObject;
                goto loop;

            case SCRIPT_OPCODE_FUNCTION_REFERENCE:
                stackTop++;
                stackTop->type = SCRIPT_VAR_FUNCTION;
                stackTop->payload = *(int *)codePos;
                codePos += sizeof(int);
                goto loop;

            case SCRIPT_OPCODE_GET_LOCAL:
                stackTop++;
                GetVariableValue(GetVariable(localId, *(unsigned short *)codePos), stackTop);
                AddRefToValue(stackTop);
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_SET_LOCAL_REF:
                objectId = GetVariable(localId, *(unsigned short *)codePos);
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_CLEAR_LOCAL:
                SafeRemoveVariable(localId, *(unsigned short *)codePos);
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_EVAL_INDEX:
                stackTop--;
                EvalArray(stackTop, stackTop + 1);
                goto loop;

            case SCRIPT_OPCODE_SET_INDEXED_REF:
                objectId = EvalArrayRef(objectId, stackTop);
                stackTop--;
                goto loop;

            case SCRIPT_OPCODE_CLEAR_INDEXED:
                ClearArray(objectId, stackTop);
                stackTop--;
                goto loop;

            case SCRIPT_OPCODE_NEW_ARRAY:
                stackTop++;
                GetEmptyArray(stackTop);
                goto loop;

            case SCRIPT_OPCODE_GET_FIELD:
                stackTop++;
                GetVariableFieldValue(GetVariableField(objectId, *(unsigned short *)codePos), stackTop);
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_SET_FIELD_REF:
                objectId = GetVariableField(objectId, *(unsigned short *)codePos);
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_CLEAR_FIELD:
                ClearVariableField(objectId, *(unsigned short *)codePos);
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_STORE_TEMP:
                objectId = scrVarPub.tempValueHandle;
                SetVariableValue(objectId, stackTop);
                stackTop--;
                goto loop;

            case SCRIPT_OPCODE_SET_LOCAL:
                if (stackTop->type != SCRIPT_VAR_CODEPOS) {
                    SetVariableFieldValue(GetVariable(localId, *(unsigned short *)codePos), stackTop);
                    stackTop--;
                }
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_SET_LOCAL_AND_CLEAR:
                if (stackTop->type != SCRIPT_VAR_CODEPOS) {
                    SetVariableFieldValue(GetVariable(localId, *(unsigned short *)codePos), stackTop);
                    stackTop--;
                } else {
                    SafeRemoveVariable(localId, *(unsigned short *)codePos);
                }
                codePos += sizeof(unsigned short);
                goto loop;

            case SCRIPT_OPCODE_WAITTILL_END:
                while (stackTop->type != SCRIPT_VAR_CODEPOS) {
                    RemoveRefToValue(stackTop);
                    stackTop--;
                }
                goto loop;

            case SCRIPT_OPCODE_FUNCTION_PARAMETERS_DONE:
                if (stackTop->type == SCRIPT_VAR_CODEPOS) {
                    goto loop;
                }
                Scr_Error("function called with too many parameters");

            case SCRIPT_OPCODE_STORE_REF:
                SetVariableFieldValue(objectId, stackTop);
                stackTop--;
                goto loop;

            case SCRIPT_OPCODE_BUILTIN_FUNCTION:
                script_vmParamNum = *codePos;
                codePos++;
                scrVmPub.valueStackTop = stackTop;
                (*(script_function_callback_t *)codePos)();
                /* 0x0048988a: codePos's home store precedes stackTop's (IL order; Mac 0xc76e8 also
                 * advances codePos first). */
                codePos += sizeof(script_function_callback_t);
                stackTop = scrVmPub.valueStackTop;
                if (script_vmParamNum) {
                    count = script_vmParamNum;
                    /* 0x0048989e: count cleared before the top store (Mac 0xc7708). */
                    script_vmParamNum = 0;
                    scrVmPub.valueStackTop -= count;
                    do {
                        RemoveRefToValue(stackTop);
                        stackTop--;
                    } while (--count);
                }
                if (scrVmPubPost.valueStackDepth) {
                    scrVmPubPost.valueStackDepth = 0;
                    goto loop;
                }
                stackTop++;
                stackTop->type = SCRIPT_VAR_UNDEFINED;
                goto loop;

            case SCRIPT_OPCODE_BUILTIN_METHOD:
                script_vmParamNum = *codePos;
                codePos++;
                scrVmPub.valueStackTop = stackTop - 1;
                if (stackTop->type == SCRIPT_VAR_OBJECT) {
                    objectId = stackTop->u.halves.valueOrRefCount;
                    if (GetVarType(objectId) == SCRIPT_VAR_ENTITY) {
                        id = GetEntnum(objectId);
                        RemoveRefToObject(objectId);
                        (*(script_method_callback_t *)codePos)(id);
                        codePos += sizeof(script_method_callback_t);
                        stackTop = scrVmPub.valueStackTop;
                        if (script_vmParamNum) {
                            count = script_vmParamNum;
                            script_vmParamNum = 0;
                            scrVmPub.valueStackTop -= count;
                            do {
                                RemoveRefToValue(stackTop);
                                stackTop--;
                            } while (--count);
                        }
                        if (scrVmPubPost.valueStackDepth) {
                            scrVmPubPost.valueStackDepth = 0;
                            goto loop;
                        }
                        stackTop++;
                        stackTop->type = SCRIPT_VAR_UNDEFINED;
                        goto loop;
                    }
                    id = GetVarType(objectId);
                    RemoveRefToObject(objectId);
                    scrVmPubPost.errorParameterIndex = SCRIPT_VM_ERROR_PARAMETER_SELF;
                    Scr_Error(va("%s is not an entity", script_variableTypeNames[id]));
                }
                id = stackTop->type;
                RemoveRefToValue(stackTop);
                scrVmPubPost.errorParameterIndex = SCRIPT_VM_ERROR_PARAMETER_SELF;
                Scr_Error(va("%s is not an entity", script_variableTypeNames[id]));

            case SCRIPT_OPCODE_WAIT:
                if (devCount) {
                    Scr_Error("wait not allowed in /# ... #/ comment (call as a thread to fix)");
                }
                if (CastFloat(stackTop)) {
                    waitTime = *(float *)&stackTop->payload;
                    if (waitTime >= 0) {
                        if (waitTime < SCRIPT_VM_MAX_WAIT_SECONDS) {
                            id = (FastRound(waitTime * SCRIPT_VM_MSEC_PER_SECOND) + script_currentTimeKey) & SCRIPT_VM_TIME_MASK;
                            GetObjectVariable(GetArray(GetVariable(scrVarPub.timeArrayHandle, id)), startLocalId);
                            stackTop--;
                            VM_ArchiveStack(stackTop - stackBase, codePos, localId, startLocalId, stackBase, id);
                            ++stackBase;
                            stackBase->type = SCRIPT_VAR_UNDEFINED;
                            return startLocalId;
                        }
                        Scr_Error(va("wait of %.0f seconds is too long", waitTime));
                    }
                    Scr_Error(va("negative wait of %g is not allowed", waitTime));
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_PRE_FUNCTION_CALL:
                stackTop++;
                AddRefToObject(localId);
                stackTop->type = SCRIPT_VAR_OBJECT;
                stackTop->u.halves.valueOrRefCount = localId;
                stackTop++;
                stackTop->type = SCRIPT_VAR_UNDEFINED;
                goto loop;

            case SCRIPT_OPCODE_SCRIPT_FUNCTION:
                RemoveRefToObject(localId);
                if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
                    script_returnStack[scrVmPub.callStackDepth++] = codePos;
                    objectId = GetSelf(localId);
                    AddRefToObject(objectId);
                    localId = AllocThread(objectId);
                    stackTop[-*(int *)(codePos + sizeof(script_codepos_t))].type = SCRIPT_VAR_CODEPOS;
                    stackTop[-*(int *)(codePos + sizeof(script_codepos_t))].payload = (coduo_script_value_payload_t)(codePos + sizeof(script_codepos_t) + sizeof(int));
                    codePos = *(script_codepos_t *)codePos;
                    goto loop;
                }
                Scr_Error("script stack overflow (too many embedded function calls)");

            case SCRIPT_OPCODE_SCRIPT_FUNCTION_POINTER:
                RemoveRefToObject(localId);
                if (stackTop->type == SCRIPT_VAR_FUNCTION) {
                    if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
                        script_returnStack[scrVmPub.callStackDepth++] = codePos;
                        tempCodePos = (script_codepos_t)stackTop->payload;
                        stackTop--;
                        objectId = GetSelf(localId);
                        AddRefToObject(objectId);
                        localId = AllocThread(objectId);
                        stackTop[-*(int *)codePos].type = SCRIPT_VAR_CODEPOS;
                        stackTop[-*(int *)codePos].payload = (coduo_script_value_payload_t)(codePos + sizeof(int));
                        codePos = tempCodePos;
                        goto loop;
                    }
                    scrVmPubPost.errorParameterIndex = 1;
                    Scr_Error("script stack overflow (too many embedded function calls)");
                }
                Scr_Error(va("%s is not a function pointer", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_SCRIPT_METHOD:
                RemoveRefToObject(localId);
                if (stackTop->type == SCRIPT_VAR_OBJECT) {
                    if (IsFieldObject(stackTop->u.halves.valueOrRefCount)) {
                        if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
                            script_returnStack[scrVmPub.callStackDepth++] = codePos;
                            localId = AllocThread(stackTop->u.halves.valueOrRefCount);
                            stackTop--;
                            stackTop[-*(int *)(codePos + sizeof(script_codepos_t))].type = SCRIPT_VAR_CODEPOS;
                            stackTop[-*(int *)(codePos + sizeof(script_codepos_t))].payload = (coduo_script_value_payload_t)(codePos + sizeof(script_codepos_t) + sizeof(int));
                            codePos = *(script_codepos_t *)codePos;
                            goto loop;
                        }
                        Scr_Error("script stack overflow (too many embedded function calls)");
                    }
                    scrVmPubPost.errorParameterIndex = 1;
                    Scr_Error(va("%s is not an object", script_variableTypeNames[GetVarType(stackTop->u.halves.valueOrRefCount)]));
                }
                Scr_Error(va("%s is not an object", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_SCRIPT_METHOD_POINTER:
                RemoveRefToObject(localId);
                if (stackTop->type == SCRIPT_VAR_FUNCTION) {
                    tempCodePos = (script_codepos_t)stackTop->payload;
                    stackTop--;
                    if (stackTop->type == SCRIPT_VAR_OBJECT) {
                        if (IsFieldObject(stackTop->u.halves.valueOrRefCount)) {
                            if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
                                script_returnStack[scrVmPub.callStackDepth++] = codePos;
                                localId = AllocThread(stackTop->u.halves.valueOrRefCount);
                                stackTop--;
                                stackTop[-*(int *)codePos].type = SCRIPT_VAR_CODEPOS;
                                stackTop[-*(int *)codePos].payload = (coduo_script_value_payload_t)(codePos + sizeof(int));
                                codePos = tempCodePos;
                                goto loop;
                            }
                            scrVmPubPost.errorParameterIndex = 1;
                            Scr_Error("script stack overflow (too many embedded function calls)");
                        }
                        scrVmPubPost.errorParameterIndex = 2;
                        Scr_Error(va("%s is not an object", script_variableTypeNames[GetVarType(stackTop->u.halves.valueOrRefCount)]));
                    }
                    scrVmPubPost.errorParameterIndex = 2;
                    Scr_Error(va("%s is not an object", script_variableTypeNames[stackTop->type]));
                }
                RemoveRefToValue(stackTop);
                stackTop--;
                Scr_Error(va("%s is not a function pointer", script_variableTypeNames[stackTop[1].type]));

            /* The four thread opcodes are separate copies (Mac calls VM_Execute
             * at 0xc7d70, 0xc7e24, 0xc7eec, 0xc7ff0); MSVC cross-jumps the
             * method forms into the first two, leaving retail's two calls. */
            case SCRIPT_OPCODE_SCRIPT_THREAD:
                if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
                    script_returnStack[scrVmPub.callStackDepth++] = codePos;
                    objectId = GetSelf(localId);
                    AddRefToObject(objectId);
                    threadId = AllocThread(objectId);
                    objectId = threadId;
                    marker = stackTop - *(int *)(codePos + sizeof(script_codepos_t));
                    id = marker->type;
                    marker->type = SCRIPT_VAR_CODEPOS;
                    RemoveRefToObject(VM_Execute(stackTop, *(script_codepos_t *)codePos, objectId, objectId, marker));
                    marker->type = (script_variable_type_t)id;
                    stackTop = marker + 1;
                    codePos += sizeof(script_codepos_t) + sizeof(int);
                    goto loop;
                }
                scrVmPubPost.errorParameterIndex = 1;
                Scr_Error("script stack overflow (too many embedded function calls)");

            case SCRIPT_OPCODE_SCRIPT_THREAD_POINTER:
                if (stackTop->type == SCRIPT_VAR_FUNCTION) {
                    if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
                        script_returnStack[scrVmPub.callStackDepth++] = codePos;
                        tempCodePos = (script_codepos_t)stackTop->payload;
                        stackTop--;
                        objectId = GetSelf(localId);
                        AddRefToObject(objectId);
                        threadId = AllocThread(objectId);
                        objectId = threadId;
                        marker = stackTop - *(int *)codePos;
                        id = marker->type;
                        marker->type = SCRIPT_VAR_CODEPOS;
                        RemoveRefToObject(VM_Execute(stackTop, tempCodePos, objectId, objectId, marker));
                        marker->type = (script_variable_type_t)id;
                        stackTop = marker + 1;
                        codePos += sizeof(int);
                        goto loop;
                    }
                    scrVmPubPost.errorParameterIndex = 1;
                    Scr_Error("script stack overflow (too many embedded function calls)");
                }
                Scr_Error(va("%s is not a function pointer", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_SCRIPT_METHOD_THREAD:
                if (stackTop->type == SCRIPT_VAR_OBJECT) {
                    if (IsFieldObject(stackTop->u.halves.valueOrRefCount)) {
                        if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
                            script_returnStack[scrVmPub.callStackDepth++] = codePos;
                            threadId = AllocThread(stackTop->u.halves.valueOrRefCount);
                            stackTop--;
                            objectId = threadId;
                            marker = stackTop - *(int *)(codePos + sizeof(script_codepos_t));
                            id = marker->type;
                            marker->type = SCRIPT_VAR_CODEPOS;
                            RemoveRefToObject(VM_Execute(stackTop, *(script_codepos_t *)codePos, objectId, objectId, marker));
                            marker->type = (script_variable_type_t)id;
                            stackTop = marker + 1;
                            codePos += sizeof(script_codepos_t) + sizeof(int);
                            goto loop;
                        }
                        scrVmPubPost.errorParameterIndex = 1;
                        Scr_Error("script stack overflow (too many embedded function calls)");
                    }
                    scrVmPubPost.errorParameterIndex = 2;
                    Scr_Error(va("%s is not an object", script_variableTypeNames[GetVarType(stackTop->u.halves.valueOrRefCount)]));
                }
                scrVmPubPost.errorParameterIndex = 2;
                Scr_Error(va("%s is not an object", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_SCRIPT_METHOD_THREAD_POINTER:
                if (stackTop->type == SCRIPT_VAR_FUNCTION) {
                    tempCodePos = (script_codepos_t)stackTop->payload;
                    stackTop--;
                    if (stackTop->type == SCRIPT_VAR_OBJECT) {
                        if (IsFieldObject(stackTop->u.halves.valueOrRefCount)) {
                            if (scrVmPub.callStackDepth < SCRIPT_CALL_STACK_COUNT) {
                                script_returnStack[scrVmPub.callStackDepth++] = codePos;
                                threadId = AllocThread(stackTop->u.halves.valueOrRefCount);
                                stackTop--;
                                objectId = threadId;
                                marker = stackTop - *(int *)codePos;
                                id = marker->type;
                                marker->type = SCRIPT_VAR_CODEPOS;
                                RemoveRefToObject(VM_Execute(stackTop, tempCodePos, objectId, objectId, marker));
                                marker->type = (script_variable_type_t)id;
                                stackTop = marker + 1;
                                codePos += sizeof(int);
                                goto loop;
                            }
                            scrVmPubPost.errorParameterIndex = 1;
                            Scr_Error("script stack overflow (too many embedded function calls)");
                        }
                        scrVmPubPost.errorParameterIndex = 2;
                        Scr_Error(va("%s is not an object", script_variableTypeNames[GetVarType(stackTop->u.halves.valueOrRefCount)]));
                    }
                    scrVmPubPost.errorParameterIndex = 2;
                    Scr_Error(va("%s is not an object", script_variableTypeNames[stackTop->type]));
                }
                RemoveRefToValue(stackTop);
                stackTop--;
                Scr_Error(va("%s is not a function pointer", script_variableTypeNames[stackTop[1].type]));

            case SCRIPT_OPCODE_DROP_TOP:
                RemoveRefToValue(stackTop);
                stackTop--;
                goto loop;

            case SCRIPT_OPCODE_CAST_OBJECT:
                objectId = CastFieldObject(stackTop);
                stackTop--;
                goto loop;

            case SCRIPT_OPCODE_CAST_BOOL:
                if (stackTop->type == SCRIPT_VAR_INT) {
                    stackTop->payload = stackTop->payload != 0;
                    goto loop;
                }
                if (CastBool(stackTop)) {
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_CAST_INT:
                if (CastInt(stackTop)) {
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_CAST_FLOAT:
                if (CastFloat(stackTop)) {
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_CAST_STRING:
                if (CastString(stackTop)) {
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_BOOL_NOT:
                if (stackTop->type == SCRIPT_VAR_INT || CastBool(stackTop)) {
                    stackTop->payload = !stackTop->payload;
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_BIT_NOT:
                if (stackTop->type == SCRIPT_VAR_INT) {
                    stackTop->payload = ~stackTop->payload;
                    goto loop;
                }
                Scr_Error(va("~ cannot be applied to \"%s\"", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_JUMP_ON_FALSE:
                if (stackTop->type == SCRIPT_VAR_INT || CastBool(stackTop)) {
                    if (!stackTop->payload) {
                        codePos += *(int *)codePos;
                    }
                    codePos += sizeof(int);
                    stackTop--;
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_JUMP_ON_TRUE_BACK:
                if (stackTop->type == SCRIPT_VAR_INT || CastBool(stackTop)) {
                    if (stackTop->payload) {
                        stackTop--;
                        goto jump_back;
                    }
                    codePos += sizeof(int);
                    stackTop--;
                    goto loop;
                }
                scrVmPubPost.errorParameterIndex = 1;
                ScriptRuntime_RaiseError();

            /* BOOL_AND/BOOL_OR: Mac 0xc8230/0xc8278 add the offset and the operand
             * size separately (retail 0x0048b1bb `add ebx,[ebx]; add ebx,4`). */
            case SCRIPT_OPCODE_BOOL_AND:
                if (stackTop->type == SCRIPT_VAR_INT || CastBool(stackTop)) {
                    if (!stackTop->payload) {
                        codePos += *(int *)codePos;
                    } else {
                        stackTop--;
                    }
                    codePos += sizeof(int);
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_BOOL_OR:
                if (stackTop->type == SCRIPT_VAR_INT || CastBool(stackTop)) {
                    if (stackTop->payload) {
                        codePos += *(int *)codePos;
                    } else {
                        stackTop--;
                    }
                    codePos += sizeof(int);
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            case SCRIPT_OPCODE_JUMP_FORWARD:
                codePos += *(int *)codePos;
                goto loop;

            case SCRIPT_OPCODE_JUMP_BACK:
jump_back:
                if ((int)(rdtsc() - scrVmPub.loopWatchdogTick) >= 0) {
                    codePos += *(int *)codePos;
                    goto loop;
                }
                if (scrVmPubPost.loopWatchdogWarningFlag) {
                    Com_Printf("script runtime warning: potential infinite loop in script.\n");
                    Scr_PrintPrevCodePos(SCRIPT_VM_PRINT_CHANNEL, codePos, SCRIPT_VM_PRINT_SOURCE_POS_OFFSET);
                    codePos += *(int *)codePos;
                    scrVmPub.loopWatchdogTick = rdtsc();
                    goto loop;
                }
                if (!script_developerEnabled) {
                    Com_Printf("script runtime error: potential infinite loop in script - killing thread.\n");
                    Scr_PrintPrevCodePos(SCRIPT_VM_PRINT_CHANNEL, codePos, SCRIPT_VM_PRINT_SOURCE_POS_OFFSET);
                    scrVmPub.loopWatchdogTick = rdtsc();
                    goto thread_end;
                }
                Scr_TerminalError("potential infinite loop in script");

            case SCRIPT_OPCODE_INC:
                stackTop++;
                GetVariableFieldValue(objectId, stackTop);
                if (stackTop->type == SCRIPT_VAR_INT) {
                    stackTop->payload++;
                    goto loop;
                }
                Scr_Error(va("++ must be applied to an int (applied to %s)", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_DEC:
                stackTop++;
                GetVariableFieldValue(objectId, stackTop);
                if (stackTop->type == SCRIPT_VAR_INT) {
                    stackTop->payload--;
                    goto loop;
                }
                Scr_Error(va("-- must be applied to an int (applied to %s)", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_BIT_OR:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                if (stackTop->type != SCRIPT_VAR_INT) {
                    goto unmatching_types;
                }
                stackTop->payload |= stackTop[1].payload;
                goto loop;

            case SCRIPT_OPCODE_BIT_EX_OR:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                if (stackTop->type != SCRIPT_VAR_INT) {
                    goto unmatching_types;
                }
                stackTop->payload ^= stackTop[1].payload;
                goto loop;

            case SCRIPT_OPCODE_BIT_AND:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                if (stackTop->type != SCRIPT_VAR_INT) {
                    goto unmatching_types;
                }
                stackTop->payload &= stackTop[1].payload;
                goto loop;

            case SCRIPT_OPCODE_EQUALITY:
                stackTop--;
                if (CheckEquality(stackTop, stackTop + 1)) {
                    goto loop;
                }
                ScriptRuntime_RaiseError();

            /* INEQUALITY and PLUS keep retail's case layout order (jump tables
             * 0x0048d750, 0x0048d780). */
            case SCRIPT_OPCODE_INEQUALITY:
                stackTop--;
                if (!CastWeakerPair(stackTop, stackTop + 1)) {
                    goto unmatching_types;
                }
                switch (stackTop->type) {
                case SCRIPT_VAR_UNDEFINED:
                    stackTop->type = SCRIPT_VAR_INT;
                    stackTop->payload = 0;
                    goto loop;
                case SCRIPT_VAR_INT:
                    stackTop->payload = stackTop->payload != stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_FLOAT:
                    /* 0x0048b5ac `test ah,1; jne`: a >= compare (0 for a NaN difference). The absolute value is
                     * written here, not through Q_fabs: retail 0x0048b593..0x0048b5a1 stores the difference and the
                     * masked bits to one temporary home. Q_fabs' result is defined only through `*(int *)&tmp`,
                     * which keeps it live across the whole interpreter loop and gives it its own frame slot. */
                    stackTop->type = SCRIPT_VAR_INT;
                    {
                        float diff = *(float *)&stackTop->payload - *(float *)&stackTop[1].payload;
                        int bits = *(int *)&diff & 0x7FFFFFFF;
                        stackTop->payload = *(float *)&bits >= SCRIPT_VM_FLOAT_EQUALITY_EPSILON;
                    }
                    goto loop;
                case SCRIPT_VAR_STRING:
                case SCRIPT_VAR_LOCALIZED_STRING:
                    stackTop->type = SCRIPT_VAR_INT;
                    id = stackTop->u.halves.valueOrRefCount != stackTop[1].u.halves.valueOrRefCount;
                    SL_RemoveRefToString(stackTop->u.halves.valueOrRefCount);
                    SL_RemoveRefToString(stackTop[1].u.halves.valueOrRefCount);
                    stackTop->payload = id;
                    goto loop;
                case SCRIPT_VAR_VECTOR:
                    stackTop->type = SCRIPT_VAR_INT;
                    id = ((float *)stackTop->payload)[0] != ((float *)stackTop[1].payload)[0]
                        || ((float *)stackTop->payload)[1] != ((float *)stackTop[1].payload)[1]
                        || ((float *)stackTop->payload)[2] != ((float *)stackTop[1].payload)[2];
                    RemoveRefToVector((float *)stackTop->payload);
                    RemoveRefToVector((float *)stackTop[1].payload);
                    stackTop->payload = id;
                    goto loop;
                case SCRIPT_VAR_OBJECT:
                    stackTop->type = SCRIPT_VAR_INT;
                    id = stackTop->u.halves.valueOrRefCount != stackTop[1].u.halves.valueOrRefCount;
                    RemoveRefToObject(stackTop->u.halves.valueOrRefCount);
                    RemoveRefToObject(stackTop[1].u.halves.valueOrRefCount);
                    stackTop->payload = id;
                    goto loop;
                case SCRIPT_VAR_ANIMATION:
                    stackTop->type = SCRIPT_VAR_INT;
                    stackTop->payload = stackTop->payload != stackTop[1].payload;
                    goto loop;
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_LESS:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    stackTop->payload = *(int *)&stackTop->payload < *(int *)&stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_FLOAT:
                    stackTop->type = SCRIPT_VAR_INT;
                    stackTop->payload = *(float *)&stackTop->payload < *(float *)&stackTop[1].payload;
                    goto loop;
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_GREATER:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    stackTop->payload = *(int *)&stackTop->payload > *(int *)&stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_FLOAT:
                    stackTop->type = SCRIPT_VAR_INT;
                    stackTop->payload = *(float *)&stackTop->payload > *(float *)&stackTop[1].payload;
                    goto loop;
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_LESS_EQUAL:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    stackTop->payload = *(int *)&stackTop->payload <= *(int *)&stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_FLOAT:
                    stackTop->type = SCRIPT_VAR_INT;
                    stackTop->payload = *(float *)&stackTop->payload <= *(float *)&stackTop[1].payload;
                    goto loop;
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_GREATER_EQUAL:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    stackTop->payload = *(int *)&stackTop->payload >= *(int *)&stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_FLOAT:
                    stackTop->type = SCRIPT_VAR_INT;
                    stackTop->payload = *(float *)&stackTop->payload >= *(float *)&stackTop[1].payload;
                    goto loop;
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_SHIFT_LEFT:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                if (stackTop->type != SCRIPT_VAR_INT) {
                    goto unmatching_types;
                }
                stackTop->payload <<= stackTop[1].payload;
                goto loop;

            case SCRIPT_OPCODE_SHIFT_RIGHT:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                if (stackTop->type != SCRIPT_VAR_INT) {
                    goto unmatching_types;
                }
                *(int *)&stackTop->payload >>= stackTop[1].payload;
                goto loop;

            case SCRIPT_OPCODE_PLUS:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    stackTop->payload += stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_FLOAT:
                    *(float *)&stackTop->payload += *(float *)&stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_STRING:
                    stringValue = VM_ConcatenateStrings(stackTop);
                    SL_RemoveRefToString(stackTop->u.halves.valueOrRefCount);
                    SL_RemoveRefToString(stackTop[1].u.halves.valueOrRefCount);
                    stackTop->u.halves.valueOrRefCount = stringValue;
                    goto loop;
                case SCRIPT_VAR_VECTOR:
                    vector = AllocVector();
                    vector[0] = ((float *)stackTop->payload)[0] + ((float *)stackTop[1].payload)[0];
                    vector[1] = ((float *)stackTop->payload)[1] + ((float *)stackTop[1].payload)[1];
                    vector[2] = ((float *)stackTop->payload)[2] + ((float *)stackTop[1].payload)[2];
                    RemoveRefToVector((float *)stackTop->payload);
                    RemoveRefToVector((float *)stackTop[1].payload);
                    stackTop->payload = (coduo_script_value_payload_t)vector;
                    goto loop;
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_MINUS:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    stackTop->payload -= stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_FLOAT:
                    *(float *)&stackTop->payload -= *(float *)&stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_VECTOR:
                    vector = AllocVector();
                    vector[0] = ((float *)stackTop->payload)[0] - ((float *)stackTop[1].payload)[0];
                    vector[1] = ((float *)stackTop->payload)[1] - ((float *)stackTop[1].payload)[1];
                    vector[2] = ((float *)stackTop->payload)[2] - ((float *)stackTop[1].payload)[2];
                    RemoveRefToVector((float *)stackTop->payload);
                    RemoveRefToVector((float *)stackTop[1].payload);
                    stackTop->payload = (coduo_script_value_payload_t)vector;
                    goto loop;
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_MULTIPLY:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    *(int *)&stackTop->payload *= *(int *)&stackTop[1].payload;
                    goto loop;
                case SCRIPT_VAR_FLOAT:
                    *(float *)&stackTop->payload *= *(float *)&stackTop[1].payload;
                    goto loop;
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_DIVIDE:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    if (stackTop[1].payload) {
                        *(int *)&stackTop->payload /= *(int *)&stackTop[1].payload;
                        goto loop;
                    }
                    stackTop->payload = 0;
                    Scr_Error("divide by 0");
                case SCRIPT_VAR_FLOAT:
                    if (*(float *)&stackTop[1].payload != 0) {
                        *(float *)&stackTop->payload /= *(float *)&stackTop[1].payload;
                        goto loop;
                    }
                    stackTop->payload = 0;
                    Scr_Error("divide by 0");
                default:
                    goto unmatching_types;
                }

            case SCRIPT_OPCODE_MOD:
                stackTop--;
                CastWeakerPair(stackTop, stackTop + 1);
                if (stackTop->type != SCRIPT_VAR_INT) {
                    goto unmatching_types;
                }
                if (stackTop[1].payload) {
                    *(int *)&stackTop->payload %= *(int *)&stackTop[1].payload;
                    goto loop;
                }
                stackTop->payload = 0;
                Scr_Error("divide by 0");

            default:
unmatching_types:
                if (!scrVmPub.errorMessage) {
                    UnmatchingTypesError(stackTop, stackTop + 1);
                }
                ScriptRuntime_RaiseError();
                break;

            case SCRIPT_OPCODE_SIZE:
                GetSizeValue(stackTop);
                goto loop;

            case SCRIPT_OPCODE_WAITTILLMATCH:
            case SCRIPT_OPCODE_WAITTILL:
                if (devCount) {
                    Scr_Error("waittill not allowed in /# ... #/ comment (call as a thread to fix)");
                }
                if (stackTop->type == SCRIPT_VAR_OBJECT) {
                    if (IsFieldObject(stackTop->u.halves.valueOrRefCount)) {
                        if (stackTop[-1].type == SCRIPT_VAR_STRING) {
                            stringValue = stackTop[-1].u.halves.valueOrRefCount;
                            GetObjectVariable(GetArray(GetVariable(GetArray(GetVariable(stackTop->u.halves.valueOrRefCount, SCRIPT_VM_NOTIFY_LIST_KEY)), stringValue)), startLocalId);
                            tempValue.type = SCRIPT_VAR_OBJECT;
                            tempValue.u.halves.valueOrRefCount = stackTop->u.halves.valueOrRefCount;
                            SetNewVariableValue(GetObjectVariable(GetArray(GetObjectVariable(scrVmPub.pauseArrayHandle, GetSelf(startLocalId))), startLocalId), &tempValue);
                            SetThreadNotifyName(startLocalId, stringValue);
                            SL_RemoveRefToString(stringValue);
                            stackTop -= 2;
                            VM_ArchiveStack(stackTop - stackBase, codePos, localId, startLocalId, stackBase, 0);
                            ++stackBase;
                            stackBase->type = SCRIPT_VAR_UNDEFINED;
                            return startLocalId;
                        }
                        scrVmPubPost.errorParameterIndex = 1;
                        Scr_Error("first parameter of waittill must evaluate to a string");
                    }
                    scrVmPubPost.errorParameterIndex = 2;
                    Scr_Error(va("%s is not an object", script_variableTypeNames[GetVarType(stackTop->u.halves.valueOrRefCount)]));
                }
                scrVmPubPost.errorParameterIndex = 2;
                Scr_Error(va("%s is not an object", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_NOTIFY:
                if (stackTop->type == SCRIPT_VAR_OBJECT) {
                    if (IsFieldObject(stackTop->u.halves.valueOrRefCount)) {
                        if (stackTop[-1].type == SCRIPT_VAR_STRING) {
                            VM_Notify(stackTop->u.halves.valueOrRefCount, stackTop[-1].u.halves.valueOrRefCount, stackTop - 2);
                            while (stackTop->type != SCRIPT_VAR_CODEPOS) {
                                RemoveRefToValue(stackTop);
                                stackTop--;
                            }
                            stackTop--;
                            goto loop;
                        }
                        scrVmPubPost.errorParameterIndex = 1;
                        Scr_Error("first parameter of notify must evaluate to a string");
                    }
                    scrVmPubPost.errorParameterIndex = 2;
                    Scr_Error(va("%s is not an object", script_variableTypeNames[GetVarType(stackTop->u.halves.valueOrRefCount)]));
                }
                scrVmPubPost.errorParameterIndex = 2;
                Scr_Error(va("%s is not an object", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_ENDON:
                if (stackTop->type == SCRIPT_VAR_OBJECT) {
                    if (IsFieldObject(stackTop->u.halves.valueOrRefCount)) {
                        if (stackTop[-1].type == SCRIPT_VAR_STRING) {
                            stringValue = stackTop[-1].u.halves.valueOrRefCount;
                            AddRefToObject(startLocalId);
                            threadId = AllocThread(startLocalId);
                            GetObjectVariable(GetArray(GetVariable(GetArray(GetVariable(stackTop->u.halves.valueOrRefCount, SCRIPT_VM_NOTIFY_LIST_KEY)), stringValue)), threadId);
                            RemoveRefToObject(threadId);
                            tempValue.type = SCRIPT_VAR_OBJECT;
                            tempValue.u.halves.valueOrRefCount = stackTop->u.halves.valueOrRefCount;
                            SetNewVariableValue(GetObjectVariable(GetArray(GetObjectVariable(scrVmPub.pauseArrayHandle, startLocalId)), threadId), &tempValue);
                            SetThreadNotifyName(threadId, stringValue);
                            SL_RemoveRefToString(stringValue);
                            stackTop -= 2;
                            goto loop;
                        }
                        /* The retail string reads "endof". */
                        Scr_Error("first parameter of endof must evaluate to a string");
                    }
                    scrVmPubPost.errorParameterIndex = 1;
                    Scr_Error(va("%s is not an object", script_variableTypeNames[GetVarType(stackTop->u.halves.valueOrRefCount)]));
                }
                scrVmPubPost.errorParameterIndex = 1;
                Scr_Error(va("%s is not an object", script_variableTypeNames[stackTop->type]));

            case SCRIPT_OPCODE_PUSH_CODEPOS:
                stackTop++;
                stackTop->type = SCRIPT_VAR_CODEPOS;
                stackTop->payload = 0;
                goto loop;

            case SCRIPT_OPCODE_SWITCH_JUMP:
                codePos += *(short *)codePos;
                id = *((short *)codePos - 1);
                switch (stackTop->type) {
                case SCRIPT_VAR_INT:
                    if (IsValidArrayIndex(stackTop->payload)) {
                        caseValue = GetInternalVariableIndex(stackTop->payload);
                        break;
                    }
                    Scr_Error(va("switch index %d out of range", stackTop->payload));
                case SCRIPT_VAR_STRING:
                    caseValue = stackTop->u.halves.valueOrRefCount;
                    SL_RemoveRefToString(stackTop->u.halves.valueOrRefCount);
                    break;
                default:
                    Scr_Error(va("cannot switch on %s", script_variableTypeNames[stackTop->type]));
                    break;
                }
                stackTop--;
                if (id) {
                    do {
                        if (*(uint32_t *)codePos == caseValue) {
                            codePos = *(script_codepos_t *)(codePos + sizeof(uint32_t));
                            goto loop;
                        }
                        codePos += sizeof(script_switch_case_table_entry_t);
                    } while (--id);
                    if (!((script_switch_case_table_entry_t *)codePos)[-1].value) {
                        codePos = (script_codepos_t)((script_switch_case_table_entry_t *)codePos)[-1].codePos;
                    }
                }
                goto loop;

            case SCRIPT_OPCODE_SWITCH_TABLE:
                codePos += *(short *)codePos * sizeof(script_switch_case_table_entry_t) + sizeof(short);
                goto loop;

            case SCRIPT_OPCODE_VECTOR_FROM_LIST:
                stackTop -= 2;
                CastVector2(stackTop);
                goto loop;

            case SCRIPT_OPCODE_NOP:
                goto loop;

            case SCRIPT_OPCODE_DEVELOPER_COMMAND:
                script_vmFrameBackup[scrVmPub.callStackDepth] = codePos;
                codePos = script_developerOpcodePatchTable[codePos - script_codeBase - 1];
                scrVmPub.frameBackupOpcode[scrVmPub.callStackDepth] = *codePos++;
                devCount++;
                goto loop;

            case SCRIPT_OPCODE_DEFERRED_DEVELOPER_CHECK:
                codePos = script_vmFrameBackup[scrVmPub.callStackDepth];
                opcode = scrVmPub.frameBackupOpcode[scrVmPub.callStackDepth];
                script_vmFrameBackup[scrVmPub.callStackDepth] = NULL;
                devCount--;
                goto interrupt_return;
            }
        } catch (ScriptErrorClass) {
        }

        if (scrVmPub.forceErrorReport) {
            RuntimeError(codePos, scrVmPubPost.errorParameterIndex, scrVmPub.errorMessage, scrVmPubHead.errorSource);
        }

        /* Mac case order (0xc90ac..0xc9428), also retail's layout from
         * 0x0048c824.  SIZE and BIT_NOT are two identical cases (Mac 0xc9280,
         * 0xc93b8) that retail tail-merges at 0x0048d3a1. */
        switch (opcode) {
        case SCRIPT_OPCODE_SET_INDEXED_REF:
            ClearVariableValue(scrVarPub.tempValueHandle);
            objectId = scrVarPub.tempValueHandle;
        case SCRIPT_OPCODE_CLEAR_INDEXED:
            if (scrVmPubPost.errorParameterIndex < 0) {
                scrVmPubPost.errorParameterIndex = 1;
            }
            RemoveRefToValue(stackTop);
            stackTop--;
            break;

        case SCRIPT_OPCODE_CAST_OBJECT:
            RemoveRefToValue(stackTop);
            ClearVariableValue(scrVarPub.tempValueHandle);
            objectId = GetObject(scrVarPub.tempValueHandle);
            stackTop--;
            break;

        case SCRIPT_OPCODE_SET_LOCAL:
        case SCRIPT_OPCODE_SET_LOCAL_AND_CLEAR:
            while (script_vmParamNum) {
                RemoveRefToValue(scrVmPub.valueStackTop);
                scrVmPub.valueStackTop--;
                script_vmParamNum--;
            }
            stackTop--;
        case SCRIPT_OPCODE_GET_FIELD:
        case SCRIPT_OPCODE_CLEAR_FIELD:
            /* Index cleared first: retail 0x0048cb88..0x0048cb94 loads codePos, stores the index, then stores
             * codePos, so this tail differs from INC/DEC's and both keep their own blocks (0x0048cf2d). */
            scrVmPubPost.errorParameterIndex = 0;
            codePos += sizeof(unsigned short);
            break;

        case SCRIPT_OPCODE_STORE_REF:
            while (script_vmParamNum) {
                RemoveRefToValue(scrVmPub.valueStackTop);
                scrVmPub.valueStackTop--;
                script_vmParamNum--;
            }
            stackTop--;
            scrVmPubPost.errorParameterIndex = 0;
            break;

        case SCRIPT_OPCODE_BUILTIN_FUNCTION:
            if (scrVmPubPost.errorParameterIndex > 0) {
                scrVmPubPost.errorParameterIndex = script_vmParamNum - scrVmPubPost.errorParameterIndex + 1;
            }
            codePos += sizeof(script_function_callback_t);
            while (script_vmParamNum) {
                RemoveRefToValue(scrVmPub.valueStackTop);
                scrVmPub.valueStackTop--;
                script_vmParamNum--;
            }
            stackTop = scrVmPub.valueStackTop + 1;
            stackTop->type = SCRIPT_VAR_UNDEFINED;
            break;

        case SCRIPT_OPCODE_BUILTIN_METHOD:
            if (scrVmPubPost.errorParameterIndex > 0) {
                scrVmPubPost.errorParameterIndex = script_vmParamNum - scrVmPubPost.errorParameterIndex + 2;
            } else if (scrVmPubPost.errorParameterIndex < 0) {
                scrVmPubPost.errorParameterIndex = 1;
            }
            codePos += sizeof(script_method_callback_t);
            while (script_vmParamNum) {
                RemoveRefToValue(scrVmPub.valueStackTop);
                scrVmPub.valueStackTop--;
                script_vmParamNum--;
            }
            stackTop = scrVmPub.valueStackTop + 1;
            stackTop->type = SCRIPT_VAR_UNDEFINED;
            break;

        case SCRIPT_OPCODE_INC:
        case SCRIPT_OPCODE_DEC:
            scrVmPubPost.errorParameterIndex = 0;
            break;

        case SCRIPT_OPCODE_SIZE:
            RemoveRefToValue(stackTop);
            stackTop->type = SCRIPT_VAR_UNDEFINED;
            break;

        case SCRIPT_OPCODE_EVAL_INDEX:
            RemoveRefToValue(stackTop);
            RemoveRefToValue(stackTop + 1);
            stackTop->type = SCRIPT_VAR_UNDEFINED;
            break;

        case SCRIPT_OPCODE_FUNCTION_PARAMETERS_DONE:
            do {
                RemoveRefToValue(stackTop);
            } while ((--stackTop)->type != SCRIPT_VAR_CODEPOS);
            break;

        case SCRIPT_OPCODE_SCRIPT_FUNCTION:
            codePos += sizeof(script_codepos_t);
            script_vmParamNum = *(int *)codePos;
            codePos += sizeof(int);
            while (script_vmParamNum) {
                RemoveRefToValue(stackTop);
                stackTop--;
                script_vmParamNum--;
            }
            stackTop--;
            stackTop->type = SCRIPT_VAR_UNDEFINED;
            break;

        case SCRIPT_OPCODE_SCRIPT_METHOD:
            codePos += sizeof(script_codepos_t);
        case SCRIPT_OPCODE_SCRIPT_FUNCTION_POINTER:
        case SCRIPT_OPCODE_SCRIPT_METHOD_POINTER:
            script_vmParamNum = *(int *)codePos + 1;
            codePos += sizeof(int);
            while (script_vmParamNum) {
                RemoveRefToValue(stackTop);
                stackTop--;
                script_vmParamNum--;
            }
            stackTop--;
            stackTop->type = SCRIPT_VAR_UNDEFINED;
            break;

        case SCRIPT_OPCODE_SCRIPT_METHOD_THREAD:
            codePos += sizeof(script_codepos_t);
        case SCRIPT_OPCODE_SCRIPT_THREAD_POINTER:
        case SCRIPT_OPCODE_SCRIPT_METHOD_THREAD_POINTER:
            script_vmParamNum = *(int *)codePos + 1;
            codePos += sizeof(int);
            while (script_vmParamNum) {
                RemoveRefToValue(stackTop);
                stackTop--;
                script_vmParamNum--;
            }
            stackTop++;
            stackTop->type = SCRIPT_VAR_UNDEFINED;
            break;

        case SCRIPT_OPCODE_WAIT:
            scrVmPubPost.errorParameterIndex = 1;
            stackTop--;
            break;

        case SCRIPT_OPCODE_BIT_NOT:
            RemoveRefToValue(stackTop);
            stackTop->type = SCRIPT_VAR_UNDEFINED;
            break;

        case SCRIPT_OPCODE_JUMP_ON_FALSE:
        case SCRIPT_OPCODE_JUMP_ON_TRUE_BACK:
        case SCRIPT_OPCODE_BOOL_AND:
        case SCRIPT_OPCODE_BOOL_OR:
            codePos += sizeof(int);
            stackTop--;
            break;

        case SCRIPT_OPCODE_VECTOR_FROM_LIST:
            ClearVector(stackTop);
            break;

        case SCRIPT_OPCODE_WAITTILLMATCH:
            codePos++;
        case SCRIPT_OPCODE_WAITTILL:
        case SCRIPT_OPCODE_ENDON:
            RemoveRefToValue(stackTop);
            stackTop--;
            RemoveRefToValue(stackTop);
            stackTop--;
            break;

        case SCRIPT_OPCODE_NOTIFY:
            while (stackTop->type != SCRIPT_VAR_CODEPOS) {
                RemoveRefToValue(stackTop);
                stackTop--;
            }
            RemoveRefToValue(stackTop);
            stackTop--;
            break;

        case SCRIPT_OPCODE_SWITCH_JUMP:
            RemoveRefToValue(stackTop);
            codePos += id * sizeof(script_switch_case_table_entry_t);
            stackTop--;
            break;
        }

        RuntimeError(codePos, scrVmPubPost.errorParameterIndex, scrVmPub.errorMessage, scrVmPubHead.errorSource);
        scrVmPub.errorMessage = NULL;
        scrVmPubHead.errorSource = NULL;
        scrVmPubPost.errorParameterIndex = 0;
    }
    return 0;
}
