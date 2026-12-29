#ifndef SCRIPT_YY_PARSE_C_DECLS
#define SCRIPT_YY_PARSE_C_DECLS
#include <stdint.h>
#include <string.h>
#include <malloc.h>

#include "client/engine/scripting/script_compile.h"

/* Recovered Bison parser for the script grammar: the bison.simple
 * driver and the 124 grammar actions.  Windows evidence: CoDUOMP.exe
 * 0x00490f50..0x00491cbb and its action jump table at 0x00491cbc.
 * YYACCEPT/YYABORT jump to the yyacceptlab/yyabortlab tails of the later
 * (1.28-style) skeleton: retail's return tails are `return 2`, a shared
 * `return 0` and a shared `return 1` falling into the epilogue
 * (0x00491c8e..0x00491c9e, every abort site jumps to 0x00491c99); Mac
 * yyparse likewise ends in one li r3,0 / li r3,1 pair.  The skeleton's
 * yyfree_stacks stays 0 because MSVC's <malloc.h> defines alloca (stack
 * growth uses alloca, no free); its dead tests still set retail's
 * front-end numbering.
 * It is part of the scr_yacc unit (LTCG); the node constructors keep their
 * cdecl stack arguments because every word is a by-value sval_u.  The
 * actions wrap their position and opcode words in node_pos and node1_
 * (0x00481c70, 0x00481c60), which LTCG inlines everywhere. */

#define YYFINAL		251
#define YYFLAG		-32768
#define YYNTBASE	90

#define YYTRANSLATE(x) ((unsigned)(x) <= 343 ? script_yytranslate[x] : 115)

#define YYLAST		1066

#define yyerrok		(yyerrstatus = 0)
#define yyclearin	(yychar = YYEMPTY)
#define YYEMPTY		-2
#define YYEOF		0
#define YYACCEPT	goto yyacceptlab
#define YYABORT 	goto yyabortlab
#define YYERROR		goto yyerrlab1
#define YYTERROR	1
#define YYERRCODE	256

#define YYINITDEPTH 200
#define YYMAXDEPTH 10000

/* node0 word of an empty list head. */
#define SCRIPT_YY_EMPTY_LIST 0

/* Script VM operators carried by the binary-operator nodes. */
enum {
    SCRIPT_OPCODE_BIT_OR = 0x3d,
    SCRIPT_OPCODE_BIT_EX_OR,
    SCRIPT_OPCODE_BIT_AND,
    SCRIPT_OPCODE_EQUALITY,
    SCRIPT_OPCODE_INEQUALITY,
    SCRIPT_OPCODE_LESS,
    SCRIPT_OPCODE_GREATER,
    SCRIPT_OPCODE_LESS_EQUAL,
    SCRIPT_OPCODE_GREATER_EQUAL,
    SCRIPT_OPCODE_SHIFT_LEFT,
    SCRIPT_OPCODE_SHIFT_RIGHT,
    SCRIPT_OPCODE_PLUS,
    SCRIPT_OPCODE_MINUS,
    SCRIPT_OPCODE_MULTIPLY,
    SCRIPT_OPCODE_DIVIDE,
    SCRIPT_OPCODE_MOD
};

/* The parse tree yyparse hands back to ScriptImport_ParseSource (retail 0x00b6acec): a scr_yacc file static in
 * region 1. */
static sval_u yaccResult;

#endif /* SCRIPT_YY_PARSE_C_DECLS */

#if !defined(SCRIPT_YY_PARSE_C_PIECE) || SCRIPT_YY_PARSE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00490f30..0x00490f4a.
 * Name: exact same-module Mac symbol __yy_memcpy (Mac 0x105850: r3 = to,
 * r4 = from, the Bison 1.25 order). The generated parser uses
 * this overlap-agnostic forward byte copy only while growing its stacks. */
static void __yy_memcpy(char *to, char *from, int count)
{
    register char *f = from;
    register char *t = to;
    register int i = count;

    while (i-- > 0)
        *t++ = *f++;
}

/* Source: CoDUOMP.exe 0x00490f50..0x00491cbb. */
int yyparse(void)
{
    register int yystate;
    register int yyn;
    register short *yyssp;
    register stype_t *yyvsp;
    int yyerrstatus;	/*  number of tokens to shift before error messages enabled */
    int yychar1 = 0;	/*  lookahead token as an internal (translated) token number */

    short yyssa[YYINITDEPTH];	/*  the state stack			*/
    stype_t yyvsa[YYINITDEPTH];	/*  the semantic value stack		*/

    short *yyss = yyssa;	/*  refer to the stacks thru separate pointers */
    stype_t *yyvs = yyvsa;	/*  to allow yyoverflow to reallocate them elsewhere */

#define YYPOPSTACK   (yyvsp--, yyssp--)

    int yystacksize = YYINITDEPTH;
    int yyfree_stacks = 0;	/* never set: YYSTACK_USE_ALLOCA */

    stype_t yyval;	/*  the variable used to return		*/
			/*  semantic values from the action	*/
			/*  routines				*/

    int yylen;

    yystate = 0;
    yyerrstatus = 0;
    yynerrs = 0;
    yychar = YYEMPTY;	/* Cause a token to be read.  */

    /* Initialize stack pointers.
       Waste one element of value and location stack
       so that they stay on the same level as the state stack.
       The wasted elements are never initialized.  */

    yyssp = yyss - 1;
    yyvsp = yyvs;

/* Push a new state, which is found in  yystate  .  */
/* In all cases, when you get here, the value and location stacks
   have just been pushed. so pushing a state here evens the stacks.  */
yynewstate:

    *++yyssp = yystate;

    if (yyssp >= yyss + yystacksize - 1) {
        /* Give user a chance to reallocate the stack */
        /* Use copies of these so that the &'s don't force the real ones into memory. */
        stype_t *yyvs1 = yyvs;
        short *yyss1 = yyss;

        /* Get the current used size of the three stacks, in elements.  */
        int size = yyssp - yyss + 1;

        /* Extend the stack our own way.  */
        if (yystacksize >= YYMAXDEPTH) {
            yyerror("parser stack overflow");
            if (yyfree_stacks) {
                free(yyss);
                free(yyvs);
            }
            return 2;
        }
        yystacksize *= 2;
        if (yystacksize > YYMAXDEPTH)
            yystacksize = YYMAXDEPTH;
        yyss = (short *)alloca(yystacksize * sizeof(*yyssp));
        __yy_memcpy((char *)yyss, (char *)yyss1, size * sizeof(*yyssp));
        yyvs = (stype_t *)alloca(yystacksize * sizeof(*yyvsp));
        __yy_memcpy((char *)yyvs, (char *)yyvs1, size * sizeof(*yyvsp));

        yyssp = yyss + size - 1;
        yyvsp = yyvs + size - 1;

        if (yyssp >= yyss + yystacksize - 1)
            YYABORT;
    }

    goto yybackup;
yybackup:

/* Do appropriate processing given the current state.  */
/* Read a lookahead token if we need one and don't already have one.  */
/* yyresume: */

    /* First try to decide what to do without reference to lookahead token.  */

    yyn = script_yypact[yystate];
    if (yyn == YYFLAG)
        goto yydefault;

    /* Not known => get a lookahead token if don't already have one.  */

    /* yychar is either YYEMPTY or YYEOF
       or a valid token in external form.  */

    if (yychar == YYEMPTY) {
        yychar = yylex();
    }

    /* Convert token to internal form (in yychar1) for indexing tables with */

    if (yychar <= 0) {	/* This means end of input. */
        yychar1 = 0;
        yychar = YYEOF;	/* Don't call YYLEX any more */
    } else {
        yychar1 = YYTRANSLATE(yychar);
    }

    yyn += yychar1;
    if (yyn < 0 || yyn > YYLAST || script_yycheck[yyn] != yychar1)
        goto yydefault;

    yyn = script_yytable[yyn];

    /* yyn is what to do for this token type in this state.
       Negative => reduce, -yyn is rule number.
       Positive => shift, yyn is new state.
         New state is final state => don't bother to shift,
         just return success.
       0, or most negative number => error.  */

    if (yyn < 0) {
        if (yyn == YYFLAG)
            goto yyerrlab;
        yyn = -yyn;
        goto yyreduce;
    } else if (yyn == 0)
        goto yyerrlab;

    if (yyn == YYFINAL)
        YYACCEPT;

    /* Shift the lookahead token.  */

    /* Discard the token being shifted unless it is eof.  */
    if (yychar != YYEOF)
        yychar = YYEMPTY;

    *++yyvsp = yylval;

    /* count tokens shifted since error; after three, turn off error status.  */
    if (yyerrstatus) yyerrstatus--;

    yystate = yyn;
    goto yynewstate;

/* Do the default action for the current state.  */
yydefault:

    yyn = script_yydefact[yystate];
    if (yyn == 0)
        goto yyerrlab;

/* Do a reduction.  yyn is the number of a rule to reduce with.  */
yyreduce:
    yylen = script_yyr2[yyn];
    if (yylen > 0)
        yyval = yyvsp[1 - yylen]; /* implement default value of the action */

    switch (yyn) {

case 1:
{
    yaccResult = node2_(yyval.s.val, yyvsp[0].s.val);
    break;
}
case 2:
{
    yyval.s.val = node2(SCR_AST_KIND_PRIMITIVE_EXPRESSION, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 3:
{
    yyval.s.val = node5(SCR_AST_KIND_BOOL_OR, yyval.s.val, node_pos(yyval.s.pos), yyvsp[0].s.val, node_pos(yyvsp[0].s.pos), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 4:
{
    yyval.s.val = node5(SCR_AST_KIND_BOOL_AND, yyval.s.val, node_pos(yyval.s.pos), yyvsp[0].s.val, node_pos(yyvsp[0].s.pos), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 5:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_BIT_OR), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 6:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_BIT_EX_OR), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 7:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_BIT_AND), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 8:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_EQUALITY), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 9:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_INEQUALITY), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 10:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_LESS), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 11:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_GREATER), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 12:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_LESS_EQUAL), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 13:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_GREATER_EQUAL), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 14:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_SHIFT_LEFT), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 15:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_SHIFT_RIGHT), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 16:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_PLUS), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 17:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_MINUS), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 18:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_MULTIPLY), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 19:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_DIVIDE), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 20:
{
    yyval.s.val = node4(SCR_AST_KIND_BINARY_OPERATOR, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_MOD), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 21:
{
    yyval.s.val = node2(SCR_AST_KIND_CAST_BOOL, yyvsp[0].s.val, node_pos(yyvsp[0].s.pos));
    break;
}
case 22:
{
    yyval.s.val = node2(SCR_AST_KIND_CAST_INT, yyvsp[0].s.val, node_pos(yyvsp[0].s.pos));
    break;
}
case 23:
{
    yyval.s.val = node2(SCR_AST_KIND_CAST_FLOAT, yyvsp[0].s.val, node_pos(yyvsp[0].s.pos));
    break;
}
case 24:
{
    yyval.s.val = node2(SCR_AST_KIND_CAST_STRING, yyvsp[0].s.val, node_pos(yyvsp[0].s.pos));
    break;
}
case 25:
{
    yyval.s.val = node2(SCR_AST_KIND_BOOL_NOT, yyvsp[0].s.val, node_pos(yyvsp[0].s.pos));
    break;
}
case 26:
{
    yyval.s.val = node2(SCR_AST_KIND_BOOL_COMPLEMENT, yyvsp[0].s.val, node_pos(yyvsp[0].s.pos));
    break;
}
case 27:
{
    yyval.s.val = node1(SCR_AST_KIND_FOR_CONDITION, yyval.s.val);
    break;
}
case 28:
{
    yyval.s.val = node0(SCRIPT_YY_EMPTY_LIST);
    break;
}
case 31:
{
    yyval.s.val = node3(SCR_AST_KIND_SCRIPT_FUNCTION_REF, yyval.s.val, yyvsp[0].s.val, node_pos(yyval.s.pos));
    script_pendingLoadCount++;
    break;
}
case 32:
{
    yyval.s.val = node2(SCR_AST_KIND_FUNCTION_REF, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 33:
{
    yyval.s.val = node3(SCR_AST_KIND_SCRIPT_FUNCTION_REF, yyval.s.val, yyvsp[0].s.val, node_pos(yyval.s.pos));
    script_pendingLoadCount++;
    yyval.s.pos = yyvsp[-1].s.pos;
    break;
}
case 34:
{
    yyval.s.val = node2(SCR_AST_KIND_FUNCTION_REF, yyvsp[0].s.val, node_pos(yyval.s.pos));
    break;
}
case 35:
{
    yyval.s.val = node2(SCR_AST_KIND_SCRIPT_FUNCTION_NAME, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 36:
{
    yyval.s.val = node2(SCR_AST_KIND_FUNCTION_POINTER_CALL, yyvsp[-2].s.val, node_pos(yyvsp[-2].s.pos));
    break;
}
case 37:
{
    yyval.s.val = node2(SCR_AST_KIND_FUNCTION_CALL, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 38:
{
    yyval.s.val = node3(SCR_AST_KIND_METHOD_CALL, yyvsp[0].s.val, node_pos(yyval.s.pos), node_pos(yyvsp[0].s.pos));
    yyval.s.pos = yyvsp[0].s.pos;
    break;
}
case 39:
{
    yyval.s.val = node3(SCR_AST_KIND_FUNCTION_CALL_VALUE, yyval.s.val, yyvsp[-1].s.val, node_pos(yyvsp[-2].s.pos));
    yyval.s.pos = yyvsp[-2].s.pos;
    break;
}
case 40:
{
    yyval.s.val = node5(SCR_AST_KIND_METHOD_CALL_VALUE, yyval.s.val, yyvsp[-3].s.val, yyvsp[-1].s.val, node_pos(yyval.s.pos), node_pos(yyvsp[-2].s.pos));
    yyval.s.pos = yyvsp[-2].s.pos;
    break;
}
case 41:
{
    yyval.s.val = node2(SCR_AST_KIND_EXPRESSION_LIST, yyvsp[-1].s.val, node_pos(yyval.s.pos));
    break;
}
case 42:
{
    yyval.s.val = node2(SCR_AST_KIND_INTEGER_LITERAL, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 43:
{
    yyval.s.val = node2(SCR_AST_KIND_FLOAT_LITERAL, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 44:
{
    yyval.s.val = node2(SCR_AST_KIND_NEGATED_INTEGER_LITERAL, yyvsp[0].s.val, node_pos(yyval.s.pos));
    break;
}
case 45:
{
    yyval.s.val = node2(SCR_AST_KIND_NEGATED_FLOAT_LITERAL, yyvsp[0].s.val, node_pos(yyval.s.pos));
    break;
}
case 46:
{
    yyval.s.val = node2(SCR_AST_KIND_STRING, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 47:
{
    yyval.s.val = node2(SCR_AST_KIND_ISTRING, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 48:
{
    yyval.s.val = node1(SCR_AST_KIND_CALL_VALUE, yyval.s.val);
    break;
}
case 49:
{
    yyval.s.val = node2(SCR_AST_KIND_REFERENCE_EXPRESSION, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 50:
{
    yyval.s.val = node1(SCR_AST_KIND_UNDEFINED, node_pos(yyval.s.pos));
    break;
}
case 51:
{
    yyval.s.val = node1(SCR_AST_KIND_SELF, node_pos(yyval.s.pos));
    break;
}
case 52:
{
    yyval.s.val = node1(SCR_AST_KIND_LEVEL, node_pos(yyval.s.pos));
    break;
}
case 53:
{
    yyval.s.val = node1(SCR_AST_KIND_ANIM, node_pos(yyval.s.pos));
    break;
}
case 54:
{
    yyval.s.val = node1(SCR_AST_KIND_GAME, node_pos(yyval.s.pos));
    break;
}
case 55:
{
    yyval.s.val = node2(SCR_AST_KIND_SIZE, yyval.s.val, node_pos(yyval.s.pos));
    yyval.s.pos = yyvsp[0].s.pos;
    break;
}
case 56:
{
    yyval.s.val = node2(SCR_AST_KIND_SCRIPT_FUNCTION_NAME, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 57:
{
    yyval.s.val = node0(SCR_AST_KIND_EMPTY_ARRAY);
    break;
}
case 58:
{
    yyval.s.val = node2(SCR_AST_KIND_ANIMATION, yyvsp[0].s.val, node_pos(yyvsp[0].s.pos));
    break;
}
case 59:
{
    yyval.s.val = node2(SCR_AST_KIND_FALSE, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 60:
{
    yyval.s.val = node2(SCR_AST_KIND_TRUE, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 61:
{
    yyval.s.val = node1(SCR_AST_KIND_ANIMTREE, node_pos(yyval.s.pos));
    break;
}
case 62:
{
    yyval.s.val = node4(SCR_AST_KIND_OBJECT_STRING_REF, yyval.s.val, yyvsp[0].s.val, node_pos(yyval.s.pos), node_pos(yyvsp[0].s.pos));
    yyval.s.pos = yyvsp[0].s.pos;
    break;
}
case 63:
{
    yyval.s.val = node4(SCR_AST_KIND_OBJECT_INDEX_OBJECT_REF, yyval.s.val, yyvsp[-1].s.val, node_pos(yyval.s.pos), node_pos(yyvsp[-1].s.pos));
    yyval.s.pos = yyvsp[-2].s.pos;
    break;
}
case 64:
{
    yyval.s.val = node2(SCR_AST_KIND_STRING_REF, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 65:
{
    yyval.s.val = node1(SCR_AST_KIND_CALL_STATEMENT, yyval.s.val);
    break;
}
case 66:
{
    yyval.s.val = node3(SCR_AST_KIND_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node_pos(yyvsp[-1].s.pos));
    break;
}
case 67:
{
    yyval.s.val = node2(SCR_AST_KIND_RETURN_VALUE_STATEMENT, yyvsp[0].s.val, node_pos(yyval.s.pos));
    break;
}
case 68:
{
    yyval.s.val = node1(SCR_AST_KIND_RETURN_STATEMENT, node_pos(yyval.s.pos));
    break;
}
case 69:
{
    yyval.s.val = node3(SCR_AST_KIND_WAIT_STATEMENT, yyvsp[0].s.val, node_pos(yyvsp[0].s.pos), node_pos(yyval.s.pos));
    break;
}
case 70:
{
    yyval.s.val = node2(SCR_AST_KIND_INC_STATEMENT, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 71:
{
    yyval.s.val = node2(SCR_AST_KIND_DEC_STATEMENT, yyval.s.val, node_pos(yyval.s.pos));
    break;
}
case 72:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_BIT_OR), node_pos(yyvsp[-1].s.pos));
    break;
}
case 73:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_BIT_EX_OR), node_pos(yyvsp[-1].s.pos));
    break;
}
case 74:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_BIT_AND), node_pos(yyvsp[-1].s.pos));
    break;
}
case 75:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_SHIFT_LEFT), node_pos(yyvsp[-1].s.pos));
    break;
}
case 76:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_SHIFT_RIGHT), node_pos(yyvsp[-1].s.pos));
    break;
}
case 77:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_PLUS), node_pos(yyvsp[-1].s.pos));
    break;
}
case 78:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_MINUS), node_pos(yyvsp[-1].s.pos));
    break;
}
case 79:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_MULTIPLY), node_pos(yyvsp[-1].s.pos));
    break;
}
case 80:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_DIVIDE), node_pos(yyvsp[-1].s.pos));
    break;
}
case 81:
{
    yyval.s.val = node4(SCR_AST_KIND_REF_ASSIGNMENT_STATEMENT, yyval.s.val, yyvsp[0].s.val, node1_(SCRIPT_OPCODE_MOD), node_pos(yyvsp[-1].s.pos));
    break;
}
case 82:
{
    yyval.s.val = node4(SCR_AST_KIND_WAITTILL_STATEMENT, yyval.s.val, yyvsp[-1].s.val, node_pos(yyval.s.pos), node_pos(yyvsp[-3].s.pos));
    break;
}
case 83:
{
    yyval.s.val = node4(SCR_AST_KIND_WAITTILLMATCH_STATEMENT, yyval.s.val, yyvsp[-1].s.val, node_pos(yyval.s.pos), node_pos(yyvsp[-3].s.pos));
    break;
}
case 84:
{
    yyval.s.val = node4(SCR_AST_KIND_NOTIFY_STATEMENT, yyval.s.val, yyvsp[-1].s.val, node_pos(yyval.s.pos), node_pos(yyvsp[-3].s.pos));
    break;
}
case 85:
{
    yyval.s.val = node4(SCR_AST_KIND_ENDON_STATEMENT, yyval.s.val, yyvsp[-1].s.val, node_pos(yyval.s.pos), node_pos(yyvsp[-1].s.pos));
    break;
}
case 86:
{
    yyval.s.val = node1(SCR_AST_KIND_BREAK_STATEMENT, node_pos(yyval.s.pos));
    break;
}
case 87:
{
    yyval.s.val = node1(SCR_AST_KIND_CONTINUE_STATEMENT, node_pos(yyval.s.pos));
    break;
}
case 88:
{
    yyval.s.val = node4(SCR_AST_KIND_DO_WHILE_STATEMENT, yyvsp[-4].s.val, yyvsp[-1].s.val, node_pos(yyvsp[-1].s.pos), node_pos(yyvsp[-3].s.pos));
    break;
}
case 89:
{
    yyval.s.val = node0(SCRIPT_YY_EMPTY_LIST);
    break;
}
case 92:
{
    yyval.s.val = node2(SCR_AST_KIND_STATEMENT_BLOCK, yyvsp[-1].s.val, node_pos(yyval.s.pos));
    break;
}
case 93:
{
    yyval.s.val = node3(SCR_AST_KIND_IF_STATEMENT, yyvsp[-2].s.val, yyvsp[0].s.val, node_pos(yyvsp[-2].s.pos));
    break;
}
case 94:
{
    yyval.s.val = node4(SCR_AST_KIND_IF_ELSE_STATEMENT, yyvsp[-4].s.val, yyvsp[-2].s.val, yyvsp[0].s.val, node_pos(yyvsp[-4].s.pos));
    break;
}
case 95:
{
    yyval.s.val = node4(SCR_AST_KIND_WHILE_STATEMENT, yyvsp[-2].s.val, yyvsp[0].s.val, node_pos(yyvsp[-2].s.pos), node_pos(yyval.s.pos));
    break;
}
case 96:
{
    yyval.s.val = node6(SCR_AST_KIND_FOR_STATEMENT, yyvsp[-5].s.val, yyvsp[-4].s.val, yyvsp[-2].s.val, yyvsp[0].s.val, node_pos(yyvsp[-4].s.pos), node_pos(yyval.s.pos));
    break;
}
case 97:
{
    yyval.s.val = node3(SCR_AST_KIND_SWITCH_STATEMENT, yyvsp[-2].s.val, yyvsp[0].s.val, node_pos(yyvsp[-2].s.pos));
    break;
}
case 98:
{
    yyval.s.val = node2(SCR_AST_KIND_DEVELOPER_STATEMENT_BLOCK, yyvsp[-1].s.val, node_pos(yyval.s.pos));
    break;
}
case 99:
{
    yyval.s.val = node0(SCRIPT_YY_EMPTY_LIST);
    break;
}
case 100:
{
    yyval.s.val = node2(SCR_AST_KIND_CASE_STATEMENT, yyvsp[-1].s.val, node_pos(yyval.s.pos));
    break;
}
case 101:
{
    yyval.s.val = node1(SCR_AST_KIND_DEFAULT_STATEMENT, node_pos(yyval.s.pos));
    break;
}
case 103:
{
    yyval.s.val = append_node(yyval.s.val, yyvsp[0].s.val);
    break;
}
case 104:
{
    yyval.s.val = linked_list_end(node0(SCRIPT_YY_EMPTY_LIST));
    break;
}
case 105:
{
    yyval.s.val = prepend_node(node2_(yyvsp[0].s.val, node_pos(yyvsp[0].s.pos)), yyval.s.val);
    break;
}
case 106:
{
    yyval.s.val = prepend_node(node2_(yyval.s.val, node_pos(yyval.s.pos)), node0(SCRIPT_YY_EMPTY_LIST));
    break;
}
case 107:
{
    yyval.s.val = node0(SCRIPT_YY_EMPTY_LIST);
    break;
}
case 108:
{
    yyval.s.val = append_node(yyval.s.val, node2_(yyvsp[0].s.val, node_pos(yyvsp[0].s.pos)));
    break;
}
case 109:
{
    yyval.s.val = append_node(linked_list_end(node0(SCRIPT_YY_EMPTY_LIST)), node2_(yyval.s.val, node_pos(yyval.s.pos)));
    break;
}
case 110:
{
    yyval.s.val = linked_list_end(node0(SCRIPT_YY_EMPTY_LIST));
    break;
}
case 111:
{
    yyval.s.val = append_node(yyval.s.val, node2_(yyvsp[0].s.val, node_pos(yyvsp[0].s.pos)));
    break;
}
case 112:
{
    yyval.s.val = append_node(linked_list_end(node0(SCRIPT_YY_EMPTY_LIST)), node2_(yyval.s.val, node_pos(yyval.s.pos)));
    break;
}
case 113:
{
    yyval.s.val = append_node(yyval.s.val, node2_(yyvsp[0].s.val, node_pos(yyvsp[0].s.pos)));
    break;
}
case 114:
{
    yyval.s.val = append_node(linked_list_end(node0(SCRIPT_YY_EMPTY_LIST)), node2_(yyval.s.val, node_pos(yyval.s.pos)));
    break;
}
case 115:
{
    yyval.s.val = prepend_node(node2_(yyvsp[0].s.val, node_pos(yyvsp[0].s.pos)), yyval.s.val);
    break;
}
case 116:
{
    yyval.s.val = prepend_node(node2_(yyval.s.val, node_pos(yyval.s.pos)), node0(SCRIPT_YY_EMPTY_LIST));
    break;
}
case 117:
{
    yyval.s.val = node4(SCR_AST_KIND_FUNCTION_DEFINITION, yyval.s.val, yyvsp[-4].s.val, yyvsp[-1].s.val, node_pos(yyval.s.pos));
    break;
}
case 118:
{
    yyval.s.val = node4(SCR_AST_KIND_DEVELOPER_FUNCTION_DEFINITION, yyvsp[-7].s.val, yyvsp[-5].s.val, yyvsp[-2].s.val, node_pos(yyvsp[-7].s.pos));
    break;
}
case 119:
{
    yyval.s.val = node2(SCR_AST_KIND_USING_ANIMTREE, yyvsp[-2].s.val, node_pos(yyvsp[-2].s.pos));
    break;
}
case 120:
{
    yyval.s.val = append_node(yyval.s.val, node2_(yyvsp[0].s.val, node_pos(yyvsp[0].s.pos)));
    break;
}
case 121:
{
    yyval.s.val = linked_list_end(node0(SCRIPT_YY_EMPTY_LIST));
    break;
}
case 122:
{
    yyval.s.val = node0(SCRIPT_YY_EMPTY_LIST);
    break;
}
case 123:
{
    yyval.s.val = append_node(yyval.s.val, yyvsp[-1].s.val);
    break;
}
case 124:
{
    yyval.s.val = linked_list_end(node0(SCRIPT_YY_EMPTY_LIST));
    break;
}

    }
    /* the action file gets copied in in place of this dollarsign */

    yyvsp -= yylen;
    yyssp -= yylen;

    *++yyvsp = yyval;

    /* Now "shift" the result of the reduction.
       Determine what state that goes to,
       based on the state we popped back to
       and the rule number reduced by.  */

    yyn = script_yyr1[yyn];

    yystate = script_yypgoto[yyn - YYNTBASE] + *yyssp;
    if (yystate >= 0 && yystate <= YYLAST && script_yycheck[yystate] == *yyssp)
        yystate = script_yytable[yystate];
    else
        yystate = script_yydefgoto[yyn - YYNTBASE];

    goto yynewstate;

yyerrlab:   /* here on detecting error */

    if (!yyerrstatus)
        /* If not already recovering from an error, report this error.  */
    {
        ++yynerrs;
        yyerror("parse error");
    }

    goto yyerrlab1;
yyerrlab1:   /* here on error raised explicitly by an action */

    if (yyerrstatus == 3) {
        /* if just tried and failed to reuse lookahead token after an error, discard it.  */

        /* return failure if at end of input */
        if (yychar == YYEOF)
            YYABORT;

        yychar = YYEMPTY;
    }

    /* Else will try to reuse lookahead token
       after shifting the error token.  */

    yyerrstatus = 3;		/* Each real token shifted decrements this */

    goto yyerrhandle;

yyerrdefault:  /* current state does not do anything special for the error token. */

yyerrpop:   /* pop the current state because it cannot handle the error token */

    if (yyssp == yyss) YYABORT;
    yyvsp--;
    yystate = *--yyssp;

yyerrhandle:

    yyn = script_yypact[yystate];
    if (yyn == YYFLAG)
        goto yyerrdefault;

    yyn += YYTERROR;
    if (yyn < 0 || yyn > YYLAST || script_yycheck[yyn] != YYTERROR)
        goto yyerrdefault;

    yyn = script_yytable[yyn];
    if (yyn < 0) {
        if (yyn == YYFLAG)
            goto yyerrpop;
        yyn = -yyn;
        goto yyreduce;
    } else if (yyn == 0)
        goto yyerrpop;

    if (yyn == YYFINAL)
        YYACCEPT;

    *++yyvsp = yylval;

    yystate = yyn;
    goto yynewstate;

yyacceptlab:
    /* YYACCEPT comes here.  */
    if (yyfree_stacks) {
        free(yyss);
        free(yyvs);
    }
    return 0;

yyabortlab:
    /* YYABORT comes here.  */
    if (yyfree_stacks) {
        free(yyss);
        free(yyvs);
    }
    return 1;
}

#endif

#if !defined(SCRIPT_YY_PARSE_C_PIECE) || SCRIPT_YY_PARSE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00493720..0x0049375d, which retail also inlines at
 * both yyparse error reports.
 * Name: generated parser callback yyerror. */
int yyerror(const char *s)
{
    if (yychar == YYEOF) {
        CompileError(g_last_out_pos, "unexpected end of file found");
    } else if (yychar != TOKEN_BAD) {
        CompileError(g_last_out_pos, "bad syntax");
    }

    return 0;
}
#endif
