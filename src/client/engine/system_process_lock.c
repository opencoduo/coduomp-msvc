#include "system_process_lock.h"

#include "system_localization.h"
#include "qcommon/com_sprintf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* win_main region 1, 0x009cf1b0..0x009cf1cf: 32 bytes, the next object (sys_sysMB)
 * starts at 0x009cf1d0. Retail formats "__<exe name>" into it with an unbounded sprintf. The original name is
 * unknown; `lockFile` is chosen for retail's c1 key order (between sys_cmdline and sys_sysMB). */
static char lockFile[SYS_PROCESS_LOCK_NAME_CAPACITY];

#include <windows.h>
#include <tlhelp32.h>

#ifndef SYS_FATAL_EXIT_STATUS
#define SYS_FATAL_EXIT_STATUS (-1)
#endif
enum {
    SYS_PROCESS_ID_BYTES = 4,
    SYS_PROCESS_LOCK_DIALOG_FLAGS =
        MB_YESNOCANCEL | MB_ICONWARNING,
    SYS_PROCESS_LOCK_ERROR_FLAGS = MB_ICONERROR
};

/* Source: CoDUOMP.exe 0x0046c2c0..0x0046c2ec, a separate noreturn body that
 * Sys_CheckProcessLock enters by JMP from both lock-write failures
 * (0x0046c56d, 0x0046c5a4). Exact source name is unavailable; the role name
 * states the proven behaviour. */
static __declspec(noreturn) void Sys_ProcessLockDiskFull(void)
{
    MessageBoxA(NULL, Sys_LocalizeString("WIN_DISK_FULL_BODY"), Sys_LocalizeString("WIN_DISK_FULL_TITLE"),
                SYS_PROCESS_LOCK_ERROR_FLAGS);
    exit(SYS_FATAL_EXIT_STATUS);
}

/* Source: CoDUOMP.exe 0x0046c2f0..0x0046c409.
 * and the
 * OpenProcess/Toolhelp import calls. Exact source name is unavailable; the
 * role name states the proven check: the process must exist and one of its
 * modules must have the same basename as the current executable. */
qboolean Sys_ProcessMatchesExecutable(uint32_t processId)
{
    HANDLE process;
    HANDLE snapshot;
    MODULEENTRY32 module;
    char currentPath[MAX_PATH];
    char *currentName;
    char *cursor;
    qboolean matched;

    process = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);
    if (!process)
        return qfalse;
    CloseHandle(process);

    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, processId);
    if (snapshot == INVALID_HANDLE_VALUE)
        return qfalse;

    matched = qfalse;
    module.dwSize = sizeof(module);
    if (Module32First(snapshot, &module)) {
        GetModuleFileNameA(NULL, currentPath, sizeof(currentPath));
        currentPath[sizeof(currentPath) - 1] = 0;

        currentName = currentPath;
        for (cursor = currentPath; *cursor; cursor++) {
            if (*cursor == '\\' || *cursor == ':')
                currentName = cursor + 1;
        }

        do {
            if (!stricmp(module.szModule, currentName)) {
                matched = qtrue;
                break;
            }
        } while (Module32Next(snapshot, &module));
    }

    CloseHandle(snapshot);
    return matched;
}

/* Source: CoDUOMP.exe 0x0046c410..0x0046c488.
 * Evidence: the exact
 * "__%s" format string at 0x0059efa0. Exact source name is unavailable; the
 * role name describes the derived hidden per-executable lock filename. */
void Sys_InitProcessLockFile(void)
{
    char executablePath[MAX_PATH];
    char *executableName;
    char *cursor;
    GetModuleFileNameA(NULL, executablePath, sizeof(executablePath));
    executablePath[sizeof(executablePath) - 1] = '\0';

    executableName = executablePath;
    for (cursor = executablePath;
         *cursor != '\0';
         ++cursor) {
        if (*cursor == '\\' || *cursor == ':')
            executableName = cursor + 1;
        else if (*cursor == '.')
            *cursor = '\0';
    }

    sprintf(lockFile, "__%s", executableName);
}

/* Source: CoDUOMP.exe 0x0046c490..0x0046c5a8 with the shared cold error tail
 * at 0x0046c2c0..0x0046c2e9.
 * the exact
 * early-localization references at 0x0059ef70..0x0059efbc, and the Win32
 * file/process imports. Exact source name is unavailable; the role name
 * describes the read-check-prompt-rewrite lifecycle of the PID lock. */
qboolean Sys_CheckProcessLock(void)
{
    DWORD pid;
    DWORD savedPid;
    DWORD count;
    HANDLE f;
    int answer;

    pid = GetCurrentProcessId();

    /* Each ReadFile/WriteFile outcome closes the handle on its own path
     * (0x0046c4ee, 0x0046c54e, 0x0046c593, 0x0046c5a2); the prompt answer is
     * tested as YES, NO, CANCEL (0x0046c529..0x0046c542). */
    f = CreateFileA(lockFile, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_HIDDEN, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        if (ReadFile(f, &savedPid, sizeof(savedPid), &count, NULL) && count == SYS_PROCESS_ID_BYTES) {
            CloseHandle(f);
            if (pid != savedPid && Sys_ProcessMatchesExecutable(savedPid))
                return qfalse;

            answer = MessageBoxA(NULL, Sys_LocalizeString("WIN_IMPROPER_QUIT_BODY"),
                                 Sys_LocalizeString("WIN_IMPROPER_QUIT_TITLE"), SYS_PROCESS_LOCK_DIALOG_FLAGS);
            if (answer == IDYES) {
                Com_SetSafeMode();
            } else if (answer == IDNO) {
                /* Keep the lock and continue normally. */
            } else if (answer == IDCANCEL) {
                return qfalse;
            }
        } else {
            CloseHandle(f);
        }
    }

    f = CreateFileA(lockFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_HIDDEN, NULL);
    if (f == INVALID_HANDLE_VALUE)
        Sys_ProcessLockDiskFull();

    if (WriteFile(f, &pid, sizeof(pid), &count, NULL) && count == SYS_PROCESS_ID_BYTES) {
        CloseHandle(f);
        return qtrue;
    }
    CloseHandle(f);
    Sys_ProcessLockDiskFull();
}

/* Source: CoDUOMP.exe 0x0046c5b0..0x0046c5bb.
 * Role name: the retained Windows-only boundary deletes the hidden
 * per-executable PID lock. MSVC also expands it inline at shutdown and mode
 * transition call sites. */
void Sys_DeleteProcessLockFile(void)
{
    (void)DeleteFileA(lockFile);
}
