#ifndef SCRIPT_YY_RUNTIME_C_DECLS
#define SCRIPT_YY_RUNTIME_C_DECLS
#define _POSIX_C_SOURCE 200809L

#include "compat/coduo_posix.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "script_runtime_host.h"

#include "script_error_reporting.h"
#include "script_yy_runtime.h"
#include "script_yy_tokens.h"

/* The generated scanner calls the CRT fileno function (retail 0x00493535),
 * not the stdio field macro. */
#undef fileno

/* Recovered generated Flex scanner runtime and game-specific lexer actions.
 * Primary Windows evidence:
 *   yylex                 0x00491fa0..0x00492e96
 *   yy_get_next_buffer    0x00493020..0x004931ba
 *   yy_get_previous_state 0x004931c0..0x00493282
 *   yy_try_NUL_trans      0x00493290..0x00493327
 *   yyrestart             0x00493330..0x004933b7
 *   yy_switch_to_buffer   0x004933c0..0x00493420
 *   yy_load_buffer_state  0x00493430..0x0049345c
 *   yy_create_buffer      0x00493460..0x004934df
 *   yy_delete_buffer      0x004934e0..0x00493510
 *   yy_init_buffer        0x00493520..0x00493555
 *   yy_flush_buffer       0x00493560..0x004935b3
 *   yy_scan_buffer        0x004935c0..0x0049362b
 *   yy_scan_string        0x00493630..0x00493653
 *   yy_scan_bytes         0x00493660..0x004936c5
 *   yy_fatal_error        0x004936d0..0x004936e9
 *   yy_flex_alloc         0x004936f0..0x004936f9
 *   yy_flex_realloc       0x00493700..0x0049370a
 *   yy_flex_free          0x00493710..0x00493717
 *   yyerror               0x00493720..0x0049375c
 * The generated DFA tables remain external data objects. */

/* Generated Flex 2.5.4 scanner constants. */
#define YY_BUF_SIZE 16384
#define YY_READ_BUF_SIZE 8192
#define YY_END_OF_BUFFER_CHAR 0
#define YY_EOB_CHAR_COUNT 2
#define YY_END_OF_BUFFER 94
#define YY_JAM_BASE 395
#define YY_JAM_STATE 244
#define YY_FIRST_TEMPLATE_STATE 245
#define YY_NUL_EC 1
#define YY_EXIT_FAILURE 2
#define YY_STATE_EOF(state) (YY_END_OF_BUFFER + (state) + 1)
#define YY_START ((yy_start - 1) / 2)
#define BEGIN yy_start = 1 + 2 *

#define YY_BUFFER_NEW 0
#define YY_BUFFER_NORMAL 1
#define YY_BUFFER_EOF_PENDING 2

#define EOB_ACT_CONTINUE_SCAN 0
#define EOB_ACT_END_OF_FILE 1
#define EOB_ACT_LAST_MATCH 2

/* Start conditions of the script grammar's lexer. */
#define INITIAL 0
#define SCRIPT_YY_SC_SCRIPT 1
#define SCRIPT_YY_SC_COMMENT 2

void yy_fatal_error(const char *message);
void *yy_flex_alloc(size_t size);
void *yy_flex_realloc(void *ptr, size_t size);
void yy_flex_free(void *ptr);
void yyrestart(FILE *inputFile);
void yy_load_buffer_state(void);
void yy_init_buffer(script_yy_buffer_t *buffer, FILE *inputFile);
void yy_flush_buffer(script_yy_buffer_t *buffer);
script_yy_buffer_t *yy_create_buffer(FILE *inputFile, int size);
void yy_switch_to_buffer(script_yy_buffer_t *buffer);
script_yy_buffer_t *yy_scan_buffer(char *base, uint32_t size);
script_yy_buffer_t *yy_scan_bytes(const char *bytes, int32_t length);
int yy_get_next_buffer(void);
int yy_get_previous_state(void);
int yy_try_NUL_trans(int yy_current_state);
int32_t yywrap(void);

/* Flex scanner state: file statics of the scr_yacc unit (C, so region 1 holds only internal-linkage objects).
 * Explicit-zero skeleton statics (yy_current_buffer, yy_c_buf_p, yy_start, yyin, yyout) are retail region 2
 * 0x0389fe50..0x0389fe63 in skeleton declaration order; yy_init's 1 is initialized data (script_yyInit). The
 * uninitialized ones are region 1 0x00b6acdc..0x00b6acff in c1-key order: yy_hold_char < yy_last_accepting_cpos <
 * g_last_out_pos < yy_n_chars < yaccResult < g_out_pos < in_ptr < yy_did_buffer_switch_on_eof <
 * yy_last_accepting_state. g_last_out_pos is a recovery name chosen for key order.
 * yy_c_buf_p's internal linkage lets c2 keep its value across the `*yy_cp = hold` char store at the top of yylex
 * (retail stores the hold char and yy_bp through the loaded pointer, 0x00492048/0x0049204a), which sets yylex's
 * ESI/EDI roles. */
static script_yy_buffer_t *yy_current_buffer = 0;
static uint8_t yy_hold_char;
static int32_t yy_n_chars;
static char *yy_c_buf_p = 0;
static int32_t yy_start = 0;
static qboolean yy_did_buffer_switch_on_eof;
static FILE *yyin = 0;
static FILE *yyout = 0;
static int32_t yy_last_accepting_state;
static char *yy_last_accepting_cpos;

/* The game's YY_INPUT and YY_USER_ACTION state: the source cursor and the token source positions. */
static char *in_ptr;
static uint32_t g_out_pos;
static uint32_t g_last_out_pos;

#define YY_FATAL_ERROR(msg) yy_fatal_error(msg)
#define YY_NEW_FILE yyrestart(yyin)
#define ECHO (void)fwrite(yytext, yyleng, 1, yyout)
#define yyterminate() return 0

/* The script source is read from a NUL-terminated memory cursor one line at
 * a time. */
#define YY_INPUT(buf, result, max_size) \
    { \
        char c = '*'; \
        int n; \
        for (n = 0; n < max_size && (c = *in_ptr++) != 0 && c != '\n'; ++n) \
            buf[n] = c; \
        if (c == '\n') \
            buf[n++] = c; \
        else if (c == 0) \
            --in_ptr; \
        result = n; \
    }

#define YY_USER_ACTION \
    { \
        yylval.source.sourcePos = g_out_pos; \
        g_last_out_pos = g_out_pos; \
        g_out_pos += yyleng; \
    }

#define YY_DO_BEFORE_ACTION \
    yytext = yy_bp; \
    yyleng = (int)(yy_cp - yy_bp); \
    yy_hold_char = *yy_cp; \
    *yy_cp = '\0'; \
    yy_c_buf_p = yy_cp;

#define YY_RULE_SETUP YY_USER_ACTION
#define YY_BREAK break;
#endif /* SCRIPT_YY_RUNTIME_C_DECLS */

#if !defined(SCRIPT_YY_RUNTIME_C_PIECE) || SCRIPT_YY_RUNTIME_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00491fa0..0x0049301f, the generated scanner with its
 * action jump table (0x00492e98). */
int yylex(void)
{
    register int yy_current_state;
    register char *yy_cp, *yy_bp;
    register int yy_act;

    if (script_yyInit) {
        script_yyInit = 0;

        if (!yy_start)
            yy_start = 1;

        if (!yyin)
            yyin = stdin;

        if (!yyout)
            yyout = stdout;

        if (!yy_current_buffer)
            yy_current_buffer = yy_create_buffer(yyin, YY_BUF_SIZE);

        yy_load_buffer_state();
    }

    while (1) {
        yy_cp = yy_c_buf_p;

        /* Support of yytext. */
        *yy_cp = yy_hold_char;

        /* yy_bp points to the position in yy_ch_buf of the start of
         * the current run. */
        yy_bp = yy_cp;

        yy_current_state = yy_start;
yy_match:
        do {
            register unsigned char yy_c = script_yyEc[(unsigned char)*yy_cp];
            if (script_yyAccept[yy_current_state]) {
                yy_last_accepting_state = yy_current_state;
                yy_last_accepting_cpos = yy_cp;
            }
            while (script_yyChk[script_yyBase[yy_current_state] + yy_c] != yy_current_state) {
                yy_current_state = (int)script_yyDef[yy_current_state];
                if (yy_current_state >= YY_FIRST_TEMPLATE_STATE)
                    yy_c = script_yyMeta[(unsigned int)yy_c];
            }
            yy_current_state = script_yyNxt[script_yyBase[yy_current_state] + (unsigned int)yy_c];
            ++yy_cp;
        } while (script_yyBase[yy_current_state] != YY_JAM_BASE);

yy_find_action:
        yy_act = script_yyAccept[yy_current_state];
        if (yy_act == 0) { /* have to back up */
            yy_cp = yy_last_accepting_cpos;
            yy_current_state = yy_last_accepting_state;
            yy_act = script_yyAccept[yy_current_state];
        }

        YY_DO_BEFORE_ACTION;

do_action: /* This label is used only to access EOF actions. */

        switch (yy_act) { /* beginning of action switch */
        case 0: /* must back up */
            /* undo the effects of YY_DO_BEFORE_ACTION */
            *yy_cp = yy_hold_char;
            yy_cp = yy_last_accepting_cpos;
            yy_current_state = yy_last_accepting_state;
            goto yy_find_action;

        case 1:
            YY_RULE_SETUP
            { }
            YY_BREAK
        case 2:
            YY_RULE_SETUP
            { BEGIN(SCRIPT_YY_SC_SCRIPT); }
            YY_BREAK
        case 3:
            YY_RULE_SETUP
            { }
            YY_BREAK
        case 4:
            YY_RULE_SETUP
            { }
            YY_BREAK
        case 5:
            YY_RULE_SETUP
            { }
            YY_BREAK
        case 6:
            YY_RULE_SETUP
            { BEGIN(SCRIPT_YY_SC_COMMENT); }
            YY_BREAK
        case 7:
            YY_RULE_SETUP
            { StringValue(yytext + 1, yyleng - 2); return TOKEN_STRING; }
            YY_BREAK
        case 8:
            YY_RULE_SETUP
            { StringValue(yytext + 2, yyleng - 3); return TOKEN_ISTRING; }
            YY_BREAK
        case 9:
            YY_RULE_SETUP
            return TOKEN_LEFT_CURLY;
            YY_BREAK
        case 10:
            YY_RULE_SETUP
            return TOKEN_RIGHT_CURLY;
            YY_BREAK
        case 11:
            YY_RULE_SETUP
            return TOKEN_LEFT_PAREN;
            YY_BREAK
        case 12:
            YY_RULE_SETUP
            return TOKEN_RIGHT_PAREN;
            YY_BREAK
        case 13:
            YY_RULE_SETUP
            return TOKEN_LEFT_BRACKET;
            YY_BREAK
        case 14:
            YY_RULE_SETUP
            return TOKEN_RIGHT_BRACKET;
            YY_BREAK
        case 15:
            YY_RULE_SETUP
            return TOKEN_BOOL_OR;
            YY_BREAK
        case 16:
            YY_RULE_SETUP
            return TOKEN_BOOL_AND;
            YY_BREAK
        case 17:
            YY_RULE_SETUP
            return TOKEN_BIT_OR;
            YY_BREAK
        case 18:
            YY_RULE_SETUP
            return TOKEN_BIT_EX_OR;
            YY_BREAK
        case 19:
            YY_RULE_SETUP
            return TOKEN_BIT_AND;
            YY_BREAK
        case 20:
            YY_RULE_SETUP
            return TOKEN_EQUALITY;
            YY_BREAK
        case 21:
            YY_RULE_SETUP
            return TOKEN_INEQUALITY;
            YY_BREAK
        case 22:
            YY_RULE_SETUP
            return TOKEN_LESS;
            YY_BREAK
        case 23:
            YY_RULE_SETUP
            return TOKEN_GREATER;
            YY_BREAK
        case 24:
            YY_RULE_SETUP
            return TOKEN_LESS_EQUAL;
            YY_BREAK
        case 25:
            YY_RULE_SETUP
            return TOKEN_GREATER_EQUAL;
            YY_BREAK
        case 26:
            YY_RULE_SETUP
            return TOKEN_SHIFT_LEFT;
            YY_BREAK
        case 27:
            YY_RULE_SETUP
            return TOKEN_SHIFT_RIGHT;
            YY_BREAK
        case 28:
            YY_RULE_SETUP
            return TOKEN_PLUS;
            YY_BREAK
        case 29:
            YY_RULE_SETUP
            return TOKEN_MINUS;
            YY_BREAK
        case 30:
            YY_RULE_SETUP
            return TOKEN_MULTIPLY;
            YY_BREAK
        case 31:
            YY_RULE_SETUP
            return TOKEN_DIVIDE;
            YY_BREAK
        case 32:
            YY_RULE_SETUP
            return TOKEN_MOD;
            YY_BREAK
        case 33:
            YY_RULE_SETUP
            return TOKEN_NOT;
            YY_BREAK
        case 34:
            YY_RULE_SETUP
            return TOKEN_COMPLEMENT;
            YY_BREAK
        case 35:
            YY_RULE_SETUP
            { IntegerValue(yytext); return TOKEN_INT; }
            YY_BREAK
        case 36:
            YY_RULE_SETUP
            { FloatValue(yytext); return TOKEN_FLOAT; }
            YY_BREAK
        case 37:
            YY_RULE_SETUP
            return TOKEN_COMMA;
            YY_BREAK
        case 38:
            YY_RULE_SETUP
            return TOKEN_DOT;
            YY_BREAK
        case 39:
            YY_RULE_SETUP
            return TOKEN_QUESTION;
            YY_BREAK
        case 40:
            YY_RULE_SETUP
            return TOKEN_COLON;
            YY_BREAK
        case 41:
            YY_RULE_SETUP
            return TOKEN_ASSIGN;
            YY_BREAK
        case 42:
            YY_RULE_SETUP
            return TOKEN_SEMICOLON;
            YY_BREAK
        case 43:
            YY_RULE_SETUP
            return TOKEN_HASH;
            YY_BREAK
        case 44:
            YY_RULE_SETUP
            return TOKEN_RETURN;
            YY_BREAK
        case 45:
            YY_RULE_SETUP
            return TOKEN_WAIT;
            YY_BREAK
        case 46:
            YY_RULE_SETUP
            return TOKEN_THREAD;
            YY_BREAK
        case 47:
            YY_RULE_SETUP
            return TOKEN_UNDEFINED;
            YY_BREAK
        case 48:
            YY_RULE_SETUP
            return TOKEN_SELF;
            YY_BREAK
        case 49:
            YY_RULE_SETUP
            return TOKEN_LEVEL;
            YY_BREAK
        case 50:
            YY_RULE_SETUP
            return TOKEN_GAME;
            YY_BREAK
        case 51:
            YY_RULE_SETUP
            return TOKEN_ANIM;
            YY_BREAK
        case 52:
            YY_RULE_SETUP
            return TOKEN_IF;
            YY_BREAK
        case 53:
            YY_RULE_SETUP
            return TOKEN_ELSE;
            YY_BREAK
        case 54:
            YY_RULE_SETUP
            return TOKEN_WHILE;
            YY_BREAK
        case 55:
            YY_RULE_SETUP
            return TOKEN_FOR;
            YY_BREAK
        case 56:
            YY_RULE_SETUP
            return TOKEN_INC;
            YY_BREAK
        case 57:
            YY_RULE_SETUP
            return TOKEN_DEC;
            YY_BREAK
        case 58:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_BITWISE_OR;
            YY_BREAK
        case 59:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_BITWISE_EXOR;
            YY_BREAK
        case 60:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_BITWISE_AND;
            YY_BREAK
        case 61:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_SHIFT_LEFT;
            YY_BREAK
        case 62:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_SHIFT_RIGHT;
            YY_BREAK
        case 63:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_PLUS;
            YY_BREAK
        case 64:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_MINUS;
            YY_BREAK
        case 65:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_MULT;
            YY_BREAK
        case 66:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_DIV;
            YY_BREAK
        case 67:
            YY_RULE_SETUP
            return TOKEN_ASSIGN_MOD;
            YY_BREAK
        case 68:
            YY_RULE_SETUP
            return TOKEN_BOOL_CAST;
            YY_BREAK
        case 69:
            YY_RULE_SETUP
            return TOKEN_INT_CAST;
            YY_BREAK
        case 70:
            YY_RULE_SETUP
            return TOKEN_FLOAT_CAST;
            YY_BREAK
        case 71:
            YY_RULE_SETUP
            return TOKEN_STRING_CAST;
            YY_BREAK
        case 72:
            YY_RULE_SETUP
            return TOKEN_SIZE;
            YY_BREAK
        case 73:
            YY_RULE_SETUP
            return TOKEN_USING_ANIMTREE;
            YY_BREAK
        case 74:
            YY_RULE_SETUP
            return TOKEN_ANIMTREE;
            YY_BREAK
        case 75:
            YY_RULE_SETUP
            return TOKEN_DOUBLE_COLON;
            YY_BREAK
        case 76:
            YY_RULE_SETUP
            return TOKEN_WAITTILL;
            YY_BREAK
        case 77:
            YY_RULE_SETUP
            return TOKEN_WAITTILLMATCH;
            YY_BREAK
        case 78:
            YY_RULE_SETUP
            return TOKEN_NOTIFY;
            YY_BREAK
        case 79:
            YY_RULE_SETUP
            return TOKEN_SWITCH;
            YY_BREAK
        case 80:
            YY_RULE_SETUP
            return TOKEN_CASE;
            YY_BREAK
        case 81:
            YY_RULE_SETUP
            return TOKEN_DEFAULT;
            YY_BREAK
        case 82:
            YY_RULE_SETUP
            return TOKEN_BREAK;
            YY_BREAK
        case 83:
            YY_RULE_SETUP
            return TOKEN_CONTINUE;
            YY_BREAK
        case 84:
            YY_RULE_SETUP
            return TOKEN_DO;
            YY_BREAK
        case 85:
            YY_RULE_SETUP
            return TOKEN_ENDON;
            YY_BREAK
        case 86:
            YY_RULE_SETUP
            return TOKEN_FALSE;
            YY_BREAK
        case 87:
            YY_RULE_SETUP
            return TOKEN_TRUE;
            YY_BREAK
        case 88:
            YY_RULE_SETUP
            return TOKEN_DEVELOPER_BEGIN;
            YY_BREAK
        case 89:
            YY_RULE_SETUP
            return TOKEN_DEVELOPER_END;
            YY_BREAK
        case 90:
            YY_RULE_SETUP
            { TextValue(yytext, yyleng); return TOKEN_NAME; }
            YY_BREAK
        case 91:
            YY_RULE_SETUP
            { TextValue(yytext, yyleng); return TOKEN_FILENAME; }
            YY_BREAK
        case 92:
            YY_RULE_SETUP
            { CompileError(g_last_out_pos, "bad token '%s'", yytext); return TOKEN_BAD; }
            YY_BREAK
        case 93:
            YY_RULE_SETUP
            ECHO;
            YY_BREAK
        case YY_STATE_EOF(INITIAL):
        case YY_STATE_EOF(SCRIPT_YY_SC_SCRIPT):
        case YY_STATE_EOF(SCRIPT_YY_SC_COMMENT):
            yyterminate();

        case YY_END_OF_BUFFER: {
            /* Amount of text matched not including the EOB char. */
            int yy_amount_of_matched_text = (int)(yy_cp - yytext) - 1;

            /* Undo the effects of YY_DO_BEFORE_ACTION. */
            *yy_cp = yy_hold_char;

            if (yy_current_buffer->bufferStatus == YY_BUFFER_NEW) {
                /* We're scanning a new file or input source. */
                yy_n_chars = yy_current_buffer->nChars;
                yy_current_buffer->inputFile = yyin;
                yy_current_buffer->bufferStatus = YY_BUFFER_NORMAL;
            }

            /* Note that here we test for yy_c_buf_p "<=" to the position
             * of the first EOB in the buffer, since yy_c_buf_p will
             * already have been incremented past the NUL character
             * (since all states make transitions on EOB to the
             * end-of-buffer state). */
            if (yy_c_buf_p <= &yy_current_buffer->chBuf[yy_n_chars]) {
                /* This was really a NUL. */
                int yy_next_state;

                yy_c_buf_p = yytext + yy_amount_of_matched_text;

                yy_current_state = yy_get_previous_state();

                /* Okay, we're now positioned to make the NUL
                 * transition. */
                yy_next_state = yy_try_NUL_trans(yy_current_state);

                yy_bp = yytext;

                if (yy_next_state) {
                    /* Consume the NUL. */
                    yy_cp = ++yy_c_buf_p;
                    yy_current_state = yy_next_state;
                    goto yy_match;
                } else {
                    yy_cp = yy_c_buf_p;
                    goto yy_find_action;
                }
            } else
                switch (yy_get_next_buffer()) {
                case EOB_ACT_END_OF_FILE: {
                    yy_did_buffer_switch_on_eof = 0;

                    if (yywrap()) {
                        /* Note: because we've taken care in
                         * yy_get_next_buffer() to have set up
                         * yytext, we can now set up
                         * yy_c_buf_p so that if some total
                         * hoser (like flex itself) wants to
                         * call the scanner after we return the
                         * YY_NULL, it'll still work - another
                         * YY_NULL will get returned. */
                        yy_c_buf_p = yytext;

                        yy_act = YY_STATE_EOF(YY_START);
                        goto do_action;
                    } else {
                        if (!yy_did_buffer_switch_on_eof)
                            YY_NEW_FILE;
                    }
                    break;
                }

                case EOB_ACT_CONTINUE_SCAN:
                    yy_c_buf_p = yytext + yy_amount_of_matched_text;

                    yy_current_state = yy_get_previous_state();

                    yy_cp = yy_c_buf_p;
                    yy_bp = yytext;
                    goto yy_match;

                case EOB_ACT_LAST_MATCH:
                    yy_c_buf_p = &yy_current_buffer->chBuf[yy_n_chars];

                    yy_current_state = yy_get_previous_state();

                    yy_cp = yy_c_buf_p;
                    yy_bp = yytext;
                    goto yy_find_action;
                }
            break;
        }

        default:
            YY_FATAL_ERROR("fatal flex scanner internal error--no action found");
        } /* end of action switch */
    } /* end of scanning one token */
} /* end of yylex */

/* yy_get_next_buffer - try to read in a new buffer
 *
 * Returns a code representing an action:
 *	EOB_ACT_LAST_MATCH -
 *	EOB_ACT_CONTINUE_SCAN - continue scanning from current position
 *	EOB_ACT_END_OF_FILE - end of file
 */
int yy_get_next_buffer(void)
{
    register char *dest = yy_current_buffer->chBuf;
    register char *source = yytext;
    register int number_to_move, i;
    int ret_val;

    if (yy_c_buf_p > &yy_current_buffer->chBuf[yy_n_chars + 1])
        YY_FATAL_ERROR("fatal flex scanner internal error--end of buffer missed");

    if (yy_current_buffer->fillBuffer == 0) { /* Don't try to fill the buffer, so this is an EOF. */
        if (yy_c_buf_p - yytext == 1) {
            /* We matched a single character, the EOB, so
             * treat this as a final EOF. */
            return EOB_ACT_END_OF_FILE;
        } else {
            /* We matched some text prior to the EOB, first
             * process it. */
            return EOB_ACT_LAST_MATCH;
        }
    }

    /* Try to read more data. */

    /* First move last chars to start of buffer. */
    number_to_move = (int)(yy_c_buf_p - yytext) - 1;

    for (i = 0; i < number_to_move; ++i)
        *(dest++) = *(source++);

    if (yy_current_buffer->bufferStatus == YY_BUFFER_EOF_PENDING)
        /* don't do the read, it's not guaranteed to return an EOF,
         * just force an EOF */
        yy_current_buffer->nChars = yy_n_chars = 0;

    else {
        int num_to_read = yy_current_buffer->bufSize - number_to_move - 1;

        while (num_to_read <= 0) { /* Not enough room in the buffer - grow it. */
            /* just a shorter name for the current buffer */
            script_yy_buffer_t *b = yy_current_buffer;

            int yy_c_buf_p_offset = (int)(yy_c_buf_p - b->chBuf);

            if (b->isOurBuffer) {
                int new_size = b->bufSize * 2;

                if (new_size <= 0)
                    b->bufSize += b->bufSize / 8;
                else
                    b->bufSize *= 2;

                b->chBuf = (char *)
                    /* Include room in for 2 EOB chars. */
                    yy_flex_realloc((void *)b->chBuf, b->bufSize + 2);
            } else
                /* Can't grow it, we don't own it. */
                b->chBuf = 0;

            if (!b->chBuf)
                YY_FATAL_ERROR("fatal error - scanner input buffer overflow");

            yy_c_buf_p = &b->chBuf[yy_c_buf_p_offset];

            num_to_read = yy_current_buffer->bufSize - number_to_move - 1;
        }

        if (num_to_read > YY_READ_BUF_SIZE)
            num_to_read = YY_READ_BUF_SIZE;

        /* Read in more data. */
        YY_INPUT((&yy_current_buffer->chBuf[number_to_move]), yy_n_chars, num_to_read);

        yy_current_buffer->nChars = yy_n_chars;
    }

    if (yy_n_chars == 0) {
        if (number_to_move == 0) {
            ret_val = EOB_ACT_END_OF_FILE;
            yyrestart(yyin);
        } else {
            ret_val = EOB_ACT_LAST_MATCH;
            yy_current_buffer->bufferStatus = YY_BUFFER_EOF_PENDING;
        }
    } else
        ret_val = EOB_ACT_CONTINUE_SCAN;

    yy_n_chars += number_to_move;
    yy_current_buffer->chBuf[yy_n_chars] = YY_END_OF_BUFFER_CHAR;
    yy_current_buffer->chBuf[yy_n_chars + 1] = YY_END_OF_BUFFER_CHAR;

    yytext = &yy_current_buffer->chBuf[0];

    return ret_val;
}

/* yy_get_previous_state - get the state just before the EOB char was reached */
int yy_get_previous_state(void)
{
    register int yy_current_state;
    register char *yy_cp;

    yy_current_state = yy_start;

    for (yy_cp = yytext; yy_cp < yy_c_buf_p; ++yy_cp) {
        register unsigned char yy_c = (*yy_cp ? script_yyEc[(unsigned char)*yy_cp] : YY_NUL_EC);
        if (script_yyAccept[yy_current_state]) {
            yy_last_accepting_state = yy_current_state;
            yy_last_accepting_cpos = yy_cp;
        }
        while (script_yyChk[script_yyBase[yy_current_state] + yy_c] != yy_current_state) {
            yy_current_state = (int)script_yyDef[yy_current_state];
            if (yy_current_state >= YY_FIRST_TEMPLATE_STATE)
                yy_c = script_yyMeta[(unsigned int)yy_c];
        }
        yy_current_state = script_yyNxt[script_yyBase[yy_current_state] + (unsigned int)yy_c];
    }

    return yy_current_state;
}

/* yy_try_NUL_trans - try to make a transition on the NUL character
 *
 * synopsis
 *	next_state = yy_try_NUL_trans( current_state );
 */
int yy_try_NUL_trans(int yy_current_state)
{
    register int yy_is_jam;
    register char *yy_cp = yy_c_buf_p;

    register unsigned char yy_c = YY_NUL_EC;
    if (script_yyAccept[yy_current_state]) {
        yy_last_accepting_state = yy_current_state;
        yy_last_accepting_cpos = yy_cp;
    }
    while (script_yyChk[script_yyBase[yy_current_state] + yy_c] != yy_current_state) {
        yy_current_state = (int)script_yyDef[yy_current_state];
        if (yy_current_state >= YY_FIRST_TEMPLATE_STATE)
            yy_c = script_yyMeta[(unsigned int)yy_c];
    }
    yy_current_state = script_yyNxt[script_yyBase[yy_current_state] + (unsigned int)yy_c];
    yy_is_jam = (yy_current_state == YY_JAM_STATE);

    return yy_is_jam ? 0 : yy_current_state;
}

void yyrestart(FILE *inputFile)
{
    if (yy_current_buffer == NULL) {
        yy_current_buffer =
            yy_create_buffer(yyin,
                                 YY_BUF_SIZE);
    }

    yy_init_buffer(yy_current_buffer, inputFile);
    yy_load_buffer_state();
}

/* Source: CoDUOMP.exe 0x004933c0..0x00493421.
 * Name: generated Flex function yy_switch_to_buffer. */
void yy_switch_to_buffer(script_yy_buffer_t *buffer)
{
    if (yy_current_buffer == buffer) {
        return;
    }

    if (yy_current_buffer != NULL) {
        *yy_c_buf_p = (char)yy_hold_char;
        yy_current_buffer->bufPos = yy_c_buf_p;
        yy_current_buffer->nChars = yy_n_chars;
    }

    yy_current_buffer = buffer;
    yy_load_buffer_state();
    yy_did_buffer_switch_on_eof = qtrue;
}

/* Source: CoDUOMP.exe 0x00493430..0x0049345d.
 * Name: generated Flex function yy_load_buffer_state. */
void yy_load_buffer_state(void)
{
    yy_n_chars = yy_current_buffer->nChars;
    yy_c_buf_p = yy_current_buffer->bufPos;
    yytext = yy_c_buf_p;
    yyin = yy_current_buffer->inputFile;
    yy_hold_char = (uint8_t)*yy_c_buf_p;
}

script_yy_buffer_t *yy_create_buffer(FILE *file, int size)
{
    script_yy_buffer_t *b;

    b = (script_yy_buffer_t *)yy_flex_alloc(sizeof(script_yy_buffer_t));
    if (!b)
        YY_FATAL_ERROR("out of dynamic memory in yy_create_buffer()");

    b->bufSize = size;

    /* yy_ch_buf has to be 2 characters longer than the size given because
     * we need to put in 2 end-of-buffer characters. */
    b->chBuf = (char *)yy_flex_alloc(b->bufSize + 2);
    if (!b->chBuf)
        YY_FATAL_ERROR("out of dynamic memory in yy_create_buffer()");

    b->isOurBuffer = 1;

    yy_init_buffer(b, file);

    return b;
}

/* Source: CoDUOMP.exe 0x004934e0..0x00493511.
 * Name: generated Flex function yy_delete_buffer. */
void yy_delete_buffer(script_yy_buffer_t *buffer)
{
    if (buffer == NULL) {
        return;
    }

    if (buffer == yy_current_buffer) {
        yy_current_buffer = NULL;
    }

    if (buffer->isOurBuffer != qfalse) {
        yy_flex_free(buffer->chBuf);
    }

    yy_flex_free(buffer);
}

/* Source: CoDUOMP.exe 0x00493520..0x00493556.
 * Name: generated Flex function yy_init_buffer. */
void yy_init_buffer(script_yy_buffer_t *buffer, FILE *inputFile)
{
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    yy_flush_buffer(buffer);
    buffer->inputFile = inputFile;
    buffer->fillBuffer = qtrue;
    buffer->isInteractive = inputFile ? (isatty(fileno(inputFile)) > 0) : 0;
}

void yy_flush_buffer(script_yy_buffer_t *buffer)
{
    if (buffer == NULL) {
        return;
    }

    buffer->nChars = 0;
    buffer->chBuf[0] = '\0';
    buffer->chBuf[1] = '\0';
    buffer->bufPos = buffer->chBuf;
    buffer->atBol = qtrue;
    buffer->bufferStatus = YY_BUFFER_NEW;

    if (buffer == yy_current_buffer) {
        yy_load_buffer_state();
    }
}

/* Source: CoDUOMP.exe 0x004935c0..0x0049362c.
 * Name: generated Flex function yy_scan_buffer. */
script_yy_buffer_t *yy_scan_buffer(char *base, uint32_t size)
{
    script_yy_buffer_t *buffer;

    if (size < YY_EOB_CHAR_COUNT ||
        base[size - 2] != '\0' || base[size - 1] != '\0') {
        return NULL;
    }

    buffer = yy_flex_alloc(sizeof(*buffer));
    if (buffer == NULL) {
        yy_fatal_error("out of dynamic memory in yy_scan_buffer()");
    }

    buffer->bufSize = (int32_t)size - YY_EOB_CHAR_COUNT;
    buffer->chBuf = base;
    buffer->bufPos = buffer->chBuf;
    buffer->isOurBuffer = qfalse;
    buffer->inputFile = NULL;
    buffer->nChars = buffer->bufSize;
    buffer->isInteractive = qfalse;
    buffer->atBol = qtrue;
    buffer->fillBuffer = qfalse;
    buffer->bufferStatus = YY_BUFFER_NEW;

    yy_switch_to_buffer(buffer);
    return buffer;
}

/* Source: CoDUOMP.exe 0x00493630..0x00493654.
 * Name: generated Flex function yy_scan_string. */
script_yy_buffer_t *yy_scan_string(const char *text)
{
    int32_t length = 0;
    while (text[length] != '\0') {
        ++length;
    }

    return yy_scan_bytes(text, length);
}

/* Source: CoDUOMP.exe 0x00493660..0x004936c6.
 * Name: generated Flex function yy_scan_bytes. */
script_yy_buffer_t *yy_scan_bytes(const char *bytes, int32_t length)
{
    uint32_t allocationSize;
    char *buffer;
    int32_t index;
    script_yy_buffer_t *state;

    allocationSize = (uint32_t)length + YY_EOB_CHAR_COUNT;
    buffer = yy_flex_alloc((size_t)allocationSize);
    if (buffer == NULL) {
        yy_fatal_error("out of dynamic memory in yy_scan_bytes()");
    }

    for (index = 0; index < length; ++index) {
        buffer[index] = bytes[index];
    }
    buffer[length] = buffer[length + 1] = '\0';

    state = yy_scan_buffer(buffer, allocationSize);
    if (state == NULL) {
        yy_fatal_error("bad buffer in yy_scan_bytes()");
    }

    state->isOurBuffer = qtrue;
    return state;
}

void yy_fatal_error(const char *message)
{
    fprintf(stderr, "%s\n", message);
    exit(2);
}

/* Source: CoDUOMP.exe 0x004936f0..0x004936fa.
 * Name: generated Flex function yy_flex_alloc. */
void *yy_flex_alloc(size_t size)
{
    return malloc(size);
}

/* Source: CoDUOMP.exe 0x00493700..0x0049370b.
 * Name: generated Flex function yy_flex_realloc. */
void *yy_flex_realloc(void *ptr, size_t size)
{
    return realloc(ptr, size);
}

/* Source: CoDUOMP.exe 0x00493710..0x00493718.
 * Name: generated Flex function yy_flex_free. */
void yy_flex_free(void *ptr)
{
    free(ptr);
}
#endif

#if !defined(SCRIPT_YY_RUNTIME_C_PIECE) || SCRIPT_YY_RUNTIME_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00493810..0x00493815.
 * Name and return type: same-module Mac symbol yywrap. */
int32_t yywrap(void)
{
    return 1;
}
#endif
