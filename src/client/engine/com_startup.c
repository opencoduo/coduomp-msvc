#ifndef COM_STARTUP_C_DECLS
#define COM_STARTUP_C_DECLS
#include "q_shared.h"
#include "reference_client_crt.h"

#include "client/common/client_branding.h"

/* The retail image was compiled Dec  6 2004 at 20:33:18: its __DATE__ and
 * __TIME__ expansions are the .rdata strings 0x0058e668 and 0x0058e674
 * (Com_GetBuildVersion 0x00401150, Com_Init 0x0043bc19). A byte-identical
 * rebuild supplies those expansions. */
#undef CODUOMP_DISPLAY_BUILD_DATE
#undef CODUOMP_DISPLAY_BUILD_TIME
#define CODUOMP_DISPLAY_BUILD_DATE "Dec  6 2004"
#define CODUOMP_DISPLAY_BUILD_TIME "20:33:18"
#include "reference_client_crt.h"
#include "com_startup.h"

#include "animation/xanim_pool.h"
#include "client/cgame.h"
#include "filesystem/filesystem.h"
#include "filesystem/server_namespace.h"
#include "qcommon/hunk.h"
#include "qcommon/sound_types.h"
#include "networking/net_address.h"
#include "networking/net_channel.h"
#include "scripting/script_runtime.h"
#include "server/server.h"
#include "system_console.h"
#include "system_event.h"
#include "system_info.h"
#include "system_platform.h"
#include "system_process_lock.h"
#include "ui/ui_module_loader.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

#ifndef COM_CONSOLE_VISIBLE
#define COM_CONSOLE_VISIBLE 1
#endif
enum {
    COM_CONFIGURE_CHECKSUM_MULTIPLIER = 31337,
    COM_CONFIGURE_CHECKSUM_MASK = 268435455,
    COM_RECOMMENDED_CVAR_LIMIT = 256,
    COM_RECOMMENDED_CVAR_NAME_BYTES = 128,
    COM_RECOMMENDED_CVAR_VALUE_BYTES = 256,
    COM_RECOMMENDED_MINIMUM_SYSTEM_MB = 128,
    COM_RECOMMENDED_SYSTEM_ALLOWANCE_MB = 8,
    COM_RECOMMENDED_MINIMUM_VIDEO_MB = 32,
    COM_BUILD_VERSION_CAPACITY = 1024,
    COM_BUILD_NUMBER = 1463,
    COM_QPORT_MASK = 65535
};
#endif /* COM_STARTUP_C_DECLS */

#if !defined(COM_STARTUP_C_PIECE) || COM_STARTUP_C_PIECE == 1
char comBuildVersion[COM_BUILD_VERSION_CAPACITY];
                                        /* original 0x04e3d2e0 */

/* Source: CoDUOMP.exe 0x00401150..0x00401176.
 * Evidence: the PE body formats the build number, compile date, and compile
 * time into the static buffer at 0x04e3d2e0 and returns that buffer. The exact
 * source symbol is absent from the Mac binary; the role name follows the
 * common-system naming used by the surrounding source. MSVC retained this
 * out-of-line definition while also inlining it into Com_Init. */
const char *Com_GetBuildVersion(void)
{
    (void)sprintf(comBuildVersion, "%d %s %s",
                  COM_BUILD_NUMBER, CODUOMP_DISPLAY_BUILD_DATE,
                  CODUOMP_DISPLAY_BUILD_TIME);
    return comBuildVersion;
}
#endif

#if !defined(COM_STARTUP_C_PIECE) || COM_STARTUP_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0043b2c0..0x0043b2e8. Name: exact Mac symbol Com_ConfigureChecksum, called by Mac
 * Com_ConfigureFileChanged and Com_SetRecommended as here. Windows also inlines it into
 * Com_ConfigureFileChanged. */
static uint32_t Com_ConfigureChecksum(
    const int8_t *data, int32_t length)
{
    uint32_t checksum = 0;
    int32_t index;

    for (index = 0; index < length; ++index) {
        checksum =
            checksum * (uint32_t)COM_CONFIGURE_CHECKSUM_MULTIPLIER +
            (uint32_t)(int32_t)data[index];
    }
    checksum &= (uint32_t)COM_CONFIGURE_CHECKSUM_MASK;
    return checksum + 1u;
}

/* Source: CoDUOMP.exe 0x0043b2f0..0x0043b359.
 * and the
 * original strings at 0x005986c8..0x005986fa.
 * Name and return role: exact same-module Mac symbol
 * Com_ConfigureFileChanged. Input bytes are sign-extended before the original
 * 32-bit wrapping multiply/add; the final mask reserves zero as "unset". */
qboolean Com_ConfigureFileChanged(void)
{
    void *fileBuffer;
    const int32_t fileLength =
        FS_ReadFile("configure_mp.csv", &fileBuffer);
    uint32_t checksum;

    if (fileLength < 0) {
        Com_Error(ERR_FATAL,
                  "EXE_ERR_NOT_FOUND\x15" "configure_mp.csv");
    }

    checksum = Com_ConfigureChecksum(
        (const int8_t *)fileBuffer, fileLength);
    FS_FreeFile(fileBuffer);
    return Sys_ConfigureChecksumChanged((int32_t)checksum);
}

/* Source: CoDUOMP.exe 0x0043b360..0x0043bb98.
 * and exact
 * strings 0x00598300..0x005986fa.
 * Name: exact same-module Mac symbol Com_SetRecommended. The Windows linker
 * inlines the parser-session transitions and command-buffer append paths.
 *
 * configure_mp.csv is ordered from lower to higher hardware requirements.
 * The PE therefore replaces the selected values for each qualifying row while
 * the selected CPU threshold remains below the detected CPU allowance. The
 * exact tie path compares the already selected video/system thresholds with
 * the detected allowances; it is retained even though comparing against the
 * current row would look more conventional. */
void Com_SetRecommended(qboolean restartSound)
{
    char cvarNames[COM_RECOMMENDED_CVAR_LIMIT]
                  [COM_RECOMMENDED_CVAR_NAME_BYTES];
    char cvarValues[COM_RECOMMENDED_CVAR_LIMIT]
                   [COM_RECOMMENDED_CVAR_VALUE_BYTES];
    sys_info_t info;
    sys_info_t selected;
    sys_info_t row;
    void *fileBuffer;
    int fileLength;
    char *parse;
    char *token;
    int cvarCount;
    int cvarIndex;
    qboolean selectRow;
    int checksum;
    cvar_t *cvar;

    Com_Printf("========= autoconfigure\n");

    /* Retail 0x0043b39c widens the detected record in place into the
     * allowances each row is checked against. */
    Sys_GetInfo(&info);
    info.cpuFrequencyMHz *= 1.0200000000000000178;
    if (info.physicalMemoryMB < COM_RECOMMENDED_MINIMUM_SYSTEM_MB)
        info.physicalMemoryMB = COM_RECOMMENDED_MINIMUM_SYSTEM_MB;
    else
        info.physicalMemoryMB += COM_RECOMMENDED_SYSTEM_ALLOWANCE_MB;
    if (info.videoMemoryMB < COM_RECOMMENDED_MINIMUM_VIDEO_MB)
        info.videoMemoryMB = COM_RECOMMENDED_MINIMUM_VIDEO_MB;

    fileLength = FS_ReadFile("configure_mp.csv", &fileBuffer);
    if (fileLength < 0)
        Com_Error(ERR_FATAL, "EXE_ERR_NOT_FOUND\x15" "configure_mp.csv");

    parse = fileBuffer;
    Com_BeginParseSession("configure_mp.csv");
    Com_SetCSV(qtrue);

    cvarCount = 0;
    selected.cpuFrequencyMHz = -1.0;
    selected.physicalMemoryMB = 0;
    selected.videoMemoryMB = 0;

    /* Retail 0x0043b441: one loop reads the column header when no cvar
     * names are known yet and treats every later line as a hardware row. */
    for (;;) {
        token = Com_Parse(&parse);
        if (!parse)
            break;

        if (!token[0] || token[0] == '#') {
            Com_SkipRestOfLine(&parse);
            continue;
        }

        if (!cvarCount) {
            if (stricmp(token, "cpu mhz"))
                Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: \"cpu mhz\" should be the first column\n");
            token = Com_ParseOnLine(&parse);
            if (stricmp(token, "sys mb"))
                Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: \"sys mb\" should be the second column\n");
            token = Com_ParseOnLine(&parse);
            if (stricmp(token, "vid mb"))
                Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: \"vid mb\" should be the third column\n");

            for (;;) {
                token = Com_ParseOnLine(&parse);
                if (!parse)
                    Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: unexpected end-of-file");
                if (!token[0])
                    break;
                if (strlen(token) > sizeof(cvarNames[0]) - 1)
                    Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: cvar name \"%s\" longer than %i\n", token, sizeof(cvarNames[0]) - 1);
                if (cvarCount >= sizeof(cvarNames) / sizeof(cvarNames[0]))
                    Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: more than %i cvars\n", sizeof(cvarNames) / sizeof(cvarNames[0]));
                strcpy(cvarNames[cvarCount++], token);
            }
            continue;
        }

        row.cpuFrequencyMHz = atof(token);
        if (row.cpuFrequencyMHz < 0)
            Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: cpu mhz %g not allowed to be less than 0\n", row.cpuFrequencyMHz);
        row.physicalMemoryMB = atoi(Com_ParseOnLine(&parse));
        if (row.physicalMemoryMB < COM_RECOMMENDED_MINIMUM_SYSTEM_MB)
            Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: sys mb %i not allowed to be less than 128\n", row.physicalMemoryMB);
        row.videoMemoryMB = atoi(Com_ParseOnLine(&parse));
        if (row.videoMemoryMB < COM_RECOMMENDED_MINIMUM_VIDEO_MB)
            Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: vid mb %i not allowed to be less than 32\n", row.videoMemoryMB);

        /* The tie path compares the already selected thresholds with the
         * detected allowances, as retail does (0x0043b777). */
        selectRow = qfalse;
        if (info.cpuFrequencyMHz >= row.cpuFrequencyMHz && info.physicalMemoryMB >= row.physicalMemoryMB && info.videoMemoryMB >= row.videoMemoryMB) {
            if (selected.cpuFrequencyMHz < info.cpuFrequencyMHz ||
                (selected.cpuFrequencyMHz == info.cpuFrequencyMHz &&
                 (selected.videoMemoryMB < info.videoMemoryMB ||
                  (selected.videoMemoryMB == info.videoMemoryMB && selected.physicalMemoryMB < info.physicalMemoryMB)))) {
                selectRow = qtrue;
                selected = row;
            }
        }

        for (cvarIndex = 0; cvarIndex < cvarCount; cvarIndex++) {
            token = Com_ParseOnLine(&parse);
            if (!parse)
                Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: unexpected end-of-file");
            if (!token[0])
                Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: missing entry for cvar '%s' in row %lg %i %i\n", cvarNames[cvarIndex], row.cpuFrequencyMHz, row.physicalMemoryMB, row.videoMemoryMB);
            if (strlen(token) > sizeof(cvarValues[0]) - 1)
                Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: entry '%s' for cvar '%s' in row %lg %i %i is longer than %i\n", token, cvarNames[cvarIndex], row.cpuFrequencyMHz, row.physicalMemoryMB, row.videoMemoryMB, sizeof(cvarValues[0]) - 1);
            if (selectRow)
                strcpy(cvarValues[cvarIndex], token);
        }

        token = Com_ParseOnLine(&parse);
        if (token[0])
            Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: extra cvar value column(s) in row %lg %i %i\n", row.cpuFrequencyMHz, row.physicalMemoryMB, row.videoMemoryMB);
    }

    Com_EndParseSession();

    checksum = Com_ConfigureChecksum(fileBuffer, fileLength);
    FS_FreeFile(fileBuffer);

    if (selected.cpuFrequencyMHz >= 0 && selected.physicalMemoryMB && selected.videoMemoryMB) {
        Com_Printf("configure_mp.csv: using configuration %.0f cpu MHz %i sys MB %i vid MB\n", selected.cpuFrequencyMHz, selected.physicalMemoryMB, selected.videoMemoryMB);
        Cbuf_AddText("exec configure_mp.cfg");
        Cbuf_Execute();
        for (cvarIndex = 0; cvarIndex < cvarCount; cvarIndex++) {
            (void)Cvar_Set(cvarNames[cvarIndex], cvarValues[cvarIndex]);
            cvar = Cvar_FindVar(cvarNames[cvarIndex]);
            cvar->flags |= CVAR_ARCHIVE;
        }
        Sys_ArchiveInfo(checksum);
        if (restartSound)
            Cbuf_AddText("snd_restart\n");
    } else {
        /* Retail re-reads the hardware record for the message (0x0043bb4a). */
        Sys_GetInfo(&info);
        Com_Error(ERR_FATAL, "\x15" "configure_mp.csv: \x14" "EXE_ERR_COULDNT_CONFIGURE\x15" " %.0f cpu MHz %i sys MB %i vid MB\n", info.cpuFrequencyMHz, info.physicalMemoryMB, info.videoMemoryMB);
    }
}

/* Source: CoDUOMP.exe 0x0043bba0..0x0043bc0f.
 * Name: exact same-version Mac symbol Script_Init. Role and argument order
 * independently match the recovered Linux engine initialization. The Windows
 * optimizer inlines Scr_Init, accounting for the complete body after
 * the three cvar reads. */
void Script_Init(void)
{
    qboolean debugReport;

    debugReport =
        com_developer->integer != 0 ||
        com_logfile->integer != 0;

    Scr_Init(debugReport, com_developerScript->integer,
             com_developer->integer);
}

/* Source: CoDUOMP.exe 0x0043bc10..0x0043c253.
 * exact PE
 * strings and cvar operands, and the same-module Mac symbol Com_Init.
 * The source-level calls below retain the original order while replacing
 * MSVC's inlined Cvar_Init, Cbuf_Init, CL_InitKeyCommands, SL_Init, and VM_Init bodies
 * with their recovered boundaries. The two stock logo assignments are
 * intentionally consecutive: the Windows executable performs both. */
void Com_Init(char *commandLine)
{
    char *s;

    Com_Printf("%s %s build %s %s\n",
               CODUOMP_DISPLAY_PRODUCT, CODUOMP_DISPLAY_VERSION, "win-x86",
               CODUOMP_DISPLAY_BUILD_DATE);

    if (setjmp(abortframe) != 0) {
        Com_ErrorCleanup();
        Sys_Error("Error during initialization");
    }

    Com_ClearPushEventsForStartup();
    Cvar_Init();
    Com_ParseCommandLine(commandLine);
    Swap_Init();
    Cbuf_Init();
    Com_InitZoneMemory();
    Cmd_Init();
    Com_StartupVariable(NULL);
    Com_StartupVariable("developer");
    CL_InitKeyCommands();
    FS_InitFilesystem();
    Com_InitJournaling();


    Cbuf_AddText("exec default_mp.cfg\n");
    Cbuf_AddText("exec language.cfg\n");
    Cbuf_AddText("exec uoconfig_mp.cfg\n");
    Cbuf_AddText("exec autoexec_mp.cfg\n");
    if (Com_SafeMode())
        Cbuf_AddText("exec safemode_mp.cfg\n");
    Cbuf_Execute();

    com_recommendedSet =
        Cvar_Get("com_recommendedSet", "0", CVAR_ARCHIVE);
    if (com_recommendedSet->integer == 0 ||
        Com_ConfigureFileChanged() != qfalse) {
        Com_SetRecommended(qfalse);
        (void)Cvar_Set("com_recommendedSet", "1");
    }

    if (Sys_InfoChanged() != qfalse)
        Com_SetRecommended(qfalse);


    Com_StartupVariable(NULL);
    SEH_UpdateLanguageInfo();

    dedicated = Cvar_Get("dedicated", "0", CVAR_LATCH);
    if (dedicated->integer != 0) {
        Sys_HideSplashWindow();
        Sys_ShowConsole(COM_CONSOLE_VISIBLE, qtrue);
        Sys_DeleteProcessLockFile();
    }

    Com_InitHunkMemory();
    cvar_modifiedFlags &= ~(uint32_t)CVAR_ARCHIVE;

    com_maxfps =
        Cvar_Get("com_maxfps", "85", CVAR_ARCHIVE);
    com_developer =
        Cvar_Get("developer", "0", CVAR_TEMP);
    com_developerScript =
        Cvar_Get("developer_script", "0", CVAR_TEMP);
    com_logfile = Cvar_Get("logfile", "0", 0);
    com_statmon = Cvar_Get("com_statmon", "0", 0);
    com_timescale =
        Cvar_Get("timescale", "1",
                 CVAR_CHEAT |
                     CVAR_SCRIPT_MAKE_SERVERINFO);
    com_fixedtime =
        Cvar_Get("fixedtime", "0", CVAR_CHEAT);
    com_viewlog =
        Cvar_Get("viewlog", "0", CVAR_CHEAT);
    com_speeds = Cvar_Get("com_speeds", "0", 0);
    sv_paused = Cvar_Get("sv_paused", "0", CVAR_ROM);
    cl_paused = Cvar_Get("cl_paused", "0", CVAR_ROM);
    com_sv_running = Cvar_Get("sv_running", "0", CVAR_ROM);
    com_cl_running = Cvar_Get("cl_running", "0", CVAR_ROM);
    com_introPlayed =
        Cvar_Get("com_introplayed", "0", CVAR_ARCHIVE);
    com_animCheck = Cvar_Get("com_animCheck", "0", 0);
    hunk_used = 0;

    if (dedicated->integer != 0 && com_viewlog->integer == 0)
        (void)Cvar_Set("viewlog", "1");

    /* Retail tests the cvar pointer first (0x0043c020). */
    if (com_developer && com_developer->integer) {
        Cmd_AddCommand("error", Com_Error_f);
        Cmd_AddCommand("crash", Com_Crash_f);
        Cmd_AddCommand("freeze", Com_Freeze_f);
    }
    Cmd_AddCommand("quit", Com_Quit_f);
    Cmd_AddCommand("writeconfig", Com_WriteConfig_f);
    Cmd_AddCommand("writedefaults", Com_WriteDefaults_f);

    /* Retail formats the version before pushing the cvar flags (0x0043c0c5). */
    s = va("%s %s build %s %s", CODUOMP_DISPLAY_PRODUCT, CODUOMP_DISPLAY_VERSION, Com_GetBuildVersion(), "win-x86");
    com_version = Cvar_Get("version", s, CVAR_ROM);
    com_shortversion =
        Cvar_Get("shortversion", "1.51",
                 CVAR_ROM | CVAR_SERVERINFO);

    Sys_Init();
    Netchan_Init((int32_t)(Com_Milliseconds() & COM_QPORT_MASK));
    Script_Init();
    XAnimInit();
    DObjInit();
    VM_Init();
    SV_Init();
    Sys_InitNetworking();
    dedicated->modified = qfalse;

    if (dedicated->integer == 0) {
        CL_Init();
        Sys_ShowConsole(com_viewlog->integer, qfalse);
    }

    com_frameTime = (int32_t)Com_Milliseconds();
    (void)Com_AddStartupCommands();
    (void)Cvar_Set("r_uiFullScreen", "1");
    CL_StartHunkUsers();

    /* Two separate dedicated tests in retail (0x0043c1a2, 0x0043c1bc). */
    if (dedicated->integer == 0)
        Sys_ShowConsole(com_viewlog->integer, qfalse);

    if (dedicated->integer == 0) {
        (void)Cvar_Set("cl_movieplaying", "0");

        if (com_introPlayed->integer == 0) {
            (void)Cvar_Set(
                com_introPlayed->name, "1");
            Cbuf_AddText("cinematic atvi.bik\n");
            (void)Cvar_Set(
                "nextmap", "cinematic gmi_logo.roq");
            (void)Cvar_Set(
                "nextmap", "cinematic iw_logo.roq");
        }
    }

    (void)Cvar_Set("com_statmon", "0");
    com_configAutowriteEnabled = qtrue;
    Com_Printf("--- Common Initialization Complete ---\n");
}
#endif
