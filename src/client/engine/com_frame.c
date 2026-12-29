#include "q_shared.h"

#include "client/cgame.h"
#include "scripting/script_runtime.h"
#include "server/server.h"
#include "system_console.h"
#include "system_process_lock.h"

#include <setjmp.h>

#include <windows.h>

#ifndef COM_CONSOLE_VISIBLE
#define COM_CONSOLE_VISIBLE 1
#endif
enum {
    COM_STATMON_FPS_ENTRY = 0,
    COM_STATMON_FILE_ENTRY = 1,
    COM_STATMON_WARNING_DURATION_MSEC = 3000,
    COM_STATMON_SLOW_FRAME_MSEC = 33
};

/* Region-1 static of the common unit (original 0x00981e80); the name is a
 * choice that reproduces its name-hash slot. */
static int32_t prevFrameTime;
int32_t com_frameNumber;              /* original 0x049290a0 */

/* Source: CoDUOMP.exe 0x0043c580..0x0043c9e5.
 * Name and source-level boundaries: exact same-module Mac symbol Com_Frame.
 * The Windows optimizer inlines Com_WriteConfiguration, the millisecond clock,
 * and the dedicated-mode Sys_ShowConsole call; the maintained source uses
 * their recovered APIs. */
void Com_Frame(void)
{
    static int32_t lastTime; /* Quake 3 name; original 0x00980230 */
    int32_t frameStartTime;
    int32_t serverStartTime;
    int32_t clientStartTime;
    int32_t frameEndTime;
    int32_t postServerTime;
    int32_t minimumMsec;
    int32_t msec;
    int32_t realMsec;
    int32_t scaledMsec;

    if (setjmp(abortframe) != 0) {
        Com_ErrorCleanup();
        return;
    }

    /* Retail clears the phase times after setjmp (0x0043c5af). */
    frameStartTime = 0;
    serverStartTime = 0;
    postServerTime = 0;
    clientStartTime = 0;
    frameEndTime = 0;

    Com_WriteConfiguration();

    if (com_statmon->integer != 0 && fs_fileAccess != qfalse) {
        StatMon_Warning(COM_STATMON_FILE_ENTRY,
                        COM_STATMON_WARNING_DURATION_MSEC,
                        "gfx/2d/warning@file.jpg");
        fs_fileAccess = qfalse;
    }

    if (com_viewlog->modified != qfalse) {
        if (dedicated->value == 0.0f)
            Sys_ShowConsole(com_viewlog->integer, qfalse);
        com_viewlog->modified = qfalse;
    }

    SetAnimCheck(com_animCheck->integer);

    if (com_speeds->integer != 0)
        frameStartTime = (int32_t)Sys_Milliseconds();

    minimumMsec = 1;
    if (com_maxfps->integer > 0 && dedicated->integer == 0)
        minimumMsec = 1000 / com_maxfps->integer;

    do {
        com_frameTime = Com_EventLoop();
        if (lastTime > com_frameTime)
            lastTime = com_frameTime;
        msec = com_frameTime - lastTime;
    } while (msec < minimumMsec);

    Cbuf_Execute();
    lastTime = com_frameTime;

    realMsec = Com_ClampMsec(msec);
    scaledMsec = Com_ModifyMsec(realMsec);

    if (com_speeds->integer != 0)
        serverStartTime = (int32_t)Sys_Milliseconds();

    SV_Frame(realMsec);

    if (dedicated->modified != qfalse) {
        const int32_t previousDedicated = dedicated->integer;
        (void)Cvar_Get("dedicated", "0", 0);
        dedicated->modified = qfalse;

        if (dedicated->integer == 0) {
            qboolean processLockAvailable = qtrue;
            processLockAvailable = Sys_CheckProcessLock();
            if (processLockAvailable == qfalse) {
                Com_Printf(
                    "cannot become non-dedicated, since a non-dedicated "
                    "game is already running\n");
                Cvar_Set("dedicated", va("%i", previousDedicated));
                (void)Cvar_Get("dedicated", "1", 0);
                dedicated->modified = qfalse;
            } else {
                SV_RemoveDedicatedCommands();
                CL_Init();
                CL_StartHunkUsers();
                Sys_ShowConsole(com_viewlog->integer, qfalse);
            }
        } else {
            CL_Shutdown();
            Sys_ShowConsole(COM_CONSOLE_VISIBLE, qtrue);
            Sys_DeleteProcessLockFile();
            /* Inlined in retail; "say"/"tell" are sv_ccmds literals (0x0059c158). */
            SV_AddDedicatedCommands();
        }
    }

    if (com_speeds->integer != 0)
        postServerTime = (int32_t)Sys_Milliseconds();

    if (dedicated->integer == 0) {
        (void)Com_EventLoop();
        Cbuf_Execute();

        if (com_speeds->integer != 0)
            clientStartTime = (int32_t)Sys_Milliseconds();

        CL_Frame(scaledMsec, realMsec);

        /* Retail rereads the stored frame time after the warning call
         * (0x0043c949). */
        if (com_statmon->integer || com_speeds->integer) {
            const int32_t previousFrameTime = prevFrameTime;

            prevFrameTime = (int32_t)Sys_Milliseconds();
            if (com_statmon->integer && prevFrameTime - previousFrameTime > COM_STATMON_SLOW_FRAME_MSEC &&
                previousFrameTime)
                StatMon_Warning(COM_STATMON_FPS_ENTRY, COM_STATMON_WARNING_DURATION_MSEC, "gfx/2d/warning@fps.jpg");

            if (com_speeds->integer)
                frameEndTime = prevFrameTime;
        }
    } else if (com_speeds->integer != 0) {
        frameEndTime = (int32_t)Sys_Milliseconds();
        clientStartTime = frameEndTime;
    }

    if (com_speeds->integer != 0) {
        int32_t all, sv, ev, cl;

        /* Quake III phase arithmetic; the separate `cl -=` statement gives
         * retail's backend-first subtraction (0x0043c99f). */
        all = frameEndTime - serverStartTime;
        sv = postServerTime - serverStartTime;
        ev = serverStartTime - frameStartTime + clientStartTime - postServerTime;
        cl = frameEndTime - clientStartTime;
        sv -= time_game;
        cl -= time_frontend + time_backend;
        Com_Printf(
            "frame:%i all:%3i sv:%3i ev:%3i cl:%3i "
            "gm:%3i rf:%3i bk:%3i\n",
            com_frameNumber, all, sv, ev, cl,
            time_game, time_frontend, time_backend);
    }

    ++com_frameNumber;
}
