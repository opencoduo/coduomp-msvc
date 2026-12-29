#include "precompiler.h"

#include "reference_client_crt.h"
#include "precompiler_float.h"
#include "precompiler_services.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void *GetMemory(size_t size);
void *GetClearedMemory(size_t size);
void FreeMemory(void *memory);
void Log_Write(const char *format, ...);

enum {
    PC_DEFINE_HASH_INDEX_BIAS = 119,
    PC_DEFINE_HASH_SHIFT_A = 10,
    PC_DEFINE_HASH_BUCKET_MASK = PC_DEFINE_HASH_BUCKET_COUNT - 1,
    PC_DEFINE_PARAMETER_NOT_FOUND = -1,
    PC_CTIME_DATE_MONTH_DAY_OFFSET = 4,
    PC_CTIME_DATE_MONTH_DAY_LENGTH = 7,
    PC_CTIME_DATE_YEAR_OFFSET = 20,
    PC_CTIME_DATE_YEAR_LENGTH = 4,
    PC_CTIME_TIME_OFFSET = 11,
    PC_CTIME_TIME_LENGTH = 8
};

/* Source: CoDUOMP.exe 0x00442cd0..0x00443020.
 * Name: exact same-module Mac symbol PC_ReadDefineParms. */
qboolean PC_ReadDefineParms(source_t *source, const define_t *define,
                            token_t **parms,
                            int32_t maxparms)
{
    token_t token, *t, *last;
    int32_t i, done, lastcomma, numparms, indent;

    if (!PC_ReadSourceToken(source, &token)) {
        SourceError(source, "define %s missing parms", define->name);
        return qfalse;
    }
    if (define->numParms > maxparms) {
        SourceError(source, "define with more than %d parameters", maxparms);
        return qfalse;
    }
    for (i = 0; i < define->numParms; i++)
        parms[i] = NULL;
    /* if no leading "(" */
    if (strcmp(token.string, "(")) {
        PC_UnreadSourceToken(source, &token);
        SourceError(source, "define %s missing parms", define->name);
        return qfalse;
    }
    /* read the define parameters */
    for (done = 0, numparms = 0, indent = 0; !done;) {
        if (numparms >= maxparms) {
            SourceError(source, "define %s with too many parms", define->name);
            return qfalse;
        }
        if (numparms >= define->numParms) {
            SourceWarning(source, "define %s has too many parms", define->name);
            return qfalse;
        }
        parms[numparms] = NULL;
        lastcomma = 1;
        last = NULL;
        while (!done) {
            if (!PC_ReadSourceToken(source, &token)) {
                SourceError(source, "define %s incomplete", define->name);
                return qfalse;
            }
            if (!strcmp(token.string, ",")) {
                if (indent <= 0) {
                    if (lastcomma)
                        SourceWarning(source, "too many comma's");
                    lastcomma = 1;
                    break;
                }
            }
            lastcomma = 0;
            if (!strcmp(token.string, "(")) {
                indent++;
                continue;
            } else if (!strcmp(token.string, ")")) {
                if (--indent <= 0) {
                    if (!parms[define->numParms - 1])
                        SourceWarning(source, "too few define parms");
                    done = 1;
                    break;
                }
            }
            if (numparms < define->numParms) {
                t = PC_CopyToken(&token);
                t->next = NULL;
                if (last)
                    last->next = t;
                else
                    parms[numparms] = t;
                last = t;
            }
        }
        numparms++;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00443030..0x004430d7.
 * Name: exact same-module Mac symbol PC_StringizeTokens. */
qboolean PC_StringizeTokens(token_t *tokens,
                            token_t *token)
{
    token_t *t;

    token->type = PC_TOKEN_TYPE_STRING;
    token->whitespaceStart = NULL;
    token->whitespaceEnd = NULL;
    token->string[0] = '\0';
    strcat(token->string, "\"");
    for (t = tokens; t; t = t->next)
        strncat(token->string, t->string, MAX_TOKEN_CHARS - strlen(token->string));
    strncat(token->string, "\"", MAX_TOKEN_CHARS - strlen(token->string));
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004430e0..0x00443174.
 * Name: exact same-module Mac symbol PC_MergeTokens. */
qboolean PC_MergeTokens(token_t *t1, const token_t *t2)
{
    /* merging of a name with a name or number */
    if (t1->type == PC_TOKEN_TYPE_NAME &&
        (t2->type == PC_TOKEN_TYPE_NAME || t2->type == PC_TOKEN_TYPE_NUMBER)) {
        strcat(t1->string, t2->string);
        return qtrue;
    }
    /* merging of two strings */
    if (t1->type == PC_TOKEN_TYPE_STRING && t2->type == PC_TOKEN_TYPE_STRING) {
        /* remove trailing double quote */
        t1->string[strlen(t1->string) - 1] = '\0';
        /* concat without leading double quote */
        strcat(t1->string, &t2->string[1]);
        return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00443180..0x004431cf.
 * Evidence: repaired executable-gap record.
 * Role name: the botlib PC_PrintDefineHashTable diagnostic. */
void PC_PrintDefineHashTable(define_t **defineHash)
{
    int32_t bucket;
    for (bucket = 0; bucket < PC_DEFINE_HASH_BUCKET_COUNT; ++bucket) {
        define_t *define;
        Log_Write("%4d:", bucket);
        for (define = defineHash[bucket]; define != NULL;
             define = define->hashNext) {
            Log_Write(" %s", define->name);
        }
        Log_Write("\n");
    }
}

/* Source: CoDUOMP.exe 0x004431d0..0x00443207.
 * Name: exact same-module Mac symbol PC_NameHash. */
uint32_t PC_NameHash(const char *name)
{
    uint32_t hash = 0;
    int32_t index;
    int32_t signedHash;
    int32_t foldedHash;
    for (index = 0; name[index] != '\0'; ++index) {
        const int32_t character = (int8_t)name[index];
        hash += (uint32_t)((index + PC_DEFINE_HASH_INDEX_BIAS) * character);
    }

    signedHash = (int32_t)hash;
    foldedHash = signedHash >> PC_DEFINE_HASH_SHIFT_A;
    foldedHash ^= signedHash;
    foldedHash >>= PC_DEFINE_HASH_SHIFT_A;
    foldedHash ^= signedHash;
    return (uint32_t)foldedHash & PC_DEFINE_HASH_BUCKET_MASK;
}

/* Source: CoDUOMP.exe 0x00443210..0x00443220.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PC_AddDefineToHash. */
void PC_AddDefineToHash(define_t *define, define_t **defineHash)
{
    const uint32_t bucket = PC_NameHash(define->name);
    define->hashNext = defineHash[bucket];
    defineHash[bucket] = define;
}

/* Source: CoDUOMP.exe 0x00443230..0x00443299.
 * Name: exact same-module Mac symbol PC_FindHashedDefine. */
define_t *PC_FindHashedDefine(define_t **defineHash,
                                 const char *name)
{
    const uint32_t bucket = PC_NameHash(name);
    define_t *define;
    for (define = defineHash[bucket]; define != NULL;
         define = define->hashNext) {
        if (strcmp(define->name, name) == 0)
            return define;
    }
    return NULL;
}

/* Source: CoDUOMP.exe 0x004432a0..0x004432f9.
 * Evidence: repaired executable-gap record.
 * Role name: the botlib PC_FindDefine list lookup. */
define_t *PC_FindDefine(define_t *defines, const char *name)
{
    define_t *define;
    for (define = defines; define != NULL;
         define = define->next) {
        if (strcmp(define->name, name) == 0)
            return define;
    }
    return NULL;
}

/* Source: CoDUOMP.exe 0x00443300..0x0044335a.
 * Name: exact same-module Mac symbol PC_FindDefineParm. */
int32_t PC_FindDefineParm(const define_t *define, const char *name)
{
    int32_t parmIndex = 0;
    token_t *parm;
    for (parm = define->parms; parm != NULL;
         parm = parm->next, ++parmIndex) {
        if (strcmp(parm->string, name) == 0)
            return parmIndex;
    }
    return PC_DEFINE_PARAMETER_NOT_FOUND;
}

/* Source: CoDUOMP.exe 0x00443360..0x004433f6.
 * Name: exact same-module Mac symbol PC_FreeDefine. */
void PC_FreeDefine(define_t *define)
{
    token_t *parm;
    token_t *token;
    for (parm = define->parms; parm != NULL;) {
        token_t *next = parm->next;
        PC_FreeToken(parm);
        parm = next;
    }
    for (token = define->tokens; token != NULL;) {
        token_t *next = token->next;
        PC_FreeToken(token);
        token = next;
    }
    FreeMemory(define);
}

/* Source: CoDUOMP.exe 0x00443400..0x00443545.
 * Role name: install the four standard botlib builtin definitions. */
void PC_AddBuiltinDefines(source_t *source)
{
    int32_t i;
    define_t *define;
    struct builtin {
        char *string;
        int32_t builtin;
    } builtin[] = {
        {"__LINE__", PC_BUILTIN_LINE},
        {"__FILE__", PC_BUILTIN_FILE},
        {"__DATE__", PC_BUILTIN_DATE},
        {"__TIME__", PC_BUILTIN_TIME},
        {NULL, 0}
    };

    for (i = 0; builtin[i].string; i++) {
        define = (define_t *)GetMemory(sizeof(define_t) + strlen(builtin[i].string) + 1);
        memset(define, 0, sizeof(define_t));
        define->name = define->nameStorage;
        strcpy(define->name, builtin[i].string);
        define->flags |= PC_DEFINE_FLAG_BUILTIN;
        define->builtin = builtin[i].builtin;
        /* add the define to the source */
        PC_AddDefineToHash(define, source->defineHash);
    }
}

/* Source: CoDUOMP.exe 0x00443550..0x0044373e.
 * Name: exact same-module Mac symbol PC_ExpandBuiltinDefine. */
qboolean PC_ExpandBuiltinDefine(source_t *source,
                                const token_t *deftoken,
                                const define_t *define,
                                token_t **firsttoken,
                                token_t **lasttoken)
{
    token_t *token;
    time_t t;
    char *curtime;

    token = PC_CopyToken(deftoken);
    switch (define->builtin) {
    case PC_BUILTIN_LINE:
        sprintf(token->string, "%d", deftoken->line);
        token->intValue = deftoken->line;
        token->floatValue = deftoken->line;
        token->type = PC_TOKEN_TYPE_NUMBER;
        token->subtype = PC_TOKEN_SUBTYPE_DECIMAL_INTEGER;
        *firsttoken = token;
        *lasttoken = token;
        break;
    case PC_BUILTIN_FILE:
        strcpy(token->string, source->scriptStack->filename);
        token->type = PC_TOKEN_TYPE_NAME;
        token->subtype = strlen(token->string);
        *firsttoken = token;
        *lasttoken = token;
        break;
    case PC_BUILTIN_DATE:
        t = time(NULL);
        curtime = ctime(&t);
        strcpy(token->string, "\"");
        strncat(token->string, curtime + PC_CTIME_DATE_MONTH_DAY_OFFSET, PC_CTIME_DATE_MONTH_DAY_LENGTH);
        strncat(token->string + PC_CTIME_DATE_MONTH_DAY_LENGTH, curtime + PC_CTIME_DATE_YEAR_OFFSET,
                PC_CTIME_DATE_YEAR_LENGTH);
        strcat(token->string, "\"");
        /* Retail 0x00443663 frees the CRT's static ctime buffer, as botlib
         * does (apparent original-source bug). */
        free(curtime);
        token->type = PC_TOKEN_TYPE_NAME;
        token->subtype = strlen(token->string);
        *firsttoken = token;
        *lasttoken = token;
        break;
    case PC_BUILTIN_TIME:
        t = time(NULL);
        curtime = ctime(&t);
        strcpy(token->string, "\"");
        strncat(token->string, curtime + PC_CTIME_TIME_OFFSET, PC_CTIME_TIME_LENGTH);
        strcat(token->string, "\"");
        /* Retail 0x004436e9: same free of the static ctime buffer. */
        free(curtime);
        token->type = PC_TOKEN_TYPE_NAME;
        token->subtype = strlen(token->string);
        *firsttoken = token;
        *lasttoken = token;
        break;
    default:
        *firsttoken = NULL;
        *lasttoken = NULL;
        break;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00443750..0x00443a9a.
 * Name: exact same-module Mac symbol PC_ExpandDefine. */
qboolean PC_ExpandDefine(source_t *source,
                         const token_t *deftoken,
                         const define_t *define,
                         token_t **firsttoken,
                         token_t **lasttoken)
{
    token_t *parms[PC_DEFINE_MAX_PARMS], *dt, *pt, *t;
    token_t *t1, *t2, *first, *last, *nextpt, token;
    int32_t parmnum, i;

    /* if it is a builtin define */
    if (define->builtin) {
        return PC_ExpandBuiltinDefine(source, deftoken, define, firsttoken, lasttoken);
    }
    /* if the define has parameters */
    if (define->numParms) {
        if (!PC_ReadDefineParms(source, define, parms, PC_DEFINE_MAX_PARMS))
            return qfalse;
    }
    /* empty list at first */
    first = NULL;
    last = NULL;
    /* create a list with tokens of the expanded define */
    for (dt = define->tokens; dt; dt = dt->next) {
        parmnum = -1;
        /* if the token is a name, it could be a define parameter */
        if (dt->type == PC_TOKEN_TYPE_NAME)
            parmnum = PC_FindDefineParm(define, dt->string);
        /* if it is a define parameter */
        if (parmnum >= 0) {
            for (pt = parms[parmnum]; pt; pt = pt->next) {
                t = PC_CopyToken(pt);
                /* add the token to the list */
                t->next = NULL;
                if (last)
                    last->next = t;
                else
                    first = t;
                last = t;
            }
        } else {
            /* if stringizing operator */
            if (dt->string[0] == '#' && dt->string[1] == '\0') {
                /* the stringizing operator must be followed by a define parameter */
                if (dt->next)
                    parmnum = PC_FindDefineParm(define, dt->next->string);
                else
                    parmnum = -1;
                if (parmnum >= 0) {
                    /* step over the stringizing operator */
                    dt = dt->next;
                    /* stringize the define parameter tokens */
                    if (!PC_StringizeTokens(parms[parmnum], &token)) {
                        SourceError(source, "can't stringize tokens");
                        return qfalse;
                    }
                    t = PC_CopyToken(&token);
                } else {
                    SourceWarning(source, "stringizing operator without define parameter");
                    continue;
                }
            } else {
                t = PC_CopyToken(dt);
            }
            /* add the token to the list */
            t->next = NULL;
            if (last)
                last->next = t;
            else
                first = t;
            last = t;
        }
    }
    /* check for the merging operator */
    for (t = first; t;) {
        if (t->next) {
            /* if the merging operator */
            if (t->next->string[0] == '#' && t->next->string[1] == '#') {
                t1 = t;
                t2 = t->next->next;
                if (t2) {
                    if (!PC_MergeTokens(t1, t2)) {
                        SourceError(source, "can't merge %s with %s", t1->string, t2->string);
                        return qfalse;
                    }
                    PC_FreeToken(t1->next);
                    t1->next = t2->next;
                    if (t2 == last)
                        last = t1;
                    PC_FreeToken(t2);
                    continue;
                }
            }
        }
        t = t->next;
    }
    /* store the first and last token of the list */
    *firsttoken = first;
    *lasttoken = last;
    /* free all the parameter tokens */
    for (i = 0; i < define->numParms; i++) {
        for (pt = parms[i]; pt; pt = nextpt) {
            nextpt = pt->next;
            PC_FreeToken(pt);
        }
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00443aa0..0x00443aef.
 * Name: exact same-module Mac symbol PC_ExpandDefineIntoSource. */
qboolean PC_ExpandDefineIntoSource(source_t *source,
                                   const token_t *token,
                                   const define_t *define)
{
    token_t *firstToken;
    token_t *lastToken;
    if (PC_ExpandDefine(source, token, define, &firstToken, &lastToken) ==
        qfalse) {
        return qfalse;
    }
    if (firstToken == NULL || lastToken == NULL)
        return qfalse;

    lastToken->next = source->tokens;
    source->tokens = firstToken;
    return qtrue;
}

#define PATHSEPERATOR_CHAR '\\'

/* Source: CoDUOMP.exe 0x00443af0..0x00443b4e.
 * Name: exact same-module Mac symbol PC_ConvertPath. The Windows body writes
 * backslashes; maintained POSIX builds select their native slash after the
 * same duplicate-separator collapse. */
void PC_ConvertPath(char *path)
{
    char *ptr;

    /* remove double path separators */
    for (ptr = path; *ptr;) {
        if ((*ptr == '\\' || *ptr == '/') &&
            (*(ptr + 1) == '\\' || *(ptr + 1) == '/')) {
            strcpy(ptr, ptr + 1);
        } else {
            ptr++;
        }
    }
    /* set OS dependent path separators */
    for (ptr = path; *ptr;) {
        if (*ptr == '/' || *ptr == '\\')
            *ptr = PATHSEPERATOR_CHAR;
        ptr++;
    }
}

/* Source: CoDUOMP.exe 0x00443b50..0x00443dad.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PC_Directive_include. */
qboolean PC_Directive_include(source_t *source)
{
    script_t *script;
    token_t token;
    char path[PC_SOURCE_INCLUDE_PATH_CAPACITY];

    if (source->skip > 0)
        return qtrue;
    if (!PC_ReadSourceToken(source, &token)) {
        SourceError(source, "#include without file name");
        return qfalse;
    }
    if (token.linesCrossed > 0) {
        SourceError(source, "#include without file name");
        return qfalse;
    }
    if (token.type == PC_TOKEN_TYPE_STRING) {
        StripDoubleQuotes(token.string);
        PC_ConvertPath(token.string);
        script = LoadScriptFile(token.string);
        if (!script) {
            strcpy(path, source->includePath);
            strcat(path, token.string);
            script = LoadScriptFile(path);
        }
    } else if (token.type == PC_TOKEN_TYPE_PUNCTUATION && *token.string == '<') {
        strcpy(path, source->includePath);
        while (PC_ReadSourceToken(source, &token)) {
            if (token.linesCrossed > 0) {
                PC_UnreadSourceToken(source, &token);
                break;
            }
            if (token.type == PC_TOKEN_TYPE_PUNCTUATION && *token.string == '>')
                break;
            strncat(path, token.string, PC_SOURCE_INCLUDE_PATH_CAPACITY);
        }
        if (*token.string != '>')
            SourceWarning(source, "#include missing trailing >");
        if (!strlen(path)) {
            SourceError(source, "#include without file name between < >");
            return qfalse;
        }
        PC_ConvertPath(path);
        script = LoadScriptFile(path);
    } else {
        SourceError(source, "#include without file name");
        return qfalse;
    }
    if (!script) {
        SourceError(source, "file %s not found", path);
        return qfalse;
    }
    PC_PushScript(source, script);
    return qtrue;
}
