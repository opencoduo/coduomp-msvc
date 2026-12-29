#ifndef SCRIPT_COMPILE_EXPR_C_DECLS
#define SCRIPT_COMPILE_EXPR_C_DECLS
#include "script_runtime_host.h"

#include "script_callbacks.h"
#include "script_code_emit.h"
#include "script_compile_expr.h"
#include "script_source_positions.h"
#include "script_string.h"
#include "script_variable.h"

#include <string.h>

#ifndef SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS
#define SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS 1
#endif
#ifndef SCRIPT_CODEGEN_MODE_RELEASE_STRINGS
#define SCRIPT_CODEGEN_MODE_RELEASE_STRINGS 2
#endif
#ifndef SCRIPT_STRING_USAGE_FUNCTION
#define SCRIPT_STRING_USAGE_FUNCTION 2
#endif
#ifndef SCRIPT_OPCODE_STORE_TEMP
#define SCRIPT_OPCODE_STORE_TEMP 0x1b
#endif
#ifndef SCRIPT_OPCODE_DEVELOPER_COMMAND
#define SCRIPT_OPCODE_DEVELOPER_COMMAND 0x57
#endif
enum {
    SCRIPT_FUNCTION_REFERENCE_COUNT_CHILD = 0,
    SCRIPT_FUNCTION_DEFINITION_CHILD = 1,
    SCRIPT_FUNCTION_REFERENCE_FIRST_CHILD = 2,
    SCRIPT_OPCODE_FUNCTION_REFERENCE = 0x10,
    SCRIPT_OPCODE_BOOL_AND = 0x37,
    SCRIPT_OPCODE_BOOL_OR = 0x38,
    SCRIPT_OPCODE_PRE_FUNCTION_CALL = 0x24,
    SCRIPT_OPCODE_SCRIPT_FUNCTION = 0x25,
    SCRIPT_OPCODE_SCRIPT_FUNCTION_POINTER = 0x26,
    SCRIPT_OPCODE_SCRIPT_FUNCTION_STATEMENT = 0x27,
    SCRIPT_OPCODE_SCRIPT_FUNCTION_POINTER_STATEMENT = 0x28,
    SCRIPT_OPCODE_SCRIPT_THREAD = 0x29,
    SCRIPT_OPCODE_SCRIPT_THREAD_POINTER = 0x2a,
    SCRIPT_OPCODE_SCRIPT_THREAD_STATEMENT = 0x2b,
    SCRIPT_OPCODE_SCRIPT_THREAD_POINTER_STATEMENT = 0x2c,
    SCRIPT_THREAD_LOCAL_DEPTH_STACK = 2,
    SCRIPT_OPCODE_SIZE = 0x4d,
    SCRIPT_OPCODE_VECTOR_FROM_LIST = 0x55,
    SCRIPT_OPCODE_BUILTIN_FUNCTION = 0x21,
    SCRIPT_OPCODE_BUILTIN_METHOD = 0x22,
    SCRIPT_CALL_ARGUMENT_LIMIT = 256
};
#endif /* SCRIPT_COMPILE_EXPR_C_DECLS */

#if !defined(SCRIPT_COMPILE_EXPR_C_PIECE) || SCRIPT_COMPILE_EXPR_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0047a7c0..0x0047a846.
 * Same-module Mac symbol EmitSize(sval_u, sval_u). */
void EmitSize(sval_u expr, sval_u sourcePos)
{
    EmitPrimitiveExpression(expr);
    EmitOpcode(SCRIPT_OPCODE_SIZE, 0, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
}
#endif

#if !defined(SCRIPT_COMPILE_EXPR_C_PIECE) || SCRIPT_COMPILE_EXPR_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0047b470..0x0047b496.
 * Same-module Mac symbol EmitArrayVariable(sval_u, sval_u, sval_u, sval_u). */
void EmitArrayVariable(sval_u expr, sval_u index, sval_u sourcePos, sval_u indexSourcePos)
{
    EmitExpression(index);
    EmitPrimitiveExpression(expr);
    EmitEvalArray(sourcePos.sourcePosValue, indexSourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047b4a0..0x0047b4c9.
 * Same-module Mac symbol EmitArrayVariableRef. */
void EmitArrayVariableRef(sval_u expr, sval_u index, sval_u sourcePos, sval_u indexSourcePos)
{
    EmitExpression(index);
    EmitArrayExpressionRef(expr, sourcePos);
    EmitEvalArrayRef(sourcePos.sourcePosValue, indexSourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047b4d0..0x0047b4f9.
 * Same-module Mac symbol EmitClearArrayVariable. */
void EmitClearArrayVariable(sval_u expr, sval_u index, sval_u sourcePos, sval_u indexSourcePos)
{
    EmitExpression(index);
    EmitArrayExpressionRef(expr, sourcePos);
    EmitClearArray(sourcePos.sourcePosValue, indexSourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047b500..0x0047b55d.
 * Same-module Mac symbol EmitVariableExpression(sval_u). */
void EmitVariableExpression(sval_u expr)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_OBJECT_STRING_REF:
        EmitFieldVariable(expr.node[1], expr.node[2], expr.node[3]);
        break;
    case SCR_AST_KIND_OBJECT_INDEX_OBJECT_REF:
        EmitArrayVariable(expr.node[1], expr.node[2], expr.node[3], expr.node[4]);
        break;
    case SCR_AST_KIND_STRING_REF:
        EmitLocalVariable(expr.node[1]);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047b560..0x0047b58a.
 * Same-module Mac symbol EmitExpressionList(sval_u). Each list item holds a
 * positioned expression {expr, sourcePos} and the next item. Retail calls
 * this body from all six emitters that use it (EmitCall 0x0047bf71/0x0047c099,
 * EmitMethod 0x0047c201/0x0047c341, EmitArrayExpressionListRef 0x0047c847,
 * EmitExpressionListFieldObject 0x0047c8e6); with the retail compile order
 * (script_compile_statements.h declaration order) LTCG keeps every call. */
int EmitExpressionList(sval_u exprlist)
{
    sval_u *node;
    int expr_count;

    expr_count = 0;
    for (node = exprlist.node->node; node; node = node[1].node) {
        EmitExpression(node->node[0]);
        ++expr_count;
    }

    return expr_count;
}

/* Source: CoDUOMP.exe 0x0047b590..0x0047b5a9.
 * Same-module Mac symbol GetSingleParameter(sval_u). */
sval_u *GetSingleParameter(sval_u exprlist)
{
    if (!exprlist.node->node) {
        return NULL;
    }

    if (exprlist.node->node[1].node) {
        return NULL;
    }

    return exprlist.node->node;
}

/* Source: CoDUOMP.exe 0x0047b5b0..0x0047b5db.
 * Same-module Mac symbol AddExpressionListOpcodePos(sval_u). */
void AddExpressionListOpcodePos(sval_u exprlist)
{
    sval_u *node;

    if (!script_debugReportMode) {
        return;
    }

    for (node = exprlist.node->node; node; node = node[1].node) {
        AddOpcodePos(node->node[1].sourcePosValue);
    }
}

/* Source: CoDUOMP.exe 0x0047b5e0..0x0047b62a.
 * Name/signature: exact same-module Mac symbol
 * AddFilePrecache(unsigned short, unsigned int). */
uint16_t AddFilePrecache(uint16_t filename, uint32_t sourcePos)
{
    uint16_t scriptSlot;
    SL_AddRefToString(filename);
    script_precacheScriptList->filenameHandle = filename;
    script_precacheScriptList->sourcePos = sourcePos;
    ++script_precacheScriptList;

    scriptSlot = GetVariable(
        script_scriptHandles, filename);
    return GetObject(scriptSlot);
}

/* Source: CoDUOMP.exe 0x0047b630..0x0047b8f9.
 * Same-module Mac symbol EmitFunction(sval_u, sval_u): a function-reference
 * node and its source position. */
void EmitFunction(sval_u func, sval_u sourcePos)
{
    uint16_t functionObject;
    uint16_t countSlot;
    VariableValue countValue;
    uint16_t referenceSlot;
    VariableValue referenceValue;

    if (script_codegenState == SCRIPT_CODEGEN_MODE_RELEASE_STRINGS) {
        CompileRemoveRefToString(func.node[1].stringValue);
        if (func.node[0].type == SCR_AST_KIND_SCRIPT_FUNCTION_REF) {
            CompileRemoveRefToString(func.node[2].stringValue);
            --script_pendingLoadCount;
        }
        return;
    }

    functionObject = 0;
    switch (func.node[0].type) {
    case SCR_AST_KIND_FUNCTION_REF: {
        const uint16_t functionHandle = FindVariable(script_currentFunctionRoot, func.node[1].stringValue);
        CompileTransferRefToString(func.node[1].stringValue, SCRIPT_STRING_USAGE_FUNCTION);
        if (functionHandle == 0) {
            CompileError(sourcePos.sourcePosValue, "unknown function");
            return;
        }
        functionObject = FindObject(functionHandle);
        break;
    }
    case SCR_AST_KIND_SCRIPT_FUNCTION_REF: {
        const uint16_t canonicalFilename = Scr_CreateCanonicalFilename(SL_ConvertToString(func.node[1].stringValue));
        uint16_t loadedScript;
        uint16_t scriptRoot;
        uint16_t functionHandle;
        VariableValue functionValue;

        CompileRemoveRefToString(func.node[1].stringValue);
        loadedScript = FindVariable(script_codeObject, canonicalFilename);
        scriptRoot = AddFilePrecache(canonicalFilename, sourcePos.sourcePosValue);
        CompileRemoveRefToString(canonicalFilename);

        /* 0x0047b6db tests the loaded-script handle with JE to the
         * GetVariable arm: the loaded arm is the fall-through. */
        if (loadedScript) {
            functionHandle = FindVariable(scriptRoot, func.node[2].stringValue);
            CompileTransferRefToString(func.node[2].stringValue, SCRIPT_STRING_USAGE_FUNCTION);
            if (functionHandle == 0) {
                CompileError(sourcePos.sourcePosValue, "unknown function");
                return;
            }
        } else {
            functionHandle = GetVariable(scriptRoot, func.node[2].stringValue);
            CompileTransferRefToString(func.node[2].stringValue, SCRIPT_STRING_USAGE_FUNCTION);
        }

        GetVariableValue(functionHandle, &functionValue);
        if (functionValue.type == SCRIPT_VAR_CODEPOS) {
            EmitCodepos(functionValue.payload);
            return;
        }
        if (functionValue.type == SCRIPT_VAR_INT) {
            if (script_codegenState != SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS) {
                CompileError(sourcePos.sourcePosValue, "normal script cannot reference /# ... #/ comment");
            }
            EmitCodepos(functionValue.payload);
            return;
        }
        functionObject = GetObject(functionHandle);
        break;
    }
    }

    EmitCodepos(0);
    if (script_codegenState == SCRIPT_CODEGEN_MODE_RELEASE_STRINGS) {
        return;
    }

    countSlot = GetVariable(functionObject, SCRIPT_FUNCTION_REFERENCE_COUNT_CHILD);
    GetVariableValue(countSlot, &countValue);
    if (countValue.type == SCRIPT_VAR_UNDEFINED) {
        countValue.type = SCRIPT_VAR_INT;
        countValue.payload = 0;
    }

    referenceSlot = GetVariable(functionObject, countValue.payload + SCRIPT_FUNCTION_REFERENCE_FIRST_CHILD);
    /* 0x0047b87e loads the cursor before the mode test (EDI) and branches
     * JE to the developer-buffer arm, CODEPOS arm first. */
    referenceValue.payload = (uintptr_t)script_codeEmitPos;
    if (script_codegenState != SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS) {
        referenceValue.type = SCRIPT_VAR_CODEPOS;
    } else {
        referenceValue.type = SCRIPT_VAR_INT;
        referenceValue.payload = (uintptr_t)(script_codeEmitPos + (script_codeTransferEnd - script_codeTransferBase));
    }
    SetNewVariableValue(referenceSlot, &referenceValue);

    ++countValue.payload;
    SetVariableValue(countSlot, &countValue);
    AddOpcodePos(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047b900..0x0047b974.
 * Same-module Mac symbol EmitGetFunction(sval_u, sval_u). */
void EmitGetFunction(sval_u func, sval_u sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_FUNCTION_REFERENCE, 1, 0);
    EmitFunction(func, sourcePos);
}

/* Source: CoDUOMP.exe 0x0047b980..0x0047b9d8.
 * Same-module Mac symbol EmitPostScriptFunction(sval_u, int, bool, sval_u). */
void EmitPostScriptFunction(sval_u func, int param_count, bool bMethod, sval_u nameSourcePos)
{
    if (!bMethod) {
        EmitOpcode(SCRIPT_OPCODE_SCRIPT_FUNCTION, -1 - param_count, 3);
    } else {
        EmitOpcode(SCRIPT_OPCODE_SCRIPT_FUNCTION_STATEMENT, -2 - param_count, 3);
    }
    EmitFunction(func, nameSourcePos);
    EmitInteger(param_count);
}

/* Source: CoDUOMP.exe 0x0047b9e0..0x0047ba50.
 * Same-module Mac symbol
 * EmitPostScriptFunctionPointer(sval_u, int, bool, sval_u, sval_u). */
void EmitPostScriptFunctionPointer(sval_u expr, int param_count, bool bMethod, sval_u nameSourcePos, sval_u sourcePos)
{
    EmitExpression(expr);
    if (!bMethod) {
        EmitOpcode(SCRIPT_OPCODE_SCRIPT_FUNCTION_POINTER, -2 - param_count, 3);
    } else {
        EmitOpcode(SCRIPT_OPCODE_SCRIPT_FUNCTION_POINTER_STATEMENT, -3 - param_count, 3);
    }
    AddOpcodePos(sourcePos.sourcePosValue);
    AddOpcodePos(nameSourcePos.sourcePosValue);
    EmitInteger(param_count);
}

/* Source: CoDUOMP.exe 0x0047ba50..0x0047bb7d.
 * Same-module Mac symbol EmitPostScriptThread(sval_u, int, bool, sval_u).
 * Both authoritative implementations maintain the current operand-stack depth
 * here rather than adding another local (mode 2). */
void EmitPostScriptThread(sval_u func, int param_count, bool bMethod, sval_u sourcePos)
{
    if (!bMethod) {
        EmitOpcode(SCRIPT_OPCODE_SCRIPT_THREAD, 1 - param_count, SCRIPT_THREAD_LOCAL_DEPTH_STACK);
    } else {
        EmitOpcode(SCRIPT_OPCODE_SCRIPT_THREAD_STATEMENT, -param_count, SCRIPT_THREAD_LOCAL_DEPTH_STACK);
    }
    EmitFunction(func, sourcePos);
    EmitInteger(param_count);
}

/* Source: CoDUOMP.exe 0x0047bb80..0x0047bcb7.
 * Same-module Mac symbol EmitPostScriptThreadPointer(sval_u, int, bool, sval_u). */
void EmitPostScriptThreadPointer(sval_u expr, int param_count, bool bMethod, sval_u sourcePos)
{
    EmitExpression(expr);
    if (!bMethod) {
        EmitOpcode(SCRIPT_OPCODE_SCRIPT_THREAD_POINTER, -param_count, SCRIPT_THREAD_LOCAL_DEPTH_STACK);
    } else {
        EmitOpcode(SCRIPT_OPCODE_SCRIPT_THREAD_POINTER_STATEMENT, -1 - param_count, SCRIPT_THREAD_LOCAL_DEPTH_STACK);
    }
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitInteger(param_count);
}

/* Source: CoDUOMP.exe 0x0047bcc0..0x0047bcfe.
 * Same-module Mac symbol EmitPostScriptFunctionCall(sval_u, int, bool, sval_u).
 * The Windows compiler also inlines this dispatch into EmitPostFunctionCall. */
void EmitPostScriptFunctionCall(sval_u func_name, int param_count, bool bMethod, sval_u nameSourcePos)
{
    switch (func_name.node[0].type) {
    case SCR_AST_KIND_SCRIPT_FUNCTION_NAME:
        EmitPostScriptFunction(func_name.node[1], param_count, bMethod, nameSourcePos);
        break;
    case SCR_AST_KIND_FUNCTION_POINTER_CALL:
        EmitPostScriptFunctionPointer(func_name.node[1], param_count, bMethod, nameSourcePos, func_name.node[2]);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047bd00..0x0047bd53.
 * Same-module Mac symbol
 * EmitPostScriptThreadCall(sval_u, int, bool, sval_u, sval_u). */
void EmitPostScriptThreadCall(sval_u func_name, int param_count, bool bMethod, sval_u sourcePos, sval_u nameSourcePos)
{
    switch (func_name.node[0].type) {
    case SCR_AST_KIND_SCRIPT_FUNCTION_NAME:
        EmitPostScriptThread(func_name.node[1], param_count, bMethod, nameSourcePos);
        break;
    case SCR_AST_KIND_FUNCTION_POINTER_CALL:
        EmitPostScriptThreadPointer(func_name.node[1], param_count, bMethod, func_name.node[2]);
        break;
    }
    AddOpcodePos(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047bd60..0x0047bd78.
 * Same-module Mac symbol EmitPreFunctionCall(sval_u). */
void EmitPreFunctionCall(sval_u func_name)
{
    if (func_name.node[0].type == SCR_AST_KIND_FUNCTION_CALL) {
        EmitOpcode(SCRIPT_OPCODE_PRE_FUNCTION_CALL, 2, 0);
    }
}

/* Source: CoDUOMP.exe 0x0047bd80..0x0047bde9.
 * Same-module Mac symbol EmitPostFunctionCall(sval_u, int, bool). */
void EmitPostFunctionCall(sval_u func_name, int param_count, bool bMethod)
{
    switch (func_name.node[0].type) {
    case SCR_AST_KIND_FUNCTION_CALL:
        EmitPostScriptFunctionCall(func_name.node[1], param_count, bMethod, func_name.node[2]);
        break;
    case SCR_AST_KIND_METHOD_CALL:
        EmitPostScriptThreadCall(func_name.node[1], param_count, bMethod, func_name.node[2], func_name.node[3]);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047bdf0..0x0047be38.
 * Same-module Mac symbol GetBuiltin(sval_u). */
uint16_t GetBuiltin(sval_u func_name)
{
    /* coduo_lnxded 0x0809e81a walks the parameter itself and re-reads the
     * name after the lookup; there is no name local. */
    if (func_name.node[0].type != SCR_AST_KIND_FUNCTION_CALL) {
        return 0;
    }

    func_name = func_name.node[1];
    if (func_name.node[0].type != SCR_AST_KIND_SCRIPT_FUNCTION_NAME) {
        return 0;
    }

    func_name = func_name.node[1];
    if (func_name.node[0].type != SCR_AST_KIND_FUNCTION_REF) {
        return 0;
    }

    if (FindVariable(script_currentFunctionRoot, func_name.node[1].stringValue)) {
        return 0;
    }

    return func_name.node[1].stringValue;
}

/* Source: CoDUOMP.exe 0x0047be40..0x0047c0c4.
 * Same-module Mac symbol EmitCall(sval_u, sval_u, bool). The Windows compiler
 * inlines GetBuiltin, the bytecode operand emitters, and the pre/post
 * script-call dispatchers. */
void EmitCall(sval_u func_name, sval_u params, bool bStatement)
{
    /* Declaration order follows coduo_lnxded (EmitCall 0x0809e8a4,
     * EmitMethod 0x0809eae0). */
    int param_count;
    uint16_t name;
    unsigned int sourcePos;
    const char *pName;
    int type;
    script_function_callback_t func;
    uint32_t savedChecksum;
    uint8_t *savedPos;

    name = GetBuiltin(func_name);
    if (name) {
        pName = SL_ConvertToString(name);
        type = 0;
        func = Scr_GetFunction(&pName, &type);
        sourcePos = func_name.node[2].sourcePosValue;
        savedChecksum = script_codeChecksum;
        savedPos = TempMalloc(0);

        if (type) {
            if (script_codegenState) {
                type = 0;
            } else {
                if (!bStatement) {
                    CompileError(sourcePos, "developer command can only be used as a statement if not in a /# ... #/ comment");
                }

                if (!script_runtimeDeveloperScriptFlag) {
                    script_codegenState = SCRIPT_CODEGEN_MODE_RELEASE_STRINGS;
                } else {
                    if (!script_codeNeedsDeferredCheck) {
                        EmitOpcode(SCRIPT_OPCODE_DEVELOPER_COMMAND, 0, 0);
                        script_codeTransferBase = script_codeEmitPos;
                    }
                    script_codegenState = SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS;
                }
            }
        }

        param_count = EmitExpressionList(params);
        if (param_count >= SCRIPT_CALL_ARGUMENT_LIMIT) {
            CompileRemoveRefToString(name);
            CompileError(sourcePos, "parameter count exceeds 256");
        }

        if (!func) {
            CompileError(sourcePos, "unknown (builtin) function '%s'", pName);
            CompileRemoveRefToString(name);
        } else {
            CompileRemoveRefToString(name);
            EmitOpcode(SCRIPT_OPCODE_BUILTIN_FUNCTION, 1 - param_count, 1);
            EmitByte((uint8_t)param_count);
            EmitBuiltinFunction(func);
            AddOpcodePos(sourcePos);
        }

        AddExpressionListOpcodePos(params);
        if (bStatement) {
            EmitDecTop();
        }

        if (type) {
            script_codegenState = 0;
            if (script_runtimeDeveloperScriptFlag) {
                script_codeNeedsDeferredCheck = qtrue;
            } else {
                TempMemorySetPos(savedPos);
            }
            script_codeChecksum = savedChecksum;
        }
        return;
    }

    EmitPreFunctionCall(func_name);
    param_count = EmitExpressionList(params);
    EmitPostFunctionCall(func_name, param_count, false);
    AddExpressionListOpcodePos(params);
    if (bStatement) {
        EmitDecTop();
    }
}

/* Source: CoDUOMP.exe 0x0047c0d0..0x0047c383.
 * Same-module Mac symbol EmitMethod(sval_u, sval_u, sval_u, sval_u, bool):
 * the receiver expression, the function-call descriptor, the arguments and
 * the receiver source position. */
void EmitMethod(sval_u expr, sval_u func_name, sval_u params, sval_u methodSourcePos, bool bStatement)
{
    /* Declaration order follows coduo_lnxded (EmitCall 0x0809e8a4,
     * EmitMethod 0x0809eae0). */
    int param_count;
    uint16_t name;
    unsigned int sourcePos;
    const char *pName;
    int type;
    script_method_callback_t meth;
    uint32_t savedChecksum;
    uint8_t *savedPos;

    name = GetBuiltin(func_name);
    if (name) {
        pName = SL_ConvertToString(name);
        type = 0;
        meth = Scr_GetMethod(&pName, &type);
        sourcePos = func_name.node[2].sourcePosValue;
        savedChecksum = script_codeChecksum;
        savedPos = TempMalloc(0);

        if (type) {
            if (script_codegenState) {
                type = 0;
            } else {
                if (!bStatement) {
                    CompileError(sourcePos, "developer command can only be used as a statement if not in a /# ... #/ comment");
                }

                if (!script_runtimeDeveloperScriptFlag) {
                    script_codegenState = SCRIPT_CODEGEN_MODE_RELEASE_STRINGS;
                } else {
                    if (!script_codeNeedsDeferredCheck) {
                        EmitOpcode(SCRIPT_OPCODE_DEVELOPER_COMMAND, 0, 0);
                        script_codeTransferBase = script_codeEmitPos;
                    }
                    script_codegenState = SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS;
                }
            }
        }

        param_count = EmitExpressionList(params);
        EmitPrimitiveExpression(expr);
        if (param_count >= SCRIPT_CALL_ARGUMENT_LIMIT) {
            CompileRemoveRefToString(name);
            CompileError(sourcePos, "parameter count exceeds 256");
        }

        if (!meth) {
            CompileError(sourcePos, "unknown (builtin) method '%s'", pName);
            CompileRemoveRefToString(name);
        } else {
            CompileRemoveRefToString(name);
            EmitOpcode(SCRIPT_OPCODE_BUILTIN_METHOD, -param_count, 1);
            EmitByte((uint8_t)param_count);
            EmitBuiltinMethod(meth);
            AddOpcodePos(sourcePos);
        }

        AddOpcodePos(methodSourcePos.sourcePosValue);
        AddExpressionListOpcodePos(params);
        if (bStatement) {
            EmitDecTop();
        }

        if (type) {
            script_codegenState = 0;
            if (script_runtimeDeveloperScriptFlag) {
                script_codeNeedsDeferredCheck = qtrue;
            } else {
                TempMemorySetPos(savedPos);
            }
            script_codeChecksum = savedChecksum;
        }
        return;
    }

    EmitPreFunctionCall(func_name);
    param_count = EmitExpressionList(params);
    EmitPrimitiveExpression(expr);
    EmitPostFunctionCall(func_name, param_count, true);
    AddOpcodePos(methodSourcePos.sourcePosValue);
    AddExpressionListOpcodePos(params);
    if (bStatement) {
        EmitDecTop();
    }
}

/* Source: CoDUOMP.exe 0x0047c390..0x0047c533.
 * Name/signature: exact same-module Mac symbol AdjustFunctionAddresses().
 * Each unresolved call operand is stored as the payload of a child beginning
 * at key 2; child 0 holds the count and child 1 holds the definition. */
void AdjustFunctionAddresses(void)
{
    uint16_t functionSlot;
    uint16_t functionObject;
    uint16_t definitionSlot;
    uint16_t referenceCountSlot;
    uint16_t referenceSlot;
    VariableValue referenceCountValue;
    VariableValue definitionValue;
    VariableValue *referenceValue;
    int32_t referenceIndex;

    /* Retail 0x0047c3bb..0x0047c3c6 clears the definition value once, before
     * the loop, and only a found definition replaces it: a function without a
     * definition keeps the previous function's value type (EBX) for the
     * developer-comment check below. */
    definitionValue.type = SCRIPT_VAR_UNDEFINED;
    definitionValue.payload = 0;
    for (functionSlot = FindNextSibling(script_currentFunctionRoot); functionSlot; functionSlot = FindNextSibling(functionSlot)) {
        functionObject = FindObject(functionSlot);
        definitionSlot = FindVariable(functionObject, SCRIPT_FUNCTION_DEFINITION_CHILD);
        if (definitionSlot) {
            GetVariableValue(definitionSlot, &definitionValue);
        }

        referenceCountSlot = FindVariable(functionObject, SCRIPT_FUNCTION_REFERENCE_COUNT_CHILD);
        if (referenceCountSlot) {
            /* Retail reloads the count from this value each iteration
             * (0x0047c4da) and compares it signed. */
            GetVariableValue(referenceCountSlot, &referenceCountValue);
            for (referenceIndex = 0; referenceIndex < (int32_t)referenceCountValue.payload; referenceIndex++) {
                referenceSlot = FindVariable(functionObject, referenceIndex + SCRIPT_FUNCTION_REFERENCE_FIRST_CHILD);
                referenceValue = GetVariableValueAddress(referenceSlot);
                if (definitionValue.type == SCRIPT_VAR_INT && GetVarType(referenceSlot) == SCRIPT_VAR_CODEPOS) {
                    CompileError2((uint8_t *)referenceValue->payload, "normal script cannot reference /# ... #/ comment");
                } else if (definitionSlot) {
                    *(uint32_t *)referenceValue->payload = definitionValue.payload;
                } else {
                    CompileError2((uint8_t *)referenceValue->payload, "unknown function");
                }
            }
        }

        if (definitionSlot) {
            SetVariableValue(functionSlot, &definitionValue);
        }
    }
}

/* Source: CoDUOMP.exe 0x0047c540..0x0047c599.
 * Same-module Mac symbol SpecifyThreadPosition(unsigned short, sval_u). */
void SpecifyThreadPosition(uint16_t posId, sval_u sourcePos)
{
    uint16_t definitionSlot;
    VariableValue pos;

    definitionSlot = GetVariable(posId, SCRIPT_FUNCTION_DEFINITION_CHILD);
    GetVariableValue(definitionSlot, &pos);
    if (pos.type != SCRIPT_VAR_UNDEFINED) {
        CompileError(sourcePos.sourcePosValue, "function already defined");
        return;
    }

    pos.payload = 0;
    pos.type = SCRIPT_VAR_CODEPOS;
    SetNewVariableValue(definitionSlot, &pos);
}

/* Source: CoDUOMP.exe 0x0047c5a0..0x0047c606.
 * Same-module Mac symbol SpecifyDeveloperThreadPosition(unsigned short, sval_u). */
void SpecifyDeveloperThreadPosition(uint16_t posId, sval_u sourcePos)
{
    uint16_t definitionSlot;
    VariableValue pos;

    if (!script_runtimeDeveloperScriptFlag) {
        return;
    }

    definitionSlot = GetVariable(posId, SCRIPT_FUNCTION_DEFINITION_CHILD);
    GetVariableValue(definitionSlot, &pos);
    if (pos.type != SCRIPT_VAR_UNDEFINED) {
        CompileError(sourcePos.sourcePosValue, "function already defined");
        return;
    }

    pos.payload = 0;
    pos.type = SCRIPT_VAR_INT;
    SetNewVariableValue(definitionSlot, &pos);
}

/* Source: CoDUOMP.exe 0x0047c610..0x0047c653.
 * Same-module Mac symbol SetThreadPosition(unsigned short, sval_u). */
void SetThreadPosition(uint16_t posId, sval_u sourcePos)
{
    GetVariableValueAddress(FindVariable(posId, SCRIPT_FUNCTION_DEFINITION_CHILD))->payload = (uintptr_t)TempMalloc(0);
}

/* Source: CoDUOMP.exe 0x0047c660..0x0047c6b3.
 * Same-module Mac symbol SetDeveloperThreadPosition(unsigned short, sval_u). */
void SetDeveloperThreadPosition(uint16_t posId, sval_u sourcePos)
{
    GetVariableValueAddress(FindVariable(posId, SCRIPT_FUNCTION_DEFINITION_CHILD))->payload = (uintptr_t)(TempMalloc(0) + (script_codeTransferEnd - script_codeTransferBase));
}

/* Source: CoDUOMP.exe 0x0047c6c0..0x0047c6fa.
 * Same-module Mac symbol EmitCallExpression(sval_u, bool). Retail keeps this
 * body out of line: EmitPrimitiveExpression tail-jumps to it (0x0047c97b). */
void EmitCallExpression(sval_u expr, bool bStatement)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_FUNCTION_CALL_VALUE:
        EmitCall(expr.node[1], expr.node[2], bStatement);
        break;
    case SCR_AST_KIND_METHOD_CALL_VALUE:
        EmitMethod(expr.node[1], expr.node[2], expr.node[3], expr.node[4], bStatement);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047c700..0x0047c73c.
 * Same-module Mac symbol EmitCallExpressionRef(sval_u). */
void EmitCallExpressionRef(sval_u expr)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_FUNCTION_CALL_VALUE:
        EmitCallRef(expr.node[1], expr.node[2], expr.node[3]);
        break;
    case SCR_AST_KIND_METHOD_CALL_VALUE:
        EmitMethodRef(expr.node[1], expr.node[2], expr.node[3], expr.node[4]);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047c740..0x0047c797.
 * Same-module Mac symbol EmitCallExpressionFieldObject(sval_u). */
void EmitCallExpressionFieldObject(sval_u expr)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_FUNCTION_CALL_VALUE:
        EmitCall(expr.node[1], expr.node[2], false);
        EmitCastFieldObject(expr.node[3].sourcePosValue);
        break;
    case SCR_AST_KIND_METHOD_CALL_VALUE:
        EmitMethod(expr.node[1], expr.node[2], expr.node[3], expr.node[4], false);
        EmitCastFieldObject(expr.node[5].sourcePosValue);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047c7a0..0x0047c7fb.
 * Same-module Mac symbol EmitPrimitiveExpressionList(sval_u, sval_u). */
void EmitPrimitiveExpressionList(sval_u exprlist, sval_u sourcePos)
{
    /* The only list walk retail inlines (0x0047c7a6..0x0047c7c3), written
     * here as the EmitExpressionList loop; a counted for loop would make the
     * VECTOR_FROM_LIST EmitOpcode call inline, which retail calls. */
    sval_u *node;
    int expr_count;

    expr_count = 0;
    node = exprlist.node->node;
    while (node) {
        EmitExpression(node->node[0]);
        ++expr_count;
        node = node[1].node;
    }

    switch (expr_count) {
    case 1:
        break;
    case 3:
        EmitOpcode(SCRIPT_OPCODE_VECTOR_FROM_LIST, -2, 0);
        AddExpressionListOpcodePos(exprlist);
        break;
    default:
        CompileError(sourcePos.sourcePosValue, "expression list must have 1 or 3 parameters");
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047c800..0x0047c889.
 * Same-module Mac symbol EmitArrayExpressionListRef(sval_u, sval_u). */
void EmitArrayExpressionListRef(sval_u exprlist, sval_u sourcePos)
{
    sval_u *node;

    node = GetSingleParameter(exprlist);
    if (node) {
        EmitArrayPrimitiveExpressionRef(node->node[0], node->node[1]);
        return;
    }

    if (EmitExpressionList(exprlist) == 3) {
        EmitOpcode(SCRIPT_OPCODE_VECTOR_FROM_LIST, -2, 0);
        AddExpressionListOpcodePos(exprlist);
        EmitOpcode(SCRIPT_OPCODE_STORE_TEMP, -1, 0);
        return;
    }

    CompileError(sourcePos.sourcePosValue, "not an array, string, or vector");
}

/* Source: CoDUOMP.exe 0x0047c890..0x0047c8f0.
 * Same-module Mac symbol EmitExpressionListFieldObject(sval_u, sval_u). */
void EmitExpressionListFieldObject(sval_u exprlist, sval_u sourcePos)
{
    sval_u *node;

    node = GetSingleParameter(exprlist);
    if (node) {
        EmitPrimitiveExpressionFieldObject(node->node[0], node->node[1]);
        return;
    }

    CompileError(sourcePos.sourcePosValue, "not an object");
    EmitExpressionList(exprlist);
}

/* Source: CoDUOMP.exe 0x0047c8f0..0x0047ca00.
 * Same-module Mac symbol EmitPrimitiveExpression(sval_u). */
void EmitPrimitiveExpression(sval_u expr)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_EXPRESSION_LIST:
        EmitPrimitiveExpressionList(expr.node[1], expr.node[2]);
        break;
    case SCR_AST_KIND_INTEGER_LITERAL:
        EmitGetInteger(expr.node[1].intValue);
        break;
    case SCR_AST_KIND_FLOAT_LITERAL:
        EmitGetFloat(expr.node[1].floatValue);
        break;
    case SCR_AST_KIND_NEGATED_INTEGER_LITERAL:
        EmitGetInteger(-expr.node[1].intValue);
        break;
    case SCR_AST_KIND_NEGATED_FLOAT_LITERAL:
        EmitGetFloat(-expr.node[1].floatValue);
        break;
    case SCR_AST_KIND_STRING:
        EmitGetString(expr.node[1].stringValue);
        break;
    case SCR_AST_KIND_ISTRING:
        EmitGetIString(expr.node[1].stringValue);
        break;
    case SCR_AST_KIND_CALL_VALUE:
        EmitCallExpression(expr.node[1], false);
        break;
    case SCR_AST_KIND_REFERENCE_EXPRESSION:
        EmitVariableExpression(expr.node[1]);
        break;
    case SCR_AST_KIND_UNDEFINED:
        EmitGetUndefined();
        break;
    case SCR_AST_KIND_SELF:
        EmitSelf();
        break;
    case SCR_AST_KIND_LEVEL:
        EmitLevel();
        break;
    case SCR_AST_KIND_ANIM:
        EmitAnim();
        break;
    case SCR_AST_KIND_GAME:
        EmitGame();
        break;
    case SCR_AST_KIND_SIZE:
        EmitSize(expr.node[1], expr.node[2]);
        break;
    case SCR_AST_KIND_SCRIPT_FUNCTION_NAME:
        EmitGetFunction(expr.node[1], expr.node[2]);
        break;
    case SCR_AST_KIND_EMPTY_ARRAY:
        EmitEmptyArray();
        break;
    case SCR_AST_KIND_ANIMATION:
        EmitAnimation(expr.node[1], expr.node[2]);
        break;
    case SCR_AST_KIND_FALSE:
        EmitFalse();
        break;
    case SCR_AST_KIND_TRUE:
        EmitTrue();
        break;
    case SCR_AST_KIND_ANIMTREE:
        EmitAnimTree(expr.node[1].sourcePosValue);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047caa0..0x0047cb90.
 * Same-module Mac symbol EmitBoolOrExpression(sval_u, sval_u, sval_u, sval_u). */
void EmitBoolOrExpression(sval_u expr1, sval_u expr1sourcePos, sval_u expr2, sval_u expr2sourcePos)
{
    char *pos;
    char *nextPos;

    EmitExpression(expr1);
    EmitOpcode(SCRIPT_OPCODE_BOOL_OR, -1, 0);
    AddOpcodePos(expr1sourcePos.sourcePosValue);
    EmitInteger(0);
    pos = (char *)script_codeEmitPos;
    EmitExpression(expr2);
    EmitCastBool(expr2sourcePos.sourcePosValue);
    nextPos = (char *)TempMalloc(0);
    *(int *)pos = nextPos - pos - 4;
}

/* Source: CoDUOMP.exe 0x0047cb90..0x0047cc80.
 * Same-module Mac symbol EmitBoolAndExpression(sval_u, sval_u, sval_u, sval_u). */
void EmitBoolAndExpression(sval_u expr1, sval_u expr1sourcePos, sval_u expr2, sval_u expr2sourcePos)
{
    char *pos;
    char *nextPos;

    EmitExpression(expr1);
    EmitOpcode(SCRIPT_OPCODE_BOOL_AND, -1, 0);
    AddOpcodePos(expr1sourcePos.sourcePosValue);
    EmitInteger(0);
    pos = (char *)script_codeEmitPos;
    EmitExpression(expr2);
    EmitCastBool(expr2sourcePos.sourcePosValue);
    nextPos = (char *)TempMalloc(0);
    *(int *)pos = nextPos - pos - 4;
}

/* Source: CoDUOMP.exe 0x0047cc80..0x0047cd1d.
 * Same-module Mac symbol
 * EmitBinaryOperatorExpression(sval_u, sval_u, sval_u, sval_u). */
void EmitBinaryOperatorExpression(sval_u expr1, sval_u expr2, sval_u opcode, sval_u sourcePos)
{
    EmitExpression(expr1);
    EmitExpression(expr2);
    EmitOpcode(opcode.type, -1, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047cd20..0x0047cdd9.
 * Same-module Mac symbol
 * EmitBinaryEqualsOperatorExpression(sval_u, sval_u, sval_u, sval_u). */
void EmitBinaryEqualsOperatorExpression(sval_u lhs, sval_u rhs, sval_u opcode, sval_u sourcePos)
{
    script_codeAddStringRefs = qtrue;
    EmitVariableExpression(lhs);
    script_codeAddStringRefs = qfalse;
    EmitExpression(rhs);
    EmitOpcode(opcode.type, -1, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitVariableExpressionRef(lhs);
    EmitSetVariableField(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047cde0..0x0047ceee.
 * Same-module Mac symbol EmitExpression(sval_u). */
void EmitExpression(sval_u expr)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_PRIMITIVE_EXPRESSION:
        EmitPrimitiveExpression(expr.node[1]);
        break;
    case SCR_AST_KIND_BOOL_OR:
        EmitBoolOrExpression(expr.node[1], expr.node[2], expr.node[3], expr.node[4]);
        break;
    case SCR_AST_KIND_BOOL_AND:
        EmitBoolAndExpression(expr.node[1], expr.node[2], expr.node[3], expr.node[4]);
        break;
    case SCR_AST_KIND_BINARY_OPERATOR:
        EmitBinaryOperatorExpression(expr.node[1], expr.node[2], expr.node[3], expr.node[4]);
        break;
    case SCR_AST_KIND_CAST_BOOL:
        EmitExpression(expr.node[1]);
        EmitCastBool(expr.node[2].sourcePosValue);
        break;
    case SCR_AST_KIND_CAST_INT:
        EmitExpression(expr.node[1]);
        EmitCastInt(expr.node[2].sourcePosValue);
        break;
    case SCR_AST_KIND_CAST_FLOAT:
        EmitExpression(expr.node[1]);
        EmitCastFloat(expr.node[2].sourcePosValue);
        break;
    case SCR_AST_KIND_CAST_STRING:
        EmitExpression(expr.node[1]);
        EmitCastString(expr.node[2].sourcePosValue);
        break;
    case SCR_AST_KIND_BOOL_NOT:
        EmitExpression(expr.node[1]);
        EmitBoolNot(expr.node[2].sourcePosValue);
        break;
    case SCR_AST_KIND_BOOL_COMPLEMENT:
        EmitExpression(expr.node[1]);
        EmitBoolComplement(expr.node[2].sourcePosValue);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047cf50..0x0047cfae.
 * Same-module Mac symbol EmitVariableExpressionRef(sval_u). */
void EmitVariableExpressionRef(sval_u expr)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_OBJECT_STRING_REF:
        EmitFieldVariableRef(expr.node[1], expr.node[2], expr.node[3]);
        break;
    case SCR_AST_KIND_OBJECT_INDEX_OBJECT_REF:
        EmitArrayVariableRef(expr.node[1], expr.node[2], expr.node[3], expr.node[4]);
        break;
    case SCR_AST_KIND_STRING_REF:
        EmitLocalVariableRef(expr.node[1]);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047cfb0..0x0047d01c.
 * Same-module Mac symbol EmitArrayExpressionRef(sval_u, sval_u). */
void EmitArrayExpressionRef(sval_u expr, sval_u sourcePos)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_EXPRESSION_LIST:
        EmitArrayExpressionListRef(expr.node[1], sourcePos);
        break;
    case SCR_AST_KIND_CALL_VALUE:
        EmitCallExpressionRef(expr.node[1]);
        break;
    case SCR_AST_KIND_REFERENCE_EXPRESSION:
        EmitVariableExpressionRef(expr.node[1]);
        break;
    case SCR_AST_KIND_ANIM:
        EmitAnimObject();
        break;
    default:
        CompileError(sourcePos.sourcePosValue, "not an array, string, or vector");
        EmitPrimitiveExpression(expr);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047d050..0x0047d086.
 * Same-module Mac symbol EmitArrayPrimitiveExpressionRef(sval_u, sval_u). */
void EmitArrayPrimitiveExpressionRef(sval_u expr, sval_u sourcePos)
{
    if (expr.node[0].type != SCR_AST_KIND_PRIMITIVE_EXPRESSION) {
        CompileError(sourcePos.sourcePosValue, "not an array, string, or vector");
        EmitExpression(expr);
        return;
    }

    EmitArrayExpressionRef(expr.node[1], expr.node[2]);
}

/* Source: CoDUOMP.exe 0x0047d090..0x0047d111.
 * Same-module Mac symbol EmitExpressionFieldObject(sval_u, sval_u). */
void EmitExpressionFieldObject(sval_u expr, sval_u sourcePos)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_EXPRESSION_LIST:
        EmitExpressionListFieldObject(expr.node[1], sourcePos);
        break;
    case SCR_AST_KIND_CALL_VALUE:
        EmitCallExpressionFieldObject(expr.node[1]);
        break;
    case SCR_AST_KIND_REFERENCE_EXPRESSION:
        EmitVariableExpression(expr.node[1]);
        EmitCastFieldObject(expr.node[2].sourcePosValue);
        break;
    case SCR_AST_KIND_SELF:
        EmitSelfObject();
        break;
    case SCR_AST_KIND_LEVEL:
        EmitLevelObject();
        break;
    case SCR_AST_KIND_GAME:
        EmitGameRef();
        break;
    default:
        CompileError(sourcePos.sourcePosValue, "not an object");
        EmitPrimitiveExpression(expr);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047d150..0x0047d186.
 * Same-module Mac symbol EmitPrimitiveExpressionFieldObject(sval_u, sval_u). */
void EmitPrimitiveExpressionFieldObject(sval_u expr, sval_u sourcePos)
{
    if (expr.node[0].type != SCR_AST_KIND_PRIMITIVE_EXPRESSION) {
        CompileError(sourcePos.sourcePosValue, "not an object");
        EmitExpression(expr);
        return;
    }

    EmitExpressionFieldObject(expr.node[1], expr.node[2]);
}

/* Source: CoDUOMP.exe 0x0047d190..0x0047d1c9.
 * Same-module Mac symbol ConnectBreakStatements(). */
void ConnectBreakStatements(void)
{
    script_code_offset_patch_t *breakStatement;
    char *codePos;

    codePos = (char *)TempMalloc(0);
    for (breakStatement = script_breakPatchList; breakStatement; breakStatement = breakStatement->next) {
        *(int *)breakStatement->patch = codePos - breakStatement->patch;
    }
}

/* Source: CoDUOMP.exe 0x0047d1d0..0x0047d212.
 * Same-module Mac symbol ConnectContinueStatements(). */
void ConnectContinueStatements(void)
{
    script_code_offset_patch_t *continueStatement;
    char *codePos;

    EmitNOP();
    codePos = (char *)TempMalloc(0);
    for (continueStatement = script_continuePatchList; continueStatement; continueStatement = continueStatement->next) {
        *(int *)continueStatement->patch = codePos - continueStatement->patch;
    }
}

/* Source: CoDUOMP.exe 0x0047d220..0x0047d22f.
 * Same-module Mac symbol IsUndefinedPrimitiveExpression(sval_u). An int
 * result (xor eax,eax; cmp edx,0x1b; sete al): IsUndefinedExpression's
 * inlined copy 0x0047d23a sets AL straight from the compare, as a C++ bool
 * built from an int-returning helper does. */
qboolean IsUndefinedPrimitiveExpression(sval_u expr)
{
    return expr.node[0].type == SCR_AST_KIND_UNDEFINED;
}

/* Source: CoDUOMP.exe 0x0047d230..0x0047d246.
 * Same-module Mac symbol IsUndefinedExpression(sval_u); retail returns the
 * result in AL. The nested test sets AL straight from the inner compare
 * (cmp [eax],0x1b; sete al), where returning the inlined helper's value
 * widens it through ECX first. */
unsigned char IsUndefinedExpression(sval_u expr)
{
    if (expr.node[0].type == SCR_AST_KIND_PRIMITIVE_EXPRESSION) {
        if (expr.node[1].node[0].type == SCR_AST_KIND_UNDEFINED) {
            return 1;
        }
        return 0;
    }

    return 0;
}

/* Source: CoDUOMP.exe 0x0047d250..0x0047d2b2.
 * Same-module Mac symbol EmitClearVariableExpression(sval_u). */
void EmitClearVariableExpression(sval_u expr)
{
    switch (expr.node[0].type) {
    case SCR_AST_KIND_OBJECT_STRING_REF:
        EmitClearFieldVariable(expr.node[1], expr.node[2], expr.node[3], expr.node[4]);
        break;
    case SCR_AST_KIND_OBJECT_INDEX_OBJECT_REF:
        EmitClearArrayVariable(expr.node[1], expr.node[2], expr.node[3], expr.node[4]);
        break;
    case SCR_AST_KIND_STRING_REF:
        EmitClearLocalVariable(expr.node[1]);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047d2c0..0x0047d302.
 * Same-module Mac symbol EmitAssignmentStatement(sval_u, sval_u, sval_u).
 * Retail materializes the undefined test as a byte and retests it
 * (0x0047d2cf sete al; test al,al): the primitive test's value merges with
 * the non-primitive zero before the branch. Calling IsUndefinedExpression,
 * whose standalone body 0x0047d230 folds its compares, folds the inlined test
 * into the branches instead. */
void EmitAssignmentStatement(sval_u lhs, sval_u rhs, sval_u sourcePos)
{
    unsigned char undefined;

    undefined = 0;
    if (rhs.node[0].type == SCR_AST_KIND_PRIMITIVE_EXPRESSION) {
        undefined = IsUndefinedPrimitiveExpression(rhs.node[1]);
    }
    if (undefined) {
        EmitClearVariableExpression(lhs);
        return;
    }

    EmitExpression(rhs);
    EmitVariableExpressionRef(lhs);
    EmitSetVariableField(sourcePos.sourcePosValue);
}
#endif
