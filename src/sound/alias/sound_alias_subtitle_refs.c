#ifndef SOUND_ALIAS_SUBTITLE_REFS_C_DECLS
#define SOUND_ALIAS_SUBTITLE_REFS_C_DECLS
#include <ctype.h>
#include <stdint.h>
#include <string.h>

#include "sound_alias_private.h"

enum {
    SOUND_ALIAS_HASH_MULTIPLIER = 31337,
    SOUND_ALIAS_HASH_BUCKET_MASK = SND_ALIAS_HASH_BUCKET_COUNT - 1
};

#define SOUND_ALIAS_SUBTITLE_PREFIX "SUBTITLE_"
#define SOUND_ALIAS_SUBTITLE_FILE "soundaliases/subtitle.st"
#define SOUND_ALIAS_SUBTITLE_READ_WARNING_FORMAT \
    "WARNING: Could not read local copy of StringEd file %s\n"
#define SOUND_ALIAS_SUBTITLE_REFERENCE_TOKEN "REFERENCE"
#define SOUND_ALIAS_SUBTITLE_BAD_SYNTAX_FORMAT \
    "\x15" "StringEd file %s has bad syntax"
#define SOUND_ALIAS_SUBTITLE_LANG_ENGLISH_TOKEN "LANG_ENGLISH"
#endif /* SOUND_ALIAS_SUBTITLE_REFS_C_DECLS */

#if !defined(SOUND_ALIAS_SUBTITLE_REFS_C_PIECE) || SOUND_ALIAS_SUBTITLE_REFS_C_PIECE == 1
/* CoDUOMP.exe 0x00436610..0x00436645 and coduo_lnxded
 * 0x0806c7e4..0x0806c82a; canonical name confirmed by the supporting Mac
 * engine symbol. */
uint32_t Com_HashAliasName(const char *name)
{
    /* Retail lowers each signed byte through the CRT tolower (0x00436624)
     * and keeps the low byte of the 31337 recurrence (0x0043663f). */
    int hash;

    hash = 0;
    while (*name) {
        hash = hash * SOUND_ALIAS_HASH_MULTIPLIER + tolower(*name);
        name++;
    }

    return hash & SOUND_ALIAS_HASH_BUCKET_MASK;
}

/* CoDUOMP.exe 0x00436650..0x004366a1 and coduo_lnxded
 * 0x0806c82a..0x0806c8ba; canonical name confirmed by the supporting Mac
 * engine symbol. */
qboolean Com_IsValidAliasName(const char *name)
{
    /* Retail tests the signed byte against ' ' (0x00436655) and calls the CRT
     * isalpha/isalnum (0x0043665d, 0x0043667e). */
    if (*name < ' ' || (!isalpha(*name) && *name != '_')) {
        return qfalse;
    }

    while (*++name) {
        if (*name < ' ' || (!isalnum(*name) && *name != '_')) {
            return qfalse;
        }
    }

    return qtrue;
}
#endif

#if !defined(SOUND_ALIAS_SUBTITLE_REFS_C_PIECE) || SOUND_ALIAS_SUBTITLE_REFS_C_PIECE == 2
/* CoDUOMP.exe 0x004385c0..0x00438766 and coduo_lnxded
 * 0x0806e8fa..0x0806ea00; canonical name confirmed by the supporting Mac
 * engine symbol. */
qboolean Com_StringEdReferenceExists(const char *subtitle)
{
    void *fileBuffer;
    char *parseCursor;
    char *token;
    qboolean found;

    found = qfalse;
    if (Q_strncmp(subtitle, SOUND_ALIAS_SUBTITLE_PREFIX,
                  (int)(sizeof(SOUND_ALIAS_SUBTITLE_PREFIX) - 1)) != 0) {
        return qfalse;
    }

    if (FS_ReadFile(SOUND_ALIAS_SUBTITLE_FILE, &fileBuffer) < 0) {
        Com_Printf(SOUND_ALIAS_SUBTITLE_READ_WARNING_FORMAT,
                   SOUND_ALIAS_SUBTITLE_FILE);
        return qfalse;
    }

    Com_BeginParseSession(SOUND_ALIAS_SUBTITLE_FILE);
    parseCursor = fileBuffer;
    for (;;) {
        token = Com_Parse(&parseCursor);
        if (parseCursor == NULL) {
            break;
        }
        if (strcmp(token, SOUND_ALIAS_SUBTITLE_REFERENCE_TOKEN) == 0) {
            token = Com_ParseOnLine(&parseCursor);
            if (Q_stricmp(subtitle + sizeof(SOUND_ALIAS_SUBTITLE_PREFIX) - 1,
                          token) == 0) {
                found = qtrue;
                break;
            }
        }
        Com_SkipRestOfLine(&parseCursor);
    }

    Com_EndParseSession();
    FS_FreeFile(fileBuffer);
    return found;
}

/* CoDUOMP.exe 0x00438770..0x004389ee and coduo_lnxded
 * 0x0806ea00..0x0806eb5f; canonical name confirmed by the supporting Mac
 * engine symbol. */
const char *Com_GetSubtitleStringEdReference(const char *englishText)
{
    /* Region-1 static 0x00968510, the unit's last; its name is a choice that
     * reproduces that slot in the name-hash order. */
    static char retval[SND_ALIAS_SUBTITLE_REFERENCE_CAPACITY];
    void *fileBuffer;
    char *parseCursor;
    char *token;

    if (FS_ReadFile(SOUND_ALIAS_SUBTITLE_FILE, &fileBuffer) < 0) {
        Com_Printf(SOUND_ALIAS_SUBTITLE_READ_WARNING_FORMAT,
                   SOUND_ALIAS_SUBTITLE_FILE);
        return NULL;
    }

    Com_BeginParseSession(SOUND_ALIAS_SUBTITLE_FILE);
    parseCursor = fileBuffer;
    /* Retail parses the first token without testing the buffer (0x004387e6). */
    for (;;) {
        token = Com_Parse(&parseCursor);
        if (parseCursor == NULL) {
            break;
        }
        if (strcmp(token, SOUND_ALIAS_SUBTITLE_REFERENCE_TOKEN) == 0) {
            token = Com_ParseOnLine(&parseCursor);
            strcpy(retval, token);
            Com_SkipRestOfLine(&parseCursor);

            do {
                token = Com_Parse(&parseCursor);
                if (parseCursor == NULL) {
                    Com_Error(ERR_DROP,
                              SOUND_ALIAS_SUBTITLE_BAD_SYNTAX_FORMAT,
                              SOUND_ALIAS_SUBTITLE_FILE);
                }
            } while (strcmp(token, SOUND_ALIAS_SUBTITLE_LANG_ENGLISH_TOKEN) !=
                     0);

            token = Com_ParseOnLine(&parseCursor);
            if (Q_stricmp(englishText, token) == 0) {
                Com_EndParseSession();
                FS_FreeFile(fileBuffer);
                return retval;
            }
        }
        Com_SkipRestOfLine(&parseCursor);
    }

    Com_EndParseSession();
    FS_FreeFile(fileBuffer);
    return NULL;
}
#endif
