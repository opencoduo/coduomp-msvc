#ifndef SCRIPT_CODE_EMIT_C_DECLS
#define SCRIPT_CODE_EMIT_C_DECLS
#include "script_runtime_host.h"

#include "script_code_emit.h"
#include "script_compile_developer.h"
#include "script_source_positions.h"
#include "script_string.h"

#include <string.h>

#ifndef SCRIPT_CODEGEN_MODE_INTERN_STRINGS
#define SCRIPT_CODEGEN_MODE_INTERN_STRINGS 0
#endif
#ifndef SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS
#define SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS 1
#endif
#ifndef SCRIPT_CODEGEN_MODE_RELEASE_STRINGS
#define SCRIPT_CODEGEN_MODE_RELEASE_STRINGS 2
#endif
#ifndef SCRIPT_STRING_USAGE_RUNTIME
#define SCRIPT_STRING_USAGE_RUNTIME 1
#endif
#ifndef SCRIPT_OPCODE_STORE_TEMP
#define SCRIPT_OPCODE_STORE_TEMP 0x1b
#endif
enum {
    SCRIPT_CODE_OPCODE_HASH_MULTIPLIER = 31,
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
    SCRIPT_OPCODE_SET_LOCAL = 0x1c,
    SCRIPT_OPCODE_SET_LOCAL_AND_CLEAR = 0x1d,
    SCRIPT_OPCODE_STORE_REF = 0x20,
    SCRIPT_OPCODE_DROP_TOP = 0x2d,
    SCRIPT_OPCODE_CAST_OBJECT = 0x2e,
    SCRIPT_OPCODE_CAST_BOOL = 0x2f,
    SCRIPT_OPCODE_CAST_INT = 0x30,
    SCRIPT_OPCODE_CAST_FLOAT = 0x31,
    SCRIPT_OPCODE_CAST_STRING = 0x32,
    SCRIPT_OPCODE_BOOL_NOT = 0x33,
    SCRIPT_OPCODE_BIT_NOT = 0x34,
    SCRIPT_OPCODE_NOP = 0x56
};

/* Retail region 1 of scr_compiler (a C++ unit: external definitions, not COMMON), 0x009d65ce..0x009d65f3 in c1-key
 * order: two flag bytes, then nine dwords. No source names are known (the later scrCompileGlob/scrCompilePub members
 * do not fit the key order); script_codeAddStringRefs, script_codeTransferEnd, script_codegenState, script_codeDepth,
 * script_precacheScriptList, script_codeEmitPos and script_codeTransferBase are recovery names chosen for key order. */
uint8_t script_codeNeedsDeferredCheck;
uint8_t script_codeAddStringRefs;
int32_t script_codeMaxLocalDepth;
uint8_t *script_codeTransferEnd;
int32_t script_codegenState;
uint16_t script_currentFunctionRoot;
int32_t script_codeDepth;
scr_script_load_record_t *script_precacheScriptList;
int32_t script_codeMaxStackDepth;
uint8_t *script_codeEmitPos;
uint8_t *script_codeTransferBase;

/* Retail region 2 of scr_compiler (explicit zero, declaration order), 0x0389fdf0..0x0389fe17. */
uint8_t *script_developerOpBuffer = 0;
int32_t script_developerOpcodePatchCapacity = 0;
uint8_t **script_developerOpcodePatchTable = 0;
script_code_string_fixup_t *script_codeStringFixups = 0;
uint8_t script_breakAllowed = 0;
uint8_t script_breakAllowedInDeveloperBlock = 0;
script_code_offset_patch_t *script_breakPatchList = 0;
uint8_t script_continueAllowed = 0;
uint8_t script_continueAllowedInDeveloperBlock = 0;
script_code_offset_patch_t *script_continuePatchList = 0;
uint8_t script_caseAllowed = 0;
uint8_t script_caseAllowedInDeveloperBlock = 0;
script_switch_case_record_t *script_caseRecordList = 0;
#endif /* SCRIPT_CODE_EMIT_C_DECLS */

#if !defined(SCRIPT_CODE_EMIT_C_PIECE) || SCRIPT_CODE_EMIT_C_PIECE == 1
/* The authoritative emitter clusters agree on opcode values, stack deltas,
 * allocation widths, string ownership, source-position calls, and call order:
 * CoDUOMP.exe 0x00479ac0..0x0047b464 and coduo_lnxded
 * 0x0809d2f8..0x0809dee1.  The three Linux field emitters at
 * 0x0809dd26, 0x0809dd74, and 0x0809ddb6 call the inner object dispatcher at
 * 0x0809fa00, matching the Windows/Mac EmitExpressionFieldObject identity;
 * the former Linux recovery had exchanged that name with its primitive-node
 * wrapper. */

/* Function identities below follow the same-module Mac traceback symbols
 * where available. */

/* Source: CoDUOMP.exe 0x00479ac0..0x00479b07. */
void CompileRemoveRefToString(uint16_t string)
{
    if (script_codeAddStringRefs == qfalse) {
        SL_RemoveRefToString(string);
    }
}

/* Source: CoDUOMP.exe 0x00479b10..0x00479bc7. */
void EmitCanonicalString(uint16_t value)
{
    script_code_string_fixup_t *fixup;

    script_codeEmitPos = TempMalloc(sizeof(uint16_t));
    if (script_codegenState == SCRIPT_CODEGEN_MODE_RELEASE_STRINGS) {
        CompileRemoveRefToString(value);
        return;
    }

    if (script_codeAddStringRefs) {
        SL_AddRefToString(value);
    }

    if (script_codegenState == SCRIPT_CODEGEN_MODE_INTERN_STRINGS) {
        *(uint16_t *)script_codeEmitPos = SL_TransferToCanonicalString(value);
        return;
    }

    *(uint16_t *)script_codeEmitPos = value;
    fixup = (script_code_string_fixup_t *)Z_MallocInternal(sizeof(*fixup));
    fixup->codePos = (char *)script_codeEmitPos + (script_codeTransferEnd - script_codeTransferBase);
    *(uint16_t *)fixup->codePos = 0;
    fixup->next = script_codeStringFixups;
    script_codeStringFixups = fixup;
}

/* Source: CoDUOMP.exe 0x00479bd0..0x00479c0f. */
void CompileTransferRefToString(uint16_t string, uint8_t usage)
{
    if (script_codegenState == SCRIPT_CODEGEN_MODE_RELEASE_STRINGS) {
        CompileRemoveRefToString(string);
        return;
    }

    if (script_codeAddStringRefs != qfalse) {
        SL_AddRefToString(string);
    }

    SL_TransferRefToString(string, usage);
}

/* Source: CoDUOMP.exe 0x00479c10..0x00479caa. */
void EmitOpcode(uint8_t opcode, int32_t stackDelta,
                int32_t localDepthMode)
{
    if (script_codeNeedsDeferredCheck != qfalse &&
        script_codegenState == SCRIPT_CODEGEN_MODE_INTERN_STRINGS) {
        script_codeNeedsDeferredCheck = qfalse;
        Scr_TransferStatementListToDeveloperBuffer();
    }

    script_codeDepth += stackDelta;
    if (script_codeMaxStackDepth < script_codeDepth) {
        script_codeMaxStackDepth = script_codeDepth;
    }

    if (localDepthMode != 0 &&
        script_codeMaxLocalDepth < script_codeDepth) {
        script_codeMaxLocalDepth = script_codeDepth;
        if (localDepthMode == 3) {
            script_codeMaxLocalDepth = script_codeDepth + 1;
        }
    }

    script_codeEmitPos = TempMalloc(sizeof(opcode));
    script_codeLastOpcodePos = script_codeEmitPos;
    *script_codeEmitPos = opcode;
    script_codeChecksum =
        script_codeChecksum * SCRIPT_CODE_OPCODE_HASH_MULTIPLIER + opcode;
}

/* Source: CoDUOMP.exe 0x00479cb0..0x00479d18. */
void EmitNOP(void)
{
    EmitOpcode(SCRIPT_OPCODE_NOP, 0, 0);
}

/* Source: CoDUOMP.exe 0x00479d20..0x00479d48.
 * The operand emitters store through the cursor directly. A memcpy from the
 * parameter's address survives inlining as an address-taken value, so LTCG
 * cannot pass it in a register: retail EmitGetString takes its string in DI
 * and the EmitPostScript* leaves take param_count in EDI. */
void EmitInteger(int32_t value)
{
    script_codeEmitPos = TempMalloc(sizeof(value));
    *(int32_t *)script_codeEmitPos = value;
}

/* Source: CoDUOMP.exe 0x00479d50..0x00479d7a. */
void EmitShort(int16_t value)
{
    script_codeEmitPos = TempMalloc(sizeof(value));
    *(int16_t *)script_codeEmitPos = value;
}

/* Source: CoDUOMP.exe 0x00479d80..0x00479da6. */
void EmitByte(uint8_t value)
{
    uint8_t *out = TempMalloc(sizeof(*out));
    script_codeEmitPos = out;
    *out = value;
}

/* Source: CoDUOMP.exe 0x00479db0..0x00479dd8.
 * Same-module Mac name/signature: EmitFloat(float). */
void EmitFloat(float value)
{
    script_codeEmitPos = TempMalloc(sizeof(value));
    *(float *)script_codeEmitPos = value;
}

/* Source: CoDUOMP.exe 0x00479de0..0x00479e0a. */
void EmitString(uint16_t value)
{
    script_codeEmitPos = TempMalloc(sizeof(value));
    *(uint16_t *)script_codeEmitPos = value;
}

/* Source: CoDUOMP.exe 0x00479e10..0x00479e38. */
void EmitBlankPos(void)
{
    const uint32_t value = 0;
    script_codeEmitPos = TempMalloc(sizeof(value));
    *(uint32_t *)script_codeEmitPos = value;
}

/* Source: CoDUOMP.exe 0x00479e40..0x00479e68.
 * Same-module Mac name: EmitCodepos. The fixed-dword carrier is the animation
 * reference encoded in the bytecode, not a native host pointer. */
void EmitCodepos(uint32_t value)
{
    script_codeEmitPos = TempMalloc(sizeof(value));
    *(uint32_t *)script_codeEmitPos = value;
}

/* Source: CoDUOMP.exe 0x00479e70..0x00479e98.
 * Name/signature: exact same-module Mac symbol EmitBuiltinFunction. The
 * original i386 callback is four bytes; native bytecode naturally carries the
 * host callback width consumed by ScriptInterpreter_ReadBuiltinFunction. */
void EmitBuiltinFunction(script_function_callback_t function)
{
    script_codeEmitPos = TempMalloc(sizeof(function));
    *(script_function_callback_t *)script_codeEmitPos = function;
}

/* Source: CoDUOMP.exe 0x00479ea0..0x00479ec8.
 * Name/signature: exact same-module Mac symbol EmitBuiltinMethod. The original
 * i386 callback is four bytes; native bytecode naturally carries the host
 * callback width consumed by ScriptInterpreter_ReadBuiltinMethod. */
void EmitBuiltinMethod(script_method_callback_t method)
{
    script_codeEmitPos = TempMalloc(sizeof(method));
    *(script_method_callback_t *)script_codeEmitPos = method;
}

/* Source: CoDUOMP.exe 0x00479ed0..0x00479f40. */
void EmitGetUndefined(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_UNDEFINED, 1, 0);
}

/* Source: CoDUOMP.exe 0x00479f40..0x00479fcf. */
void EmitGetInteger(int32_t value)
{
    EmitOpcode(SCRIPT_OPCODE_GET_INTEGER, 1, 0);
    EmitInteger(value);
}

/* Source: CoDUOMP.exe 0x00479fd0..0x0047a05f.
 * Same-module Mac name/signature: EmitGetFloat(float). */
void EmitGetFloat(float value)
{
    EmitOpcode(SCRIPT_OPCODE_GET_FLOAT, 1, 0);
    EmitFloat(value);
}

/* Source: CoDUOMP.exe 0x0047a060..0x0047a0ef. */
void EmitFalse(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_INTEGER, 1, 0);
    EmitInteger(0);
}

/* Source: CoDUOMP.exe 0x0047a0f0..0x0047a17f. */
void EmitTrue(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_INTEGER, 1, 0);
    EmitInteger(1);
}

/* Source: CoDUOMP.exe 0x0047a180..0x0047a1d6. */
void EmitAnimTree(uint32_t sourcePos)
{
    if (script_activeAnimTreeHandle == 0) {
        CompileError(sourcePos, "#using_animtree was not specified");
        return;
    }

    EmitOpcode(SCRIPT_OPCODE_GET_INTEGER, 1, 0);
    EmitInteger(script_activeAnimTreeHandle);
}

/* Source: CoDUOMP.exe 0x0047a1e0..0x0047a254. */
void EmitSetVariableField(uint32_t sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_STORE_REF, -1, 0);
    AddOpcodePos(sourcePos);
}

/* Source: CoDUOMP.exe 0x0047a260..0x0047a2e2. */
void EmitSafeSetVariableField(sval_u expr, sval_u sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_SET_LOCAL, 0, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitCanonicalString(expr.stringValue);
}

/* Source: CoDUOMP.exe 0x0047a2f0..0x0047a372. */
void EmitSafeSetWaittillVariableField(sval_u expr, sval_u sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_SET_LOCAL_AND_CLEAR, 0, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitCanonicalString(expr.stringValue);
}

/* Source: CoDUOMP.exe 0x0047a380..0x0047a44b. */
void EmitGetString(uint16_t string)
{
    EmitOpcode(SCRIPT_OPCODE_GET_STRING, 1, 0);
    EmitString(string);
    CompileTransferRefToString(string, SCRIPT_STRING_USAGE_RUNTIME);
}

/* Source: CoDUOMP.exe 0x0047a450..0x0047a51b. */
void EmitGetIString(uint16_t string)
{
    EmitOpcode(SCRIPT_OPCODE_GET_ISTRING, 1, 0);
    EmitString(string);
    CompileTransferRefToString(string, SCRIPT_STRING_USAGE_RUNTIME);
}

/* Source: CoDUOMP.exe 0x0047a520..0x0047a58c. */
void EmitCastBool(uint32_t sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_CAST_BOOL, 0, 0);
    AddOpcodePos(sourcePos);
}

/* Source: CoDUOMP.exe 0x0047a590..0x0047a5fc. */
void EmitCastInt(uint32_t sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_CAST_INT, 0, 0);
    AddOpcodePos(sourcePos);
}

/* Source: CoDUOMP.exe 0x0047a600..0x0047a66c. */
void EmitCastFloat(uint32_t sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_CAST_FLOAT, 0, 0);
    AddOpcodePos(sourcePos);
}

/* Source: CoDUOMP.exe 0x0047a670..0x0047a6dc. */
void EmitCastString(uint32_t sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_CAST_STRING, 0, 0);
    AddOpcodePos(sourcePos);
}

/* Source: CoDUOMP.exe 0x0047a6e0..0x0047a74c. */
void EmitBoolNot(uint32_t sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_BOOL_NOT, 0, 0);
    AddOpcodePos(sourcePos);
}

/* Source: CoDUOMP.exe 0x0047a750..0x0047a7bc. */
void EmitBoolComplement(uint32_t sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_BIT_NOT, 0, 0);
    AddOpcodePos(sourcePos);
}
#endif

#if !defined(SCRIPT_CODE_EMIT_C_PIECE) || SCRIPT_CODE_EMIT_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0047a850..0x0047a8c0. */
void EmitSelf(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_SELF, 1, 0);
}

/* Source: CoDUOMP.exe 0x0047a8c0..0x0047a930. */
void EmitLevel(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_LEVEL, 1, 0);
}

/* Source: CoDUOMP.exe 0x0047a930..0x0047a9a0. */
void EmitAnim(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_ANIM, 1, 0);
}

/* Source: CoDUOMP.exe 0x0047a9a0..0x0047aa10. */
void EmitGame(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_GAME, 1, 0);
}

/* Source: CoDUOMP.exe 0x0047aa10..0x0047aa78. */
void EmitSelfObject(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_SELF_OBJECT, 0, 0);
}

/* Source: CoDUOMP.exe 0x0047aa80..0x0047aae8. */
void EmitLevelObject(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_LEVEL_OBJECT, 0, 0);
}

/* Source: CoDUOMP.exe 0x0047aaf0..0x0047ab58. */
void EmitGameRef(void)
{
    EmitOpcode(SCRIPT_OPCODE_GET_GAME_OBJECT, 0, 0);
}

/* Source: CoDUOMP.exe 0x0047ab60..0x0047abdd. */
void EmitLocalVariable(sval_u expr)
{
    EmitOpcode(SCRIPT_OPCODE_GET_LOCAL, 1, 0);
    EmitCanonicalString(expr.stringValue);
}

/* Source: CoDUOMP.exe 0x0047abe0..0x0047ac55. */
void EmitLocalVariableRef(sval_u expr)
{
    EmitOpcode(SCRIPT_OPCODE_SET_LOCAL_REF, 0, 0);
    EmitCanonicalString(expr.stringValue);
}

/* Source: CoDUOMP.exe 0x0047ac60..0x0047acc8. */
void EmitAnimObject(void)
{
    EmitOpcode(SCRIPT_OPCODE_SET_ANIM_OBJECT, 0, 0);
}

/* Source: CoDUOMP.exe 0x0047acd0..0x0047ad45. */
void EmitClearLocalVariable(sval_u expr)
{
    EmitOpcode(SCRIPT_OPCODE_CLEAR_LOCAL, 0, 0);
    EmitCanonicalString(expr.stringValue);
}

/* Source: CoDUOMP.exe 0x0047ad50..0x0047add9. */
void EmitEvalArray(uint32_t firstSourcePos, uint32_t secondSourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_EVAL_INDEX, -1, 0);
    AddOpcodePos(secondSourcePos);
    AddOpcodePos(firstSourcePos);
}

/* Source: CoDUOMP.exe 0x0047ade0..0x0047ae69. */
void EmitEvalArrayRef(uint32_t firstSourcePos,
                      uint32_t secondSourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_SET_INDEXED_REF, -1, 0);
    AddOpcodePos(secondSourcePos);
    AddOpcodePos(firstSourcePos);
}

/* Source: CoDUOMP.exe 0x0047ae70..0x0047aef9. */
void EmitClearArray(uint32_t firstSourcePos,
                    uint32_t secondSourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_CLEAR_INDEXED, -1, 0);
    AddOpcodePos(secondSourcePos);
    AddOpcodePos(firstSourcePos);
}

/* Source: CoDUOMP.exe 0x0047af00..0x0047af70. */
void EmitEmptyArray(void)
{
    EmitOpcode(SCRIPT_OPCODE_NEW_ARRAY, 1, 0);
}

/* Source: CoDUOMP.exe 0x0047af70..0x0047b087. */
void EmitAnimation(sval_u anim, sval_u sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_GET_ANIMATION, 1, 0);
    EmitCodepos(UINT32_MAX);
    AddOpcodePos(sourcePos.sourcePosValue);
    Scr_EmitAnimation((char *)script_codeEmitPos, anim.stringValue, sourcePos.sourcePosValue);
    CompileRemoveRefToString(anim.stringValue);
}

/* Source: CoDUOMP.exe 0x0047b090..0x0047b12c. */
void EmitFieldVariable(sval_u expr, sval_u field, sval_u sourcePos)
{
    EmitExpressionFieldObject(expr, sourcePos);
    EmitOpcode(SCRIPT_OPCODE_GET_FIELD, 1, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitCanonicalString(field.stringValue);
}

/* Source: CoDUOMP.exe 0x0047b130..0x0047b1b9. */
void EmitFieldVariableRef(sval_u expr, sval_u field, sval_u sourcePos)
{
    EmitExpressionFieldObject(expr, sourcePos);
    EmitOpcode(SCRIPT_OPCODE_SET_FIELD_REF, 0, 0);
    EmitCanonicalString(field.stringValue);
}

/* Source: CoDUOMP.exe 0x0047b1c0..0x0047b256. */
void EmitClearFieldVariable(sval_u expr, sval_u field, sval_u sourcePos, sval_u rhsSourcePos)
{
    EmitExpressionFieldObject(expr, sourcePos);
    EmitOpcode(SCRIPT_OPCODE_CLEAR_FIELD, 0, 0);
    AddOpcodePos(rhsSourcePos.sourcePosValue);
    EmitCanonicalString(field.stringValue);
}

/* Source: CoDUOMP.exe 0x0047b260..0x0047b2e8. */
void EmitCallRef(sval_u func_name, sval_u params, sval_u sourcePos)
{
    /* The third parameter is part of the Mac signature; the Windows body
     * never reads it. */
    EmitCall(func_name, params, false);
    EmitOpcode(SCRIPT_OPCODE_STORE_TEMP, -1, 0);
}

/* Source: CoDUOMP.exe 0x0047b2f0..0x0047b380. */
void EmitMethodRef(sval_u expr, sval_u func_name, sval_u params, sval_u methodSourcePos)
{
    EmitMethod(expr, func_name, params, methodSourcePos, false);
    EmitOpcode(SCRIPT_OPCODE_STORE_TEMP, -1, 0);
}

/* Source: CoDUOMP.exe 0x0047b380..0x0047b3f0. */
void EmitDecTop(void)
{
    EmitOpcode(SCRIPT_OPCODE_DROP_TOP, -1, 0);
}

/* Source: CoDUOMP.exe 0x0047b3f0..0x0047b464. */
void EmitCastFieldObject(uint32_t sourcePos)
{
    EmitOpcode(SCRIPT_OPCODE_CAST_OBJECT, -1, 0);
    AddOpcodePos(sourcePos);
}
#endif
