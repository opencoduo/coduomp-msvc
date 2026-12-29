#include "script_error_reporting.h"
#include "script_runtime_host.h"
#include "script_runtime_state.h"
#include "script_source_positions.h"
#include "script_value.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* Retail region 1 of scr_parser (C++ external definitions), 0x00a56b0c..0x00a56b3f in c1-key order; names
 * partly chosen for key order. */
uint32_t script_sourceNumFiles;
uint32_t script_sourcePosPoolCount;
uint32_t script_sourcePosPoolCapacity;
uint32_t script_sourceCodePosCount;
uint32_t script_sourceFileMax;
uint8_t *script_codeLastOpcodePos;
uint32_t script_sourcePosTableLimit[2];
uint8_t *script_sourcePosLastCodePos;
script_source_pos_record_t *script_sourcePosTableBuffers[2];
uint32_t script_sourcePosTableCount[2];

/* Retail region 2 of scr_parser (explicit zero, declaration order), 0x0389fe24..0x0389fe37. */
uint32_t *script_sourcePosPool = 0;
const char *script_sourcePos = 0;
const char *script_sourceFilename = 0;
script_source_file_record_t *script_sourceFiles = 0;
script_saved_source_file_t *script_savedSourceFiles = 0;

enum {
    SCRIPT_ERROR_PRINT_CHANNEL_DEFAULT = 0,
    SCRIPT_ERROR_PRINT_CHANNEL_WARNING = 4
};

/* Sources: CoDUOMP.exe 0x00481860..0x0048196b and coduo_lnxded
 * 0x080a3aaa..0x080a3c32.  Statement shape of the Linux body: the source
 * pointer parameter is the scan cursor and the line copy is a conditional
 * expression, which sets retail's copy-loop registers (0x004818bd..0x004818de). */
void PrintSourcePos(int32_t channel, const char *filename, const char *sourceText, uint32_t sourcePos)
{
    const char *lineStart;
    char *lineText;
    char *marker;
    int32_t column;
    int32_t lineLength;
    int32_t index;
    char ch;
    int32_t line;

    lineStart = sourceText;
    line = 1;
    for (; sourcePos; --sourcePos) {
        if (!*sourceText) {
            lineStart = sourceText + 1;
            ++line;
        }
        ++sourceText;
    }

    /* The copy includes the line's terminating NUL. */
    lineLength = strlen(lineStart);
    lineText = (char *)SCRIPT_HOST_ALLOCA(lineLength + 1);
    for (index = 0; index <= lineLength; ++index) {
        ch = lineStart[index];
        lineText[index] = ch == '\t' ? ' ' : ch;
    }

    Com_PrintMessage(channel, va("(file '%s'%s, line %d)\n", filename, script_savedSourceFiles ? " (savegame)" : "", line));
    Com_PrintMessage(channel, va("%s\n", lineText));

    column = sourceText - lineStart;
    marker = (char *)SCRIPT_HOST_ALLOCA(column + 2);
    Com_Memset(marker, ' ', column);
    marker[column] = '*';
    marker[column + 1] = '\0';
    Com_PrintMessage(channel, va("%s\n", marker));
}

/* Sources: CoDUOMP.exe 0x00481970..0x00481a0c and coduo_lnxded
 * 0x080a3c34..0x080a3d4e. */
void Scr_PrintPrevCodePos(int32_t channel, script_codepos_t codePos,
                          int32_t sourcePosOffset)
{
    int32_t tableIndex;
    int32_t fileIndex;
    uint8_t *codeStart;

    if (!script_debugReportMode) {
        Com_PrintMessage(channel, va("@ %d\n", codePos - script_codeBase));
        return;
    }

    tableIndex = !ScriptCode_IsLoadedCodePos(codePos);
    for (fileIndex = script_sourceNumFiles - 1; fileIndex > 0; --fileIndex) {
        codeStart = script_sourceFiles[fileIndex].codeStart[tableIndex];
        if (codeStart && codeStart < codePos)
            break;
    }

    PrintSourcePos(channel, script_sourceFiles[fileIndex].filename, script_sourceFiles[fileIndex].source, GetPrevSourcePos(codePos, sourcePosOffset));
}

/* Sources: CoDUOMP.exe 0x00481a10..0x00481ac3 and coduo_lnxded
 * 0x080a3d50..0x080a3e10. The unit is built with /GS: retail loads
 * __security_cookie into the message frame. */
void CompileError(uint32_t sourcePos, const char *format, ...)
{
    char message[MAX_STRING_CHARS];
    va_list args;

    Com_Printf("\n");
    Com_Printf("******* script compile error *******\n");
    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);

    if (!script_debugReportMode) {
        Com_Printf("%s\n", message);
    } else {
        Com_Printf("%s: ", message);
        PrintSourcePos(SCRIPT_ERROR_PRINT_CHANNEL_DEFAULT, script_sourceFilename, script_sourcePos, sourcePos);
    }

    Com_Printf("************************************\n");
    Com_Error(ERR_DROP, "\x15" "script compile error\n(see console for details)");
}

/* Sources: CoDUOMP.exe 0x00481ad0..0x00481b5c and coduo_lnxded
 * 0x080a3e12..0x080a3ea7. */
void CompileError2(script_codepos_t codePos, const char *format, ...)
{
    char message[MAX_STRING_CHARS];
    va_list args;

    Com_Printf("\n");
    Com_Printf("******* script compile error *******\n");
    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);

    Com_Printf("%s: ", message);
    Scr_PrintPrevCodePos(SCRIPT_ERROR_PRINT_CHANNEL_DEFAULT, codePos, 0);
    Com_Printf("************************************\n");
    Com_Error(ERR_DROP, "\x15" "script compile error\n(see console for details)");
}

/* Sources: CoDUOMP.exe 0x00481b60..0x00481bc1 and coduo_lnxded
 * 0x080a3ea8..0x080a3f49.  The same Mac function is named
 * RuntimeErrorInternal and retains the complete five-argument signature.
 * `detail` is present in the original interface but unused by this printer.  The offset is unsigned in the Mac
 * __F name. */
void RuntimeErrorInternal(int32_t channel, script_codepos_t codePos,
                          uint32_t sourcePosOffset, const char *message,
                          const char *detail)
{
    int32_t stackIndex;
    (void)detail;

    Com_PrintMessage(
        channel,
        va("\n******* script runtime error *******\n%s: ", message));
    Scr_PrintPrevCodePos(channel, codePos, sourcePosOffset);

    for (stackIndex = scrVmPub.callStackDepth - 1;
         stackIndex >= 0; --stackIndex) {
        Com_PrintMessage(channel, "called from:\n");
        Scr_PrintPrevCodePos(channel,
                             script_returnStack[stackIndex], 0);
    }
    Com_PrintMessage(channel, "************************************\n");
}

/* Sources: CoDUOMP.exe 0x00481bd0..0x00481c53 and coduo_lnxded
 * 0x080a3f4a..0x080a402c.  RuntimeError is also the exact supporting Mac
 * symbol name. */
void RuntimeError(script_codepos_t codePos, int32_t sourcePosOffset,
                  const char *message, const char *detail)
{
    unsigned char fatal; /* retail keeps it in BL (0x00481bf2/0x00481bf6) */
    int32_t channel;
    const char *detailText;
    const char *detailPrefix;
    if (script_debugReportMode == qfalse &&
        scrVmPub.forceErrorReport == qfalse) {
        return;
    }

    fatal = script_developerEnabled != 0 ||
                scrVmPub.forceErrorReport != qfalse
            ? qtrue
            : qfalse;
    channel = fatal == qfalse ? SCRIPT_ERROR_PRINT_CHANNEL_WARNING
                        : SCRIPT_ERROR_PRINT_CHANNEL_DEFAULT;
    RuntimeErrorInternal(channel, codePos, sourcePosOffset, message, detail);

    if (fatal == qfalse) {
        return;
    }

    /* Retail selects both strings on one branch (0x00481c1d..0x00481c2f)
     * before it derives the error code from forceErrorReport. */
    detailText = detail ? detail : "";
    detailPrefix = detail ? "\n" : "";
    Com_Error(scrVmPub.forceErrorReport ? ERR_DROP : ERR_SCRIPT,
              "\x15" "script runtime error\n(see console for details)%s%s",
              detailPrefix, detailText);
}
