#ifndef FILESYSTEM_STARTUP_C_DECLS
#define FILESYSTEM_STARTUP_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"

#include "qcommon/com_startup_commands.h"
#include "qcommon/q_command.h"
#include "qcommon/q_string.h"

#include <string.h>
#endif /* FILESYSTEM_STARTUP_C_DECLS */

#if !defined(FILESYSTEM_STARTUP_C_PIECE) || FILESYSTEM_STARTUP_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00430800..0x00430b95.
 * Name and argument role: exact same-module Mac symbol FS_Startup. Unlike the
 * Linux server build, the Windows client uses its current working directory
 * as the initial fs_basepath value. */
void FS_Startup(const char *gameName)
{
    const char *defaultHomePath;

    Com_Printf("----- FS_Startup -----\n");
    fs_packFiles = 0;

    fs_debug = Cvar_Get(
        "fs_debug", "0", CVAR_NONE);
    fs_copyfiles = Cvar_Get(
        "fs_copyfiles", "0", CVAR_INIT);
    fs_cdpath = Cvar_Get(
        "fs_cdpath", Sys_DefaultCDPath(), CVAR_INIT);
    fs_basepath = Cvar_Get(
        "fs_basepath", Sys_DefaultBasePath(), CVAR_INIT);
    fs_basegame = Cvar_Get(
        "fs_basegame", "uo", CVAR_INIT);

    defaultHomePath = Sys_DefaultHomePath();
    fs_homepath = Cvar_Get(
        "fs_homepath",
        defaultHomePath != NULL ? defaultHomePath : fs_basepath->string,
        CVAR_INIT);
    fs_game = Cvar_Get(
        "fs_game", "",
        CVAR_SYSTEMINFO | CVAR_INIT);
    fs_restrict = Cvar_Get(
        "fs_restrict", "", CVAR_INIT);
    /* The misspelled cvar name is stock behavior: CoDUOMP.exe RVA 0x308ee
     * registers the string at RVA 0x194644. Preserve the spelling for
     * compatibility with existing commands and configurations. */
    fs_skipLocalized = Cvar_Get(
        "fs_ignoreLozalized", "0",
        CVAR_LATCH | CVAR_CHEAT);

    if (fs_cdpath->string[0])
        FS_AddLocalizedGameDirectory(fs_cdpath->string, gameName);
    if (fs_basepath->string[0])
        FS_AddLocalizedGameDirectory(fs_basepath->string, gameName);
    /* Retail 0x00430973 tests fs_basepath here, not fs_homepath. */
    if (fs_basepath->string[0] && Q_stricmp(fs_homepath->string, fs_basepath->string))
        FS_AddLocalizedGameDirectory(fs_homepath->string, gameName);

    // check for additional base game so mods can be based upon other mods
    if (fs_basegame->string[0] && !Q_stricmp(gameName, "main") && Q_stricmp(fs_basegame->string, gameName)) {
        if (fs_cdpath->string[0])
            FS_AddLocalizedGameDirectory(fs_cdpath->string, fs_basegame->string);
        if (fs_basepath->string[0])
            FS_AddLocalizedGameDirectory(fs_basepath->string, fs_basegame->string);
        if (fs_homepath->string[0] && Q_stricmp(fs_homepath->string, fs_basepath->string))
            FS_AddLocalizedGameDirectory(fs_homepath->string, fs_basegame->string);
    }

    // check for additional game folder for mods
    if (fs_game->string[0] && !Q_stricmp(gameName, "main") && Q_stricmp(fs_game->string, gameName)) {
        if (fs_cdpath->string[0])
            FS_AddLocalizedGameDirectory(fs_cdpath->string, fs_game->string);
        if (fs_basepath->string[0])
            FS_AddLocalizedGameDirectory(fs_basepath->string, fs_game->string);
        if (fs_homepath->string[0] && Q_stricmp(fs_homepath->string, fs_basepath->string))
            FS_AddLocalizedGameDirectory(fs_homepath->string, fs_game->string);
    }

    FS_AddNonPackFileDirectory("xanim", "");
    FS_AddNonPackFileDirectory("xmodel", "");
    FS_AddNonPackFileDirectory("xmodelparts", "");
    FS_AddNonPackFileDirectory("xmodelsurfs", "");
    FS_AddNonPackFileDirectory("weapons", "");
    FS_AddNonPackFileDirectory("animtrees", ".atr");

    Com_ReadCDKey();
    FS_AddCommands();
    FS_DisplayPath(qtrue);

    fs_game->modified = qfalse;

    Com_Printf("----------------------\n");
    Com_Printf("%d files in pk3 files\n", fs_packFiles);
}
#endif

#if !defined(FILESYSTEM_STARTUP_C_PIECE) || FILESYSTEM_STARTUP_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00430bf0..0x00430ce1.
 * Name: exact same-module Mac symbol FS_InitFilesystem. */
void FS_InitFilesystem(void)
{
    Com_StartupVariable("fs_cdpath");
    Com_StartupVariable("fs_basepath");
    Com_StartupVariable("fs_homepath");
    Com_StartupVariable("fs_game");
    Com_StartupVariable("fs_copyfiles");
    Com_StartupVariable("fs_restrict");
    Com_StartupVariable("fs_usewolf");
    Com_StartupVariable("cl_language");

    SEH_InitLanguage();
    FS_Startup("main");
    SEH_Init_StringEd();
    SEH_UpdateLanguageInfo();
    FS_CheckRestrictedDemoPaks();

    if (FS_ReadFile("default_mp.cfg", NULL) <= 0) {
        Com_Error(
            ERR_FATAL,
            "Couldn't load %s.  Make sure Call of Duty is run from the "
            "correct folder.",
            "default_mp.cfg");
    }

    Q_strncpyz(lastValidBase, fs_basepath->string,
               sizeof(lastValidBase));
    Q_strncpyz(lastValidGame, fs_game->string,
               sizeof(lastValidGame));
    memset(fs_levelgamedir, 0, sizeof(fs_levelgamedir));
}

/* Source: CoDUOMP.exe 0x00430cf0..0x00430e40.
 * Name and checksum-feed argument: exact same-module Mac symbol FS_Restart.
 * The recovery path restores the last accepted filesystem cvars before its
 * recursive retry. */
void FS_Restart(int32_t checksumFeed)
{

    FS_Shutdown(qfalse);
    fs_checksumFeed = checksumFeed;
    FS_ClearPakReferences(qfalse);
    FS_Startup("main");
    SEH_Init_StringEd();
    SEH_UpdateLanguageInfo();
    FS_CheckRestrictedDemoPaks();

    if (FS_ReadFile("default_mp.cfg", NULL) <= 0) {
        if (lastValidBase[0] != '\0') {
            FS_PureServerSetLoadedPaks("", "");
            (void)Cvar_Set(
                "fs_basepath", lastValidBase);
            (void)Cvar_Set(
                "fs_gamedirvar", lastValidGame);
            lastValidBase[0] = '\0';
            lastValidGame[0] = '\0';
            (void)Cvar_Set("fs_restrict", "0");
            FS_Restart(checksumFeed);
            Com_Error(ERR_DROP, "Invalid game folder\n");
        }

        Com_Error(
            ERR_FATAL,
            "Couldn't load %s.  Make sure Call of Duty is run from the "
            "correct folder.",
            "default_mp.cfg");
    }

    if (Q_stricmp(fs_game->string, lastValidGame) != 0 &&
        Com_SafeMode() == qfalse) {
        Cbuf_AddText(va("exec %s\n", "uoconfig_mp.cfg"));
    }

    Q_strncpyz(lastValidBase, fs_basepath->string,
               sizeof(lastValidBase));
    Q_strncpyz(lastValidGame, fs_game->string,
               sizeof(lastValidGame));
}


/* Source: CoDUOMP.exe 0x00430e50..0x00430e83.
 * Evidence: repaired executable-gap boundary and exact same-module Mac symbol
 * FS_ConditionalRestart. A running local server owns its filesystem state;
 * otherwise a changed game directory or checksum feed triggers a restart. */
qboolean FS_ConditionalRestart(int32_t checksumFeed)
{
    if (com_sv_running->integer != 0)
        return qfalse;

    if (fs_game->modified == qfalse &&
        checksumFeed == fs_checksumFeed) {
        return qfalse;
    }

    FS_Restart(checksumFeed);
    return qtrue;
}
#endif
