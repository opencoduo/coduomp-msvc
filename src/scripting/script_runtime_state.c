#ifndef SCRIPT_RUNTIME_STATE_C_DECLS
#define SCRIPT_RUNTIME_STATE_C_DECLS
#include "script_runtime_host.h"
#include "script_runtime_state.h"
#include "script_value.h"
#include "script_variable.h"

#ifndef SCRIPT_VARIABLE_TYPE_MASK
#define SCRIPT_VARIABLE_TYPE_MASK 0x1f
#endif
#ifndef SCRIPT_VARIABLE_NAME_SHIFT
#define SCRIPT_VARIABLE_NAME_SHIFT 8
#endif
#endif /* SCRIPT_RUNTIME_STATE_C_DECLS */

#if !defined(SCRIPT_RUNTIME_STATE_C_PIECE) || SCRIPT_RUNTIME_STATE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00488170..0x00488278. */
qboolean ScriptRuntime_PruneGameVariableArray(uint16_t handle)
{
    script_variable_node_t *array = &script_varNodes[handle];

    if ((array->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) !=
        SCRIPT_VAR_ARRAY) {
        return qfalse;
    }

    for (;;) {
        uint16_t child = FindNextSibling(handle);

        for (;;) {
            script_variable_node_t *childNode;
            script_variable_type_t childType;
            uint32_t childName;
            if (child == 0) {
                return qtrue;
            }

            childNode = &script_varNodes[child];
            childType = (script_variable_type_t)(
                    childNode->packedTypeIndex &
                    SCRIPT_VARIABLE_TYPE_MASK);
            childName = childNode->packedTypeIndex >> SCRIPT_VARIABLE_NAME_SHIFT;

            switch (childType) {
            case SCRIPT_VAR_CODEPOS:
            case SCRIPT_VAR_FUNCTION:
            case SCRIPT_VAR_STACK:
            case SCRIPT_VAR_ANIMATION:
                RemoveVariable(handle, childName);
                break;

            case SCRIPT_VAR_OBJECT:
                if (ScriptRuntime_PruneGameVariableArray(
                        childNode->payload.halves.valueOrRefCount) ==
                    qfalse) {
                    RemoveVariable(handle, childName);
                    break;
                }
                /* 0x004881f3: a kept sub-array shares the default case's
                 * advance (jump table default 0x0048820b). */
                /* fall through */

            default:
                child = FindNextSibling(child);
                continue;
            }

            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x004882a0..0x004882dd and coduo_lnxded
 * 0x080aa678..0x080aa6a5.
 * The exact callback name says "GameVariable"; the allocated value is the
 * special `anim` array consumed by VM opcodes 0x0c and 0x0f. */
void Scr_AllocGameVariable(void)
{
    if (script_animObject == 0) {
        script_animObject = AllocValue();
        SetEmptyArray(script_animObject);
    }
}

/* Source: CoDUOMP.exe 0x004882e0..0x0048831a and coduo_lnxded
 * 0x080aa6a6..0x080aa6f9. */
void Scr_FreeGameVariable(qboolean shutdown)
{
    if (shutdown) {
        FreeValue(script_animObject);
        script_animObject = 0;
    } else {
        ScriptRuntime_PruneGameVariableArray(
            script_varNodes[script_animObject]
                .payload.halves.valueOrRefCount);
    }
}

/* Source: CoDUOMP.exe 0x00488320..0x00488344 and coduo_lnxded
 * 0x080aa6fa..0x080aa72a. */
void Scr_GetChecksum(uint32_t checksum[3])
{
    checksum[0] = script_codeChecksum;
    checksum[1] = (uint32_t)script_codeSize;
    checksum[2] = (uint32_t)((uintptr_t)script_codeEnd - (uintptr_t)script_codeBase);
}
#endif

#if !defined(SCRIPT_RUNTIME_STATE_C_PIECE) || SCRIPT_RUNTIME_STATE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00488360..0x004883fe. */
void ScriptRuntime_ResetValueRuntime(void)
{
    script_stackTop =
        &script_valueStack[SCRIPT_VALUE_STACK_COUNT - 1];
    scrVmPub.valueStackTop = &script_valueStack[0];
    scrVmPub.callStackDepth = 0;
    scrVmPub.errorMessage = NULL;
    scrVmPubHead.errorSource = NULL;
    scrVmPubPost.errorParameterIndex = 0;
    scrVmPub.forceErrorReport = qfalse;
    script_vmParamNum = 0;
    scrVmPubPost.valueStackDepth = 0;

    /* RECOVERY_CORRECTION: coduo_lnxded 0x080aa7c9 calls AllocValue at
     * 0x080a69fa. CoDUOMP.exe 0x004883b7..0x004883d9 inlines the same
     * occupied-value allocation. The former Linux Scr_AllocArray call
     * incorrectly created an object and changed the temporary slot's type. */
    scrVarPub.tempValueHandle = AllocValue();

    scrVarPub.timeArrayHandle = 0;
    scrVmPub.pauseArrayHandle = 0;
    script_levelObject = 0;
    script_animObject = 0;
    script_gameObject = 0;
    script_valueStack[0].type = SCRIPT_VAR_CODEPOS;
    scrVmPubPost.loopWatchdogWarningFlag = 0;
}

/* Source: CoDUOMP.exe 0x00488400..0x0048844c and coduo_lnxded
 * 0x080aa818..0x080aa870.
 * Name and signature: the game-module VM callback ABI names this Scr_Init;
 * the same source identity is independently present in the Mac engine. The
 * five post-reset stores address the same load state and animation-tree root
 * in both authoritative targets. */
void Scr_Init(int32_t debugReport, int32_t developerScript,
              int32_t developer)
{
    script_debugReportMode = debugReport;
    script_runtimeDeveloperScriptFlag = developerScript;
    script_developerEnabled = developer;
    Var_Init();
    ScriptRuntime_ResetValueRuntime();
    script_scriptsLoading = qfalse;
    script_loadingAnimTree = qfalse;
    script_scriptHandles = 0;
    script_codeObject = 0;
    script_animTreeRoot = 0;
    scrVarPub.runtimeActive = qtrue;
}

/* Source: CoDUOMP.exe 0x00488450..0x00488460 and coduo_lnxded
 * 0x080aa872..0x080aa88e.
 * Name: game-module VM callback Scr_Shutdown and same-version Mac symbol. */
void Scr_Shutdown(void)
{
    if (scrVarPub.runtimeActive != qfalse) {
        scrVarPub.runtimeActive = qfalse;
    }
}

/* Source: CoDUOMP.exe 0x00488470..0x0048847d and coduo_lnxded
 * 0x080aa890..0x080aa8a3.
 * Name: game-module VM callback Scr_Abort and same-version Mac symbol. */
void Scr_Abort(void)
{
    scrVarPub.timeArrayHandle = 0;
    scrVarPub.runtimeActive = qfalse;
}

/* Source: CoDUOMP.exe 0x00488480..0x00488489 and coduo_lnxded
 * 0x080aa8a4..0x080aa8b1.
 * Name and signature: game-module VM callback Scr_SetLoading. */
void Scr_SetLoading(int32_t enabled)
{
    scrVmPubPost.loopWatchdogWarningFlag = enabled;
}
#endif

#if !defined(SCRIPT_RUNTIME_STATE_C_PIECE) || SCRIPT_RUNTIME_STATE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00490bd0..0x00490cc5. */
void ScriptRuntime_SetObjectFieldValue(int32_t classNum,
                                       int32_t objectNum,
                                       int32_t fieldIndex,
                                       VariableValue *value)
{
    script_vmParamNum = 1;
    scrVmPub.valueStackTop = value;
    Scr_SetObjectField(classNum, objectNum, fieldIndex);

    while (script_vmParamNum != 0) {
        RemoveRefToValue(scrVmPub.valueStackTop);
        scrVmPub.valueStackTop--;
        script_vmParamNum--;
    }
}

/* Source: CoDUOMP.exe 0x00490cf0..0x00490d1e. */
void ScriptRuntime_GetObjectFieldValue(int32_t classNum,
                                       int32_t objectNum,
                                       int32_t fieldIndex,
                                       VariableValue *value)
{
    scrVmPub.valueStackTop = value - 1;
    value->type = SCRIPT_VAR_UNDEFINED;
    Scr_GetObjectField(classNum, objectNum, fieldIndex);
    scrVmPubPost.valueStackDepth = 0;
}
#endif
