/* PC_SourceWarning: retail cgame ui_shared (split from ui_parse.c). */
#include "ui_parse.h"
#include "reference_client_crt.h"

#include "qcommon/com_parse.h"
#include "qcommon/precompiler_types.h"
#include "qcommon/q_string.h"
#include "ui_memory.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    PC_COLOR_COMPONENT_COUNT = 4,
    PC_SOURCE_FILENAME_SIZE = 128
};

/*
 * Complete shared UI value/precompiler parsing layer.  The Windows cgame and
 * UI bodies have the same instruction graphs throughout this cluster; their
 * absolute calls, globals, and parser syscall numbers are module-local:
 *
 *   cgame 0x30050200..0x300509df
 *   UI    0x40011d20..0x400124ff
 *
 * Init_Display immediately follows at 0x300509e0/0x40012500.  The Mac
 * cgame/UI traceback symbols independently retain every public name, matching
 * function size, and ordering.  Both Windows diagnostic bodies also use the
 * same 128-byte filename frame at 0x30050010/0x30050090 and
 * 0x40011b30/0x40011bb0.
 */

/* Quake 3's function-local message buffers: their name-hashed .bss slots
 * (string in PC_SourceWarning and PC_SourceError) are retail's in both DLLs. */

void Com_Printf(const char *format, ...);

void PC_SourceWarning(int32_t sourceHandle, const char *format, ...)
{
    static char string[4096];
    int line;
    char filename[PC_SOURCE_FILENAME_SIZE];
    va_list argptr;

    va_start(argptr, format);
    vsprintf(string, format, argptr);
    va_end(argptr);

    filename[0] = '\0';
    line = 0;
    trap_PC_SourceFileAndLine(sourceHandle, filename, &line);

    Com_Printf("^3WARNING: %s, line %d: %s\n", filename, line, string);
}

void PC_SourceError(int32_t sourceHandle, const char *format, ...)
{
    static char string[4096];
    int line;
    char filename[PC_SOURCE_FILENAME_SIZE];
    va_list argptr;

    va_start(argptr, format);
    vsprintf(string, format, argptr);
    va_end(argptr);

    filename[0] = '\0';
    line = 0;
    trap_PC_SourceFileAndLine(sourceHandle, filename, &line);

    Com_Printf("^1Menu load error: %s, line %d: %s\n", filename, line, string);
}
