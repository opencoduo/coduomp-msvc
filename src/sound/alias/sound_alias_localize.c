/* Built with /GS: retail Com_SetStringEdReference 0x00438a90 loads the security cookie. */
#include "sound_alias_private.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STRINGED_ENTRY_REFERENCE_PREFIX "REFERENCE           "
#define STRINGED_ENTRY_ENGLISH_PREFIX "\r\nLANG_ENGLISH        \""
#define STRINGED_ENTRY_SUFFIX "\"\r\n\r\n"
#define STRINGED_END_MARKER_SUFFIX "\r\nENDMARKER\r\n\r\n\r\n"

/* Sources: CoDUOMP.exe 0x004389f0..0x00438a88 and coduo_lnxded
 * 0x0806eb5f..0x0806ec2a.
 * Name: same-module Mac symbol Com_WriteStringEdReferenceToFile. */
void Com_WriteStringEdReferenceToFile(const char *reference, const char *englishText, int32_t fileHandle)
{
    const char *text;

    /* Retail measures each literal at run time (0x004389f0). */
    text = STRINGED_ENTRY_REFERENCE_PREFIX;
    FS_Write(text, strlen(text), fileHandle);
    FS_Write(reference, strlen(reference), fileHandle);
    text = STRINGED_ENTRY_ENGLISH_PREFIX;
    FS_Write(text, strlen(text), fileHandle);
    FS_Write(englishText, strlen(englishText), fileHandle);
    text = STRINGED_ENTRY_SUFFIX;
    FS_Write(text, strlen(text), fileHandle);
}

/* StringEd keywords; retail compares each with an inlined strcmp against the
 * literal (repe cmpsb of 10 bytes, 0x00438bb3..0x00438cf8). */
#define STRINGED_REFERENCE "REFERENCE"
#define STRINGED_END_MARKER "ENDMARKER"
#define STRINGED_SUBTITLE_FILE "soundaliases/subtitle.st"
#define STRINGED_TEMPORARY_FILE "soundaliases/temp.st"

/* Sources: CoDUOMP.exe 0x00438a90..0x00438e2b and coduo_lnxded
 * 0x0806ec2b..0x0806ef7d.
 * Name: same-module Mac symbol Com_SetStringEdReference. The existing
 * StringEd file is rewritten through temp.st so an existing reference can be
 * replaced without disturbing unrelated entries or the final ENDMARKER. */
void Com_SetStringEdReference(
    const char *subtitle, const char *englishText)
{
    void *subtitleBuffer;
    char *parseCursor;
    char *writeStart;
    char temporaryOSPath[MAX_OSPATH];
    char subtitleOSPath[MAX_OSPATH];

    enum {
        END_MARKER_LINE_ENDING_LENGTH = 2,
        END_MARKER_WRITE_TRIM = sizeof(STRINGED_END_MARKER) - 1 +
            END_MARKER_LINE_ENDING_LENGTH
    };
    const char *endMarkerSuffix;
    qboolean found = qfalse;
    const char *const reference = subtitle + 9;

    const int32_t temporaryHandle =
        FS_FOpenFileWrite(STRINGED_TEMPORARY_FILE);
    if (temporaryHandle == 0) {
        Com_Printf(
            "WARNING: Could not open output file %s for writing\n",
            STRINGED_TEMPORARY_FILE);
        return;
    }

    if (FS_ReadFile(STRINGED_SUBTITLE_FILE, &subtitleBuffer) < 0) {
        Com_Printf(
            "WARNING: Could not read local copy of StringEd file %s\n",
            STRINGED_SUBTITLE_FILE);
        FS_FCloseFile(temporaryHandle);
        return;
    }

    Com_BeginParseSession(STRINGED_SUBTITLE_FILE);
    parseCursor = subtitleBuffer;
    writeStart = subtitleBuffer;

    for (;;) {
        char *token = Com_Parse(&parseCursor);
        if (parseCursor == NULL)
            break;

        if (strcmp(token, STRINGED_END_MARKER) == 0) {
            /* Retail trims the marker and line ending from the span with no
             * minimum-length test (0x00438d53..0x00438d5b). */
            if (writeStart < parseCursor)
                FS_Write(writeStart, parseCursor - writeStart - END_MARKER_WRITE_TRIM, temporaryHandle);
            break;
        }

        if (strcmp(token, STRINGED_REFERENCE) == 0) {
            token = Com_ParseOnLine(&parseCursor);
            if (strcmp(token, reference) == 0) {
                if (writeStart < parseCursor) {
                    (void)FS_Write(
                        writeStart,
                        (int32_t)(parseCursor - writeStart),
                        temporaryHandle);
                }

                Com_WriteStringEdReferenceToFile(
                    reference, englishText, temporaryHandle);
                found = qtrue;

                do {
                    writeStart = parseCursor;
                    token = Com_Parse(&parseCursor);
                    if (parseCursor == NULL) {
                        writeStart = NULL;
                        break;
                    }
                } while (
                    strcmp(token, STRINGED_REFERENCE) != 0 &&
                    strcmp(token, STRINGED_END_MARKER) != 0);

                if (parseCursor != NULL)
                    Com_UngetToken();
            }
        }

        Com_SkipRestOfLine(&parseCursor);
    }

    if (!found) {
        Com_WriteStringEdReferenceToFile(
            reference, englishText, temporaryHandle);
    }

    Com_EndParseSession();
    FS_FreeFile(subtitleBuffer);
    /* Retail measures the literal at run time (0x00438d94). */
    endMarkerSuffix = STRINGED_END_MARKER_SUFFIX;
    FS_Write(endMarkerSuffix, strlen(endMarkerSuffix), temporaryHandle);
    FS_FCloseFile(temporaryHandle);

    FS_BuildOSPath(fs_basepath->string, fs_gamedir,
                   STRINGED_TEMPORARY_FILE, temporaryOSPath);
    FS_BuildOSPath(fs_basepath->string, fs_gamedir,
                   STRINGED_SUBTITLE_FILE, subtitleOSPath);
    FS_CopyFile(temporaryOSPath, subtitleOSPath);
    FS_Remove(temporaryOSPath);
}

#define LOCALIZE_MAX_COLUMNS 256
#define LOCALIZE_FIELD_CAPACITY 1024
#define SUBTITLE_REFERENCE_PREFIX "SUBTITLE_"
#define SUBTITLE_REFERENCE_PREFIX_LENGTH 9

/* Sources: CoDUOMP.exe 0x00438e30..0x004395c5 and coduo_lnxded
 * 0x0806ef7e..0x0806fa61.
 * Name: same-module Mac symbol Com_ProcessSoundAliasFileLocalization. The second path
 * argument is present in the source ABI but is never read by this body.
 * Locals follow coduo_lnxded: one index `i` serves the field, column and
 * subtitle-character loops, `len` both subtitle and output lengths, and
 * `token` is reused for the text written to the output file. */
void Com_ProcessSoundAliasFileLocalization(const char *csvPath, const char *unusedPath)
{
    int i;
    int columnCount;
    int len;
    int localizedCount;
    char *fileBuffer;
    char *parseCursor;
    char writableOSPath[MAX_OSPATH];
    char cellValues[SND_ALIAS_FIELD_COUNT][LOCALIZE_FIELD_CAPACITY];
    char subtitleReference[LOCALIZE_FIELD_CAPACITY];
    char temporaryOSPath[MAX_OSPATH];
    char csvOSPath[MAX_OSPATH];
    char *token;
    char *rowStart;
    uint8_t seenFields[SND_ALIAS_FIELD_COUNT];
    qboolean shouldLocalize;
    int outputHandle;
    FILE *writableProbe;
    int columnMap[LOCALIZE_MAX_COLUMNS];
    snd_alias_parse_node_t parseNode;
    const char *temporaryCsv;
    qboolean hasNameColumn;
    qboolean hasFileColumn;

    temporaryCsv = "soundaliases/temp.csv";
    FS_BuildOSPath(fs_basepath->string, fs_gamedir, csvPath, writableOSPath);
    Com_Printf("Processing sound alias file %s..\n", writableOSPath);

    writableProbe = fopen(writableOSPath, "r+");
    if (!writableProbe) {
        Com_Printf("WARNING: Can not write to sound alias file %s\n", writableOSPath);
        return;
    }
    fclose(writableProbe);

    if (FS_ReadFile(csvPath, (void **)&fileBuffer) < 0) {
        Com_Printf("WARNING: Could not read sound alias file %s\n", csvPath);
        return;
    }

    outputHandle = FS_FOpenFileWrite(temporaryCsv);
    if (!outputHandle) {
        Com_Printf("WARNING: Could not open output file %s for writing\n", temporaryCsv);
        return;
    }

    Com_BeginParseSession(csvPath);
    Com_SetCSV(qtrue);
    parseCursor = fileBuffer;
    /* Retail clears both counters only here (0x00438f59). */
    columnCount = 0;
    localizedCount = 0;

    /* Top-of-loop break, not `while (parseCursor)`: Mac 0xdb0c0+0x118 tests at the
     * loop head with every continue branching back to it (its while loops test
     * at the bottom), and this form reproduces retail 0x00438e30..0x004395c5. */
    for (;;) {
        if (!parseCursor)
            break;

        while (*parseCursor == '\r')
            parseCursor++;

        if (*parseCursor == '\n') {
            parseCursor++;
            FS_Write("\r\n", 2, outputHandle);
        }

        rowStart = parseCursor;
        token = Com_Parse(&parseCursor);
        if (!parseCursor)
            break;

        /* coduo_lnxded's "#Chateau" test only sets `i`; retail drops the dead
         * store but keeps the string unreferenced at 0x005973a0. */
        if (!Q_stricmp(token, "#Chateau"))
            i = 0;

        if (!token[0] || token[0] == '#') {
            Com_SkipRestOfLine(&parseCursor);
            if (*rowStart == '\n')
                FS_Write("\r", 1, outputHandle);
            FS_Write(rowStart, parseCursor - rowStart, outputHandle);
            continue;
        }

        if (!columnCount) {
            hasNameColumn = qfalse;
            hasFileColumn = qfalse;

            do {
                columnMap[columnCount] = SND_ALIAS_FIELD_UNKNOWN;

                for (i = SND_ALIAS_FIELD_NAME; i < SND_ALIAS_FIELD_COUNT; i++) {
                    /* Retail inlines Q_stricmp's null tests before the
                     * 99999-character compare (0x0043902c). */
                    if (!Q_stricmp(soundAliasFieldNames[i], token)) {
                        columnMap[columnCount] = i;
                        if (i == SND_ALIAS_FIELD_NAME)
                            hasNameColumn = qtrue;
                        else if (i == SND_ALIAS_FIELD_FILE)
                            hasFileColumn = qtrue;
                        break;
                    }
                }

                columnCount++;
                if (columnCount == LOCALIZE_MAX_COLUMNS || !parseCursor || *parseCursor == '\n')
                    break;
                token = Com_ParseOnLine(&parseCursor);
            } while (1);

            if (!hasNameColumn || !hasFileColumn)
                Com_Error(ERR_DROP, "\x15Sound alias file %s: missing 'name' and/or 'file' columns\n", com_soundAliasGlob.currentFile);

            Com_SkipRestOfLine(&parseCursor);
            if (*rowStart == '\n')
                FS_Write("\r", 1, outputHandle);
            FS_Write(rowStart, parseCursor - rowStart, outputHandle);
            continue;
        }

        memset(seenFields, 0, sizeof(seenFields));
        Com_LoadSoundAliasDefaults(&parseNode, qfalse);

        /* Retail tests the advanced column against the count before
         * parsing the next token (0x00439193). */
        i = 0;
        for (;;) {
            strcpy(cellValues[columnMap[i]], token);
            if (token[0])
                Com_LoadSoundAliasField("", token, columnMap[i], seenFields, &parseNode);
            i++;
            if (i == columnCount)
                break;
            token = Com_ParseOnLine(&parseCursor);
        }

        if (!seenFields[SND_ALIAS_FIELD_NAME] || !seenFields[SND_ALIAS_FIELD_FILE])
            Com_Error(ERR_DROP, "\x15Sound alias file %s: alias entry missing name and/or file\n", com_soundAliasGlob.currentFile);

        shouldLocalize = qfalse;
        if (seenFields[SND_ALIAS_FIELD_SUBTITLE]) {
            len = strlen(cellValues[SND_ALIAS_FIELD_SUBTITLE]);
            for (i = 0; i < len; i++) {
                if (cellValues[SND_ALIAS_FIELD_SUBTITLE][i] >= 'A' && cellValues[SND_ALIAS_FIELD_SUBTITLE][i] <= 'Z')
                    continue;
                if (cellValues[SND_ALIAS_FIELD_SUBTITLE][i] >= '0' && cellValues[SND_ALIAS_FIELD_SUBTITLE][i] <= '9')
                    continue;
                if (cellValues[SND_ALIAS_FIELD_SUBTITLE][i] == '_')
                    continue;
                break;
            }
            if (i < len || Q_strncmp(cellValues[SND_ALIAS_FIELD_SUBTITLE], SUBTITLE_REFERENCE_PREFIX, SUBTITLE_REFERENCE_PREFIX_LENGTH)
                || !Com_StringEdReferenceExists(cellValues[SND_ALIAS_FIELD_SUBTITLE]))
                shouldLocalize = qtrue;
        }

        if (shouldLocalize) {
            for (i = 0; i < columnCount; i++) {
                if (columnMap[i] && seenFields[columnMap[i]]) {
                    if (columnMap[i] == SND_ALIAS_FIELD_SUBTITLE) {
                        /* Retail lays out the existing-reference arm first
                         * (0x004392e2). */
                        token = (char *)Com_GetSubtitleStringEdReference(cellValues[SND_ALIAS_FIELD_SUBTITLE]);
                        if (token) {
                            Com_sprintf(subtitleReference, sizeof(subtitleReference), "%s%s", SUBTITLE_REFERENCE_PREFIX, token);
                            token = Q_strupr(subtitleReference);
                        } else {
                            if (seenFields[SND_ALIAS_FIELD_SEQUENCE])
                                Com_sprintf(subtitleReference, sizeof(subtitleReference), "%s%s_%s", SUBTITLE_REFERENCE_PREFIX,
                                            cellValues[SND_ALIAS_FIELD_NAME], cellValues[SND_ALIAS_FIELD_SEQUENCE]);
                            else
                                Com_sprintf(subtitleReference, sizeof(subtitleReference), "%s%s", SUBTITLE_REFERENCE_PREFIX,
                                            cellValues[SND_ALIAS_FIELD_NAME]);
                            token = Q_strupr(subtitleReference);
                            Com_SetStringEdReference(subtitleReference, cellValues[SND_ALIAS_FIELD_SUBTITLE]);
                            localizedCount++;
                        }
                        len = strlen(token);
                        FS_Write(token, len, outputHandle);
                    } else {
                        /* Retail tests the separators separately in each arm
                         * (0x0043939a, 0x004393ef). */
                        if (i == columnCount - 1) {
                            if (strchr(cellValues[columnMap[i]], ',') || strchr(cellValues[columnMap[i]], ' ')
                                || strchr(cellValues[columnMap[i]], '\n') || strchr(cellValues[columnMap[i]], '\r'))
                                token = va("\"%s\"", cellValues[columnMap[i]]);
                            else
                                token = va("%s", cellValues[columnMap[i]]);
                        } else {
                            if (strchr(cellValues[columnMap[i]], ',') || strchr(cellValues[columnMap[i]], ' ')
                                || strchr(cellValues[columnMap[i]], '\n') || strchr(cellValues[columnMap[i]], '\r'))
                                token = va("\"%s\",", cellValues[columnMap[i]]);
                            else
                                token = va("%s,", cellValues[columnMap[i]]);
                        }
                        len = strlen(token);
                        FS_Write(token, len, outputHandle);
                    }
                } else if (i != columnCount - 1) {
                    FS_Write(",", 1, outputHandle);
                }
            }

            FS_Write("\r\n", 2, outputHandle);
            Com_SkipRestOfLine(&parseCursor);
        } else {
            Com_SkipRestOfLine(&parseCursor);
            FS_Write(rowStart, parseCursor - rowStart, outputHandle);
        }
    }

    Com_EndParseSession();
    FS_FCloseFile(outputHandle);
    FS_BuildOSPath(fs_basepath->string, fs_gamedir, temporaryCsv, temporaryOSPath);
    FS_BuildOSPath(fs_basepath->string, fs_gamedir, csvPath, csvOSPath);
    if (localizedCount)
        FS_CopyFile(temporaryOSPath, csvOSPath);
    FS_Remove(temporaryOSPath);
    Com_Printf("Localized %i sound alias subtitles\n", localizedCount);
}

/* Sources: CoDUOMP.exe 0x004395d0..0x0043968c and coduo_lnxded
 * 0x0806fa62..0x0806fb9a.
 * Name: same-module Mac symbol COM_WriteFinalStringEdFile. MSVC passes the
 * source path in EAX as an internal calling optimization; maintained source
 * exposes the ordinary two-path source signature. */
void COM_WriteFinalStringEdFile(
    const char *sourcePath, const char *destinationPath)
{
    FILE *source = fopen(sourcePath, "rb");
    long byteCount;
    void *buffer;
    FILE *destination;
    if (source == NULL)
        return;

    (void)fseek(source, 0, SEEK_END);
    byteCount = ftell(source);
    (void)fseek(source, 0, SEEK_SET);

    buffer = malloc((size_t)byteCount);
    if (fread(buffer, 1, (size_t)byteCount, source) !=
        (size_t)byteCount) {
        Com_Error(
            0,
            "\x15Short read in COM_WriteFinalStringEdFile()\n");
    }
    (void)fclose(source);

    destination = fopen(destinationPath, "wb");
    if (destination == NULL) {
        free(buffer);
        return;
    }

    if (fwrite(buffer, 1, (size_t)byteCount, destination) !=
        (size_t)byteCount) {
        Com_Error(
            0,
            "\x15Short write in COM_WriteFinalStringEdFile()\n");
    }
    (void)fclose(destination);
    free(buffer);
}
