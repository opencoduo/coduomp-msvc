#ifndef CODUOMP_SCRIPT_COMPILE_H
#define CODUOMP_SCRIPT_COMPILE_H

#include "reference_static_assert.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "../q_shared.h"
#include "script_runtime.h"
#include "scripting/script_code_emit.h"
#include "scripting/script_compile_expr.h"
#include "scripting/script_compile_statements.h"
#include "scripting/script_compile_types.h"
#include "scripting/script_compile_developer.h"
#include "scripting/script_compile_load.h"
#include "scripting/script_yy_runtime.h"
#include "scripting/script_yy_tokens.h"

enum {
    SCRIPT_YYSTACK_INITIAL_COUNT = 200,
    SCRIPT_YYSTACK_MAX_COUNT = 10000,
    SCRIPT_YYTABLE_INDEX_MAX = 1066
};

REFERENCE_STATIC_ASSERT_MSG(client_engine_scripting_script_compile_h, __LINE__, sizeof(script_yy_buffer_t) == 40,
               "i386 Flex buffer layout changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_scripting_script_compile_h, __LINE__, offsetof(stype_t, source.sourcePos) == 4,
               "i386 yacc source-position word moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_scripting_script_compile_h, __LINE__, sizeof(stype_t) == 8,
               "i386 yacc value record size changed");

/* Parse-tree constructors (scr_parsetree): every word is a by-value sval_u. */
sval_u linked_list_end(sval_u val1);
sval_u prepend_node(sval_u val1, sval_u val2);
sval_u append_node(sval_u val1, sval_u val2);
sval_u ScriptParse_ConcatLists(sval_u val1, sval_u val2);

void AddOpcodePos(uint32_t sourcePos);
uint16_t GetVariable(uint16_t parentId, uint32_t name);
uint16_t GetObject(uint16_t variableId);
uint16_t FindVariable(uint16_t parentId, uint32_t name);
uint16_t FindObject(uint16_t variableId);
const char *SL_ConvertToString(uint16_t string);
uint16_t Scr_CreateCanonicalFilename(const char *filename);
uint16_t SL_FindLowercaseString(const char *text);

extern qboolean script_yyInit;
extern int16_t script_yyAccept[];
extern int16_t script_yyBase[];
extern int16_t script_yyChk[];
extern int16_t script_yyDef[];
extern uint32_t script_yyEc[];
extern int32_t yyleng;
extern uint32_t script_yyMeta[];
extern int16_t script_yyNxt[];
extern char *yytext;
extern int32_t yychar;
extern stype_t yylval;
extern int32_t yynerrs;
extern char script_yytranslate[];
extern int16_t script_yyr1[];
extern int16_t script_yyr2[];
extern int16_t script_yydefact[];
extern int16_t script_yydefgoto[];
extern int16_t script_yypact[];
extern int16_t script_yypgoto[];
extern int16_t script_yytable[];
extern int16_t script_yycheck[];

sval_u node1_(int val1);
sval_u node_pos(unsigned int pos);
sval_u node0(int type);
sval_u node1(int type, sval_u val1);
sval_u node2(int type, sval_u val1, sval_u val2);
sval_u node2_(sval_u val1, sval_u val2);
sval_u node3(int type, sval_u val1, sval_u val2, sval_u val3);
sval_u node3_(sval_u val1, sval_u val2, sval_u val3);
sval_u node4(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4);
sval_u node4_(sval_u val1, sval_u val2, sval_u val3, sval_u val4);
sval_u node5(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5);
sval_u node6(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6);
#endif
