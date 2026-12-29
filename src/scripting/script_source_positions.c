#ifndef SCRIPT_SOURCE_POSITIONS_C_DECLS
#define SCRIPT_SOURCE_POSITIONS_C_DECLS
#include <string.h>

#include "script_runtime_host.h"
#include "script_source_positions.h"

#ifndef SCRIPT_CODEGEN_MODE_RELEASE_STRINGS
#define SCRIPT_CODEGEN_MODE_RELEASE_STRINGS 2
#endif
enum {
    SCRIPT_SOURCE_POS_INITIAL_CAPACITY = 65536,
    SCRIPT_SOURCE_FILE_INITIAL_CAPACITY = 16,
    SCRIPT_CODEGEN_MODE_RELOCATED = 1
};
#endif /* SCRIPT_SOURCE_POSITIONS_C_DECLS */

#if !defined(SCRIPT_SOURCE_POSITIONS_C_PIECE) || SCRIPT_SOURCE_POSITIONS_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0047fdb0..0x0047fdce.
 * The Windows executable retains this loaded-code predicate as a separate
 * out-of-line copy even though its recovered callers inline the same test. */
qboolean ScriptCode_IsLoadedCodePos(const uint8_t *codePos)
{
    return codePos >= script_codeBase && codePos < script_codeBase + script_codeSize;
}

/* Source: CoDUOMP.exe 0x0047fdd0..0x0047fde8.
 * Name: exact same-module Mac symbol Scr_IsInDeveloperOpcodeMemory. */
qboolean Scr_IsInDeveloperOpcodeMemory(const uint8_t *codePos)
{
    return codePos >= script_developerOpBuffer && codePos < script_codeTransferEnd;
}

/* Source: CoDUOMP.exe 0x0047fdf0..0x0047fe08.
 * Name: exact same-module Mac symbol Scr_IsInOpcodeMemory. Unlike the loaded
 * predicate above, this covers the complete committed script-code hunk. */
qboolean Scr_IsInOpcodeMemory(const uint8_t *codePos)
{
    return codePos >= script_codeBase && codePos < script_codeEnd;
}
#endif

#if !defined(SCRIPT_SOURCE_POSITIONS_C_PIECE) || SCRIPT_SOURCE_POSITIONS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00481080..0x00481183. */
void InitOpcodeLookup(void)
{
    int32_t tableIndex;
    if (script_debugReportMode == qfalse) {
        return;
    }

    for (tableIndex = 0;
         tableIndex < SCRIPT_SOURCE_POS_TABLE_COUNT; ++tableIndex) {
        script_sourcePosTableLimit[tableIndex] =
            SCRIPT_SOURCE_POS_INITIAL_CAPACITY;
        script_sourcePosTableCount[tableIndex] = 0;
        script_sourcePosTableBuffers[tableIndex] =
            (script_source_pos_record_t *)Z_MallocInternal(script_sourcePosTableLimit[tableIndex] *
                     sizeof(script_sourcePosTableBuffers[tableIndex][0]));
        memset(script_sourcePosTableBuffers[tableIndex], 0,
               script_sourcePosTableLimit[tableIndex] *
                   sizeof(script_sourcePosTableBuffers[tableIndex][0]));
    }

    script_sourcePosPoolCapacity = SCRIPT_SOURCE_POS_INITIAL_CAPACITY;
    script_sourcePosPoolCount = 0;
    script_sourcePosPool =
        (uint32_t *)Z_MallocInternal(script_sourcePosPoolCapacity * sizeof(script_sourcePosPool[0]));
    script_sourcePosLastCodePos = NULL;
    script_sourceCodePosCount = 0;

    script_sourceFileMax = SCRIPT_SOURCE_FILE_INITIAL_CAPACITY;
    script_sourceNumFiles = 0;
    script_sourceFiles =
        (script_source_file_record_t *)Z_MallocInternal(script_sourceFileMax * sizeof(script_sourceFiles[0]));
}

/* Source: CoDUOMP.exe 0x00481190..0x0048127e. */
void ShutdownOpcodeLookup(void)
{
    int32_t tableIndex;
    for (tableIndex = 0;
         tableIndex < SCRIPT_SOURCE_POS_TABLE_COUNT; ++tableIndex) {
        if (script_sourcePosTableBuffers[tableIndex] != NULL) {
            Z_FreeInternal(script_sourcePosTableBuffers[tableIndex]);
            script_sourcePosTableBuffers[tableIndex] = NULL;
        }
    }

    if (script_sourcePosPool != NULL) {
        Z_FreeInternal(script_sourcePosPool);
        script_sourcePosPool = NULL;
    }

    if (script_sourceFiles != NULL) {
        uint32_t index;
        for (index = 0; index < script_sourceNumFiles; ++index) {
            Z_FreeInternal(script_sourceFiles[index].filename);
        }
        Z_FreeInternal(script_sourceFiles);
        script_sourceFiles = NULL;
    }

    if (script_savedSourceFiles != NULL) {
        int32_t index;
        for (index = 0; index < script_savedSourceFileCount; ++index) {
            if (script_savedSourceFiles[index].source != NULL) {
                Z_FreeInternal(script_savedSourceFiles[index].source);
            }
        }
        Z_FreeInternal(script_savedSourceFiles);
        script_savedSourceFileCount = SCRIPT_SAVED_SOURCE_FILE_COUNT_NONE;
        script_savedSourceFiles = NULL;
    }
}

/* Source: CoDUOMP.exe 0x00481280..0x00481418. */
void AddOpcodePos(uint32_t sourcePos)
{
    uint32_t tableIndex;
    if (script_debugReportMode == qfalse ||
        script_codegenState == SCRIPT_CODEGEN_MODE_RELEASE_STRINGS) {
        return;
    }

    tableIndex = script_codegenState == SCRIPT_CODEGEN_MODE_RELOCATED ? 1U : 0U;

    if (script_sourcePosTableCount[tableIndex] >= script_sourcePosTableLimit[tableIndex]) {
        script_source_pos_record_t *newTable;
        script_sourcePosTableLimit[tableIndex] *= 2;
        newTable = (script_source_pos_record_t *)Z_MallocInternal(script_sourcePosTableLimit[tableIndex] * sizeof(newTable[0]));
        memset(newTable, 0, script_sourcePosTableLimit[tableIndex] * sizeof(newTable[0]));
        Com_Memcpy(newTable, script_sourcePosTableBuffers[tableIndex],
                   script_sourcePosTableCount[tableIndex] *
                       sizeof(newTable[0]));
        Z_FreeInternal(script_sourcePosTableBuffers[tableIndex]);
        script_sourcePosTableBuffers[tableIndex] = newTable;
    }

    if (script_sourcePosPoolCount >= script_sourcePosPoolCapacity) {
        uint32_t *newPool;
        script_sourcePosPoolCapacity *= 2;
        newPool = (uint32_t *)Z_MallocInternal(script_sourcePosPoolCapacity * sizeof(newPool[0]));
        Com_Memcpy(newPool, script_sourcePosPool,
                   script_sourcePosPoolCount * sizeof(newPool[0]));
        Z_FreeInternal(script_sourcePosPool);
        script_sourcePosPool = newPool;
    }

    if (script_codeLastOpcodePos == script_sourcePosLastCodePos) {
        script_sourcePosTableCount[tableIndex]--;
    } else {
        script_sourceCodePosCount = 0;
        script_sourcePosLastCodePos = script_codeLastOpcodePos;
        script_sourcePosTableBuffers[tableIndex][script_sourcePosTableCount[tableIndex]].sourcePosIndex = script_sourcePosPoolCount;
    }

    /* Retail stores each branch's code position through its own fixed table
     * (CoDUOMP.exe 0x004813a8..0x004813db). */
    if (script_codegenState != SCRIPT_CODEGEN_MODE_RELOCATED) {
        script_sourcePosTableBuffers[0][script_sourcePosTableCount[0]].codePos = script_sourcePosLastCodePos;
    } else {
        script_sourcePosTableBuffers[1][script_sourcePosTableCount[1]].codePos = script_sourcePosLastCodePos + (script_codeTransferEnd - script_codeTransferBase);
    }

    script_sourcePosPool[script_sourcePosTableBuffers[tableIndex][script_sourcePosTableCount[tableIndex]].sourcePosIndex + script_sourceCodePosCount] = sourcePos;
    script_sourcePosTableCount[tableIndex]++;
    script_sourceCodePosCount++;
    script_sourcePosPoolCount++;
}

/* Source: CoDUOMP.exe 0x00481420..0x004814aa. */
uint32_t GetPrevSourcePos(uint8_t *codePos, uint32_t sourcePosOffset)
{
    uint32_t tableIndex;
    int32_t low;
    int32_t high;
    int32_t middle;

    tableIndex = !ScriptCode_IsLoadedCodePos(codePos);
    low = 0;
    high = script_sourcePosTableCount[tableIndex] - 1;
    while (low <= high) {
        middle = (low + high) / 2;
        if (codePos > script_sourcePosTableBuffers[tableIndex][middle].codePos) {
            low = middle + 1;
            if (low == script_sourcePosTableCount[tableIndex] || codePos <= script_sourcePosTableBuffers[tableIndex][low].codePos) {
                return script_sourcePosPool[script_sourcePosTableBuffers[tableIndex][middle].sourcePosIndex + sourcePosOffset];
            }
        } else {
            high = middle - 1;
        }
    }

    return 0;
}

/* Source: CoDUOMP.exe 0x004814b0..0x004814b5. */
qboolean Scr_HasSourceFiles(void)
{
    return script_debugReportMode;
}

/* Source: CoDUOMP.exe 0x004814c0..0x00481521. */
void Scr_SaveSource(script_source_io_fn_t writeData)
{
    uint32_t index;
    writeData(&script_sourceNumFiles, sizeof(script_sourceNumFiles));

    for (index = 0; index < script_sourceNumFiles; ++index) {
        writeData(&script_sourceFiles[index].sourceLen,
                  sizeof(script_sourceFiles[index].sourceLen));
        if (script_sourceFiles[index].sourceLen > 0) {
            writeData(script_sourceFiles[index].source,
                      script_sourceFiles[index].sourceLen);
        }
    }
}

/* Source: CoDUOMP.exe 0x00481530..0x004815de. */
void Scr_LoadSource(script_source_io_fn_t readData)
{
    int i;

    readData(&script_savedSourceFileCount, sizeof(script_savedSourceFileCount));
    script_savedSourceFiles = (script_saved_source_file_t *)Z_MallocInternal(script_savedSourceFileCount * sizeof(script_savedSourceFiles[0]));
    for (i = script_savedSourceFileCount - 1; i >= 0; --i) {
        readData(&script_savedSourceFiles[i].sourceLen, sizeof(script_savedSourceFiles[i].sourceLen));
        if (script_savedSourceFiles[i].sourceLen > 0) {
            script_savedSourceFiles[i].source = (char *)Z_MallocInternal(script_savedSourceFiles[i].sourceLen);
            readData(script_savedSourceFiles[i].source, script_savedSourceFiles[i].sourceLen);
        } else {
            script_savedSourceFiles[i].source = NULL;
        }
    }
}

/* Source: CoDUOMP.exe 0x004815e0..0x00481622. */
void Scr_SkipSource(script_source_io_fn_t readData)
{
    int32_t sourceFileCount;
    int32_t index;

    readData(&sourceFileCount, sizeof(sourceFileCount));
    for (index = sourceFileCount - 1; index >= 0; --index) {
        int32_t sourceLen;

        readData(&sourceLen, sizeof(sourceLen));
        if (sourceLen > 0) {
            readData(NULL, sourceLen);
        }
    }
}

/* Source: CoDUOMP.exe 0x00481630..0x004816ad. */
script_source_file_record_t *Scr_GetNewSourceBuffer(void)
{
    if (script_sourceNumFiles >= script_sourceFileMax) {
        script_source_file_record_t *newFiles;
        script_sourceFileMax *= 2;
        newFiles = (script_source_file_record_t *)Z_MallocInternal(script_sourceFileMax * sizeof(newFiles[0]));
        Com_Memcpy(newFiles, script_sourceFiles,
                   script_sourceNumFiles * sizeof(newFiles[0]));
        Z_FreeInternal(script_sourceFiles);
        script_sourceFiles = newFiles;
    }

    return &script_sourceFiles[script_sourceNumFiles++];
}

/* Source: CoDUOMP.exe 0x004816b0..0x00481858. */
char *Scr_AddSourceBuffer(const char *filename,
                          uint8_t *normalCodeStart,
                          uint8_t *relocatedCodeStart)
{
    int32_t sourceLen;
    char *loadedSource;
    int32_t index;
    int32_t filenameLen;
    char *tracked;
    char *trackedSource;
    const char *src;
    char *dest;
    char ch;
    script_source_file_record_t *record;

    if (script_savedSourceFiles) {
        --script_savedSourceFileCount;
        sourceLen = script_savedSourceFiles[script_savedSourceFileCount].sourceLen;
        if (sourceLen < 0) {
            goto missing_source;
        }

        /* 0x00481704 walks both buffers by pointer and terminates through
         * the advanced destination. */
        loadedSource = (char *)Hunk_AllocateTempMemoryHighInternal(sourceLen + 1);
        src = script_savedSourceFiles[script_savedSourceFileCount].source;
        dest = loadedSource;
        for (index = 0; index < sourceLen; ++index) {
            ch = *src++;
            if (!ch) {
                ch = '\n';
            }
            *dest++ = ch;
        }
        *dest = 0;
        if (script_savedSourceFiles[script_savedSourceFileCount].source) {
            Z_FreeInternal(script_savedSourceFiles[script_savedSourceFileCount].source);
        }
    } else {
        int handle;

        sourceLen = FS_FOpenFileByMode(filename, &handle, FS_READ);
        if (sourceLen < 0) {
            goto missing_source;
        }

        loadedSource = (char *)Hunk_AllocateTempMemoryHighInternal(sourceLen + 1);
        FS_Read(loadedSource, sourceLen, handle);
        loadedSource[sourceLen] = 0;
        FS_FCloseFile(handle);
    }

    if (!script_sourceFiles) {
        script_sourcePos = NULL;
        return loadedSource;
    }

    /* Z_Malloc zeroes the whole combined allocation (0x004817e3..0x004817e7).
     * Besides initializing the record payload, this leaves a second NUL after
     * the transformed source so PrintSourcePos can select the post-final-line
     * sentinel without scanning uninitialized zone memory. */
    filenameLen = strlen(filename);
    tracked = (char *)Z_MallocInternal(filenameLen + sourceLen + 3);
    strcpy(tracked, filename);

    trackedSource = tracked + filenameLen + 1;
    src = loadedSource;
    dest = trackedSource;
    for (index = 0; index <= sourceLen; ++index) {
        ch = *src++;
        /* 0x00481815 selects without a branch (SETE/DEC/AND). */
        if (ch == '\n') {
            *dest = 0;
        } else {
            *dest = ch;
        }
        ++dest;
    }

    record = Scr_GetNewSourceBuffer();
    record->codeStart[SCRIPT_SOURCE_POS_TABLE_NORMAL] = normalCodeStart;
    record->codeStart[SCRIPT_SOURCE_POS_TABLE_RELOCATED] = relocatedCodeStart;
    record->filename = tracked;
    record->source = trackedSource;
    record->sourceLen = sourceLen;
    script_sourcePos = trackedSource;
    return loadedSource;

missing_source:
    if (script_sourceFiles != NULL) {
        script_source_file_record_t *record =
            Scr_GetNewSourceBuffer();
        record->codeStart[SCRIPT_SOURCE_POS_TABLE_NORMAL] = NULL;
        record->codeStart[SCRIPT_SOURCE_POS_TABLE_RELOCATED] = NULL;
        record->filename = NULL;
        record->source = NULL;
        record->sourceLen = -1;
    }
    return NULL;
}
#endif
