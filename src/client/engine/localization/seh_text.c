/* C++ in retail (/TP): the string package entry points it calls have C++
 * linkage (Mac SE_GetString__FPCci, SE_LoadLanguage__FPCci), while every
 * function and object defined here keeps C linkage for the C engine units.
 * The C++ unit takes only the C-clean headers it needs. */
#include "string_ed_api.h"
#include "qcommon/q_cvar.h"
#include "qcommon/q_string.h"

#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t byte;

/* SEH_LocalizeTextMessage missing-token policy (q_shared.h). */
typedef enum msgLocErrType_e {
    LOCMSG_SAFE = 0,
    LOCMSG_NOERR = 1
} msgLocErrType_t;

void Com_Error(errorParm_t errorCode, const char *format, ...);
void Com_Printf(const char *format, ...);
qboolean FS_LanguageHasAssets(int32_t language);
extern cvar_t *fs_skipLocalized;

qboolean SEH_StringEd_SetLanguageStrings(int32_t languageIndex);

enum {
    KSC5601_HANGUL_LEAD_FIRST = 0xb0,
    KSC5601_HANGUL_LEAD_LAST = 0xc8,
    /* Trail bytes lie strictly between these bounds. */
    KSC5601_HANGUL_TRAIL_ABOVE = 0xa0,
    KSC5601_HANGUL_TRAIL_BELOW = 0xff,
    KSC5601_HANGUL_COLLAPSE_BASE = 0xb0a0,
    KSC5601_HANGUL_ROW_WIDTH = 96,

    BIG5_LEAD_FIRST_RANGE_FIRST = 0xa1,
    BIG5_LEAD_FIRST_RANGE_LAST = 0xc6,
    BIG5_LEAD_SECOND_RANGE_FIRST = 0xc9,
    BIG5_LEAD_SECOND_RANGE_LAST = 0xf9,
    BIG5_TRAIL_FIRST_RANGE_FIRST = 0x40,
    BIG5_TRAIL_FIRST_RANGE_LAST = 0x7e,
    BIG5_TRAIL_SECOND_RANGE_FIRST = 0xa1,
    BIG5_TRAIL_SECOND_RANGE_LAST = 0xfe,
    BIG5_COLLAPSE_BASE = 0xa140,
    BIG5_SECOND_RANGE_COLLAPSED_FIRST = 0x60,
    BIG5_SECOND_RANGE_GAP = 0x20,
    BIG5_COLLAPSED_ROW_WIDTH = 160,
    BIG5_TRAILING_PUNCTUATION_FIRST = 0xa140,
    BIG5_TRAILING_PUNCTUATION_END = 0xa154,

    SHIFT_JIS_LEAD_FIRST_RANGE_FIRST = 0x81,
    SHIFT_JIS_LEAD_FIRST_RANGE_LAST = 0x9f,
    SHIFT_JIS_LEAD_SECOND_RANGE_FIRST = 0xe0,
    SHIFT_JIS_LEAD_SECOND_RANGE_LAST = 0xef,
    SHIFT_JIS_TRAIL_FIRST_RANGE_FIRST = 0x40,
    SHIFT_JIS_TRAIL_FIRST_RANGE_LAST = 0x7e,
    SHIFT_JIS_TRAIL_SECOND_RANGE_FIRST = 0x80,
    SHIFT_JIS_TRAIL_SECOND_RANGE_LAST = 0xfc,
    SHIFT_JIS_COLLAPSE_BASE = 0x8140,
    SHIFT_JIS_LOW_GAP_FIRST = 0x40,
    SHIFT_JIS_HIGH_RANGE_FIRST = 0x5f00,
    SHIFT_JIS_HIGH_RANGE_GAP = 0x4000,
    SHIFT_JIS_COLLAPSED_ROW_WIDTH = 188,
    SHIFT_JIS_TRAILING_PUNCTUATION_FIRST = 0x8140,
    SHIFT_JIS_TRAILING_PUNCTUATION_END = 0x8152,

    GB2312_LEAD_FIRST = 0xa1,
    GB2312_LEAD_LAST = 0xf7,
    /* Trail bytes lie strictly between these bounds. */
    GB2312_TRAIL_ABOVE = 0xa0,
    GB2312_TRAIL_BELOW = 0xff,
    GB2312_COLLAPSE_BASE = 0xa1a0,
    GB2312_COLLAPSED_ROW_WIDTH = 95,
    /* Trailing punctuation lies strictly above this bound. */
    GB2312_TRAILING_PUNCTUATION_ABOVE = 0xa1a0,
    GB2312_TRAILING_PUNCTUATION_END = 0xa1ae
};

enum {
    SEH_LANGUAGE_CVAR_FLAGS = CVAR_ARCHIVE | CVAR_LATCH,
    SEH_TRANSLATE_CVAR_FLAGS = CVAR_LATCH,
    /* Korean through Thai use the multibyte text paths. */
    SEH_MULTIBYTE_LANGUAGE_FIRST = LANGUAGE_KOREAN,
    SEH_MULTIBYTE_LANGUAGE_LAST = 12,
    SEH_LOCALIZED_MESSAGE_BUFFER_COUNT = 2,
    SEH_LOCALIZED_SEPARATOR = 0x14,
    SEH_PLAIN_SEPARATOR = 0x15,
    SEH_ESCAPE_CHAR = 0x16,
    SEH_FORMAT_INSERT_LENGTH = 2
};

typedef struct seh_language_info_s {
    const char *name;
    qboolean hasAssets;
} seh_language_info_t;

/* Original table at 0x005ca678; every flag begins false. */
seh_language_info_t sehLanguages[SEH_LANGUAGE_COUNT] = {
    {"english", qfalse},
    {"french", qfalse},
    {"german", qfalse},
    {"italian", qfalse},
    {"spanish", qfalse},
    {"british", qfalse},
    {"russian", qfalse},
    {"polish", qfalse},
    {"korean", qfalse},
    {"taiwanese", qfalse},
    {"japanese", qfalse},
    {"chinese", qfalse},
    {"thai", qfalse},
    {"leet", qfalse}
};

/* The cl_language* handles are C common data of the cl_main unit
 * (client_lifecycle.c) in retail; SEH_InitLanguage registers them. */
extern cvar_t *cl_language;
extern cvar_t *cl_languagesavailable;
extern cvar_t *cl_languagetranslate;
extern cvar_t *cl_languagewarnings;
extern cvar_t *cl_languagewarningsaserrors;
qboolean rendererMultibyteTextEnabled; /* original 0x009d5fac */

/* Source: CoDUOMP.exe 0x00470110..0x0047014a; no caller (SEH_InitLanguage
 * and SEH_UpdateLanguageInfo inline it). Name: exact same-module Mac symbol
 * SEH_UpdateCurrentLanguage. Re-registers cl_language and derives the
 * multibyte text flag from the global cvar, not the returned pointer. The
 * inlined copies are written in place in their callers. */
void SEH_UpdateCurrentLanguage(void)
{
    Cvar_Get("cl_language", "0", SEH_LANGUAGE_CVAR_FLAGS);
    rendererMultibyteTextEnabled = cl_language->integer >= SEH_MULTIBYTE_LANGUAGE_FIRST &&
                                   cl_language->integer <= SEH_MULTIBYTE_LANGUAGE_LAST;
}

/* Source: CoDUOMP.exe 0x00470150..0x00470158.
 * Name and signature: exact same-module Mac symbol SEH_GetCurrentLanguage. */
int32_t SEH_GetCurrentLanguage(void)
{
    return cl_language->integer;
}

/* Source: CoDUOMP.exe 0x00470160..0x00470176.
 * Name and signature: exact same-module Mac symbol SEH_GetLanguageName.
 * LTCG C: the index arrives in EAX; invalid indices fall back to English. */
const char *SEH_GetLanguageName(int32_t languageIndex)
{
    if (languageIndex < 0 || languageIndex >= SEH_LANGUAGE_COUNT)
        return sehLanguages[0].name;
    return sehLanguages[languageIndex].name;
}

/* Source: CoDUOMP.exe 0x00470180..0x004701ba.
 * Name and signature: exact same-module Mac symbol
 * SEH_GetLanguageIndexForName. LTCG C: the name arrives in EDI and the
 * index pointer in EBX; Q_stricmp is inlined down to Q_stricmpn. */
qboolean SEH_GetLanguageIndexForName(const char *name, int32_t *languageIndex)
{
    int32_t i;

    for (i = 0; i < SEH_LANGUAGE_COUNT; i++) {
        if (!Q_stricmp(name, sehLanguages[i].name)) {
            *languageIndex = i;
            return qtrue;
        }
    }

    *languageIndex = 0;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004701c0..0x00470268.
 * Name: exact same-module Mac symbol SEH_InitLanguage. */
void SEH_InitLanguage(void)
{
    cl_language = Cvar_Get("cl_language", "0", SEH_LANGUAGE_CVAR_FLAGS);
    cl_languagesavailable = Cvar_Get("cl_languagesavailable", "0", 0);
    cl_languagetranslate = Cvar_Get("cl_languagetranslate", "1", SEH_TRANSLATE_CVAR_FLAGS);
    cl_languagewarnings = Cvar_Get("cl_languagewarnings", "0", 0);
    cl_languagewarningsaserrors = Cvar_Get("cl_languagewarningsaserrors", "0", 0);
    Cvar_Get("cl_language", "0", SEH_LANGUAGE_CVAR_FLAGS);

    rendererMultibyteTextEnabled = cl_language->integer >= SEH_MULTIBYTE_LANGUAGE_FIRST &&
                                   cl_language->integer <= SEH_MULTIBYTE_LANGUAGE_LAST;
}

/* Source: CoDUOMP.exe 0x00470270..0x004703df.
 * Name: exact same-module Mac symbol SEH_UpdateLanguageInfo. Localized
 * searchpaths prove which language asset sets are installed; the current
 * language falls back to the first one whose strings load, then English. */
void SEH_UpdateLanguageInfo(void)
{
    int32_t languageCount;
    int32_t i;

    Cvar_Get("cl_language", "0", SEH_LANGUAGE_CVAR_FLAGS);
    rendererMultibyteTextEnabled = cl_language->integer >= SEH_MULTIBYTE_LANGUAGE_FIRST &&
                                   cl_language->integer <= SEH_MULTIBYTE_LANGUAGE_LAST;

    languageCount = 0;
    for (i = 0; i < SEH_LANGUAGE_COUNT; i++) {
        if (FS_LanguageHasAssets(i)) {
            sehLanguages[i].hasAssets = qtrue;
            languageCount++;
        } else {
            sehLanguages[i].hasAssets = qfalse;
        }
    }

    if (languageCount < 1)
        Com_Printf("^1ERROR: No languages available because no localized assets were found\n");
    /* Retail 0x004702e1 formats before pushing the inlined setter's force flag. */
    Cvar_Set("cl_languagesavailable", va("%i", languageCount));

    if (SEH_StringEd_SetLanguageStrings(cl_language->integer))
        return;

    for (i = 0; i < SEH_LANGUAGE_COUNT; i++) {
        if (!sehLanguages[i].hasAssets)
            continue;
        Cvar_Set("cl_language", va("%i", i));
        Cvar_Get("cl_language", "0", SEH_LANGUAGE_CVAR_FLAGS);
        rendererMultibyteTextEnabled = cl_language->integer >= SEH_MULTIBYTE_LANGUAGE_FIRST &&
                                       cl_language->integer <= SEH_MULTIBYTE_LANGUAGE_LAST;
        if (SEH_StringEd_SetLanguageStrings(i))
            break;
    }

    if (i == SEH_LANGUAGE_COUNT) {
        Cvar_Set2("cl_language", "0", qtrue);
        Cvar_Get("cl_language", "0", SEH_LANGUAGE_CVAR_FLAGS);
        rendererMultibyteTextEnabled = cl_language->integer >= SEH_MULTIBYTE_LANGUAGE_FIRST &&
                                       cl_language->integer <= SEH_MULTIBYTE_LANGUAGE_LAST;
    }
}

/* Source: CoDUOMP.exe 0x004703e0..0x0047041e.
 * Name and return role: exact same-module Mac symbol
 * SEH_VerifyLanguageSelection. LTCG C: the index arrives in ESI. The first
 * available language at or after it is selected with wraparound. Retail
 * reads the table entry without a range check (an out-of-range index reads
 * past the 14-entry table). */
int32_t SEH_VerifyLanguageSelection(int32_t languageIndex)
{
    int32_t i;

    if (sehLanguages[languageIndex].hasAssets)
        return languageIndex;

    for (i = 0; i < SEH_LANGUAGE_COUNT; i++) {
        if (sehLanguages[(languageIndex + i) % SEH_LANGUAGE_COUNT].hasAssets)
            return (languageIndex + i) % SEH_LANGUAGE_COUNT;
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00470420..0x0047042e; no caller (FS_InitFilesystem
 * and FS_Restart inline it). Name: exact same-module Mac symbol
 * SEH_Init_StringEd. */
void SEH_Init_StringEd(void)
{
    SE_Init();
}

/* Source: CoDUOMP.exe 0x00470430..0x0047043e; no caller (FS_Shutdown
 * inlines it). Name: exact same-module Mac symbol SEH_Shutdown_StringEd. */
void SEH_Shutdown_StringEd(void)
{
    SE_ShutDown();
}

/* Source: CoDUOMP.exe 0x00470440..0x00470444 (JMP SE_NewLanguage 0x00473290).
 * An unreferenced wrapper beside SEH_Init_StringEd/SEH_Shutdown_StringEd;
 * SE_NewLanguage is not inlined, so the call becomes a tail jump.
 * SEH_StringEd_SetLanguageStrings calls SE_NewLanguage directly. No direct
 * code/data xrefs and no named Mac counterpart, so its source identity
 * remains unresolved. */
void FUN_00470440(void)
{
    SE_NewLanguage();
}

/* Source: CoDUOMP.exe 0x00470450..0x0047055d.
 * Name and boolean result: exact same-module Mac symbol
 * SEH_StringEd_SetLanguageStrings. LTCG C: the index arrives in EAX. Com_Error
 * returns to its caller here, so the error paths still return qfalse. */
qboolean SEH_StringEd_SetLanguageStrings(int32_t languageIndex)
{
    const char *error;

    SE_NewLanguage();
    if (!SE_GetNumLanguages()) {
        if (!fs_skipLocalized->integer && cl_languagewarnings->integer) {
            if (cl_languagewarningsaserrors->integer)
                Com_Error(ERR_LOCALIZATION, "No language string information available for %s", SEH_GetLanguageName(languageIndex));
            else
                Com_Printf("^3WARNING: No language string information available for %s\n", SEH_GetLanguageName(languageIndex));
        }
        return qfalse;
    }

    error = SE_LoadLanguage(SEH_GetLanguageName(languageIndex), 1);
    if (error) {
        if (!fs_skipLocalized->integer && cl_languagewarnings->integer) {
            if (cl_languagewarningsaserrors->integer)
                Com_Error(ERR_LOCALIZATION, "Could not load localization strings for %s: %s", SEH_GetLanguageName(languageIndex), error);
            else
                Com_Printf("^3WARNING: Could not load localization strings for %s: %s\n", SEH_GetLanguageName(languageIndex), error);
        }
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00470560..0x00470589.
 * Name and signature: exact same-module Mac symbol SEH_StringEd_GetString.
 * LTCG C: the reference arrives in EAX and SE_GetString, the C++ string
 * package lookup, receives it in EDX. Empty and one-character references
 * bypass translation. */
const char *SEH_StringEd_GetString(const char *reference)
{
    if (cl_languagetranslate && cl_languagetranslate->integer && reference[0] && reference[1])
        return SE_GetString(reference, 0);
    return reference;
}

/* Source: CoDUOMP.exe 0x00470590..0x004706b0.
 * Name and signature: exact same-module Mac symbol SEH_SafeTranslateString.
 * Retail copies with unbounded strcpy/strcat into the 1024-byte buffer; a
 * reference longer than about 1000 characters overruns it (public bounds it). */
const char *SEH_SafeTranslateString(const char *reference)
{
    /* Retail 0x038b59f8 lies among this C++ unit's function-local statics (region 2), not with its file-scope
     * statics (region 1): the shared return buffer is local to this function. */
    static char sehSafeTranslateBuffer[MAX_STRING_CHARS];
    const char *translated;

    translated = SEH_StringEd_GetString(reference);
    if (translated)
        return translated;

    if (cl_languagewarnings->integer) {
        if (cl_languagewarningsaserrors->integer)
            Com_Error(ERR_LOCALIZATION, "Could not translate exe string \"%s\"", reference);
        else
            Com_Printf("^3WARNING: Could not translate exe string \"%s\"\n", reference);
        strcpy(sehSafeTranslateBuffer, "^1UNLOCALIZED(^7");
        strcat(sehSafeTranslateBuffer, reference);
        strcat(sehSafeTranslateBuffer, "^1)^7");
        return sehSafeTranslateBuffer;
    }

    strcpy(sehSafeTranslateBuffer, reference);
    return sehSafeTranslateBuffer;
}

/* Source: CoDUOMP.exe 0x004706c0..0x00470770.
 * Name and four-argument signature: exact same-module Mac symbol
 * SEH_GetLocalizedTokenReference. LTCG C: the reference arrives in ESI, the
 * message type in EDI and the error policy in EBX; only the output buffer
 * is pushed. SEH_StringEd_GetString is inlined. LOCMSG_NOERR returns failure
 * after the diagnostic so callers keep their unlocalized message. */
qboolean SEH_GetLocalizedTokenReference(const char *reference, char *output, const char *messageType, msgLocErrType_t errorType)
{
    const char *translated;

    translated = SEH_StringEd_GetString(reference);
    if (!translated) {
        if (cl_languagewarnings && cl_languagewarnings->integer) {
            if (cl_languagewarningsaserrors && cl_languagewarningsaserrors->integer && errorType != LOCMSG_NOERR)
                Com_Error(ERR_LOCALIZATION, "Could not translate part of %s: \"%s\"", messageType, reference);
            else
                Com_Printf("^3WARNING: Could not translate part of %s: \"%s\"\n", messageType, reference);
            translated = va("^1UNLOCALIZED(^7%s^1)^7", reference);
        } else {
            translated = va("%s", reference);
        }
        if (errorType == LOCMSG_NOERR)
            return qfalse;
    }

    /* Retail copies without a bound into the caller's 1024-byte buffer. */
    strcpy(output, translated);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00470780..0x00470a90.
 * Name and signature: exact same-module Mac symbol SEH_LocalizeTextMessage.
 * 0x14 starts a localized fragment, 0x15 a plain fragment and 0x16 escapes
 * the next fragment's format insertion. Each "%s" in a fragment is replaced
 * by the next fragment; results rotate through two 1024-byte buffers. */
/* Retail 0x038b50a0: the first word after the dynamic-init objects, ahead of every C++ function-local static,
 * where c2 places selectany (COMDAT) data in link order (seh_text before fx_util's fxNextEffectToKill; synthetic probes: no plain, static, extern, namespace, class-member, template or inline-local form lands
 * there). The name is a reconstruction. */
__declspec(selectany) int32_t sehLocalizedMessageBufferIndex;

const char *SEH_LocalizeTextMessage(const char *input, const char *messageType, msgLocErrType_t errorType)
{
    /* Rotating storage at retail 0x038b51f8, among the C++ function-local statics (region 2). */
    static char sehLocalizedMessageBuffers[SEH_LOCALIZED_MESSAGE_BUFFER_COUNT][MAX_STRING_CHARS];
    char fragment[MAX_STRING_CHARS];
    char trailing[MAX_STRING_CHARS];
    char *output;
    const char *cursor;
    const char *start;
    int32_t outputLength;
    int32_t fragmentLength;
    int32_t pendingInsertions;
    qboolean translate;
    qboolean allowInsertion;
    qboolean insertedHere;
    qboolean restorePercents;
    int32_t i;

    sehLocalizedMessageBufferIndex = (sehLocalizedMessageBufferIndex + 1) % SEH_LOCALIZED_MESSAGE_BUFFER_COUNT;
    /* Mac 0xcb230 clears the buffer, then rereads the index for output. */
    memset(sehLocalizedMessageBuffers[sehLocalizedMessageBufferIndex], 0, MAX_STRING_CHARS);
    output = sehLocalizedMessageBuffers[sehLocalizedMessageBufferIndex];

    outputLength = 0;
    translate = qtrue;
    allowInsertion = qtrue;
    pendingInsertions = 0;
    restorePercents = qfalse;
    insertedHere = qfalse;
    start = input;
    cursor = input;

    while (*start) {
        if (*cursor && *cursor != SEH_LOCALIZED_SEPARATOR && *cursor != SEH_PLAIN_SEPARATOR && *cursor != SEH_ESCAPE_CHAR) {
            cursor++;
            continue;
        }

        if (cursor > start) {
            fragmentLength = cursor - start;
            /* Retail copies the fragment into the 1024-byte buffer without
             * a bound: Mac 0xcb230 calls Q_strncpyz with the fragment length
             * plus one, which retail inlines (0x0047082d..0x00470842). */
            Q_strncpyz(fragment, start, fragmentLength + 1);

            if (translate) {
                if (!SEH_GetLocalizedTokenReference(fragment, fragment, messageType, errorType))
                    return NULL;
                fragmentLength = strlen(fragment);
            }

            if ((unsigned int)(fragmentLength + outputLength) >= MAX_STRING_CHARS) {
                if (cl_languagewarnings && cl_languagewarnings->integer && cl_languagewarningsaserrors && cl_languagewarningsaserrors->integer && errorType != LOCMSG_NOERR)
                    Com_Error(ERR_DROP, "%s too long when translated: \"%s\"", messageType, input);
                Com_Printf("%s too long when translated: \"%s\"\n", messageType, input);
                /* Retail goes on to write past the 1024-byte result buffer. */
            }

            for (i = 0; i < fragmentLength - 1; i++) {
                if (fragment[i] == '%' && fragment[i + 1] == 's') {
                    if (allowInsertion && !insertedHere) {
                        pendingInsertions++;
                        insertedHere = qtrue;
                    } else {
                        fragment[i] = SEH_ESCAPE_CHAR;
                        restorePercents = qtrue;
                    }
                }
            }

            if (pendingInsertions - insertedHere) {
                /* Retail copies the tail and terminates only when a %s is
                 * found (0x0047095e..0x0047097e); otherwise the trailing
                 * buffer keeps its previous contents. */
                for (i = 0; i < outputLength - 1; i++) {
                    if (output[i] == '%' && output[i + 1] == 's') {
                        strcpy(trailing, &output[i + SEH_FORMAT_INSERT_LENGTH]);
                        output[i] = 0;
                        break;
                    }
                }
                strcpy(&output[i], fragment);
                strcpy(&output[i + fragmentLength], trailing);
                outputLength -= SEH_FORMAT_INSERT_LENGTH;
                pendingInsertions--;
            } else {
                strcpy(&output[outputLength], fragment);
            }
            /* Assignment order picks retail's register/schedule ties. */
            insertedHere = qfalse;
            outputLength += fragmentLength;
        }

        allowInsertion = qtrue;
        if (*cursor == SEH_LOCALIZED_SEPARATOR) {
            translate = qtrue;
            cursor++;
        } else if (*cursor == SEH_PLAIN_SEPARATOR) {
            translate = qfalse;
            cursor++;
        }
        if (*cursor == SEH_ESCAPE_CHAR) {
            allowInsertion = qfalse;
            cursor++;
        }
        start = cursor;
    }

    if (restorePercents) {
        for (i = 0; i < outputLength; i++) {
            if (output[i] == SEH_ESCAPE_CHAR)
                output[i] = '%';
        }
    }
    return output;
}

/* Source: CoDUOMP.exe 0x00470aa0..0x00470aba.
 * The Mac build inlines this predicate into its named KSC5601 collapse and
 * character-reader routines; the Windows function boundary and byte ranges
 * prove its role. */
static byte Korean_ValidKSC5601HangulCode(
    uint8_t lead, uint8_t trail)
{
    return (lead >= KSC5601_HANGUL_LEAD_FIRST &&
           lead <= KSC5601_HANGUL_LEAD_LAST &&
           trail > KSC5601_HANGUL_TRAIL_ABOVE &&
           trail < KSC5601_HANGUL_TRAIL_BELOW) ? 1 : 0;
}

/* Source: CoDUOMP.exe 0x00470ac0..0x00470adf.
 * Evidence: repaired function record. */
byte Korean_ValidKSC5601HangulCodePacked(int32_t character)
{
    return Korean_ValidKSC5601HangulCode(
        (uint8_t)((uint32_t)character >> 8),
        (uint8_t)character);
}

/* Source: CoDUOMP.exe 0x00470ae0..0x00470b13.
 * Name and signature: exact same-module Mac symbol
 * Korean_CollapseKSC5601HangulCode. */
int32_t Korean_CollapseKSC5601HangulCode(unsigned int character)
{
    if (Korean_ValidKSC5601HangulCodePacked(character)) {
        character -= KSC5601_HANGUL_COLLAPSE_BASE;
        return (character >> 8) * KSC5601_HANGUL_ROW_WIDTH + (character & 0xff);
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00470b20..0x00470b4e.
 * Name and signature: exact same-module Mac symbol Taiwanese_ValidBig5Code. */
byte Taiwanese_ValidBig5Code(unsigned int character)
{
    byte lead = (byte)(character >> 8);
    byte trail = (byte)character;

    if (((lead >= BIG5_LEAD_FIRST_RANGE_FIRST && lead <= BIG5_LEAD_FIRST_RANGE_LAST) ||
         (lead >= BIG5_LEAD_SECOND_RANGE_FIRST && lead <= BIG5_LEAD_SECOND_RANGE_LAST)) &&
        ((trail >= BIG5_TRAIL_FIRST_RANGE_FIRST && trail <= BIG5_TRAIL_FIRST_RANGE_LAST) ||
         (trail >= BIG5_TRAIL_SECOND_RANGE_FIRST && trail <= BIG5_TRAIL_SECOND_RANGE_LAST)))
        return 1;
    return 0;
}

/* Source: CoDUOMP.exe 0x00470b50..0x00470b63.
 * Name and signature: exact same-module Mac symbol
 * Taiwanese_IsTrailingPunctuation. */
byte Taiwanese_IsTrailingPunctuation(unsigned int character)
{
    if (character >= BIG5_TRAILING_PUNCTUATION_FIRST && character < BIG5_TRAILING_PUNCTUATION_END)
        return 1;
    return 0;
}

/* Source: CoDUOMP.exe 0x00470b70..0x00470bc4.
 * Name and signature: exact same-module Mac symbol
 * Taiwanese_CollapseBig5Code. */
int32_t Taiwanese_CollapseBig5Code(unsigned int character)
{
    if (Taiwanese_ValidBig5Code(character)) {
        character -= BIG5_COLLAPSE_BASE;
        if ((character & 0xff) >= BIG5_SECOND_RANGE_COLLAPSED_FIRST)
            character -= BIG5_SECOND_RANGE_GAP;
        return (character >> 8) * BIG5_COLLAPSED_ROW_WIDTH + (character & 0xff);
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00470bd0..0x00470bf9.
 * The Windows optimizer emits this byte-pair specialization for
 * SEH_ReadCharFromString. */
static byte Japanese_ValidShiftJISBytes(byte lead, byte trail)
{
    if (((lead >= SHIFT_JIS_LEAD_FIRST_RANGE_FIRST && lead <= SHIFT_JIS_LEAD_FIRST_RANGE_LAST) ||
         (lead >= SHIFT_JIS_LEAD_SECOND_RANGE_FIRST && lead <= SHIFT_JIS_LEAD_SECOND_RANGE_LAST)) &&
        ((trail >= SHIFT_JIS_TRAIL_FIRST_RANGE_FIRST && trail <= SHIFT_JIS_TRAIL_FIRST_RANGE_LAST) ||
         (trail >= SHIFT_JIS_TRAIL_SECOND_RANGE_FIRST && trail <= SHIFT_JIS_TRAIL_SECOND_RANGE_LAST)))
        return 1;
    return 0;
}

/* Source: CoDUOMP.exe 0x00470c00..0x00470c2e.
 * Evidence: repaired function record.
 * Name and signature: exact same-module Mac symbol
 * Japanese_ValidShiftJISCode. */
byte Japanese_ValidShiftJISCode(unsigned int character)
{
    return Japanese_ValidShiftJISBytes((byte)(character >> 8), (byte)character);
}

/* Source: CoDUOMP.exe 0x00470c30..0x00470c43.
 * Name and signature: exact same-module Mac symbol
 * Japanese_IsTrailingPunctuation. */
byte Japanese_IsTrailingPunctuation(unsigned int character)
{
    if (character >= SHIFT_JIS_TRAILING_PUNCTUATION_FIRST && character < SHIFT_JIS_TRAILING_PUNCTUATION_END)
        return 1;
    return 0;
}

/* Source: CoDUOMP.exe 0x00470c50..0x00470cb8.
 * Name and signature: exact same-module Mac symbol
 * Japanese_CollapseShiftJISCode. */
int32_t Japanese_CollapseShiftJISCode(unsigned int character)
{
    if (Japanese_ValidShiftJISCode(character)) {
        character -= SHIFT_JIS_COLLAPSE_BASE;
        if ((character & 0xff) >= SHIFT_JIS_LOW_GAP_FIRST)
            --character;
        if ((character & 0xff00) >= SHIFT_JIS_HIGH_RANGE_FIRST)
            character -= SHIFT_JIS_HIGH_RANGE_GAP;
        return (character >> 8) * SHIFT_JIS_COLLAPSED_ROW_WIDTH + (character & 0xff);
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00470cc0..0x00470cda.
 * Evidence: repaired function record.
 * The Windows optimizer emits this byte-pair specialization alongside the
 * packed-code function. */
static byte Chinese_ValidGBBytes(uint8_t lead, uint8_t trail)
{
    return (lead >= GB2312_LEAD_FIRST &&
           lead <= GB2312_LEAD_LAST &&
           trail > GB2312_TRAIL_ABOVE &&
           trail < GB2312_TRAIL_BELOW) ? 1 : 0;
}

/* Source: CoDUOMP.exe 0x00470ce0..0x00470cff.
 * Name and signature: exact same-module Mac symbol Chinese_ValidGBCode. */
byte Chinese_ValidGBCode(int32_t character)
{
    return Chinese_ValidGBBytes(
        (uint8_t)((uint32_t)character >> 8),
        (uint8_t)character);
}

/* Source: CoDUOMP.exe 0x00470d00..0x00470d13.
 * Name and signature: exact same-module Mac symbol
 * Chinese_IsTrailingPunctuation. */
byte Chinese_IsTrailingPunctuation(unsigned int character)
{
    if (character > GB2312_TRAILING_PUNCTUATION_ABOVE && character < GB2312_TRAILING_PUNCTUATION_END)
        return 1;
    return 0;
}

/* Source: CoDUOMP.exe 0x00470d20..0x00470d50.
 * Name and signature: exact same-module Mac symbol Chinese_CollapseGBCode. */
int32_t Chinese_CollapseGBCode(unsigned int character)
{
    if (Chinese_ValidGBCode(character)) {
        character -= GB2312_COLLAPSE_BASE;
        return (character >> 8) * GB2312_COLLAPSED_ROW_WIDTH + (character & 0xff);
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00470d60..0x00470e9f.
 * Name and signature: exact same-module Mac symbol SEH_ReadCharFromString.
 * Invalid multibyte pairs consume only their first byte. */
int32_t SEH_ReadCharFromString(const char **text, qboolean *isTrailingPunctuation)
{
    const uint8_t *cursor = (const uint8_t *)*text;
    int32_t letter;

    if (rendererMultibyteTextEnabled) {
        switch (cl_language->integer) {
        case LANGUAGE_KOREAN:
            if (Korean_ValidKSC5601HangulCode(cursor[0], cursor[1])) {
                letter = (cursor[0] << 8) + cursor[1];
                *text = (const char *)(cursor + 2);
                if (isTrailingPunctuation)
                    *isTrailingPunctuation = qfalse;
                return letter;
            }
            break;
        case LANGUAGE_TAIWANESE:
            if (Taiwanese_ValidBig5Code((cursor[0] << 8) + cursor[1])) {
                letter = (cursor[0] << 8) + cursor[1];
                *text = (const char *)(cursor + 2);
                if (isTrailingPunctuation)
                    *isTrailingPunctuation = Taiwanese_IsTrailingPunctuation(letter);
                return letter;
            }
            break;
        case LANGUAGE_JAPANESE:
            if (Japanese_ValidShiftJISBytes(cursor[0], cursor[1])) {
                letter = (cursor[0] << 8) + cursor[1];
                *text = (const char *)(cursor + 2);
                if (isTrailingPunctuation)
                    *isTrailingPunctuation = Japanese_IsTrailingPunctuation(letter);
                return letter;
            }
            break;
        case LANGUAGE_CHINESE:
            if (Chinese_ValidGBCode((cursor[0] << 8) + cursor[1])) {
                letter = (cursor[0] << 8) + cursor[1];
                *text = (const char *)(cursor + 2);
                if (isTrailingPunctuation)
                    *isTrailingPunctuation = Chinese_IsTrailingPunctuation(letter) != 0;
                return letter;
            }
            break;
        }
    }

    letter = *cursor;
    *text = (const char *)(cursor + 1);
    if (isTrailingPunctuation)
        *isTrailingPunctuation =
            letter == '!' || letter == '?' || letter == ',' || letter == '.' || letter == ';' || letter == ':';
    return letter;
}

/* Source: CoDUOMP.exe 0x00470eb0..0x00470eb5.
 * Evidence: repaired function record.
 * Name and signature: exact same-module Mac symbol Language_IsAsian. */
qboolean Language_IsAsian(void)
{
    return rendererMultibyteTextEnabled;
}

/* Source: CoDUOMP.exe 0x00470ec0..0x00470eda.
 * Evidence: repaired function record.
 * Exact Mac name was not retained. The predicate is true for every language
 * except Taiwanese, Japanese, and Chinese, the three source encodings whose
 * text layout does not use ordinary inter-word spaces. */
qboolean Language_UsesSpaces(void)
{
    return cl_language->integer < LANGUAGE_TAIWANESE ||
           cl_language->integer > LANGUAGE_CHINESE;
}

/* Source: CoDUOMP.exe 0x00470ee0..0x00471041.
 * Name and signature: exact same-module Mac symbol SEH_PrintStrlen. The
 * Windows optimizer inlines SEH_ReadCharFromString into this body; the
 * `for` loop raises its call-site frequency so all four validators inline. */
int32_t SEH_PrintStrlen(const char *text)
{
    int32_t length = 0;
    const char *cursor = text;

    if (cursor != NULL) {
        for (; *cursor; ) {
            const int32_t character =
                SEH_ReadCharFromString(&cursor, NULL);

            if (character == '^' && cursor != NULL && *cursor != '^' &&
                *cursor >= '0' && *cursor <= '9') {
                ++cursor;
            } else if (character != '\n' && character != '\r') {
                ++length;
            }
        }
    }

    return length;
}




#ifdef __cplusplus
}
#endif
