#ifndef FILESYSTEM_COMMANDS_C_DECLS
#define FILESYSTEM_COMMANDS_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"

#include "qcommon/q_command.h"

#include <stdint.h>
#endif /* FILESYSTEM_COMMANDS_C_DECLS */

#if !defined(FILESYSTEM_COMMANDS_C_PIECE) || FILESYSTEM_COMMANDS_C_PIECE == 1
/*
 * The console-facing filesystem command cluster is common to both engines.
 * The complete target bodies below retain the original differences in command
 * registration order and localized search-path display behavior.
 */

/* Source: CoDUOMP.exe 0x0042f5a0..0x0042f75f.
 * Name and argument role: exact same-module Mac symbol FS_DisplayPath. A true
 * filter suppresses localized search paths that are disabled or belong to a
 * language other than the active language. */
void FS_DisplayPath(qboolean bLanguageCull)
{
    searchpath_t *s;
    int32_t i;

    Com_Printf("Current language: %s\n", SEH_GetLanguageName(cl_language->integer));
    if (fs_skipLocalized->integer)
        Com_Printf("    localized assets are being ignored\n");
    Com_Printf("Current search path:\n");

    for (s = fs_searchpaths; s; s = s->next) {
        if (bLanguageCull && !FS_UseSearchPath(s))
            continue;

        if (s->pack) {
            Com_Printf("%s (%i files)\n", s->pack->pakFilename, s->pack->numFiles);
            if (s->localized)
                Com_Printf("    localized assets pak file for %s\n", SEH_GetLanguageName(s->language));
            if (fs_numServerPaks) {
                /* Negated test first: matches the retail literal order of the two messages. */
                if (!FS_PakIsPure(s->pack))
                    Com_Printf("    not on the pure list\n");
                else
                    Com_Printf("    on the pure list\n");
            }
        } else {
            Com_Printf("%s/%s\n", s->dir->path, s->dir->gamedir);
            if (s->localized)
                Com_Printf("    localized assets game folder for %s\n", SEH_GetLanguageName(s->language));
        }
    }

    Com_Printf("\nFile Handles:\n");
    for (i = 1; i < FS_HANDLE_COUNT; i++) {
        if (fs_handleFiles[i].ioObject)
            Com_Printf("handle %i: %s\n", i, fs_handleFiles[i].name);
    }
}

/* Source: CoDUOMP.exe 0x0042f760..0x0042f766.
 * Evidence: repaired executable-gap boundary and exact same-module Mac symbol
 * FS_Path_f. */
void FS_Path_f(void)
{
    FS_DisplayPath(qfalse);
}

/* Source: CoDUOMP.exe 0x0042f770..0x0042f779.
 * Evidence: repaired executable-gap boundary and exact same-module Mac symbol
 * FS_FullPath_f. Unlike the ordinary path command, this requests localized
 * search-path filtering. */
void FS_FullPath_f(void)
{
    FS_DisplayPath(qtrue);
}
#endif

#if !defined(FILESYSTEM_COMMANDS_C_PIECE) || FILESYSTEM_COMMANDS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00440180..0x00440251; coduo_lnxded
 * 0x0807596b..0x08075a5e. Name and command contract: exact same-module Mac
 * symbol FS_Dir_f. MSVC inlines the one-call FS_ListFiles wrapper while the
 * Linux compiler retains it; both original bodies therefore implement this
 * same source-level operation. */
void FS_Dir_f(void)
{
    const char *path;
    const char *extension;
    char **dirnames;
    int ndirs;
    int i;

    if (Cmd_Argc() < 2 || Cmd_Argc() > 3) {
        Com_Printf("usage: dir <directory> [extension]\n");
        return;
    }

    if (Cmd_Argc() == 2) {
        path = Cmd_Argv(1);
        extension = "";
    } else {
        path = Cmd_Argv(1);
        extension = Cmd_Argv(2);
    }

    Com_Printf("Directory of %s %s\n", path, extension);
    Com_Printf("---------------\n");

    dirnames = FS_ListFiles(path, extension, &ndirs);

    for (i = 0; i < ndirs; i++) {
        Com_Printf("%s\n", dirnames[i]);
    }
    FS_FreeFileList(dirnames);
}

/* Source: CoDUOMP.exe 0x00440260..0x00440340; coduo_lnxded
 * 0x08075a5f..0x08075b4d. Name: exact same-module Mac symbol FS_NewDir_f.
 * The stripped Linux reconstruction's FS_FDir_f name described the console
 * command rather than the original function; both bodies are behaviorally
 * identical. */
void FS_NewDir_f(void)
{
    const char *filter;
    char **dirnames;
    int ndirs;
    int i;

    if (Cmd_Argc() < 2) {
        Com_Printf("usage: fdir <filter>\n");
        Com_Printf("example: fdir *q3dm*.bsp\n");
        return;
    }

    filter = Cmd_Argv(1);

    Com_Printf("---------------\n");

    dirnames = FS_ListFilteredFiles("", "", filter, &ndirs);

    FS_SortFileList(dirnames, ndirs);

    for (i = 0; i < ndirs; i++) {
        FS_ConvertPath(dirnames[i]);
        Com_Printf("%s\n", dirnames[i]);
    }
    Com_Printf("%d files listed\n", ndirs);
    FS_FreeFileList(dirnames);
}

/* Source: CoDUOMP.exe 0x00440350..0x0044039b; coduo_lnxded
 * 0x08075b4e..0x08075b81. Name and command contract: exact same-module Mac
 * symbol FS_TouchFile_f. MSVC inlines FS_TouchFile; Linux retains the call. */
void FS_TouchFile_f(void)
{
    if (Cmd_Argc() != 2) {
        Com_Printf("Usage: touchFile <file>\n");
        return;
    }

    (void)FS_TouchFile(Cmd_Argv(1));
}
#endif

#if !defined(FILESYSTEM_COMMANDS_C_PIECE) || FILESYSTEM_COMMANDS_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00440900..0x0044092b.
 * Exact source symbol is absent from the Mac traceback table; named by its
 * command-lifecycle role. This retained, unreferenced body removes exactly
 * four commands. FS_Shutdown's separately inlined sequence also removes
 * "fullpath"; that behavioral distinction is present in the PE and is not
 * normalized here. */
void FS_RemoveCommands(void)
{
    Cmd_RemoveCommand("path");
    Cmd_RemoveCommand("dir");
    Cmd_RemoveCommand("fdir");
    Cmd_RemoveCommand("touchFile");
}

/* Source: CoDUOMP.exe 0x00440930..0x0044097e.
 * Name and registration order: exact same-module Mac symbol
 * FS_AddCommands. */
void FS_AddCommands(void)
{
    /* Retail registers "path" with the localized-filtering body (0x0042f770)
     * and "fullpath" with the plain one (0x0042f760). */
    Cmd_AddCommand("path", FS_FullPath_f);
    Cmd_AddCommand("fullpath", FS_Path_f);
    Cmd_AddCommand("dir", FS_Dir_f);
    Cmd_AddCommand("fdir", FS_NewDir_f);
    Cmd_AddCommand("touchFile", FS_TouchFile_f);
}
#endif
