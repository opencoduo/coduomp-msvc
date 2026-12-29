#include "log.h"

#include "libvar.h"
#include "../q_shared.h"

#include <stdarg.h>
#include <string.h>

#define MAX_LOGFILENAMESIZE 1024

/* Q3 botlib log state. Retail filename at 0x009a73a0 and fp at 0x009a77a0
 * (0x400 apart); Log_Open copies with strncpy(..., 0x400). Quake 3 l_log.c's
 * file static: l_log's region-1 .bss. */
typedef struct logfile_s {
    char filename[MAX_LOGFILENAMESIZE];
    FILE *fp;
    int numwrites;
} logfile_t;

static logfile_t logfile;

/* Source: CoDUOMP.exe 0x004425b0..0x00442644.
 * Evidence: repaired executable-gap record.
 * Role name and messages: botlib Log_Open. */
void Log_Open(const char *filename)
{
    if (filename == NULL || strlen(filename) == 0) {
        Com_Printf("openlog <filename>\n");
        return;
    }
    if (logfile.fp != NULL) {
        Com_Printf("^1Error: log file %s is already opened\n", logfile.filename);
        return;
    }

    logfile.fp = fopen(filename, "wb");
    if (logfile.fp == NULL) {
        Com_Printf("^1Error: can't open the log file %s\n", filename);
        return;
    }

    strncpy(logfile.filename, filename, MAX_LOGFILENAMESIZE);
    Com_Printf("Opened log %s\n", logfile.filename);
}

/* Source: CoDUOMP.exe 0x00442650..0x00442679.
 * Evidence: repaired executable-gap record.
 * Role name: create the botlib log only when the LibVar "log" switch is
 * nonzero. */
void Log_Create(const char *filename)
{
    if (LibVarValue("log", "0") != 0.0f)
        Log_Open(filename);
}

/* Source: CoDUOMP.exe 0x00442680..0x004426c0.
 * Evidence: repaired executable-gap record. A failed fclose leaves
 * logfile.fp intact, matching the original retryable state. */
void Log_Close(void)
{
    if (logfile.fp == NULL)
        return;

    if (fclose(logfile.fp) != 0) {
        Com_Printf("^1Error: can't close log file %s\n", logfile.filename);
        return;
    }

    logfile.fp = NULL;
    Com_Printf("Closed log %s\n", logfile.filename);
}

/* Source: CoDUOMP.exe 0x004426d0..0x004426de.
 * Evidence: repaired executable-gap record. */
void Log_Shutdown(void)
{
    if (logfile.fp != NULL)
        Log_Close();
}

/* Source: CoDUOMP.exe 0x004426e0..0x00442707.
 * Evidence: repaired executable-gap record. */
void Log_Write(const char *format, ...)
{
    va_list args;

    if (logfile.fp == NULL)
        return;

    va_start(args, format);
    vfprintf(logfile.fp, format, args);
    va_end(args);
    fflush(logfile.fp);
}

/* Source: CoDUOMP.exe 0x00442710..0x00442715.
 * Evidence: repaired executable-gap record. */
FILE *Log_FilePointer(void)
{
    return logfile.fp;
}

/* Source: CoDUOMP.exe 0x00442720..0x00442730.
 * Evidence: repaired executable-gap record. */
void Log_Flush(void)
{
    if (logfile.fp != NULL)
        fflush(logfile.fp);
}
