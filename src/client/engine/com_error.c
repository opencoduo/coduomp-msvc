#ifndef COM_ERROR_C_DECLS
#define COM_ERROR_C_DECLS
#include "q_shared.h"

#include "com_startup.h"
#include "client/cgame.h"
#include "client/console.h"
#include "animation/dobj.h"
#include "animation/xanim_pool.h"
#include "filesystem/filesystem.h"
#include "qcommon/hunk.h"
#include "scripting/script_runtime.h"
#include "server/server.h"
#include "sound/sound_system.h"
#include "system_platform.h"
#include "ui/ui_module_loader.h"
#include "renderer/renderer_api.h"

#include "qcommon/q_string.h"

#include <setjmp.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

enum {
    COM_ERROR_MESSAGE_CVAR_FLAGS = 64,
    COM_VC_COMPILE_QUIT_MODE = 2,
    COM_ERROR_BURST_INTERVAL_MSEC = 100,
    COM_ERROR_BURST_FATAL_THRESHOLD = 3,
    COM_WEAPON_MEMORY_GAME_OWNER = 1,
    COM_WEAPON_MEMORY_CGAME_OWNER = 2
};
#endif /* COM_ERROR_C_DECLS */

#if !defined(COM_ERROR_C_PIECE) || COM_ERROR_C_PIECE == 1
/* Region-1 statics of the common unit: Quake 3's `abortframe` (0x00980238) and
 * the error code Com_ErrorCleanup consumes (0x0098067c; the name is a choice
 * that reproduces its name-hash slot). */
static errorParm_t errorcode;
char com_errorMessage[COM_ERROR_MESSAGE_CAPACITY];
/* NOT_FROM_ORIGINAL_SOURCE: native setjmp/longjmp carrier corresponding to
 * the executable's MSVC CRT jump buffer; its layout is intentionally supplied
 * by each target platform's CRT rather than copied from the Win32 object. */
static jmp_buf abortframe;

/* Source: CoDUOMP.exe 0x00439e10..0x00439f1a.
 * Name: exact same-module Mac symbol Com_ErrorCleanup. The Windows build
 * defers CL_CDDialog through cls.cdDialogRequested; the Mac implementation
 * calls its platform-specific no-op directly. */
void Com_ErrorCleanup(void)
{
    /* Retail 0x00439e10 tests 2, 5, 1/3, 4 in this order (no switch). */
    if (errorcode == ERR_SERVER_DISCONNECT) {
        /* Reconstruction transcription fix: CoDUOMP.exe 0x00439e1b pushes
         * 0x005989a4, the own-listen-server disconnect string. */
        Com_Shutdown("EXE_DISCONNECTEDFROMOWNLISTENSERVER");
        com_errorEntered = qfalse;
    } else if (errorcode == ERR_END_GAME) {
        /* Reconstruction transcription fix: CoDUOMP.exe 0x00439e3e pushes
         * 0x00598994, the end-game string. */
        Com_Shutdown("EXE_ENDOFGAME");
        com_errorEntered = qfalse;
    } else if (errorcode == ERR_DROP || errorcode == ERR_DISCONNECT) {
        Com_Printf("********************\nERROR: %s\n********************\n", com_errorMessage); /* retail 0x0059895c: no leading newline */
        if (errorcode == ERR_DROP && (!dedicated || !dedicated->integer))
            CL_ConsoleFixPosition();
        Com_Shutdown(com_errorMessage);
        com_errorEntered = qfalse;
        if (errorcode == ERR_DROP && Cvar_Get("r_vc_compile", "0", 0)->integer == COM_VC_COMPILE_QUIT_MODE)
            Com_Quit_f();
    } else if (errorcode == ERR_NEED_CD) {
        Com_Shutdown("EXE_SERVERDIDNTHAVECD");
        if (com_cl_running && com_cl_running->integer) {
            com_errorEntered = qfalse;
            CL_CDDialog();
            Com_Restart();
            return;
        }
        Com_Printf("Server didn't have CD\n");
    }

    Com_Restart();
}
#endif

#if !defined(COM_ERROR_C_PIECE) || COM_ERROR_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00439f80..0x00439f8c.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol Com_CleanupSkeletons. */
void Com_CleanupSkeletons(void)
{
    sv_frameRunning = qfalse;
    cl_frameRunning = qfalse;
}

/* Source: CoDUOMP.exe 0x00439f90..0x0043a011.
 * Name and argument: exact same-module Mac symbol Com_SetErrorMessage.
 * Local to this file with no header prototype: Com_Error is its only caller
 * and retail passes the message in EDI (0x00439fa4). LTCG walks Com_Error's
 * callees in declaration order, so CL_Shutdown (declared with the client
 * prototypes in q_shared.h) is reached before this helper's Cvar_Get, which
 * keeps Cvar_Set2 0x0043dc50 a stack-argument function. */
void Com_SetErrorMessage(const char *message)
{
    const char *localized;

    (void)Cvar_Get(
        "com_errorMessage", "", COM_ERROR_MESSAGE_CVAR_FLAGS);

    if (message && message[0]) {
        localized = SEH_LocalizeTextMessage(message, "error message", LOCMSG_NOERR);
        if (localized) {
            Cvar_Set("com_errorMessage", localized);
            Q_strncpyz(com_errorMessage, localized, COM_ERROR_MESSAGE_CAPACITY);
        } else {
            Cvar_Set("com_errorMessage", message);
        }
    } else {
        Cvar_Set("com_errorMessage", "");
    }
}

/* Source: CoDUOMP.exe 0x0043a020..0x0043a2b9. Retail is /GS (0x1004 frame),
 * as is this unit; the inlined DObjInit buffer in Com_Restart is not a char
 * array, so Com_Restart keeps no cookie.
 * Retail callers continue after the call (for example 0x004011da), so the
 * original declaration had no noreturn. Retail formats with an unbounded
 * vsprintf (0x0043a09a) and copies the message with an inlined strcpy
 * (0x0043a0a4). */
void Com_Error(errorParm_t errorCode, const char *format, ...)
{
    /* Quake 3 statics (original 0x00969220 and 0x0096921c). */
    static uint32_t lastErrorTime;
    static int32_t errorCount;
    char originalMessage[COM_ERROR_MESSAGE_CAPACITY];
    va_list args;
    const char *localized;
    uint32_t now;

    if (com_errorEntered)
        Sys_Error("recursive error after: %s", com_errorMessage);

    Com_ClearTempMemory();

    va_start(args, format);
    vsprintf(com_errorMessage, format, args);
    va_end(args);
    strcpy(originalMessage, com_errorMessage);

    if (errorCode == ERR_SCRIPT || errorCode == ERR_LOCALIZATION)
        errorCode = ERR_DROP;

    com_errorEntered = qtrue;
    FS_PureServerSetLoadedPaks("", "");
    SEH_UpdateLanguageInfo();

    if (errorCode == ERR_DISCONNECT || errorCode == ERR_NEED_CD || errorCode == ERR_END_GAME) {
        if (com_errorMessage[0]) {
            localized = SEH_LocalizeTextMessage(com_errorMessage, "error message", LOCMSG_NOERR);
            if (localized)
                Q_strncpyz(com_errorMessage, localized, COM_ERROR_MESSAGE_CAPACITY);
        }
    } else {
        /* Retail passes one argument after the command (0x0043a103). */
        if (uivm)
            VM_Call(uivm, UIVM_SET_ACTIVE_MENU, 0);
        Com_SetErrorMessage(com_errorMessage);
    }

    if (errorCode != ERR_DISCONNECT)
        Scr_Abort();

    MSS_ErrorCleanup();
    Com_CleanupSkeletons();
    Com_ResetParseSessions();
    if (re.ResetImageAllocations)
        re.ResetImageAllocations();
    FS_ResetFiles();

    if (errorCode == ERR_DROP)
        Cbuf_Init();

    Com_FreeWeaponInfoMemory(COM_WEAPON_MEMORY_GAME_OWNER, qfalse);
    Com_FreeWeaponInfoMemory(COM_WEAPON_MEMORY_CGAME_OWNER, qfalse);

    now = Sys_Milliseconds();
    if ((int32_t)(now - lastErrorTime) < COM_ERROR_BURST_INTERVAL_MSEC) {
        if (++errorCount > COM_ERROR_BURST_FATAL_THRESHOLD)
            errorCode = ERR_FATAL;
    } else {
        errorCount = 0;
    }
    lastErrorTime = now;

    /* Retail tests 2, 5, 1, 3, 4 in this order (0x0043a239). */
    if (errorCode == ERR_SERVER_DISCONNECT || errorCode == ERR_END_GAME || errorCode == ERR_DROP ||
        errorCode == ERR_DISCONNECT || errorCode == ERR_NEED_CD) {
        scr_updateScreenRecursionGuard = qfalse;
        errorcode = errorCode;
        longjmp(abortframe, -1);
    }

    CL_Shutdown();
    /* Retail format 0x005988bc carries a \x14 marker before the message. */
    SV_Shutdown(va("EXE_SERVER_FATAL_CRASHED\x15 \x14%s", originalMessage));
    Hunk_ClearToStart();
    Com_Close();
    Sys_Error("%s", com_errorMessage);
}
#endif

#if !defined(COM_ERROR_C_PIECE) || COM_ERROR_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0043d2a0..0x0043d346.
 * Name and source-level call sequence: exact same-module Mac symbol
 * Com_Restart. MSVC inlines DObjShutdown, DObjInit, Com_InitDObj, and parts
 * of the script shutdown/initialization path into the Windows body. */
void Com_Restart(void)
{
    Com_ShutdownDObj();
    DObjShutdown();
    XAnimShutdown();
    Scr_Shutdown();
    Script_Init();
    XAnimInit();
    DObjInit();
    Com_InitDObj();
}
#endif
