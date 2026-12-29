#include "precompiler.h"

#include "precompiler_float.h"
#include "precompiler_services.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void *GetMemory(size_t size);

#define PC_NUMBER_FLOAT_BASE 10.0L

/* Source: CoDUOMP.exe .data 0x005c53d8..0x005c564c. The 52 ordered
 * punctuation/subtype pairs and terminating null entry are present as one
 * contiguous original initializer. */
punctuation_t default_punctuations[] = {
    {">>=", PC_PUNCTUATION_SHIFT_RIGHT_ASSIGN, NULL},
    {"<<=", PC_PUNCTUATION_SHIFT_LEFT_ASSIGN, NULL},
    {"...", PC_PUNCTUATION_ELLIPSIS, NULL},
    {"##", PC_PUNCTUATION_TOKEN_PASTE, NULL},
    {"&&", PC_OPERATOR_LOGICAL_AND, NULL},
    {"||", PC_OPERATOR_LOGICAL_OR, NULL},
    {">=", PC_OPERATOR_GREATER_OR_EQUAL, NULL},
    {"<=", PC_OPERATOR_LESS_OR_EQUAL, NULL},
    {"==", PC_OPERATOR_EQUAL, NULL},
    {"!=", PC_OPERATOR_NOT_EQUAL, NULL},
    {"*=", PC_PUNCTUATION_MULTIPLY_ASSIGN, NULL},
    {"/=", PC_PUNCTUATION_DIVIDE_ASSIGN, NULL},
    {"%=", PC_PUNCTUATION_MODULO_ASSIGN, NULL},
    {"+=", PC_PUNCTUATION_ADD_ASSIGN, NULL},
    {"-=", PC_PUNCTUATION_SUBTRACT_ASSIGN, NULL},
    {"++", PC_OPERATOR_INCREMENT, NULL},
    {"--", PC_OPERATOR_DECREMENT, NULL},
    {"&=", PC_PUNCTUATION_BITWISE_AND_ASSIGN, NULL},
    {"|=", PC_PUNCTUATION_BITWISE_OR_ASSIGN, NULL},
    {"^=", PC_PUNCTUATION_BITWISE_XOR_ASSIGN, NULL},
    {">>", PC_OPERATOR_SHIFT_RIGHT, NULL},
    {"<<", PC_OPERATOR_SHIFT_LEFT, NULL},
    {"->", PC_PUNCTUATION_POINTER_MEMBER, NULL},
    {"::", PC_PUNCTUATION_SCOPE, NULL},
    {".*", PC_PUNCTUATION_MEMBER_POINTER, NULL},
    {"*", PC_OPERATOR_MULTIPLY, NULL},
    {"/", PC_OPERATOR_DIVIDE, NULL},
    {"%", PC_OPERATOR_MODULO, NULL},
    {"+", PC_OPERATOR_ADD, NULL},
    {"-", PC_OPERATOR_SUBTRACT, NULL},
    {"=", PC_PUNCTUATION_ASSIGN, NULL},
    {"&", PC_OPERATOR_BITWISE_AND, NULL},
    {"|", PC_OPERATOR_BITWISE_OR, NULL},
    {"^", PC_OPERATOR_BITWISE_XOR, NULL},
    {"~", PC_OPERATOR_BITWISE_NOT, NULL},
    {"!", PC_OPERATOR_LOGICAL_NOT, NULL},
    {">", PC_OPERATOR_GREATER, NULL},
    {"<", PC_OPERATOR_LESS, NULL},
    {".", PC_PUNCTUATION_PERIOD, NULL},
    {",", PC_PUNCTUATION_COMMA, NULL},
    {";", PC_PUNCTUATION_SEMICOLON, NULL},
    {":", PC_OPERATOR_TERNARY_COLON, NULL},
    {"?", PC_OPERATOR_TERNARY_QUESTION, NULL},
    {"(", PC_OPERATOR_OPEN_PARENTHESIS, NULL},
    {")", PC_OPERATOR_CLOSE_PARENTHESIS, NULL},
    {"{", PC_PUNCTUATION_OPEN_BRACE, NULL},
    {"}", PC_PUNCTUATION_CLOSE_BRACE, NULL},
    {"[", PC_PUNCTUATION_OPEN_BRACKET, NULL},
    {"]", PC_PUNCTUATION_CLOSE_BRACKET, NULL},
    {"\\", PC_PUNCTUATION_BACKSLASH, NULL},
    {"#", PC_PUNCTUATION_PREPROCESSOR, NULL},
    {"$", PC_PUNCTUATION_DOLLAR, NULL},
    {NULL, 0, NULL}
};

/* Source: CoDUOMP.exe 0x00447100..0x00447209.
 * Name: exact same-module Mac symbol SetScriptPunctuations. */
void SetScriptPunctuations(script_t *script, punctuation_t *punctuations)
{
    int i;
    punctuation_t *p, *lastp, *newp;

    if (!script->punctuationTable)
        script->punctuationTable = (punctuation_t **)GetMemory(
            PC_PUNCTUATION_BUCKET_COUNT * sizeof(punctuation_t *));
    memset(script->punctuationTable, 0,
           PC_PUNCTUATION_BUCKET_COUNT * sizeof(punctuation_t *));

    for (i = 0; punctuations[i].text; i++) {
        newp = &punctuations[i];
        lastp = NULL;
        for (p = script->punctuationTable[(unsigned int)newp->text[0]]; p;
             p = p->next) {
            if (strlen(p->text) < strlen(newp->text)) {
                newp->next = p;
                if (lastp)
                    lastp->next = newp;
                else
                    script->punctuationTable[(unsigned int)newp->text[0]] = newp;
                break;
            }
            lastp = p;
        }
        if (!p) {
            newp->next = NULL;
            if (lastp)
                lastp->next = newp;
            else
                script->punctuationTable[(unsigned int)newp->text[0]] = newp;
        }
    }
}

/* Source: CoDUOMP.exe 0x00447210..0x00447247.
 * Evidence: repaired executable-gap record.
 * Name: same-module family name PS_PunctuationStringForSubtype. */
const char *PS_PunctuationStringForSubtype(script_t *script, int num)
{
    int i;

    for (i = 0; script->punctuations[i].text; i++) {
        if (script->punctuations[i].subtype == num)
            return script->punctuations[i].text;
    }
    return "unkown punctuation";
}

/* Source: CoDUOMP.exe 0x00447250..0x004472b2.
 * Name: exact same-module Mac symbol ScriptError. */
void ScriptError(script_t *script, const char *format, ...)
{
    char message[PC_DIAGNOSTIC_CAPACITY];
    va_list args;
    if ((script->flags & PC_SCRIPT_FLAG_NO_ERRORS) != 0)
        return;

    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);

    Com_Printf("^1Error: file %s, line %d: %s\n",
               script->filename, script->line, message);
}

/* Source: CoDUOMP.exe 0x004472c0..0x00447322.
 * Name: exact same-module Mac symbol ScriptWarning. */
void ScriptWarning(script_t *script, const char *format, ...)
{
    char message[PC_DIAGNOSTIC_CAPACITY];
    va_list args;
    if ((script->flags & PC_SCRIPT_FLAG_NO_WARNINGS) != 0)
        return;

    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);

    Com_Printf("file %s, line %d: %s\n",
               script->filename, script->line, message);
}

/* Source: CoDUOMP.exe 0x00447330..0x0044735e.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PS_CreatePunctuationTable. */
void PS_CreatePunctuationTable(script_t *script,
                               punctuation_t *punctuations)
{
    if (punctuations)
        SetScriptPunctuations(script, punctuations);
    else
        SetScriptPunctuations(script, default_punctuations);
    if (punctuations)
        script->punctuations = punctuations;
    else
        script->punctuations = default_punctuations;
}

/* Source: CoDUOMP.exe 0x00447360..0x0044741e.
 * Name: exact same-module Mac symbol PS_ReadWhiteSpace. */
qboolean PS_ReadWhiteSpace(script_t *script)
{
    while (1) {
        /* skip white space; plain char compares signed (JG/JLE) */
        while (*script->scriptCursor <= ' ') {
            if (!*script->scriptCursor)
                return qfalse;
            if (*script->scriptCursor == '\n')
                script->line++;
            script->scriptCursor++;
        }
        /* skip comments */
        if (*script->scriptCursor == '/') {
            /* comments // */
            if (*(script->scriptCursor + 1) == '/') {
                script->scriptCursor++;
                do {
                    script->scriptCursor++;
                    if (!*script->scriptCursor)
                        return qfalse;
                } while (*script->scriptCursor != '\n');
                script->line++;
                script->scriptCursor++;
                if (!*script->scriptCursor)
                    return qfalse;
                continue;
            }
            /* comments slash-star */
            else if (*(script->scriptCursor + 1) == '*') {
                script->scriptCursor++;
                do {
                    script->scriptCursor++;
                    if (!*script->scriptCursor)
                        return qfalse;
                    if (*script->scriptCursor == '\n')
                        script->line++;
                } while (!(*script->scriptCursor == '*' && *(script->scriptCursor + 1) == '/'));
                script->scriptCursor++;
                if (!*script->scriptCursor)
                    return qfalse;
                script->scriptCursor++;
                if (!*script->scriptCursor)
                    return qfalse;
                continue;
            }
        }
        break;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00447420..0x004475ad.
 * and its
 * compiler-owned switch tables at 0x004475b0..0x0044763b.
 * Name: exact same-module Mac symbol PS_ReadEscapeCharacter. */
qboolean PS_ReadEscapeCharacter(script_t *script, char *out)
{
    int32_t c, val;

    /* step over the leading '\\' */
    script->scriptCursor++;
    /* determine the escape character; retail keeps Quake 3's case order */
    switch (*script->scriptCursor) {
    case '\\': c = '\\'; break;
    case 'n': c = '\n'; break;
    case 'r': c = '\r'; break;
    case 't': c = '\t'; break;
    case 'v': c = '\v'; break;
    case 'b': c = '\b'; break;
    case 'f': c = '\f'; break;
    case 'a': c = '\a'; break;
    case '\'': c = '\''; break;
    case '\"': c = '\"'; break;
    case '\?': c = '\?'; break;
    case 'x':
        script->scriptCursor++;
        for (val = 0;; script->scriptCursor++) {
            c = *script->scriptCursor;
            if (c >= '0' && c <= '9')
                c = c - '0';
            else if (c >= 'A' && c <= 'Z')
                c = c - 'A' + 10;
            else if (c >= 'a' && c <= 'z')
                c = c - 'a' + 10;
            else
                break;
            val = (val << 4) + c;
        }
        script->scriptCursor--;
        if (val > 0xff) {
            ScriptWarning(script, "too large value in escape character");
            val = 0xff;
        }
        c = val;
        break;
    default: /* decimal ASCII code, not octal */
        if (*script->scriptCursor < '0' || *script->scriptCursor > '9')
            ScriptError(script, "unknown escape char");
        for (val = 0;; script->scriptCursor++) {
            c = *script->scriptCursor;
            if (c >= '0' && c <= '9')
                c = c - '0';
            else
                break;
            val = val * 10 + c;
        }
        script->scriptCursor--;
        if (val > 0xff) {
            ScriptWarning(script, "too large value in escape character");
            val = 0xff;
        }
        c = val;
        break;
    }
    /* step over the escape character or the last digit of the number */
    script->scriptCursor++;
    *out = c;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00447640..0x0044779b.
 * Name: exact same-module Mac symbol PS_ReadString. */
qboolean PS_ReadString(script_t *script, token_t *token,
                       int32_t quote)
{
    int32_t len, tmpline;
    char *tmpscript_p;

    if (quote == '\"')
        token->type = PC_TOKEN_TYPE_STRING;
    else
        token->type = PC_TOKEN_TYPE_LITERAL;

    len = 0;
    /* leading quote */
    token->string[len++] = *script->scriptCursor++;
    while (1) {
        /* minus 2 because trailing double quote and zero have to be appended */
        if (len >= MAX_TOKEN_CHARS - 2) {
            ScriptError(script, "string longer than MAX_TOKEN = %d", MAX_TOKEN_CHARS);
            return qfalse;
        }
        /* if there is an escape character and escape characters inside a
         * string are allowed */
        if (*script->scriptCursor == '\\' && !(script->flags & PC_SCRIPT_FLAG_NO_STRING_ESCAPE_CHARS)) {
            if (!PS_ReadEscapeCharacter(script, &token->string[len])) {
                token->string[len] = 0;
                return qfalse;
            }
            len++;
        }
        /* if a trailing quote */
        else if (*script->scriptCursor == quote) {
            /* step over the double quote */
            script->scriptCursor++;
            /* if white spaces in a string are not allowed */
            if (script->flags & PC_SCRIPT_FLAG_NO_STRING_CONCAT)
                break;
            tmpscript_p = script->scriptCursor;
            tmpline = script->line;
            /* read unusefull stuff between possible two following strings */
            if (!PS_ReadWhiteSpace(script)) {
                script->scriptCursor = tmpscript_p;
                script->line = tmpline;
                break;
            }
            /* if there's no leading double quote */
            if (*script->scriptCursor != quote) {
                script->scriptCursor = tmpscript_p;
                script->line = tmpline;
                break;
            }
            /* step over the new leading double quote */
            script->scriptCursor++;
        } else {
            if (*script->scriptCursor == '\0') {
                token->string[len] = 0;
                ScriptError(script, "missing trailing quote");
                return qfalse;
            }
            if (*script->scriptCursor == '\n') {
                token->string[len] = 0;
                ScriptError(script, "newline inside string %s", token->string);
                return qfalse;
            }
            token->string[len++] = *script->scriptCursor++;
        }
    }
    /* trailing quote */
    token->string[len++] = quote;
    /* end string with a zero */
    token->string[len] = '\0';
    /* the sub type is the length of the string */
    token->subtype = len;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004477a0..0x00447816.
 * Name: exact same-module Mac symbol PS_ReadName. */
qboolean PS_ReadName(script_t *script, token_t *token)
{
    int32_t length = 0;
    char c;
    token->type = PC_TOKEN_TYPE_NAME;

    do {
        token->string[length++] = *script->scriptCursor++;
        if (length >= MAX_TOKEN_CHARS) {
            ScriptError(script, "name longer than MAX_TOKEN = %d",
                        MAX_TOKEN_CHARS);
            return qfalse;
        }
        c = *script->scriptCursor;
    } while ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
             (c >= '0' && c <= '9') || c == '_');

    token->string[length] = '\0';
    token->subtype = length;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00447820..0x00447977.
 * Name: exact same-module Mac symbol NumberValue. */
void NumberValue(const char *string, int32_t subtype,
                 uint32_t *intvalue, long double *floatvalue)
{
    /* Retail 0x00447820 converts both the decimal divisor and the integer
     * result as unsigned (FILD plus the 2^32 bias), as botlib's unsigned
     * long parameters do. */
    uint32_t dotfound = 0;

    *intvalue = 0;
    *floatvalue = 0;
    /* floating point number */
    if (subtype & PC_TOKEN_SUBTYPE_FLOAT) {
        while (*string) {
            if (*string == '.') {
                if (dotfound)
                    return;
                dotfound = 10;
                string++;
            }
            if (dotfound) {
                *floatvalue = *floatvalue + (double)(*string - '0') / (double)dotfound;
                dotfound *= 10;
            } else {
                *floatvalue = *floatvalue * 10.0 + (double)(*string - '0');
            }
            string++;
        }
        *intvalue = (uint32_t)*floatvalue;
    } else if (subtype & PC_TOKEN_SUBTYPE_DECIMAL) {
        while (*string)
            *intvalue = *intvalue * 10 + (*string++ - '0');
        *floatvalue = *intvalue;
    } else if (subtype & PC_TOKEN_SUBTYPE_HEX) {
        /* step over the leading 0x or 0X */
        string += 2;
        while (*string) {
            *intvalue <<= 4;
            if (*string >= 'a' && *string <= 'f')
                *intvalue += *string - 'a' + 10;
            else if (*string >= 'A' && *string <= 'F')
                *intvalue += *string - 'A' + 10;
            else
                *intvalue += *string - '0';
            string++;
        }
        *floatvalue = *intvalue;
    } else if (subtype & PC_TOKEN_SUBTYPE_OCTAL) {
        /* step over the first zero */
        string += 1;
        while (*string)
            *intvalue = (*intvalue << 3) + (*string++ - '0');
        *floatvalue = *intvalue;
    } else if (subtype & PC_TOKEN_SUBTYPE_BINARY) {
        /* step over the leading 0b or 0B */
        string += 2;
        while (*string)
            *intvalue = (*intvalue << 1) + (*string++ - '0');
        *floatvalue = *intvalue;
    }
}


/* Source: CoDUOMP.exe 0x00447980..0x00447c4b.
 * Name: exact same-module Mac symbol PS_ReadNumber. */
qboolean PS_ReadNumber(script_t *script, token_t *token)
{
    int32_t len = 0, i;
    int32_t octal, dot;
    char c;

    /* CoDUOMP.exe 0x00447983 writes only type; the incoming subtype is ORed
     * (PS_ReadToken clears the whole record first). */
    token->type = PC_TOKEN_TYPE_NUMBER;
    /* check for a hexadecimal number */
    if (*script->scriptCursor == '0' &&
        (*(script->scriptCursor + 1) == 'x' || *(script->scriptCursor + 1) == 'X')) {
        token->string[len++] = *script->scriptCursor++;
        token->string[len++] = *script->scriptCursor++;
        c = *script->scriptCursor;
        /* hexadecimal; the 'A'..'A' range is the botlib original */
        while ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'A')) {
            token->string[len++] = *script->scriptCursor++;
            if (len >= MAX_TOKEN_CHARS) {
                ScriptError(script, "hexadecimal number longer than MAX_TOKEN = %d", MAX_TOKEN_CHARS);
                return qfalse;
            }
            c = *script->scriptCursor;
        }
        token->subtype |= PC_TOKEN_SUBTYPE_HEX;
    }
    /* check for a binary number */
    else if (*script->scriptCursor == '0' &&
             (*(script->scriptCursor + 1) == 'b' || *(script->scriptCursor + 1) == 'B')) {
        token->string[len++] = *script->scriptCursor++;
        token->string[len++] = *script->scriptCursor++;
        c = *script->scriptCursor;
        /* binary */
        while (c == '0' || c == '1') {
            token->string[len++] = *script->scriptCursor++;
            if (len >= MAX_TOKEN_CHARS) {
                ScriptError(script, "binary number longer than MAX_TOKEN = %d", MAX_TOKEN_CHARS);
                return qfalse;
            }
            c = *script->scriptCursor;
        }
        token->subtype |= PC_TOKEN_SUBTYPE_BINARY;
    } else {
        /* decimal or octal integer or floating point number */
        octal = qfalse;
        dot = qfalse;
        if (*script->scriptCursor == '0')
            octal = qtrue;
        while (1) {
            c = *script->scriptCursor;
            if (c == '.')
                dot = qtrue;
            else if (c == '8' || c == '9')
                octal = qfalse;
            else if (c < '0' || c > '9')
                break;
            token->string[len++] = *script->scriptCursor++;
            if (len >= MAX_TOKEN_CHARS - 1) {
                ScriptError(script, "number longer than MAX_TOKEN = %d", MAX_TOKEN_CHARS);
                return qfalse;
            }
        }
        if (octal)
            token->subtype |= PC_TOKEN_SUBTYPE_OCTAL;
        else
            token->subtype |= PC_TOKEN_SUBTYPE_DECIMAL;
        if (dot)
            token->subtype |= PC_TOKEN_SUBTYPE_FLOAT;
    }
    for (i = 0; i < PC_NUMBER_SUFFIX_CHECK_COUNT; i++) {
        c = *script->scriptCursor;
        /* check for a LONG number */
        if ((c == 'l' || c == 'L') && !(token->subtype & PC_TOKEN_SUBTYPE_LONG)) {
            script->scriptCursor++;
            token->subtype |= PC_TOKEN_SUBTYPE_LONG;
        }
        /* check for an UNSIGNED number */
        else if ((c == 'u' || c == 'U') && !(token->subtype & (PC_TOKEN_SUBTYPE_UNSIGNED | PC_TOKEN_SUBTYPE_FLOAT))) {
            script->scriptCursor++;
            token->subtype |= PC_TOKEN_SUBTYPE_UNSIGNED;
        }
    }
    token->string[len] = '\0';
    NumberValue(token->string, token->subtype, &token->intValue, &token->floatValue);
    if (!(token->subtype & PC_TOKEN_SUBTYPE_FLOAT))
        token->subtype |= PC_TOKEN_SUBTYPE_INTEGER;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00447c50..0x00447d2b.
 * Evidence: repaired executable-gap record.
 * Name: same-family Mac symbol PS_ReadLiteral. */
qboolean PS_ReadLiteral(script_t *script, token_t *token)
{
    token->type = PC_TOKEN_TYPE_LITERAL;
    token->string[0] = *script->scriptCursor++;

    if (*script->scriptCursor == '\0') {
        ScriptError(script, "end of file before trailing '");
        return qfalse;
    }

    if (*script->scriptCursor == '\\') {
        if (PS_ReadEscapeCharacter(script, &token->string[1]) == qfalse)
            return qfalse;
    } else {
        token->string[1] = *script->scriptCursor++;
    }

    if (*script->scriptCursor != '\'') {
        ScriptWarning(script, "too many characters in literal, ignored");
        while (*script->scriptCursor != '\0' &&
               *script->scriptCursor != '\'' &&
               *script->scriptCursor != '\n') {
            ++script->scriptCursor;
        }
        /* Retail 0x00447cf9..0x00447cff steps over a found quote and then
         * still stores and skips the following byte (botlib original). */
        if (*script->scriptCursor == '\'')
            script->scriptCursor++;
    }

    token->string[2] = *script->scriptCursor++;
    token->string[3] = '\0';
    token->subtype = token->string[1];
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00447d30..0x00447dc6.
 * Name: exact same-module Mac symbol PS_ReadPunctuation. */
qboolean PS_ReadPunctuation(script_t *script, token_t *token)
{
    int len;
    const char *p;
    punctuation_t *punc;

    for (punc = script->punctuationTable[(unsigned int)*script->scriptCursor];
         punc; punc = punc->next) {
        p = punc->text;
        len = strlen(p);
        if (script->scriptCursor + len <= script->endCursor) {
            if (!strncmp(script->scriptCursor, p, len)) {
                strncpy(token->string, p, MAX_TOKEN_CHARS);
                script->scriptCursor += len;
                token->type = PC_TOKEN_TYPE_PUNCTUATION;
                token->subtype = punc->subtype;
                return qtrue;
            }
        }
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00447dd0..0x00447e42.
 * Name: exact same-module Mac symbol PS_ReadPrimitive. */
qboolean PS_ReadPrimitive(script_t *script,
                          token_t *token)
{
    int32_t len;

    len = 0;
    while (*script->scriptCursor > ' ' && *script->scriptCursor != ';') {
        if (len >= MAX_TOKEN_CHARS) {
            ScriptError(script, "primitive token longer than MAX_TOKEN = %d", MAX_TOKEN_CHARS);
            return qfalse;
        }
        token->string[len++] = *script->scriptCursor++;
    }
    token->string[len] = 0;
    /* copy the token into the script structure */
    memcpy(&script->token, token, sizeof(token_t));
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00447e50..0x00447fbe.
 * Name: exact same-module Mac symbol PS_ReadToken. */
qboolean PS_ReadToken(script_t *script, token_t *token)
{
    if (script->tokenAvailable) {
        script->tokenAvailable = qfalse;
        memcpy(token, &script->token, sizeof(token_t));
        return qtrue;
    }

    script->lastScriptCursor = script->scriptCursor;
    script->lastLine = script->line;
    memset(token, 0, sizeof(token_t));

    script->whitespaceStart = script->scriptCursor;
    token->whitespaceStart = script->scriptCursor;
    if (!PS_ReadWhiteSpace(script))
        return qfalse;

    script->whitespaceEnd = script->scriptCursor;
    token->whitespaceEnd = script->scriptCursor;
    token->line = script->line;
    token->linesCrossed = script->line - script->lastLine;

    if (*script->scriptCursor == '\"') {
        if (!PS_ReadString(script, token, '\"'))
            return qfalse;
    } else if (*script->scriptCursor == '\'') {
        if (!PS_ReadString(script, token, '\''))
            return qfalse;
    } else if ((*script->scriptCursor >= '0' && *script->scriptCursor <= '9') ||
               (*script->scriptCursor == '.' &&
                (*(script->scriptCursor + 1) >= '0' &&
                 *(script->scriptCursor + 1) <= '9'))) {
        if (!PS_ReadNumber(script, token))
            return qfalse;
    } else if (script->flags & PC_SCRIPT_FLAG_PRIMITIVE) {
        return PS_ReadPrimitive(script, token);
    } else if ((*script->scriptCursor >= 'a' && *script->scriptCursor <= 'z') ||
               (*script->scriptCursor >= 'A' && *script->scriptCursor <= 'Z') ||
               *script->scriptCursor == '_') {
        if (!PS_ReadName(script, token))
            return qfalse;
    } else if (!PS_ReadPunctuation(script, token)) {
        ScriptError(script, "can't read token");
        return qfalse;
    }

    memcpy(&script->token, token, sizeof(token_t));
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00447fc0..0x0044808e.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PS_ExpectTokenString. */
qboolean PS_ExpectTokenString(script_t *script, const char *string)
{
    token_t token;
    if (PS_ReadToken(script, &token) == qfalse) {
        ScriptError(script, "couldn't find expected %s", string);
        return qfalse;
    }

    if (strcmp(token.string, string)) {
        ScriptError(script, "expected %s, found %s", string, token.string);
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00448090..0x004483aa.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PS_ExpectTokenType. */
qboolean PS_ExpectTokenType(script_t *script, int32_t type,
                            int32_t subtype,
                            token_t *token)
{
    char str[MAX_TOKEN_CHARS];

    if (!PS_ReadToken(script, token)) {
        ScriptError(script, "couldn't read expected token");
        return qfalse;
    }

    if (token->type != type) {
        /* The PE does not initialize this buffer for an invalid type outside
         * the parser's five token kinds. Valid callers always select one. */
        if (type == PC_TOKEN_TYPE_STRING)
            strcpy(str, "string");
        else if (type == PC_TOKEN_TYPE_LITERAL)
            strcpy(str, "literal");
        else if (type == PC_TOKEN_TYPE_NUMBER)
            strcpy(str, "number");
        else if (type == PC_TOKEN_TYPE_NAME)
            strcpy(str, "name");
        else if (type == PC_TOKEN_TYPE_PUNCTUATION)
            strcpy(str, "punctuation");
        ScriptError(script, "expected a %s, found %s", str, token->string);
        return qfalse;
    }
    if (token->type == PC_TOKEN_TYPE_NUMBER) {
        if ((token->subtype & subtype) != subtype) {
            /* As above, retail leaves the buffer uninitialized when no radix
             * bit is requested. */
            if (subtype & PC_TOKEN_SUBTYPE_DECIMAL)
                strcpy(str, "decimal");
            if (subtype & PC_TOKEN_SUBTYPE_HEX)
                strcpy(str, "hex");
            if (subtype & PC_TOKEN_SUBTYPE_OCTAL)
                strcpy(str, "octal");
            if (subtype & PC_TOKEN_SUBTYPE_BINARY)
                strcpy(str, "binary");
            if (subtype & PC_TOKEN_SUBTYPE_LONG)
                strcat(str, " long");
            if (subtype & PC_TOKEN_SUBTYPE_UNSIGNED)
                strcat(str, " unsigned");
            if (subtype & PC_TOKEN_SUBTYPE_FLOAT)
                strcat(str, " float");
            if (subtype & PC_TOKEN_SUBTYPE_INTEGER)
                strcat(str, " integer");
            ScriptError(script, "expected %s, found %s", str, token->string);
            return qfalse;
        }
    } else if (token->type == PC_TOKEN_TYPE_PUNCTUATION) {
        if (subtype < 0) {
            ScriptError(script, "BUG: wrong punctuation subtype");
            return qfalse;
        }
        if (token->subtype != subtype) {
            /* Retail 0x00448348..0x0044836f passes the whole 12-byte
             * punctuation record by value for %s, indexed by the one-based
             * subtype (apparent original-source bug, as in botlib). */
            ScriptError(script, "expected %s, found %s",
                        script->punctuations[subtype], token->string);
            return qfalse;
        }
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004483b0..0x004483d4.
 * Name: same-family symbol PS_ReadTokenOrError. */
qboolean PS_ReadTokenOrError(script_t *script,
                             token_t *token)
{
    if (PS_ReadToken(script, token) == qfalse) {
        ScriptError(script, "couldn't read expected token");
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004483e0..0x0044847c.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_CheckTokenString. */
qboolean PS_CheckTokenString(script_t *script, const char *string)
{
    token_t token;
    if (PS_ReadToken(script, &token) == qfalse)
        return qfalse;

    if (strcmp(token.string, string) == 0)
        return qtrue;

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    script->scriptCursor = script->lastScriptCursor;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00448480..0x00448513.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_CheckTokenType. */
qboolean PS_CheckTokenType(script_t *script, int32_t type,
                           int32_t subtype,
                           token_t *token)
{
    token_t readToken;
    if (PS_ReadToken(script, &readToken) == qfalse)
        return qfalse;

    if (readToken.type == type &&
        (readToken.subtype & subtype) == subtype) {
        memcpy(token, &readToken, sizeof(*token));
        return qtrue;
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    script->scriptCursor = script->lastScriptCursor;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00448520..0x004485c9.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_SkipUntilString. */
qboolean PS_SkipUntilString(script_t *script, const char *string)
{
    token_t token;

    while (PS_ReadToken(script, &token)) {
        if (!strcmp(token.string, string))
            return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004485d0..0x004485db.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_UnreadLastToken. */
void PS_UnreadLastToken(script_t *script)
{
    script->tokenAvailable = qtrue;
}

/* Source: CoDUOMP.exe 0x004485e0..0x004485fe.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_UnreadToken. */
void PS_UnreadToken(script_t *script,
                    const token_t *token)
{
    memcpy(&script->token, token, sizeof(script->token));
    script->tokenAvailable = qtrue;
}

/* Source: CoDUOMP.exe 0x00448600..0x0044861b.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_ReadWhitespaceChar. The PE writes only AL on
 * both returns, proving that this client build's return type is one byte. */
char PS_ReadWhitespaceChar(script_t *script)
{
    if (script->whitespaceStart != script->whitespaceEnd)
        return *script->whitespaceStart++;
    return '\0';
}

/* Source: CoDUOMP.exe 0x00448620..0x00448664.
 * Name: exact same-module Mac symbol StripDoubleQuotes. */
void StripDoubleQuotes(char *string)
{
    if (*string == '"')
        strcpy(string, string + 1);
    if (string[strlen(string) - 1] == '"')
        string[strlen(string) - 1] = '\0';
}

/* Source: CoDUOMP.exe 0x00448670..0x004486b4.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol StripSingleQuotes. */
void StripSingleQuotes(char *string)
{
    if (*string == '\'')
        strcpy(string, string + 1);
    if (string[strlen(string) - 1] == '\'')
        string[strlen(string) - 1] = '\0';
}

/* Source: CoDUOMP.exe 0x004486c0..0x0044877b.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_ReadFloat. */
double PS_ReadFloat(script_t *script)
{
    token_t token;
    double sign = 1.0;

    (void)PS_ReadTokenOrError(script, &token);
    if (strcmp(token.string, "-") == 0) {
        sign = -1.0;
        (void)PS_ExpectTokenType(script, PC_TOKEN_TYPE_NUMBER,
                                 PC_TOKEN_SUBTYPE_NONE, &token);
    } else if (token.type != PC_TOKEN_TYPE_NUMBER) {
        ScriptError(script, "expected float value, found %s\n",
                    token.string);
    }

    return sign * token.floatValue;
}


/* Source: CoDUOMP.exe 0x00448780..0x00448847.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_ReadInteger. */
int32_t PS_ReadInteger(script_t *script)
{
    token_t token;
    int32_t sign = 1;

    (void)PS_ReadTokenOrError(script, &token);
    if (strcmp(token.string, "-") == 0) {
        sign = -1;
        (void)PS_ExpectTokenType(script, PC_TOKEN_TYPE_NUMBER,
                                 PC_TOKEN_SUBTYPE_INTEGER, &token);
    } else if (token.type != PC_TOKEN_TYPE_NUMBER ||
               token.subtype == PC_TOKEN_SUBTYPE_FLOAT) {
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        ScriptError(script, "expected integer value, found %s\n",
                    token.string);
    }

    return sign * token.intValue;
}

/* Source: CoDUOMP.exe 0x00448850..0x00448857.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol SetScriptFlags. */
void SetScriptFlags(script_t *script, int32_t flags)
{
    script->flags = flags;
}

/* Source: CoDUOMP.exe 0x00448860..0x00448867.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol GetScriptFlags. */
int32_t GetScriptFlags(const script_t *script)
{
    return script->flags;
}

/* Source: CoDUOMP.exe 0x00448870..0x004488b9.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol ResetScript. */
void ResetScript(script_t *script)
{
    script->scriptCursor = script->buffer;
    script->lastScriptCursor = script->buffer;
    script->whitespaceStart = NULL;
    script->whitespaceEnd = NULL;
    script->tokenAvailable = qfalse;
    script->line = 1;
    script->lastLine = 1;
    memset(&script->token, 0, sizeof(script->token));
}

/* Source: CoDUOMP.exe 0x004488c0..0x004488d0.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol EndOfScript. */
qboolean EndOfScript(script_t *script)
{
    return script->scriptCursor >= script->endCursor ? qtrue : qfalse;
}

/* Source: CoDUOMP.exe 0x004488d0..0x004488dd.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_LinesCrossed. */
int32_t PS_LinesCrossed(const script_t *script)
{
    return script->line - script->lastLine;
}

/* Source: CoDUOMP.exe 0x004488e0..0x00448944.
 * Evidence: repaired executable-gap record.
 * Name: same-family symbol PS_FindStringInScript. */
qboolean PS_FindStringInScript(script_t *script, const char *string)
{
    const char first = string[0];
    const size_t length = strlen(string);

    while (PS_ReadWhiteSpace(script) != qfalse) {
        if (*script->scriptCursor == first &&
            strncmp(script->scriptCursor, string, length) == 0) {
            return qtrue;
        }
        ++script->scriptCursor;
    }
    return qfalse;
}
