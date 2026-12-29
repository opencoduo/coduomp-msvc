#include "script_runtime_host.h"

#include "script_code_emit.h"
#include "script_compile_developer.h"
#include "script_compile_expr.h"
#include "script_compile_statements.h"
#include "script_error_reporting.h"
#include "script_source_positions.h"
#include "script_temp_memory.h"
#include "reference_client_crt.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS
#define SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS 1
#endif
#ifndef SCRIPT_CODEGEN_MODE_RELEASE_STRINGS
#define SCRIPT_CODEGEN_MODE_RELEASE_STRINGS 2
#endif
#ifndef SCRIPT_OPCODE_FUNCTION_PARAMETERS_DONE
#define SCRIPT_OPCODE_FUNCTION_PARAMETERS_DONE 0x1f
#endif
enum {
    SCRIPT_STRING_USAGE_CASE = 1,
    SCRIPT_OPCODE_RETURN = 0x00,
    SCRIPT_OPCODE_RETURN_VALUE = 0x01,
    SCRIPT_OPCODE_WAITTILL_END = 0x1e,
    SCRIPT_OPCODE_WAIT = 0x23,
    SCRIPT_OPCODE_JUMP_ON_FALSE = 0x35,
    SCRIPT_OPCODE_JUMP_ON_TRUE_BACK = 0x36,
    SCRIPT_OPCODE_JUMP_FORWARD = 0x39,
    SCRIPT_OPCODE_JUMP_BACK = 0x3a,
    SCRIPT_OPCODE_INC = 0x3b,
    SCRIPT_OPCODE_DEC = 0x3c,
    SCRIPT_OPCODE_WAITTILLMATCH = 0x4e,
    SCRIPT_OPCODE_WAITTILL = 0x4f,
    SCRIPT_OPCODE_NOTIFY = 0x50,
    SCRIPT_OPCODE_ENDON = 0x51,
    SCRIPT_OPCODE_PUSH_CODEPOS = 0x52,
    SCRIPT_OPCODE_SWITCH_JUMP = 0x53,
    SCRIPT_OPCODE_SWITCH_TABLE = 0x54,
    SCRIPT_CASE_INTEGER_TEST_BIAS = 0x7e0000u,
    SCRIPT_CASE_INTEGER_TEST_MAX = 0xfdffffu,
    SCRIPT_CASE_INTEGER_ENCODE_BIAS = 0x800000u,
    SCRIPT_CASE_INTEGER_ENCODE_MASK = 0xffffffu
};

/* Source: CoDUOMP.exe 0x0047d310..0x0047d34c.
 * Same-module Mac symbol EmitExpressionStatement(sval_u). */
void EmitExpressionStatement(sval_u expr)
{
    /* 0x0047d310 dispatches to EmitCall and EmitMethod itself; retail's only
     * EmitCallExpression call is EmitPrimitiveExpression's tail jump. */
    switch (expr.node[0].type) {
    case SCR_AST_KIND_FUNCTION_CALL_VALUE:
        EmitCall(expr.node[1], expr.node[2], true);
        break;
    case SCR_AST_KIND_METHOD_CALL_VALUE:
        EmitMethod(expr.node[1], expr.node[2], expr.node[3], expr.node[4], true);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047d350..0x0047d3cd.
 * Same-module Mac symbol EmitReturnStatement(sval_u). */
void EmitReturnStatement(sval_u expr)
{
    EmitExpression(expr);
    EmitOpcode(SCRIPT_OPCODE_RETURN_VALUE, -1, 0);
}

/* Source: CoDUOMP.exe 0x0047d3d0..0x0047d435.
 * Same-module Mac symbol EmitEndStatement(). */
void EmitEndStatement(void)
{
    EmitOpcode(SCRIPT_OPCODE_RETURN, 0, 0);
}

/* Source: CoDUOMP.exe 0x0047d440..0x0047d4ef.
 * Same-module Mac symbol EmitWaitStatement(sval_u, sval_u, sval_u). */
void EmitWaitStatement(sval_u expr, sval_u sourcePos, sval_u waitSourcePos)
{
    if (script_codegenState) {
        CompileError(waitSourcePos.sourcePosValue, "wait not allowed in /# ... #/ comment");
    }

    EmitExpression(expr);
    EmitOpcode(SCRIPT_OPCODE_WAIT, -1, 0);
    AddOpcodePos(waitSourcePos.sourcePosValue);
    AddOpcodePos(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047d4f0..0x0047d5db.
 * Same-module Mac symbol EmitIfStatement(sval_u, sval_u, sval_u). */
void EmitIfStatement(sval_u expr, sval_u stmt, sval_u sourcePos)
{
    char *pos;
    char *nextPos;

    EmitExpression(expr);
    EmitOpcode(SCRIPT_OPCODE_JUMP_ON_FALSE, -1, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitInteger(0);
    pos = (char *)script_codeEmitPos;
    EmitStatement(stmt);
    EmitNOP();
    nextPos = (char *)TempMalloc(0);
    *(int *)pos = nextPos - pos - 4;
}

/* Source: CoDUOMP.exe 0x0047d5e0..0x0047d774.
 * Same-module Mac symbol EmitIfElseStatement(sval_u, sval_u, sval_u, sval_u). */
void EmitIfElseStatement(sval_u expr, sval_u stmt1, sval_u stmt2, sval_u sourcePos)
{
    char *pos1;
    char *pos2;
    char *nextPos1;
    char *nextPos2;

    EmitExpression(expr);
    EmitOpcode(SCRIPT_OPCODE_JUMP_ON_FALSE, -1, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitInteger(0);
    pos1 = (char *)script_codeEmitPos;
    EmitStatement(stmt1);
    EmitOpcode(SCRIPT_OPCODE_JUMP_FORWARD, 0, 0);
    EmitInteger(0);
    pos2 = (char *)script_codeEmitPos;
    nextPos1 = (char *)TempMalloc(0);
    *(int *)pos1 = nextPos1 - pos1 - 4;
    EmitStatement(stmt2);
    EmitNOP();
    nextPos2 = (char *)TempMalloc(0);
    *(int *)pos2 = nextPos2 - pos2;
}

/* Source: CoDUOMP.exe 0x0047d780..0x0047da10.
 * Same-module Mac symbol EmitWhileStatement(sval_u, sval_u, sval_u, sval_u). */
void EmitWhileStatement(sval_u expr, sval_u stmt, sval_u sourcePos, sval_u whileSourcePos)
{
    uint8_t bOldBreak;
    uint8_t bOldCanBreak;
    script_code_offset_patch_t *oldBreakChildren;
    uint8_t bOldContinue;
    uint8_t bOldCanContinue;
    script_code_offset_patch_t *oldContinueChildren;
    char *pos;
    char *nextPos;
    char *loopPos;

    EmitNOP();
    bOldBreak = script_breakAllowed;
    bOldCanBreak = script_breakAllowedInDeveloperBlock;
    oldBreakChildren = script_breakPatchList;
    script_breakAllowed = qfalse;
    script_breakAllowedInDeveloperBlock = qfalse;
    bOldContinue = script_continueAllowed;
    bOldCanContinue = script_continueAllowedInDeveloperBlock;
    oldContinueChildren = script_continuePatchList;
    script_continueAllowed = qfalse;
    script_continueAllowedInDeveloperBlock = qfalse;
    loopPos = (char *)TempMalloc(0);
    EmitExpression(expr);
    EmitOpcode(SCRIPT_OPCODE_JUMP_ON_FALSE, -1, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitInteger(0);
    pos = (char *)script_codeEmitPos;
    script_breakAllowed = qtrue;
    script_breakAllowedInDeveloperBlock = script_codegenState != 0;
    script_breakPatchList = NULL;
    script_continueAllowed = qtrue;
    script_continueAllowedInDeveloperBlock = script_codegenState != 0;
    script_continuePatchList = NULL;
    EmitStatement(stmt);
    script_breakAllowed = qfalse;
    script_breakAllowedInDeveloperBlock = qfalse;
    script_continueAllowed = qfalse;
    script_continueAllowedInDeveloperBlock = qfalse;
    ConnectContinueStatements();
    EmitOpcode(SCRIPT_OPCODE_JUMP_BACK, 0, 0);
    AddOpcodePos(whileSourcePos.sourcePosValue);
    nextPos = (char *)TempMalloc(0);
    EmitInteger(loopPos - nextPos);
    nextPos = (char *)TempMalloc(0);
    *(int *)pos = nextPos - pos - 4;
    ConnectBreakStatements();
    script_breakAllowed = bOldBreak;
    script_breakAllowedInDeveloperBlock = bOldCanBreak;
    script_breakPatchList = oldBreakChildren;
    script_continueAllowed = bOldContinue;
    script_continueAllowedInDeveloperBlock = bOldCanContinue;
    script_continuePatchList = oldContinueChildren;
}

/* Source: CoDUOMP.exe 0x0047da10..0x0047dbdd.
 * Same-module Mac symbol EmitDoWhileStatement(sval_u, sval_u, sval_u, sval_u). */
void EmitDoWhileStatement(sval_u stmt, sval_u expr, sval_u sourcePos, sval_u whileSourcePos)
{
    uint8_t bOldBreak;
    uint8_t bOldCanBreak;
    script_code_offset_patch_t *oldBreakChildren;
    uint8_t bOldContinue;
    uint8_t bOldCanContinue;
    script_code_offset_patch_t *oldContinueChildren;
    char *nextPos;
    char *loopPos;

    EmitNOP();
    bOldBreak = script_breakAllowed;
    bOldCanBreak = script_breakAllowedInDeveloperBlock;
    oldBreakChildren = script_breakPatchList;
    bOldContinue = script_continueAllowed;
    bOldCanContinue = script_continueAllowedInDeveloperBlock;
    oldContinueChildren = script_continuePatchList;
    script_breakAllowed = qtrue;
    script_breakAllowedInDeveloperBlock = script_codegenState != 0;
    script_breakPatchList = NULL;
    script_continueAllowed = qtrue;
    script_continueAllowedInDeveloperBlock = script_codegenState != 0;
    script_continuePatchList = NULL;
    loopPos = (char *)TempMalloc(0);
    EmitStatement(stmt);
    script_breakAllowed = qfalse;
    script_breakAllowedInDeveloperBlock = qfalse;
    script_continueAllowed = qfalse;
    script_continueAllowedInDeveloperBlock = qfalse;
    ConnectContinueStatements();
    EmitExpression(expr);
    EmitOpcode(SCRIPT_OPCODE_JUMP_ON_TRUE_BACK, -1, 0);
    AddOpcodePos(whileSourcePos.sourcePosValue);
    AddOpcodePos(sourcePos.sourcePosValue);
    nextPos = (char *)TempMalloc(0);
    EmitInteger(loopPos - nextPos);
    ConnectBreakStatements();
    script_breakAllowed = bOldBreak;
    script_breakAllowedInDeveloperBlock = bOldCanBreak;
    script_breakPatchList = oldBreakChildren;
    script_continueAllowed = bOldContinue;
    script_continueAllowedInDeveloperBlock = bOldCanContinue;
    script_continuePatchList = oldContinueChildren;
}

/* Source: CoDUOMP.exe 0x0047dbe0..0x0047de4b.
 * Same-module Mac symbol
 * EmitForStatement(sval_u, sval_u, sval_u, sval_u, sval_u, sval_u). Only
 * forSourcePos is recorded after the back-jump. */
void EmitForStatement(sval_u stmt1, sval_u expr, sval_u stmt2, sval_u stmt, sval_u sourcePos, sval_u forSourcePos)
{
    uint8_t bOldBreak;
    uint8_t bOldCanBreak;
    script_code_offset_patch_t *oldBreakChildren;
    uint8_t bOldContinue;
    uint8_t bOldCanContinue;
    script_code_offset_patch_t *oldContinueChildren;
    char *pos;
    char *nextPos;
    char *loopPos;

    bOldBreak = script_breakAllowed;
    bOldCanBreak = script_breakAllowedInDeveloperBlock;
    oldBreakChildren = script_breakPatchList;
    script_breakAllowed = qfalse;
    script_breakAllowedInDeveloperBlock = qfalse;
    bOldContinue = script_continueAllowed;
    bOldCanContinue = script_continueAllowedInDeveloperBlock;
    oldContinueChildren = script_continuePatchList;
    script_continueAllowed = qfalse;
    script_continueAllowedInDeveloperBlock = qfalse;
    EmitStatement(stmt1);
    EmitNOP();
    loopPos = (char *)TempMalloc(0);
    if (expr.node[0].type == SCR_AST_KIND_FOR_CONDITION) {
        EmitExpression(expr.node[1]);
        EmitOpcode(SCRIPT_OPCODE_JUMP_ON_FALSE, -1, 0);
        AddOpcodePos(sourcePos.sourcePosValue);
        EmitInteger(0);
        pos = (char *)script_codeEmitPos;
    } else {
        /* 0x0047dcc2 stores the NULL in the else arm. */
        pos = NULL;
    }
    script_breakAllowed = qtrue;
    script_breakAllowedInDeveloperBlock = script_codegenState != 0;
    script_breakPatchList = NULL;
    script_continueAllowed = qtrue;
    script_continueAllowedInDeveloperBlock = script_codegenState != 0;
    script_continuePatchList = NULL;
    EmitStatement(stmt);
    script_breakAllowed = qfalse;
    script_breakAllowedInDeveloperBlock = qfalse;
    script_continueAllowed = qfalse;
    script_continueAllowedInDeveloperBlock = qfalse;
    ConnectContinueStatements();
    EmitStatement(stmt2);
    EmitOpcode(SCRIPT_OPCODE_JUMP_BACK, 0, 0);
    AddOpcodePos(forSourcePos.sourcePosValue);
    nextPos = (char *)TempMalloc(0);
    EmitInteger(loopPos - nextPos);
    if (pos) {
        nextPos = (char *)TempMalloc(0);
        *(int *)pos = nextPos - pos - 4;
    }
    ConnectBreakStatements();
    script_breakAllowed = bOldBreak;
    script_breakAllowedInDeveloperBlock = bOldCanBreak;
    script_breakPatchList = oldBreakChildren;
    script_continueAllowed = bOldContinue;
    script_continueAllowedInDeveloperBlock = bOldCanContinue;
    script_continuePatchList = oldContinueChildren;
}

/* Source: CoDUOMP.exe 0x0047de50..0x0047dee2.
 * Same-module Mac symbol EmitIncStatement(sval_u, sval_u). */
void EmitIncStatement(sval_u expr, sval_u sourcePos)
{
    EmitVariableExpressionRef(expr);
    EmitOpcode(SCRIPT_OPCODE_INC, 1, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitSetVariableField(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047def0..0x0047df82.
 * Same-module Mac symbol EmitDecStatement(sval_u, sval_u). */
void EmitDecStatement(sval_u expr, sval_u sourcePos)
{
    EmitVariableExpressionRef(expr);
    EmitOpcode(SCRIPT_OPCODE_DEC, 1, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitSetVariableField(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047df90..0x0047dfb2.
 * Same-module Mac symbol EmitFormalParameterListRefInternal(sval_u *). The
 * Windows compiler also inlines this helper into EmitFormalParameterListRef. */
void EmitFormalParameterListRefInternal(sval_u *node)
{
    for (node = node[1].node; node; node = node[1].node) {
        EmitSafeSetVariableField(node->node[0], node->node[1]);
    }
}

/* Source: CoDUOMP.exe 0x0047dfc0..0x0047dfe2.
 * Same-module Mac symbol EmitFormalWaittillParameterListRefInternal(sval_u *).
 * The Windows compiler also inlines this helper into EmitWaittillStatement. */
void EmitFormalWaittillParameterListRefInternal(sval_u *node)
{
    for (node = node[1].node; node; node = node[1].node) {
        EmitSafeSetWaittillVariableField(node->node[0], node->node[1]);
    }
}

/* Source: CoDUOMP.exe 0x0047dff0..0x0047e147.
 * Same-module Mac symbol EmitWaittillStatement(sval_u, sval_u, sval_u, sval_u). */
void EmitWaittillStatement(sval_u obj, sval_u exprlist, sval_u sourcePos, sval_u waitSourcePos)
{
    sval_u *node;

    if (script_codegenState) {
        CompileError(waitSourcePos.sourcePosValue, "waittill not allowed in developer script");
    }

    node = exprlist.node->node[1].node;
    EmitExpression(node->node[0]);
    EmitPrimitiveExpression(obj);
    EmitOpcode(SCRIPT_OPCODE_WAITTILL, -2, 0);
    AddOpcodePos(waitSourcePos.sourcePosValue);
    AddOpcodePos(node->node[1].sourcePosValue);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitFormalWaittillParameterListRefInternal(node);
    EmitOpcode(SCRIPT_OPCODE_WAITTILL_END, 0, 0);
}

/* Source: CoDUOMP.exe 0x0047e150..0x0047e2ee.
 * Same-module Mac symbol
 * EmitWaittillmatchStatement(sval_u, sval_u, sval_u, sval_u). */
void EmitWaittillmatchStatement(sval_u obj, sval_u exprlist, sval_u sourcePos, sval_u waitSourcePos)
{
    sval_u *node;
    int exprCount;

    if (script_codegenState) {
        CompileError(waitSourcePos.sourcePosValue, "waittillmatch not allowed in developer script");
    }

    /* Both list walks are while loops: counted for loops raise the static
     * block frequency of the inlined TempMalloc sites past LTCG's inline
     * threshold, where retail calls Hunk_ReallocateTempMemory (0x0047e1f9). */
    exprCount = 0;
    node = exprlist.node->node[1].node[1].node;
    while (node) {
        EmitExpression(node->node[0]);
        ++exprCount;
        node = node[1].node;
    }

    node = exprlist.node->node[1].node;
    EmitExpression(node->node[0]);
    EmitPrimitiveExpression(obj);
    EmitOpcode(SCRIPT_OPCODE_WAITTILLMATCH, -2 - exprCount, 0);
    AddOpcodePos(waitSourcePos.sourcePosValue);
    AddOpcodePos(node->node[1].sourcePosValue);
    AddOpcodePos(sourcePos.sourcePosValue);
    node = node[1].node;
    while (node) {
        AddOpcodePos(node->node[1].sourcePosValue);
        node = node[1].node;
    }
    EmitByte(exprCount);
    EmitOpcode(SCRIPT_OPCODE_WAITTILL_END, 0, 0);
}

/* Source: CoDUOMP.exe 0x0047e2f0..0x0047e46d.
 * Same-module Mac symbol EmitNotifyStatement(sval_u, sval_u, sval_u, sval_u). */
void EmitNotifyStatement(sval_u obj, sval_u exprlist, sval_u sourcePos, sval_u notifySourcePos)
{
    sval_u *node;
    sval_u *startNode;
    int expr_count;

    EmitOpcode(SCRIPT_OPCODE_PUSH_CODEPOS, 1, 0);
    expr_count = 0;
    startNode = NULL;
    for (node = exprlist.node->node; node; node = node[1].node) {
        startNode = node;
        EmitExpression(node->node[0]);
        ++expr_count;
    }

    EmitPrimitiveExpression(obj);
    EmitOpcode(SCRIPT_OPCODE_NOTIFY, -2 - expr_count, 0);
    AddOpcodePos(notifySourcePos.sourcePosValue);
    AddOpcodePos(startNode->node[1].sourcePosValue);
    AddOpcodePos(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047e470..0x0047e514.
 * Same-module Mac symbol EmitEndOnStatement(sval_u, sval_u, sval_u, sval_u). */
void EmitEndOnStatement(sval_u obj, sval_u expr, sval_u sourcePos, sval_u exprSourcePos)
{
    EmitExpression(expr);
    EmitPrimitiveExpression(obj);
    EmitOpcode(SCRIPT_OPCODE_ENDON, -2, 0);
    AddOpcodePos(exprSourcePos.sourcePosValue);
    AddOpcodePos(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047e520..0x0047e539. */
int CompareCaseInfo(const void *left, const void *right)
{
    const script_switch_case_table_entry_t *leftCase = (const script_switch_case_table_entry_t *)left;
    const script_switch_case_table_entry_t *rightCase = (const script_switch_case_table_entry_t *)right;

    if (leftCase->value > rightCase->value) {
        return -1;
    }
    if (leftCase->value < rightCase->value) {
        return 1;
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x0047e540..0x0047e8c4.
 * Same-module Mac symbol EmitSwitchStatement(sval_u, sval_u, sval_u). */
void EmitSwitchStatement(sval_u expr, sval_u stmt, sval_u sourcePos)
{
    uint8_t bOldCase;
    uint8_t bOldCanCase;
    script_switch_case_record_t *oldCaseStatements;
    uint8_t bOldBreak;
    uint8_t bOldCanBreak;
    script_code_offset_patch_t *oldBreakChildren;
    char *pos;
    char *nextPos;
    script_switch_case_record_t *caseStatement;
    script_switch_case_table_entry_t *table;
    int num;
    int i;

    bOldCase = script_caseAllowed;
    bOldCanCase = script_caseAllowedInDeveloperBlock;
    oldCaseStatements = script_caseRecordList;
    script_caseAllowed = qfalse;
    script_caseAllowedInDeveloperBlock = qfalse;
    bOldBreak = script_breakAllowed;
    bOldCanBreak = script_breakAllowedInDeveloperBlock;
    oldBreakChildren = script_breakPatchList;
    script_breakAllowed = qfalse;
    script_breakAllowedInDeveloperBlock = qfalse;
    EmitExpression(expr);
    EmitOpcode(SCRIPT_OPCODE_SWITCH_JUMP, -1, 0);
    EmitInteger(0);
    pos = (char *)script_codeEmitPos;
    script_caseAllowed = qtrue;
    script_caseAllowedInDeveloperBlock = script_codegenState != 0;
    script_caseRecordList = NULL;
    script_breakAllowed = qtrue;
    script_breakAllowedInDeveloperBlock = script_codegenState != 0;
    script_breakPatchList = NULL;
    EmitStatement(stmt);
    script_caseAllowed = qfalse;
    script_caseAllowedInDeveloperBlock = qfalse;
    script_breakAllowed = qfalse;
    script_breakAllowedInDeveloperBlock = qfalse;
    EmitOpcode(SCRIPT_OPCODE_SWITCH_TABLE, 0, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
    EmitShort(0);
    nextPos = (char *)TempMalloc(0);
    *(int *)pos = nextPos - pos;
    /* 0x0047e738: pos is reused as the table cursor (EBP, [esp+0x18])
     * while nextPos stays live for the count store and qsort. */
    pos = nextPos;

    /* Uncounted loops, as in EmitWaittillmatchStatement: counted for loops make
     * LTCG inline ConnectBreakStatements, which retail calls (0x0047e87d). */
    /* 0x0047e72e: retail tests the list head before caseStatement takes it,
     * so the entry-block load and test are a CSE temporary (coalesced into
     * EDI) and caseStatement's c2 priority loses its entry-block term; the
     * inlined EmitInteger/EmitCodepos size temporary then outranks it and
     * takes ESI. */
    num = 0;
    if (script_caseRecordList) {
        caseStatement = script_caseRecordList;
        do {
            EmitInteger(caseStatement->value);
            EmitCodepos((uintptr_t)caseStatement->codePos);
            ++num;
            caseStatement = caseStatement->next;
        } while (caseStatement);
    }

    *(short *)(nextPos - 2) = num;
    qsort(nextPos, num, sizeof(script_switch_case_table_entry_t), CompareCaseInfo);
    /* 0x0047e83e: `cmp esi,1; jle`, then a separate count-down of the
     * pairs (`lea edi,[esi-1]`) walking pos. */
    i = 1;
    while (i < num) {
        table = (script_switch_case_table_entry_t *)pos;
        if (table[0].value == table[1].value) {
            caseStatement = script_caseRecordList;
            while (caseStatement) {
                if (caseStatement->value == table[0].value) {
                    CompileError(caseStatement->sourcePos, "duplicate case expression");
                }
                caseStatement = caseStatement->next;
            }
        }
        pos += sizeof(script_switch_case_table_entry_t);
        ++i;
    }

    ConnectBreakStatements();
    script_caseAllowed = bOldCase;
    script_caseAllowedInDeveloperBlock = bOldCanCase;
    script_caseRecordList = oldCaseStatements;
    script_breakAllowed = bOldBreak;
    script_breakAllowedInDeveloperBlock = bOldCanBreak;
    script_breakPatchList = oldBreakChildren;
}

/* Source: CoDUOMP.exe 0x0047e8d0..0x0047e941.
 * Same-module Mac symbol EmitCaseStatementInfo(unsigned int, sval_u). */
void EmitCaseStatementInfo(unsigned int name, sval_u sourcePos)
{
    script_switch_case_record_t *newCaseStatement;

    if (script_codegenState == SCRIPT_CODEGEN_MODE_RELEASE_STRINGS) {
        return;
    }

    newCaseStatement = (script_switch_case_record_t *)Hunk_AllocateTempMemoryHighInternal(sizeof(*newCaseStatement));
    newCaseStatement->value = name;
    newCaseStatement->codePos = TempMalloc(0);
    if (script_codegenState == SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS) {
        newCaseStatement->codePos += script_codeTransferEnd - script_codeTransferBase;
    }
    newCaseStatement->sourcePos = sourcePos.sourcePosValue;
    newCaseStatement->next = script_caseRecordList;
    script_caseRecordList = newCaseStatement;
}

/* Source: CoDUOMP.exe 0x0047e950..0x0047ea1a.
 * Same-module Mac symbol EmitCaseStatement(sval_u, sval_u). An integer case
 * value is stored with the entity-key normalization of
 * GetInternalVariableIndex (subtract the bias, then mask). */
void EmitCaseStatement(sval_u expr, sval_u sourcePos)
{
    unsigned int name;

    switch (expr.node[0].type) {
    case SCR_AST_KIND_INTEGER_LITERAL:
        /* 0x0047e98f keeps the literal in ESI for the range test, the va
         * argument and the in-place encoding. */
        name = expr.node[1].intValue;
        if (name + SCRIPT_CASE_INTEGER_TEST_BIAS > SCRIPT_CASE_INTEGER_TEST_MAX) {
            CompileError(sourcePos.sourcePosValue, va("case index %d out of range", name));
            return;
        }
        name = (name - SCRIPT_CASE_INTEGER_ENCODE_BIAS) & SCRIPT_CASE_INTEGER_ENCODE_MASK;
        break;
    case SCR_AST_KIND_STRING:
        /* 0x0047e97b loads the string once into AX for the call and
         * widens the same value into ESI for the case name. */
        name = expr.node[1].stringValue;
        CompileTransferRefToString(expr.node[1].stringValue, SCRIPT_STRING_USAGE_CASE);
        break;
    default:
        CompileError(sourcePos.sourcePosValue, "case expression must be an int or string");
        EmitPrimitiveExpression(expr);
        return;
    }

    if (!script_caseAllowed) {
        CompileError(sourcePos.sourcePosValue, "illegal case statement");
        return;
    }

    if (!script_caseAllowedInDeveloperBlock && script_codegenState) {
        CompileError(sourcePos.sourcePosValue, "cannot use /# ... #/ comments directly around a case statement");
        return;
    }

    EmitCaseStatementInfo(name, sourcePos);
}

/* Source: CoDUOMP.exe 0x0047ea20..0x0047ea4c.
 * Same-module Mac symbol EmitDefaultStatement(sval_u). */
void EmitDefaultStatement(sval_u sourcePos)
{
    if (!script_caseAllowed) {
        CompileError(sourcePos.sourcePosValue, "illegal default statement");
        return;
    }

    EmitCaseStatementInfo(0, sourcePos);
}

/* Source: CoDUOMP.exe 0x0047ea50..0x0047eae7.
 * Same-module Mac symbol EmitBreakStatement(sval_u). */
void EmitBreakStatement(sval_u sourcePos)
{
    script_code_offset_patch_t *newBreak;

    if (!script_breakAllowed) {
        CompileError(sourcePos.sourcePosValue, "illegal break statement");
        return;
    }

    if (!script_breakAllowedInDeveloperBlock && script_codegenState) {
        CompileError(sourcePos.sourcePosValue, "cannot use /# ... #/ comments directly around a break statement");
        return;
    }

    EmitOpcode(SCRIPT_OPCODE_JUMP_FORWARD, 0, 0);
    EmitInteger(0);
    newBreak = (script_code_offset_patch_t *)Hunk_AllocateTempMemoryHighInternal(sizeof(*newBreak));
    newBreak->patch = (char *)script_codeEmitPos;
    newBreak->next = script_breakPatchList;
    script_breakPatchList = newBreak;
}

/* Source: CoDUOMP.exe 0x0047eaf0..0x0047eb87.
 * Same-module Mac symbol EmitContinueStatement(sval_u). */
void EmitContinueStatement(sval_u sourcePos)
{
    script_code_offset_patch_t *newContinue;

    if (!script_continueAllowed) {
        CompileError(sourcePos.sourcePosValue, "illegal continue statement");
        return;
    }

    if (!script_continueAllowedInDeveloperBlock && script_codegenState) {
        CompileError(sourcePos.sourcePosValue, "cannot use /# ... #/ comments directly around a continue statement");
        return;
    }

    EmitOpcode(SCRIPT_OPCODE_JUMP_FORWARD, 0, 0);
    EmitInteger(0);
    newContinue = (script_code_offset_patch_t *)Hunk_AllocateTempMemoryHighInternal(sizeof(*newContinue));
    newContinue->patch = (char *)script_codeEmitPos;
    newContinue->next = script_continuePatchList;
    script_continuePatchList = newContinue;
}

/* Source: CoDUOMP.exe 0x0047eb90..0x0047ed93.
 * Same-module Mac symbol EmitStatement(sval_u). */
void EmitStatement(sval_u val)
{
    switch (val.node[0].type) {
    case SCR_AST_KIND_ASSIGNMENT_STATEMENT:
        EmitAssignmentStatement(val.node[1], val.node[2], val.node[3]);
        break;
    case SCR_AST_KIND_CALL_STATEMENT:
        EmitExpressionStatement(val.node[1]);
        break;
    case SCR_AST_KIND_RETURN_VALUE_STATEMENT:
        EmitReturnStatement(val.node[1]);
        break;
    case SCR_AST_KIND_RETURN_STATEMENT:
        EmitEndStatement();
        break;
    case SCR_AST_KIND_WAIT_STATEMENT:
        EmitWaitStatement(val.node[1], val.node[2], val.node[3]);
        break;
    case SCR_AST_KIND_IF_STATEMENT:
        EmitIfStatement(val.node[1], val.node[2], val.node[3]);
        break;
    case SCR_AST_KIND_IF_ELSE_STATEMENT:
        EmitIfElseStatement(val.node[1], val.node[2], val.node[3], val.node[4]);
        break;
    case SCR_AST_KIND_WHILE_STATEMENT:
        EmitWhileStatement(val.node[1], val.node[2], val.node[3], val.node[4]);
        break;
    case SCR_AST_KIND_DO_WHILE_STATEMENT:
        EmitDoWhileStatement(val.node[1], val.node[2], val.node[3], val.node[4]);
        break;
    case SCR_AST_KIND_FOR_STATEMENT:
        EmitForStatement(val.node[1], val.node[2], val.node[3], val.node[4], val.node[5], val.node[6]);
        break;
    case SCR_AST_KIND_INC_STATEMENT:
        EmitIncStatement(val.node[1], val.node[2]);
        break;
    case SCR_AST_KIND_DEC_STATEMENT:
        EmitDecStatement(val.node[1], val.node[2]);
        break;
    case SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT:
        EmitBinaryEqualsOperatorExpression(val.node[1], val.node[2], val.node[3], val.node[4]);
        break;
    case SCR_AST_KIND_STATEMENT_BLOCK:
        EmitStatementList(val.node[1]);
        break;
    case SCR_AST_KIND_DEVELOPER_STATEMENT_BLOCK:
        EmitDeveloperStatementList(val.node[1], val.node[2]);
        break;
    case SCR_AST_KIND_WAITTILL_STATEMENT:
        EmitWaittillStatement(val.node[1], val.node[2], val.node[3], val.node[4]);
        break;
    case SCR_AST_KIND_WAITTILLMATCH_STATEMENT:
        EmitWaittillmatchStatement(val.node[1], val.node[2], val.node[3], val.node[4]);
        break;
    case SCR_AST_KIND_NOTIFY_STATEMENT:
        EmitNotifyStatement(val.node[1], val.node[2], val.node[3], val.node[4]);
        break;
    case SCR_AST_KIND_ENDON_STATEMENT:
        EmitEndOnStatement(val.node[1], val.node[2], val.node[3], val.node[4]);
        break;
    case SCR_AST_KIND_SWITCH_STATEMENT:
        EmitSwitchStatement(val.node[1], val.node[2], val.node[3]);
        break;
    case SCR_AST_KIND_CASE_STATEMENT:
        EmitCaseStatement(val.node[1], val.node[2]);
        break;
    case SCR_AST_KIND_DEFAULT_STATEMENT:
        EmitDefaultStatement(val.node[1]);
        break;
    case SCR_AST_KIND_BREAK_STATEMENT:
        EmitBreakStatement(val.node[1]);
        break;
    case SCR_AST_KIND_CONTINUE_STATEMENT:
        EmitContinueStatement(val.node[1]);
        break;
    }
}

