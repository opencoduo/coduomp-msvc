#ifndef SHARED_SCRIPT_COMPILE_STATEMENTS_H
#define SHARED_SCRIPT_COMPILE_STATEMENTS_H

#include "script_compile_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern script_code_offset_patch_t *script_breakPatchList;
extern script_code_offset_patch_t *script_continuePatchList;
extern uint8_t script_caseAllowed;
extern uint8_t script_caseAllowedInDeveloperBlock;
extern script_switch_case_record_t *script_caseRecordList;
extern uint8_t script_breakAllowed;
extern uint8_t script_breakAllowedInDeveloperBlock;
extern uint8_t script_continueAllowed;
extern uint8_t script_continueAllowedInDeveloperBlock;

/* Declaration order sets the scr_compiler unit's symbol order, which LTCG uses as each function's
 * callee order when it breaks call cycles (c2 0x1070cfdf). With EmitReturnStatement
 * first, EmitStatement's call-graph walk enters the expression cycle at EmitExpression and EmitCall
 * compiles before its in-cycle callers, as retail 0x0047be40 requires. */
void EmitReturnStatement(sval_u expr);
void EmitExpressionStatement(sval_u expr);
void EmitEndStatement(void);
void EmitWaitStatement(sval_u expr, sval_u sourcePos, sval_u waitSourcePos);
void EmitIfStatement(sval_u expr, sval_u stmt, sval_u sourcePos);
void EmitIfElseStatement(sval_u expr, sval_u stmt1, sval_u stmt2, sval_u sourcePos);
void EmitWhileStatement(sval_u expr, sval_u stmt, sval_u sourcePos, sval_u whileSourcePos);
void EmitDoWhileStatement(sval_u stmt, sval_u expr, sval_u sourcePos, sval_u whileSourcePos);
void EmitForStatement(sval_u stmt1, sval_u expr, sval_u stmt2, sval_u stmt, sval_u sourcePos, sval_u forSourcePos);
void EmitIncStatement(sval_u expr, sval_u sourcePos);
void EmitDecStatement(sval_u expr, sval_u sourcePos);
void EmitFormalParameterListRefInternal(sval_u *node);
void EmitFormalWaittillParameterListRefInternal(sval_u *node);
void EmitWaittillStatement(sval_u obj, sval_u exprlist, sval_u sourcePos, sval_u waitSourcePos);
void EmitWaittillmatchStatement(sval_u obj, sval_u exprlist, sval_u sourcePos, sval_u waitSourcePos);
void EmitNotifyStatement(sval_u obj, sval_u exprlist, sval_u sourcePos, sval_u notifySourcePos);
void EmitEndOnStatement(sval_u obj, sval_u expr, sval_u sourcePos, sval_u exprSourcePos);
int CompareCaseInfo(const void *left, const void *right);
void EmitCaseStatementInfo(unsigned int name, sval_u sourcePos);
void EmitSwitchStatement(sval_u expr, sval_u stmt, sval_u sourcePos);
void EmitCaseStatement(sval_u expr, sval_u sourcePos);
void EmitDefaultStatement(sval_u sourcePos);
void EmitBreakStatement(sval_u sourcePos);
void EmitContinueStatement(sval_u sourcePos);
void EmitStatement(sval_u val);
void EmitFormalParameterListRef(sval_u exprlist, sval_u sourcePos);
void SpecifyThread(sval_u val);

#ifdef __cplusplus
}
#endif

#endif
