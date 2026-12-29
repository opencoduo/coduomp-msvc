#ifndef HUNK_DIAGNOSTICS_C_DECLS
#define HUNK_DIAGNOSTICS_C_DECLS
/* Built with /GS: retail Hunk_Log 0x00435760 and Hunk_SmallLog 0x00435880 load the security cookie. */
#include "hunk.h"

#include "com_sprintf.h"
#include "filesystem/filesystem.h"
#include "q_command.h"
#include "q_cvar.h"
#include "q_string.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
    HUNK_LOG_BUFFER_SIZE = 4096,
    HUNK_LOG_COMPARE_LIMIT = 99999,
    HUNK_MINIMUM_MEGABYTES_DEDICATED = 1,
    HUNK_MEGABYTE_SHIFT = 20
};

#define HUNK_MINIMUM_MEGABYTES_CLIENT 80
#define HUNK_DEFAULT_CLIENT_MEGABYTES "128"
#define HUNK_DEFAULT_DEDICATED_MEGABYTES "128"

void Com_Error(errorParm_t code, const char *format, ...);
void Com_Printf(const char *format, ...);
void Sys_OutOfMemory(void);
extern cvar_t *dedicated;

#define HUNK_SIZE_FORMAT "%8i"
#define HUNK_SIZE_ARGUMENT(value) ((int32_t)(value))
#define HUNK_LOG_SIZE_FORMAT "%d"
#define HUNK_LOG_SIZE_ARGUMENT(value) ((int32_t)(value))
#endif /* HUNK_DIAGNOSTICS_C_DECLS */

#if !defined(HUNK_DIAGNOSTICS_C_PIECE) || HUNK_DIAGNOSTICS_C_PIECE == 1
/*
 * Common hunk diagnostics and initialization:
 *
 *   Com_Meminfo_f      CoDUOMP.exe 0x004355b0; coduo_lnxded 0x0806bbaa
 *   Hunk_Log           CoDUOMP.exe 0x00435760; coduo_lnxded 0x0806bd84
 *   Hunk_SmallLog      CoDUOMP.exe 0x00435880; coduo_lnxded 0x0806bedd
 *   Com_InitHunkMemory CoDUOMP.exe 0x00435a00; coduo_lnxded 0x0806c0c7
 *
 * Hunk_SmallLog uses the Windows comparison form.  Linux's unbounded
 * Q_stricmp differs only for impossible null or 100000-byte source-file
 * names; neither binary has a producer for such log records, so that compiler
 * artifact does not justify a permanent platform behavior split.
 */

void Com_Meminfo_f(void)
{
    Com_Printf(HUNK_SIZE_FORMAT " bytes total hunk\n",
               HUNK_SIZE_ARGUMENT(s_hunkTotal));
    Com_Printf(HUNK_SIZE_FORMAT " bytes total zone\n",
               HUNK_SIZE_ARGUMENT(s_zoneTotal));
    Com_Printf("\n");

    Com_Printf(HUNK_SIZE_FORMAT " low mark\n",
               HUNK_SIZE_ARGUMENT(hunk_low.mark));
    Com_Printf(HUNK_SIZE_FORMAT " low permanent\n",
               HUNK_SIZE_ARGUMENT(hunk_low.permanent));
    if (hunk_low.temp != hunk_low.permanent) {
        Com_Printf(HUNK_SIZE_FORMAT " low temp\n",
                   HUNK_SIZE_ARGUMENT(hunk_low.temp));
    }
    Com_Printf("\n");

    Com_Printf(HUNK_SIZE_FORMAT " high mark\n",
               HUNK_SIZE_ARGUMENT(hunk_high.mark));
    Com_Printf(HUNK_SIZE_FORMAT " high permanent\n",
               HUNK_SIZE_ARGUMENT(hunk_high.permanent));
    if (hunk_high.temp != hunk_high.permanent) {
        Com_Printf(HUNK_SIZE_FORMAT " high temp\n",
                   HUNK_SIZE_ARGUMENT(hunk_high.temp));
    }
    Com_Printf("\n");

    Com_Printf(HUNK_SIZE_FORMAT " total hunk in use\n",
               HUNK_SIZE_ARGUMENT(hunk_low.permanent + hunk_high.permanent));
    Com_Printf("\n");
}
#endif

#if !defined(HUNK_DIAGNOSTICS_C_PIECE) || HUNK_DIAGNOSTICS_C_PIECE == 2
void Hunk_Log(void)
{
    char line[HUNK_LOG_BUFFER_SIZE];
    size_t totalBytes;
    int32_t blockCount;
    const hunk_log_block_t *block;

    if (logfile == 0 || FS_Initialized() == qfalse) {
        return;
    }

    /* Retail clears the totals after the log test (0x004357a2). */
    totalBytes = 0;
    blockCount = 0;

    Com_sprintf(
        line, sizeof(line),
        "\r\n================\r\nHunk log\r\n================\r\n");
    (void)FS_Write(line, (int32_t)strlen(line), logfile);

    for (block = hunkblocks;
         block != NULL; block = block->next) {
        totalBytes += block->size;
        ++blockCount;
    }

    Com_sprintf(line, sizeof(line),
                HUNK_LOG_SIZE_FORMAT " Hunk memory\r\n",
                HUNK_LOG_SIZE_ARGUMENT(totalBytes));
    (void)FS_Write(line, (int32_t)strlen(line), logfile);
    Com_sprintf(line, sizeof(line), "%d hunk blocks\r\n", blockCount);
    (void)FS_Write(line, (int32_t)strlen(line), logfile);
}

void Hunk_SmallLog(void)
{
    char line[HUNK_LOG_BUFFER_SIZE];
    size_t totalBytes;
    int32_t blockCount;
    hunk_log_block_t *block;

    if (logfile == 0 || FS_Initialized() == qfalse) {
        return;
    }

    for (block = hunkblocks;
         block != NULL; block = block->next) {
        block->printed = 0;
    }

    /* Retail clears the totals after the printed-flag pass (0x004358ce). */
    totalBytes = 0;
    blockCount = 0;

    Com_sprintf(
        line, sizeof(line),
        "\r\n================\r\nHunk Small log\r\n"
        "================\r\n");
    (void)FS_Write(line, (int32_t)strlen(line), logfile);

    for (block = hunkblocks;
         block != NULL; block = block->next) {
        hunk_log_block_t *candidate;
        if (block->printed != 0) {
            continue;
        }

        for (candidate = block->next;
             candidate != NULL; candidate = candidate->next) {
            /* Retail inlines Q_stricmp's NULL tests (0x0043592e). */
            if (block->sourceLine == candidate->sourceLine &&
                !Q_stricmp(block->sourceFile, candidate->sourceFile)) {
                totalBytes += candidate->size;
                candidate->printed = 1;
            }
        }

        totalBytes += block->size;
        ++blockCount;
    }

    Com_sprintf(line, sizeof(line),
                HUNK_LOG_SIZE_FORMAT " Hunk memory\r\n",
                HUNK_LOG_SIZE_ARGUMENT(totalBytes));
    (void)FS_Write(line, (int32_t)strlen(line), logfile);
    Com_sprintf(line, sizeof(line), "%d hunk blocks\r\n", blockCount);
    (void)FS_Write(line, (int32_t)strlen(line), logfile);
}

void Com_InitHunkMemory(void)
{
    int32_t minimumMegabytes;
    const char *minimumMessage;
    cvar_t *comHunkMegs;
    const char *defaultMegabytes;

    if (FS_LoadStack() != 0) {
        Com_Error(
            ERR_FATAL,
            "\x15" "Hunk initialization failed. File system load stack not zero");
    }

    defaultMegabytes = HUNK_DEFAULT_DEDICATED_MEGABYTES;
    comHunkMegs = Cvar_Get("com_hunkMegs", defaultMegabytes,
                           CVAR_ARCHIVE | CVAR_LATCH);
    if (dedicated != NULL && dedicated->integer != 0) {
        minimumMegabytes = HUNK_MINIMUM_MEGABYTES_DEDICATED;
        minimumMessage =
            "Minimum com_hunkMegs for a dedicated server is %i, "
            "allocating %i megs.\n";
    } else {
        minimumMegabytes = HUNK_MINIMUM_MEGABYTES_CLIENT;
        minimumMessage =
            "Minimum com_hunkMegs is %i, allocating %i megs.\n";
    }

    /* Retail sizes and allocates the hunk with no size-overflow test
     * (0x00435a57..0x00435a8f). */
    if (comHunkMegs->integer < minimumMegabytes) {
        s_hunkTotal = 1024 * 1024 * minimumMegabytes;
        Com_Printf(minimumMessage, minimumMegabytes, s_hunkTotal / (1024 * 1024));
    } else {
        s_hunkTotal = comHunkMegs->integer * 1024 * 1024;
    }

    hunk_data = malloc(s_hunkTotal + HUNK_ALIGNMENT - 1);
    if (!hunk_data)
        Sys_OutOfMemory();
    hunk_allocData = hunk_data;
    hunk_data = (uint8_t *)(((uintptr_t)hunk_data + HUNK_ALIGNMENT - 1) & ~(uintptr_t)(HUNK_ALIGNMENT - 1));

    Hunk_Clear();
    Cmd_AddCommand("meminfo", Com_Meminfo_f);
}

#undef HUNK_SIZE_FORMAT
#undef HUNK_SIZE_ARGUMENT
#undef HUNK_LOG_SIZE_FORMAT
#undef HUNK_LOG_SIZE_ARGUMENT
#undef HUNK_MINIMUM_MEGABYTES_CLIENT
#undef HUNK_DEFAULT_CLIENT_MEGABYTES
#undef HUNK_DEFAULT_DEDICATED_MEGABYTES
#endif
