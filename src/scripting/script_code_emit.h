#ifndef SHARED_SCRIPT_CODE_EMIT_H
#define SHARED_SCRIPT_CODE_EMIT_H

#include "script_compile_types.h"
#include "qcommon/script_runtime_types.h"
#include "qcommon/script_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int32_t script_codegenState;
extern int32_t script_codeDepth;
extern int32_t script_codeMaxStackDepth;
extern int32_t script_codeMaxLocalDepth;
extern uint8_t *script_codeEmitPos;
/* Script compilation and animation-tree loading share this accumulator. */
extern uint32_t script_codeChecksum;
extern script_code_string_fixup_t *script_codeStringFixups;

/*
 * Original compiler-state bytes.  CoDUOMP.exe accesses 0x009d65ce and
 * 0x009d65cf exclusively with byte loads/stores; coduo_lnxded retains the
 * same one-byte objects.  Earlier client declarations as qboolean were a
 * reconstruction transcription error.
 */
extern uint8_t script_codeNeedsDeferredCheck;
extern uint8_t script_codeAddStringRefs;

void CompileRemoveRefToString(uint16_t string);
void CompileTransferRefToString(uint16_t string, uint8_t usage);
void EmitCanonicalString(uint16_t string);
void EmitOpcode(uint8_t opcode, int32_t stackDelta,
                int32_t localDepthMode);
void EmitNOP(void);
void EmitInteger(int32_t value);
void EmitShort(int16_t value);
void EmitByte(uint8_t value);
void EmitFloat(float value);
void EmitString(uint16_t value);
void EmitBlankPos(void);
void EmitCodepos(uint32_t i386CodePos);
void EmitBuiltinFunction(script_function_callback_t function);
void EmitBuiltinMethod(script_method_callback_t method);


void EmitGetUndefined(void);
void EmitGetInteger(int32_t value);
void EmitGetFloat(float value);
void EmitFalse(void);
void EmitTrue(void);
void EmitAnimTree(uint32_t sourcePos);
void EmitGetString(uint16_t string);
void EmitGetIString(uint16_t string);
void EmitSafeSetWaittillVariableField(sval_u expr, sval_u sourcePos);
void EmitSafeSetVariableField(sval_u expr, sval_u sourcePos);
void EmitSetVariableField(uint32_t sourcePos);

void EmitCastBool(uint32_t sourcePos);
void EmitCastInt(uint32_t sourcePos);
void EmitCastFloat(uint32_t sourcePos);
void EmitCastString(uint32_t sourcePos);
void EmitBoolNot(uint32_t sourcePos);
void EmitBoolComplement(uint32_t sourcePos);
void EmitSelf(void);
void EmitLevel(void);
void EmitAnim(void);
void EmitGame(void);
void EmitSelfObject(void);
void EmitLevelObject(void);
void EmitGameRef(void);
void EmitAnimObject(void);
void EmitLocalVariable(sval_u expr);
void EmitLocalVariableRef(sval_u expr);
void EmitClearLocalVariable(sval_u expr);
void EmitEvalArray(uint32_t firstSourcePos, uint32_t secondSourcePos);
void EmitEvalArrayRef(uint32_t firstSourcePos,
                      uint32_t secondSourcePos);
void EmitClearArray(uint32_t firstSourcePos,
                    uint32_t secondSourcePos);
void EmitEmptyArray(void);
void EmitAnimation(sval_u anim, sval_u sourcePos);
void EmitFieldVariable(sval_u expr, sval_u field, sval_u sourcePos);
void EmitFieldVariableRef(sval_u expr, sval_u field, sval_u sourcePos);
void EmitClearFieldVariable(sval_u expr, sval_u field, sval_u sourcePos, sval_u rhsSourcePos);
void EmitCallRef(sval_u func_name, sval_u params, sval_u sourcePos);
void EmitMethodRef(sval_u expr, sval_u func_name, sval_u params, sval_u methodSourcePos);
void EmitDecTop(void);
void EmitCastFieldObject(uint32_t sourcePos);

#ifdef __cplusplus
}
#endif

#endif
