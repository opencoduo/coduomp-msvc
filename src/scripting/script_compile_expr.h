#ifndef SHARED_SCRIPT_COMPILE_EXPR_H
#define SHARED_SCRIPT_COMPILE_EXPR_H

#include "script_compile_types.h"
#include "qcommon/q_shared_types.h"

#include <stdint.h>

void EmitGetFunction(sval_u func, sval_u sourcePos);
void EmitArrayVariable(sval_u expr, sval_u index, sval_u sourcePos, sval_u indexSourcePos);
void EmitArrayVariableRef(sval_u expr, sval_u index, sval_u sourcePos, sval_u indexSourcePos);
void EmitClearArrayVariable(sval_u expr, sval_u index, sval_u sourcePos, sval_u indexSourcePos);
void EmitVariableExpression(sval_u expr);
int EmitExpressionList(sval_u exprlist);
sval_u *GetSingleParameter(sval_u exprlist);
void AddExpressionListOpcodePos(sval_u exprlist);
uint16_t AddFilePrecache(uint16_t filename, uint32_t sourcePos);
void EmitFunction(sval_u func, sval_u sourcePos);
/* bMethod/bStatement are `bool` in the Mac __F names; the C units that include this header
 * (scr_parsetree, scr_tempmemory, scr_yacc) never call these emitters. */
#ifdef __cplusplus
void EmitPostScriptFunction(sval_u func, int param_count, bool bMethod, sval_u nameSourcePos);
void EmitPostScriptFunctionPointer(sval_u expr, int param_count, bool bMethod, sval_u nameSourcePos, sval_u sourcePos);
void EmitPostScriptThread(sval_u func, int param_count, bool bMethod, sval_u sourcePos);
void EmitPostScriptThreadPointer(sval_u expr, int param_count, bool bMethod, sval_u sourcePos);
void EmitPostScriptFunctionCall(sval_u func_name, int param_count, bool bMethod, sval_u nameSourcePos);
void EmitPostScriptThreadCall(sval_u func_name, int param_count, bool bMethod, sval_u sourcePos, sval_u nameSourcePos);
#endif
void EmitPreFunctionCall(sval_u func_name);
#ifdef __cplusplus
void EmitPostFunctionCall(sval_u func_name, int param_count, bool bMethod);
#endif
uint16_t GetBuiltin(sval_u func_name);
#ifdef __cplusplus
void EmitCall(sval_u func_name, sval_u params, bool bStatement);
void EmitMethod(sval_u expr, sval_u func_name, sval_u params, sval_u methodSourcePos, bool bStatement);
#endif
void AdjustFunctionAddresses(void);
void SpecifyThreadPosition(uint16_t posId, sval_u sourcePos);
void SpecifyDeveloperThreadPosition(uint16_t posId, sval_u sourcePos);
void SetThreadPosition(uint16_t posId, sval_u sourcePos);
void SetDeveloperThreadPosition(uint16_t posId, sval_u sourcePos);
void EmitSize(sval_u expr, sval_u sourcePos);
#ifdef __cplusplus
void EmitCallExpression(sval_u expr, bool bStatement);
#endif
void EmitCallExpressionRef(sval_u expr);
void EmitCallExpressionFieldObject(sval_u expr);
void EmitArrayExpressionListRef(sval_u exprlist, sval_u sourcePos);
void EmitExpressionListFieldObject(sval_u exprlist, sval_u sourcePos);
void EmitPrimitiveExpressionList(sval_u exprlist, sval_u sourcePos);
void EmitPrimitiveExpression(sval_u expr);
void EmitBoolOrExpression(sval_u expr1, sval_u expr1sourcePos, sval_u expr2, sval_u expr2sourcePos);
void EmitBoolAndExpression(sval_u expr1, sval_u expr1sourcePos, sval_u expr2, sval_u expr2sourcePos);
void EmitBinaryOperatorExpression(sval_u expr1, sval_u expr2, sval_u opcode, sval_u sourcePos);
void EmitBinaryEqualsOperatorExpression(sval_u lhs, sval_u rhs, sval_u opcode, sval_u sourcePos);
void EmitExpression(sval_u expr);
void EmitVariableExpressionRef(sval_u expr);
void EmitArrayExpressionRef(sval_u expr, sval_u sourcePos);
void EmitExpressionFieldObject(sval_u expr, sval_u sourcePos);
void EmitArrayPrimitiveExpressionRef(sval_u expr, sval_u sourcePos);
void EmitPrimitiveExpressionFieldObject(sval_u expr, sval_u sourcePos);
void ConnectBreakStatements(void);
void ConnectContinueStatements(void);
void EmitClearVariableExpression(sval_u expr);
qboolean IsUndefinedPrimitiveExpression(sval_u expr);
unsigned char IsUndefinedExpression(sval_u expr);
void EmitAssignmentStatement(sval_u lhs, sval_u rhs, sval_u sourcePos);

#endif
