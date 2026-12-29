
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <direct.h>

#include "platform/crt_boundary.h"
#include "platform/pbsdk.h"
#include "q_shared.h"
#include "server/server.h"
#include "system_console.h"
#include "system_info.h"
#include "system_input.h"
#include "system_localization.h"
#include "system_platform.h"
#include "system_process_lock.h"

#include <stdint.h>
#include <string.h>

enum {
    SYS_COMMAND_LINE_CAPACITY = 1024,
    SYS_CONSOLE_HIDDEN = 0,
    SYS_IDLE_SLEEP_MSEC = 5,
    SYS_ALLOW_DUPLICATE_PREFIX_LENGTH = 9
};

/* Quake 3 win_main.c's sys_cmdline: win_main region 1, 0x009cedb0..0x009cf1af.
 * Only WinMain and Com_Init consume this retained copy of the process command line. */
static char sys_cmdline[SYS_COMMAND_LINE_CAPACITY];

/* Quake 3 win_main.c's ALT_SPANK log handle, declared after sys_cmdline there (`int fh = 0;`; only its
 * Spk_Open/Spk_Close/Spk_Printf use it and nothing calls them). win_main's only region-2 object: retail
 * 0x0389fdcc between vm's currentVM and win_net's statics, unreferenced; CoD 1 CoDMP.exe has the same
 * unreferenced word between its vm and win_net data (0x01460264). */
int fh = 0;


/* Source: CoDUOMP.exe 0x0046c5c0..0x0046c8d4.
 * and the
 * imported Win32/WinMM calls.
 * Name and signature: the MSVC CRT startup caller at 0x0056fb98 proves the
 * WinMain ABI. The optional PunkBuster calls retain their positions through
 * the disabled modern platform boundary; no retired backend code is carried
 * into the recovered executable. */
int WINAPI WinMain(HINSTANCE applicationInstance,
                   HINSTANCE previousInstance,
                   LPSTR commandLine,
                   int showCommand)
{
    char workingDirectory[MAX_OSPATH];

    (void)showCommand;
    /* Retail WinMain's first call is Sys_InitLocalization (0x0046c5db); the
     * MSVC CRT startup already selected 53-bit x87 precision. */
    (void)Sys_InitLocalization();

    if (coduo_crt_strnicmp(
            commandLine, "allowdupe",
            SYS_ALLOW_DUPLICATE_PREFIX_LENGTH) != 0 ||
        (int8_t)commandLine[SYS_ALLOW_DUPLICATE_PREFIX_LENGTH] >
            (int8_t)' ') {
        Sys_InitProcessLockFile();
        if (Sys_CheckProcessLock() == qfalse) {
            Sys_ShutdownLocalization();
            return 0;
        }
    }

    if (previousInstance != NULL) {
        Sys_ShutdownLocalization();
        return 0;
    }

    Sys_InitHardwareInfo();

    /* The optimized retail helper receives the PE image base implicitly in
     * EDI. The maintained platform API makes that dependency explicit. */
    sys_checksum =
        Sys_GetExecutableChecksum(applicationInstance);
    g_wv.hInstance = applicationInstance;

    strncpy(sys_cmdline, commandLine,
            sizeof(sys_cmdline) - 1);
    sys_cmdline[sizeof(sys_cmdline) - 1] = '\0';

    Sys_CreateConsole();
    Sys_CreateSplashWindow();
    Sys_ShowSplashWindow();
    (void)SetErrorMode(SEM_FAILCRITICALERRORS);

    /* WinMain contains the same lazy WinMM-clock initialization as
     * Sys_Milliseconds and discards the first resulting timestamp. */
    (void)Sys_Milliseconds();

    Com_Init(sys_cmdline);
    _getcwd(workingDirectory, sizeof(workingDirectory));
    Com_Printf("Working directory: %s\n", workingDirectory);

    /* Retail reads dedicated->integer here without a NULL test
     * (0x0046c714). */
    if (dedicated->integer == 0 && com_viewlog->integer == 0) {
        Sys_ShowConsole(SYS_CONSOLE_HIDDEN, qfalse);
    }

    if (dedicated == NULL || dedicated->integer == 0)
        PbClientInitialize(applicationInstance);
    PbServerInitialize();
    (void)SetFocus(g_wv.hWnd);

    for (;;) {
        if (g_wv.isMinimized != qfalse ||
            (dedicated != NULL && dedicated->integer != 0)) {
            Sleep(SYS_IDLE_SLEEP_MSEC);
        }

        IN_Frame();
        Com_Frame();

        if (dedicated == NULL || dedicated->integer == 0)
            PbClientProcessEvents();
        PbServerProcessEvents();
    }
}

