#ifndef PRECOMPILER_CORE_C_DECLS
#define PRECOMPILER_CORE_C_DECLS
#include "precompiler.h"

#include "precompiler_services.h"
#include "q_string.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void *GetMemory(size_t size);
void FreeMemory(void *memory);

#define PATHSEPERATOR_STR "\\"
#endif /* PRECOMPILER_CORE_C_DECLS */

#if !defined(PRECOMPILER_CORE_C_PIECE) || PRECOMPILER_CORE_C_PIECE == 1
/* Original Windows live copied-token count at 0x04927e84. */
int32_t numtokens;

/* Source: CoDUOMP.exe 0x00442870..0x004428d2.
 * Name: exact same-module Mac symbol SourceError. */
void SourceError(source_t *source, const char *format, ...)
{
    char message[PC_DIAGNOSTIC_CAPACITY];
    va_list args;

    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);

    Com_Printf("^1Error: file %s, line %d: %s\n",
               source->scriptStack->filename,
               source->scriptStack->line, message);
}

/* Source: CoDUOMP.exe 0x004428e0..0x00442942.
 * Name: exact same-module Mac symbol SourceWarning. */
void SourceWarning(source_t *source, const char *format, ...)
{
    char message[PC_DIAGNOSTIC_CAPACITY];
    va_list args;

    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);

    Com_Printf("file %s, line %d: %s\n",
               source->scriptStack->filename,
               source->scriptStack->line, message);
}

/* Source: CoDUOMP.exe 0x00442950..0x004429b7.
 * Name: exact same-module Mac symbol PC_PushIndent. */
void PC_PushIndent(source_t *source, int32_t type, qboolean skip)
{
    indent_t *indent;
    indent = GetMemory(sizeof(*indent));
    indent->type = type;
    indent->script = source->scriptStack;
    indent->skip = (skip != 0);
    source->skip += indent->skip;
    indent->next = source->indentStack;
    source->indentStack = indent;
}

/* Source: CoDUOMP.exe 0x004429c0..0x00442a28.
 * Name: exact same-module Mac symbol PC_PopIndent. */
void PC_PopIndent(source_t *source, int32_t *type, qboolean *skip)
{
    indent_t *indent;
    *type = PC_INDENT_TYPE_NONE;
    *skip = qfalse;

    indent = source->indentStack;
    if (indent == NULL)
        return;
    /* must be an indent from the current script */
    if (source->indentStack->script != source->scriptStack)
        return;

    *type = indent->type;
    *skip = indent->skip;
    source->indentStack = source->indentStack->next;
    source->skip -= indent->skip;
    FreeMemory(indent);
}

/* Source: CoDUOMP.exe 0x00442a30..0x00442a85.
 * Name: exact same-module Mac symbol PC_PushScript. */
void PC_PushScript(source_t *source, script_t *script)
{
    script_t *s;

    for (s = source->scriptStack; s; s = s->next) {
        if (!Q_stricmp(s->filename, script->filename)) {
            SourceError(source, "%s recursively included", script->filename);
            return;
        }
    }
    script->next = source->scriptStack;
    source->scriptStack = script;
}

/* Source: CoDUOMP.exe 0x00442a90. Name: exact same-module Mac symbol
 * PC_InitTokenHeap. This build has no separate token-pool initialization. */
void PC_InitTokenHeap(void)
{
}

/* Source: CoDUOMP.exe 0x00442aa0..0x00442b0f.
 * Name: exact same-module Mac symbol PC_CopyToken. */
token_t *PC_CopyToken(const token_t *token)
{
    token_t *copy;
    copy = GetMemory(sizeof(*copy));
    if (copy == NULL) {
        Com_Error(ERR_FATAL, "EXE_ERR_OUT_OF_MEMORY");
        return NULL;
    }

    memcpy(copy, token, sizeof(*copy));
    copy->next = NULL;
    ++numtokens;
    return copy;
}

/* Source: CoDUOMP.exe 0x00442b10..0x00442b2d.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PC_FreeToken. */
void PC_FreeToken(token_t *token)
{
    FreeMemory(token);
    --numtokens;
}

/* Source: CoDUOMP.exe 0x00442b30..0x00442c91.
 * Name: exact same-module Mac symbol PC_ReadSourceToken. */
qboolean PC_ReadSourceToken(source_t *source,
                            token_t *token)
{
    token_t *t;
    script_t *script;
    int32_t type;
    qboolean skip;

    /* if there's no token already available */
    while (!source->tokens) {
        /* if there's a token to read from the script */
        if (PS_ReadToken(source->scriptStack, token))
            return qtrue;
        /* if at the end of the script */
        if (EndOfScript(source->scriptStack)) {
            /* remove all indents of the script */
            while (source->indentStack && source->indentStack->script == source->scriptStack) {
                SourceWarning(source, "missing #endif");
                PC_PopIndent(source, &type, &skip);
            }
        }
        /* if this was the initial script */
        if (!source->scriptStack->next)
            return qfalse;
        /* remove the script and return to the last one */
        script = source->scriptStack;
        source->scriptStack = source->scriptStack->next;
        FreeScript(script);
    }
    /* copy the already available token */
    memcpy(token, source->tokens, sizeof(token_t));
    /* free the read token */
    t = source->tokens;
    source->tokens = source->tokens->next;
    PC_FreeToken(t);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00442ca0..0x00442cc0.
 * Name: exact same-module Mac symbol PC_UnreadSourceToken. */
qboolean PC_UnreadSourceToken(source_t *source,
                              const token_t *token)
{
    token_t *copy = PC_CopyToken(token);
    copy->next = source->tokens;
    source->tokens = copy;
    return qtrue;
}
#endif

#if !defined(PRECOMPILER_CORE_C_PIECE) || PRECOMPILER_CORE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00446360..0x0044652f.
 * Name: exact same-module Mac symbol PC_ReadToken. */
qboolean PC_ReadToken(source_t *source, token_t *token)
{
    define_t *define;

    while (1) {
        if (!PC_ReadSourceToken(source, token))
            return qfalse;
        /* check for precompiler directives */
        if (token->type == PC_TOKEN_TYPE_PUNCTUATION && *token->string == '#') {
            /* read the precompiler directive */
            if (!PC_ReadDirective(source))
                return qfalse;
            continue;
        }
        if (token->type == PC_TOKEN_TYPE_PUNCTUATION && *token->string == '$') {
            /* read the precompiler directive */
            if (!PC_ReadDollarDirective(source))
                return qfalse;
            continue;
        }
        /* recursively concatenate strings that are behind each other still
         * resolving defines */
        if (token->type == PC_TOKEN_TYPE_STRING) {
            token_t newtoken;
            if (PC_ReadToken(source, &newtoken)) {
                if (newtoken.type == PC_TOKEN_TYPE_STRING) {
                    token->string[strlen(token->string) - 1] = '\0';
                    if (strlen(token->string) + strlen(newtoken.string + 1) + 1 >= MAX_TOKEN_CHARS) {
                        SourceError(source, "string longer than MAX_TOKEN %d\n", MAX_TOKEN_CHARS);
                        return qfalse;
                    }
                    strcat(token->string, newtoken.string + 1);
                } else {
                    PC_UnreadSourceToken(source, &newtoken);
                }
            }
        }
        /* if skipping source because of conditional compilation */
        if (source->skip)
            continue;
        /* if the token is a name */
        if (token->type == PC_TOKEN_TYPE_NAME) {
            /* check if the name is a define macro */
            define = PC_FindHashedDefine(source->defineHash, token->string);
            /* if it is a define macro */
            if (define) {
                /* expand the defined macro */
                if (!PC_ExpandDefineIntoSource(source, token, define))
                    return qfalse;
                continue;
            }
        }
        /* copy token for unreading */
        memcpy(&source->token, token, sizeof(token_t));
        /* found a token */
        return qtrue;
    }
}

/* Source: CoDUOMP.exe 0x00446530..0x00446605.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PC_ExpectTokenString. */
qboolean PC_ExpectTokenString(source_t *source, const char *string)
{
    token_t token;
    if (PC_ReadToken(source, &token) == qfalse) {
        SourceError(source, "couldn't find expected %s", string);
        return qfalse;
    }

    if (strcmp(token.string, string)) {
        SourceError(source, "expected %s, found %s", string, token.string);
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00446610..0x004468ef.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PC_ExpectTokenType. */
qboolean PC_ExpectTokenType(source_t *source, int32_t type,
                            int32_t subtype,
                            token_t *token)
{
    char expected[MAX_TOKEN_CHARS];

    if (PC_ReadToken(source, token) == qfalse) {
        SourceError(source, "couldn't read expected token");
        return qfalse;
    }

    if (token->type != type) {
        expected[0] = '\0';
        if (type == PC_TOKEN_TYPE_STRING)
            strcpy(expected, "string");
        else if (type == PC_TOKEN_TYPE_LITERAL)
            strcpy(expected, "literal");
        else if (type == PC_TOKEN_TYPE_NUMBER)
            strcpy(expected, "number");
        else if (type == PC_TOKEN_TYPE_NAME)
            strcpy(expected, "name");
        else if (type == PC_TOKEN_TYPE_PUNCTUATION)
            strcpy(expected, "punctuation");

        SourceError(source, "expected a %s, found %s", expected,
                    token->string);
        return qfalse;
    }

    if (token->type == PC_TOKEN_TYPE_NUMBER) {
        if ((token->subtype & subtype) != subtype) {
            /* Every numeric subtype accepted by this parser includes one radix
             * bit. The PE begins by copying that radix name; it does not clear
             * this buffer on the impossible no-radix path. */
            if ((subtype & PC_TOKEN_SUBTYPE_DECIMAL) != 0)
                strcpy(expected, "decimal");
            if ((subtype & PC_TOKEN_SUBTYPE_HEX) != 0)
                strcpy(expected, "hex");
            if ((subtype & PC_TOKEN_SUBTYPE_OCTAL) != 0)
                strcpy(expected, "octal");
            if ((subtype & PC_TOKEN_SUBTYPE_BINARY) != 0)
                strcpy(expected, "binary");
            if ((subtype & PC_TOKEN_SUBTYPE_LONG) != 0)
                strcat(expected, " long");
            if ((subtype & PC_TOKEN_SUBTYPE_UNSIGNED) != 0)
                strcat(expected, " unsigned");
            if ((subtype & PC_TOKEN_SUBTYPE_FLOAT) != 0)
                strcat(expected, " float");
            if ((subtype & PC_TOKEN_SUBTYPE_INTEGER) != 0)
                strcat(expected, " integer");

            SourceError(source, "expected %s, found %s", expected,
                        token->string);
            return qfalse;
        }
    } else if (token->type == PC_TOKEN_TYPE_PUNCTUATION) {
        if (token->subtype != subtype) {
            SourceError(source, "found %s", token->string);
            return qfalse;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004468f0..0x00446914.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PC_ExpectAnyToken. */
qboolean PC_ExpectAnyToken(source_t *source,
                           token_t *token)
{
    if (PC_ReadToken(source, token) == qfalse) {
        SourceError(source, "couldn't read expected token");
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00446920..0x004469cd.
 * Name: exact same-module Mac symbol PC_CheckTokenString. */
qboolean PC_CheckTokenString(source_t *source, const char *string)
{
    token_t token;
    if (PC_ReadToken(source, &token) == qfalse)
        return qfalse;

    if (strcmp(token.string, string) == 0)
        return qtrue;

    (void)PC_UnreadSourceToken(source, &token);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004469d0..0x00446a78.
 * Evidence: repaired executable-gap record.
 * Name: role-proven PC_CheckTokenType. */
qboolean PC_CheckTokenType(source_t *source, int32_t type,
                           int32_t subtype,
                           token_t *token)
{
    token_t readToken;
    if (PC_ReadToken(source, &readToken) == qfalse)
        return qfalse;

    if (readToken.type == type &&
        (readToken.subtype & subtype) == subtype) {
        memcpy(token, &readToken, sizeof(*token));
        return qtrue;
    }

    (void)PC_UnreadSourceToken(source, &readToken);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00446a80..0x00446b2b.
 * Evidence: repaired executable-gap record.
 * Name: role-proven PC_SkipUntilString. */
qboolean PC_SkipUntilString(source_t *source, const char *string)
{
    token_t token;

    while (PC_ReadToken(source, &token)) {
        if (!strcmp(token.string, string))
            return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00446b30..0x00446b51.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PC_UnreadToken. */
void PC_UnreadToken(source_t *source)
{
    (void)PC_UnreadSourceToken(source, &source->token);
}

/* Source: CoDUOMP.exe 0x00446b60..0x00446b7b.
 * Evidence: repaired executable-gap record.
 * Name: role-proven PC_UnreadTokenValue; unlike PC_UnreadToken, this form
 * pushes the caller-provided token rather than source->token. */
void PC_UnreadTokenValue(source_t *source,
                         const token_t *token)
{
    (void)PC_UnreadSourceToken(source, token);
}

/* Source: CoDUOMP.exe 0x00446b80..0x00446be3.
 * Evidence: repaired executable-gap record.
 * Name: role-proven PC_SetIncludePath. */
void PC_SetIncludePath(source_t *source, const char *path)
{
    strncpy(source->includePath, path, PC_SOURCE_INCLUDE_PATH_CAPACITY);
    /* add trailing path separator */
    if (source->includePath[strlen(source->includePath) - 1] != '\\' &&
        source->includePath[strlen(source->includePath) - 1] != '/') {
        strcat(source->includePath, PATHSEPERATOR_STR);
    }
}

/* Source: CoDUOMP.exe 0x00446bf0..0x00446bf6.
 * Evidence: repaired executable-gap record.
 * Name: role-proven PC_SetPunctuations. */
void PC_SetPunctuations(source_t *source,
                        punctuation_t *punctuations)
{
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    source->punctuations = punctuations;
}
#endif
