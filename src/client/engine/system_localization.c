#include "system_localization.h"

#include <stdio.h>
#include <string.h>

enum {
    SYS_LOCALIZATION_TEXT_CAPACITY = 4096
};

/* win_localize's region-1 .bss. The two pointers select the complete buffer and
 * the entries following its first language-name line; the text storage they point into is
 * Sys_InitLocalization's static (0x009cdda8..0x009ceda7). */
static char *sysLocalizationBuffer;  /* original 0x009cdda0 */
static char *sysLocalizationEntries; /* original 0x009cdda4 */

/* Source: CoDUOMP.exe 0x0046a720..0x0046a7e8.
 * Role name: loads the Windows early-startup localization.txt resource and
 * returns the language index named on its first line. The original statically
 * linked MSVC FILE calls are represented by the native C library boundary. */
int32_t Sys_InitLocalization(void)
{
    FILE *f;
    int32_t len;
    int32_t i;
    int32_t languageIndex;
    char *buffer;
    static char buf[SYS_LOCALIZATION_TEXT_CAPACITY];

    sysLocalizationBuffer = NULL;
    sysLocalizationEntries = NULL;

    f = fopen("localization.txt", "r");
    if (!f)
        return 0;

    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);
    sysLocalizationBuffer = buf;
    len = fread(sysLocalizationBuffer, 1, len, f);
    fclose(f);

    i = 0;
    if (!len) {
        sysLocalizationBuffer = NULL;
        return 0;
    }
    sysLocalizationBuffer[len] = 0;

    languageIndex = 0;
    buffer = sysLocalizationBuffer;
    for (; buffer[i]; i++) {
        if (buffer[i] == '\n') {
            sysLocalizationBuffer[i] = 0;
            sysLocalizationEntries = &sysLocalizationBuffer[i + 1];
            SEH_GetLanguageIndexForName(sysLocalizationBuffer, &languageIndex);
            break;
        }
    }

    return languageIndex;
}

/* Source: CoDUOMP.exe 0x0046a7f0..0x0046a7fc.
 * Role name: releases the logical early-localization view; its backing array
 * is static and is not freed. */
void Sys_ShutdownLocalization(void)
{
    sysLocalizationBuffer = NULL;
    sysLocalizationEntries = NULL;
}

/* Source: CoDUOMP.exe 0x0046a800..0x0046a80e.
 * Role name: copies a selected early-localization string into va storage. */
const char *Sys_CopyLocalizationString(const char *text)
{
    return va("%s", text);
}

/* Source: CoDUOMP.exe 0x0046a810..0x0046a953.
 * Role name: resolves a reference in the key/value token stream loaded from
 * localization.txt. Missing references deliberately return a va copy of the
 * reference itself. */
const char *Sys_LocalizeString(const char *reference)
{
    char *parse;
    const char *token;
    qboolean found;

    Com_BeginParseSession("localization");
    parse = sysLocalizationEntries;
    do {
        token = Com_Parse(&parse);
        if (!*token) {
            Com_EndParseSession();
            return Sys_CopyLocalizationString(reference);
        }
        found = !strcmp(token, reference);
        token = Com_Parse(&parse);
        if (!*token) {
            Com_EndParseSession();
            return Sys_CopyLocalizationString(reference);
        }
    } while (!found);
    Com_EndParseSession();
    return Sys_CopyLocalizationString(token);
}
