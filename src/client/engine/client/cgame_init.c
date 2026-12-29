#ifndef CGAME_INIT_C_DECLS
#define CGAME_INIT_C_DECLS
#include "cgame.h"

#include "reference_client_crt.h"
#include "console.h"
#include "../animation/dobj.h"
#include "../animation/xanim_pool.h"
#include "../localization/string_ed_api.h"
#include "../q_shared.h"
#include "qcommon/q_string.h"
#include "../physics/cm_trace.h"
#include "../renderer/renderer_api.h"
#include "../scripting/script_runtime.h"
#include "sound/alias/sound_alias.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

enum {
    CL_HUNK_USAGE_LINE_SIZE = 256
};
#endif /* CGAME_INIT_C_DECLS */

#if !defined(CGAME_INIT_C_PIECE) || CGAME_INIT_C_PIECE == 1
/* Registered as "sv_running"; original Win32 pointer is at 0x04927ed4 (defined with the common.c globals). */
extern cvar_t *com_sv_running;

/* Source: CoDUOMP.exe 0x004019a0..0x00401b36.
 * Name: exact same-module Mac symbol CL_SetExpectedHunkUsage. The Windows
 * compiler emitted the same source structure for SV_SetExpectedHunkUsage at
 * 0x0045f5c0, including the zeroed allocation and -1 fallback. */
void CL_SetExpectedHunkUsage(const char *mapBspPath)
{
    int32_t fileHandle;
    const int32_t fileLength =
        FS_FOpenFileByMode("hunkusage.dat", &fileHandle, FS_READ);
    char *fileBuffer;
    char *parseData;
    const char *token;

    /* Both failure paths share the trailing "-1" store (retail jumps from the
     * open failure into the end of the parse-failure block, 0x004019bd). */
    if (fileLength >= 0) {
        fileBuffer = Z_MallocInternal((size_t)fileLength + 1);
        memset(fileBuffer, 0, (size_t)fileLength + 1);
        (void)FS_Read(fileBuffer, fileLength, fileHandle);
        FS_FCloseFile(fileHandle);

        parseData = fileBuffer;
        for (;;) {
            token = Com_Parse(&parseData);
            if (token == NULL || token[0] == '\0')
                break;

            if (Q_strcasecmp(token, mapBspPath) == 0) {
                token = Com_Parse(&parseData);
                if (token != NULL && token[0] != '\0') {
                    (void)Cvar_Set("com_expectedhunkusage", token);
                    Z_FreeInternal(fileBuffer);
                    return;
                }
            }
        }
        Z_FreeInternal(fileBuffer);
    }

    (void)Cvar_Set("com_expectedhunkusage", "-1");
}

/* Source: CoDUOMP.exe 0x00401b40..0x00401b66.
 * Name: exact same-module Mac symbol CL_CM_LoadMap. The cgame syscall
 * dispatcher at 0x00402746 proves the map-name argument. */
void CL_CM_LoadMap(const char *mapBspPath)
{
    int32_t checksum;

    if (com_sv_running->integer == 0)
        CL_SetExpectedHunkUsage(mapBspPath);
    CM_LoadMap(mapBspPath, qtrue, &checksum);
}

/* Source: CoDUOMP.exe 0x00401b70..0x00401c41.
 * Name: exact same-module Mac symbol CL_ShutdownCGame. The optimized Win32
 * body inlines Com_UnloadSoundAliases and VM_Free after the two calls shown
 * by the Mac call graph. */
void CL_ShutdownCGame(void)
{
    Com_UnloadSoundAliases(SND_ALIAS_BANK_CGAME);
    cls.keyCatchers &= ~KEYCATCH_CGAME;

    if (cgvm == NULL) {
        return;
    }

    (void)VM_Call(cgvm, CGVM_SHUTDOWN);
    VM_Free(cgvm);
    cgvm = NULL;
}
#endif

#if !defined(CGAME_INIT_C_PIECE) || CGAME_INIT_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00401e50..0x00401f2e.
 * Name and signature: exact same-module Mac symbol CL_SubtitlePrint. The
 * Win32 optimizer inlines CL_ConsolePrint for the subtitle destination and
 * calls CL_ConsolePrint_AddLine; the Mac call graph retains CL_ConsolePrint. */
void CL_SubtitlePrint(const char *reference, int32_t timeMs,
                      int32_t lineWidth)
{
    const char *text;

    text = SEH_StringEd_GetString(reference);
    if (text == NULL) {
        if (cl_languagewarnings->integer != 0) {
            if (cl_languagewarningsaserrors->integer != 0) {
                Com_Error(
                    ERR_LOCALIZATION,
                    "Could not translate subtitle text: \"%s\"",
                    reference);
            } else {
                Com_Printf(
                    "^3WARNING: Could not translate subtitle text: \"%s\"\n",
                    reference);
            }
            text = va("^1UNLOCALIZED(^7%s^1)^7", reference);
        } else {
            text = reference;
        }
    }

    CL_ConsolePrint(CON_DEST_SUBTITLE, text, timeMs, lineWidth);
}
#endif

#if !defined(CGAME_INIT_C_PIECE) || CGAME_INIT_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00404ee0..0x00405306.
 * Name: exact same-module Mac symbol CL_UpdateLevelHunkUsage. Existing entries
 * are copied as map/value pairs, except for the current map; an unchanged
 * current-map value returns without rewriting the file. */
void CL_UpdateLevelHunkUsage(void)
{
    int32_t handle;
    const char *memlistfile = "hunkusage.dat";
    char *buf, *outbuf;
    char *buftrav;
    const char *token;
    char outstr[CL_HUNK_USAGE_LINE_SIZE];
    int32_t len, memusage;

    memusage = hunk_used;
    len = FS_FOpenFileByMode(memlistfile, &handle, FS_READ);
    if (len >= 0) {
        buf = Z_MallocInternal(len + 1);
        memset(buf, 0, len + 1);
        outbuf = Z_MallocInternal(len + 1);
        memset(outbuf, 0, len + 1);
        FS_Read(buf, len, handle);
        FS_FCloseFile(handle);

        buftrav = buf;
        outbuf[0] = '\0';
        while ((token = Com_Parse(&buftrav)) != NULL && token[0]) {
            if (!Q_strcasecmp(token, cl.mapBspName)) {
                token = Com_Parse(&buftrav);
                if (token && token[0]) {
                    if (coduo_crt_atoi(token) == memusage) {
                        Z_FreeInternal(buf);
                        Z_FreeInternal(outbuf);
                        return;
                    }
                }
            } else {
                Q_strcat(outbuf, len + 1, token);
                Q_strcat(outbuf, len + 1, " ");
                token = Com_Parse(&buftrav);
                if (token && token[0]) {
                    Q_strcat(outbuf, len + 1, token);
                    Q_strcat(outbuf, len + 1, "\n");
                } else {
                    Com_Error(ERR_DROP, "EXE_ERR_HUNGUSAGE_CORRUPT");
                }
            }
        }
        handle = FS_FOpenFileWrite(memlistfile);
        if (handle < 0)
            Com_Error(ERR_DROP, va("EXE_ERR_CANT_CREATE\x15%s", memlistfile));
        len = strlen(outbuf);
        if (FS_Write(outbuf, len, handle) != len)
            Com_Error(ERR_DROP, va("EXE_ERR_CANT_WRITE\x15%s", memlistfile));
        FS_FCloseFile(handle);
        Z_FreeInternal(buf);
        Z_FreeInternal(outbuf);
    }

    /* Retail tests the handle, not the open result; an append open that
     * fails leaves handle 0, so this diagnostic never fires (original). */
    FS_FOpenFileByMode(memlistfile, &handle, FS_APPEND);
    if (handle < 0)
        Com_Error(ERR_DROP, "EXE_ERR_HUNKUSAGE_CANT_WRITE");
    Com_sprintf(outstr, sizeof(outstr), "%s %i\n", cl.mapBspName, memusage);
    FS_Write(outstr, strlen(outstr), handle);
    FS_FCloseFile(handle);

    len = FS_FOpenFileByMode(memlistfile, &handle, FS_READ);
    if (len >= 0)
        FS_FCloseFile(handle);
}

/* Source: CoDUOMP.exe 0x00405310..0x00405500.
 * Name: exact same-module Mac symbol CL_InitCGame. The Mac call graph also
 * identifies the Win32-inlined XAnimSetUser and console-clear operations. */
void CL_InitCGame(void)
{
    const uint32_t startTime = Sys_Milliseconds();
    const char *serverInfo;
    const char *mapName;
    intptr_t apiVersion;
    int32_t elapsedMilliseconds;

    if (com_sv_running->integer == 0) {
        Com_InitDObj();
    }
    XAnimSetUser(XANIM_USER_CLIENT);
    Con_Close();

    serverInfo =
        &cl.gameState.stringData[cl.gameState.stringOffsets[CS_SERVERINFO]];
    mapName = Info_ValueForKey(serverInfo, "mapname");
    Com_sprintf(cl.mapBspName, sizeof(cl.mapBspName),
                "maps/mp/%s.bsp", mapName);

    cgvm = VM_Create("cgame", CL_CgameSystemCalls);
    if (cgvm == NULL) {
        Com_Error(ERR_DROP, "\x15VM_Create on cgame failed");
    }

    apiVersion = VM_Call(cgvm, CGVM_GET_API_VERSION);
    if (apiVersion != CGVM_API_VERSION) {
        Com_Error(ERR_FATAL,
                  "\x15" "cgame is version %d, expected %d",
                  (int32_t)apiVersion, CGVM_API_VERSION);
    }

    cls.state = CA_LOADING;
    (void)VM_Call(cgvm, CGVM_SCRIPT_FAR_HOOK, (intptr_t)Scr_NearHook(NULL));

    (void)VM_Call(cgvm, CGVM_INIT, clc.serverMessageSequence, clc.lastExecutedServerCommand, clc.clientNum);
    cls.state = CA_PRIMED;

    /* Win32 stores the wrapping subtraction in a dword and loads it with FILD,
     * so the elapsed value is interpreted as signed before conversion. */
    elapsedMilliseconds =
        (int32_t)(Sys_Milliseconds() - startTime);
    Com_Printf("CL_InitCGame: %5.2f seconds\n",
               (double)elapsedMilliseconds * 0.001);

    re.EndRegistration();
    if (Sys_LowPhysicalMemory() == qfalse) {
        Com_TouchMemory();
    }
    Con_ClearNotify();
    Con_ClearSubtitles();
    CL_UpdateLevelHunkUsage();
}
#endif

#if !defined(CGAME_INIT_C_PIECE) || CGAME_INIT_C_PIECE == 4
/* Source: CoDUOMP.exe 0x00413bb0..0x00413c29.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_InitRenderer. Renderer registration supplies the active video dimensions;
 * the console input field then adopts the original 32-pixel horizontal margin
 * and the existing 8x16 glyph metrics. */
void CL_InitRenderer(void)
{
    enum {
        CL_RENDERER_SHADER_LOAD_MODE = 2,
        CL_CONSOLE_HORIZONTAL_MARGIN = 32
    };

    re.BeginRegistration(&cls.rendererConfig);
    cls.whiteShader = re.RegisterShader(
        "white", CL_RENDERER_SHADER_LOAD_MODE);
    cls.consoleShader = re.RegisterShader(
        "console", CL_RENDERER_SHADER_LOAD_MODE);

    con_fieldWidthPixels =
        cls.rendererConfig.vidWidth - CL_CONSOLE_HORIZONTAL_MARGIN;
    g_consoleField.widthInPixels = con_fieldWidthPixels;
    g_consoleField.charWidth = con_fieldCharWidth;
    g_consoleField.charHeight = con_fieldCharHeight;
    g_consoleField.fixedSize = qtrue;
    StatMon_Reset();
}
#endif
