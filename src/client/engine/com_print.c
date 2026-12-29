#include "q_shared.h"

#include "client/console.h"
#include "filesystem/filesystem.h"
#include "platform/crt_boundary.h"
#include "platform/pbsdk.h"
#include "server/server.h"
#include "system_console.h"

#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

#define MAXPRINTMSG 4096

/* Original common console-log handle and the two independently compiled
 * recursion guards at CoDUOMP.exe 0x00981e88, 0x0389fd30
 * (Com_PrintMessage), and 0x0389fd34 (Com_VPrintf's inlined copy). The handle
 * is Quake 3's common.c static `logfile` (region 1 of the common unit). */
static int32_t logfile;

/* The common unit's explicit-zero objects (.bss region 2, 0x0389fd20..0x0389fd47) lie in this declaration order;
 * the push-event cursors (Quake 3's `com_pushedEventsHead = 0` / `com_pushedEventsTail = 0`), the DObj-pool and
 * safe-mode flags are common.c globals ahead of the print guards. */
int32_t com_pushEventHead = 0;
int32_t com_pushEventTail = 0;
qboolean comDObjInitialized = qfalse;
qboolean com_safemode = qfalse;
qboolean com_printMessageOpeningConsoleLog = qfalse;
qboolean com_vprintfOpeningConsoleLog = qfalse;
/* Original 0x0389fd38: a 4-byte explicit-zero object between the print guards and Com_PushEvent's overflow flag.
 * Nothing references it in CoDUOMP.exe, and coduo_lnxded has the same unreferenced zero word at the same place in
 * its common data (0x080efdb8, between the guards 0x080efdb0/0x080efdb4 and the overflow flag 0x080efdbc). Its
 * source identity is unknown; the name is chosen. */
qboolean com_unusedCommonWord = qfalse;

/* Source: CoDUOMP.exe 0x004398f0..0x00439a7d.
 * Name and signature: exact same-module Mac symbol Com_PrintMessage. Channel
 * CON_DEST_NONE bypasses redirection and visible console output but remains
 * eligible for the disk log, exactly as in the original branch layout.
 * Retail hands every message to the PunkBuster console capture first
 * (0x004398ff, call 0x004bd660). */
void Com_PrintMessage(int32_t channel, const char *message)
{
    struct tm *newtime;
    time_t aclock;

    PbCaptureConsoleOutput(message, MAXPRINTMSG);
    if (rd_buffer) {
        if (channel == CON_DEST_NONE)
            return;
        if (strlen(message) + strlen(rd_buffer) > rd_buffersize - 1) {
            rd_flush(rd_buffer);
            *rd_buffer = 0;
        }
        Q_strcat(rd_buffer, rd_buffersize, message);
        return;
    }

    if (channel != CON_DEST_NONE) {
        if (dedicated && !dedicated->integer)
            CL_ConsolePrint((console_message_destination_t)channel, message, 0, 0);
        Sys_Print(message);
    }

    if (com_logfile && com_logfile->integer) {
        if (!logfile && fs_searchpaths && !com_printMessageOpeningConsoleLog) {
            com_printMessageOpeningConsoleLog = qtrue;

            time(&aclock);
            newtime = localtime(&aclock);

            logfile = FS_FOpenTextFileWrite("console_mp.log");
            Com_Printf("logfile opened on %s\n", asctime(newtime));
            if (com_logfile->integer > 1)
                FS_ForceFlush(logfile);

            com_printMessageOpeningConsoleLog = qfalse;
        }
        if (logfile && fs_searchpaths)
            FS_Write(message, strlen(message), logfile);
    }
}

/* Source: CoDUOMP.exe 0x00439a80..0x00439cb2.
 * Name and signature: exact same-module Mac symbol Com_VPrintf. Its own copy
 * of the Com_PrintMessage body for the miniconsole destination opens
 * etconsole.log with the binary-mode FS_FOpenFileWrite and has its own
 * reentry guard. Retail stores no terminator after _vsnprintf (0x00439ab2). */
int32_t Com_VPrintf(const char *format, va_list args)
{
    char message[MAXPRINTMSG];
    struct tm *newtime;
    time_t aclock;

    _vsnprintf(message, sizeof(message), format, args);
    PbCaptureConsoleOutput(message, MAXPRINTMSG);
    if (rd_buffer) {
        if (strlen(message) + strlen(rd_buffer) > rd_buffersize - 1) {
            rd_flush(rd_buffer);
            *rd_buffer = 0;
        }
        Q_strcat(rd_buffer, rd_buffersize, message);
        return strlen(message);
    }

    if (dedicated && !dedicated->integer)
        CL_ConsolePrint(CON_DEST_MINICONSOLE, message, 0, 0);
    Sys_Print(message);

    if (com_logfile && com_logfile->integer) {
        if (!logfile && fs_searchpaths && !com_vprintfOpeningConsoleLog) {
            com_vprintfOpeningConsoleLog = qtrue;

            time(&aclock);
            newtime = localtime(&aclock);

            logfile = FS_FOpenFileWrite("etconsole.log");
            Com_Printf("logfile opened on %s\n", asctime(newtime));
            if (com_logfile->integer > 1)
                FS_ForceFlush(logfile);

            com_vprintfOpeningConsoleLog = qfalse;
        }
        if (logfile && fs_searchpaths)
            FS_Write(message, strlen(message), logfile);
    }
    return strlen(message);
}

/* Source: CoDUOMP.exe 0x00439cc0..0x00439d1b.
 * Name and signature: exact same-module Mac symbol Com_Printf. The explicit
 * final-byte terminator preserves the original legacy _vsnprintf boundary. */
void Com_Printf(const char *format, ...)
{
    enum { COM_PRINT_BUFFER_CAPACITY = 4096 };
    char message[COM_PRINT_BUFFER_CAPACITY];
    va_list args;

    va_start(args, format);
    (void)coduo_crt_vsnprintf(
        message, sizeof(message), format, args);
    va_end(args);
    message[COM_PRINT_BUFFER_CAPACITY - 1] = '\0';

    Com_PrintMessage(CON_DEST_MINICONSOLE, message);
}

/* Source: CoDUOMP.exe 0x00439d20..0x00439d91.
 * Name and signature: exact same-module Mac symbol Com_DPrintf. */
void Com_DPrintf(const char *format, ...)
{
    enum { COM_PRINT_BUFFER_CAPACITY = 4096 };
    char message[COM_PRINT_BUFFER_CAPACITY];
    va_list args;

    if (com_developer == NULL || com_developer->integer == 0)
        return;

    va_start(args, format);
    (void)coduo_crt_vsnprintf(
        message, sizeof(message), format, args);
    va_end(args);
    message[COM_PRINT_BUFFER_CAPACITY - 1] = '\0';

    Com_Printf("%s", message);
}
