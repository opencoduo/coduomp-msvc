#include "compat/coduo_compiler.h"
#include "script_runtime_host.h"

#include "script_string.h"
#include "script_yy_tokens.h"
#include "reference_client_crt.h"

#include <stdio.h>
#include <string.h>

enum {
    SCRIPT_YY_STRING_TOKEN_TYPE = 13
};


/* Source: CoDUOMP.exe 0x00491eb0..0x00491ec5.
 * Name and signature: same-module Mac symbol TextValue. The same action is
 * inlined into yylex at 0x00492de6 and 0x00492e1c. */
void TextValue(const char *text, int32_t length)
{
    yylval.s.val.stringValue = SL_GetLowercaseStringOfLen(text, 0, length + 1, SCRIPT_YY_STRING_TOKEN_TYPE);
}

/* Source: CoDUOMP.exe 0x00491ed0..0x00491f5b.
 * Name and signature: same-module Mac symbol StringValue. */
void StringValue(const char *str, int len)
{
    char *pC;
    char *string;

    pC = string = CODUO_ALLOCA(len + 1);
    while (len) {
        if (*str != '\\') {
            --len;
            *pC++ = *str++;
            continue;
        }
        if (!--len) {
            break;
        }
        switch (*++str) {
        case 'n':
            *pC++ = '\n';
            break;
        case 'r':
            *pC++ = '\r';
            break;
        case 't':
            *pC++ = '\t';
            break;
        default:
            *pC++ = *str;
            break;
        }
        --len;
        ++str;
    }
    *pC = 0;
    yylval.s.val.stringValue = SL_GetStringOfLen(string, 0, strlen(string) + 1, SCRIPT_YY_STRING_TOKEN_TYPE);
}

/* Source: CoDUOMP.exe 0x00491f60..0x00491f73. The same source action is
 * inlined into yylex near 0x004926a9. Name: same-module Mac symbol
 * IntegerValue. */
void IntegerValue(const char *text)
{
    /* 0x00491f60 scans "%d" (0x00592050) straight into the yylval word. */
    sscanf(text, "%d", (int *)&yylval.source.value);
}

/* Source: CoDUOMP.exe 0x00491f80..0x00491f93. The same source action is
 * inlined into yylex at 0x004926dd. Name: same-module Mac symbol
 * FloatValue. */
void FloatValue(const char *text)
{
    /* 0x00491f80 scans "%f" (0x00598a64) straight into the yylval word. */
    sscanf(text, "%f", (float *)&yylval.source.value);
}
