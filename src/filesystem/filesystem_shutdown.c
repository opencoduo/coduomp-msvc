#ifndef FILESYSTEM_SHUTDOWN_C_DECLS
#define FILESYSTEM_SHUTDOWN_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"
#include "zlib/unzip.h"

#include "qcommon/com_lifecycle.h"
#include "qcommon/com_startup_commands.h"

#include "qcommon/q_command.h"
#endif /* FILESYSTEM_SHUTDOWN_C_DECLS */

#if !defined(FILESYSTEM_SHUTDOWN_C_PIECE) || FILESYSTEM_SHUTDOWN_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004305b0..0x0043062d and coduo_lnxded
 * 0x0806523c..0x080652e3. Name and argument role: exact same-module Mac symbol
 * FS_ShutdownSearchPaths. ZIP teardown remains behind each target's archive
 * service, while the search-path ownership graph is common. */
void FS_ShutdownSearchPaths(searchpath_t *searchpath)
{
    searchpath_t *next;

    while (searchpath != NULL) {
        next = searchpath->next;

        if (searchpath->pack != NULL) {
            unzClose(searchpath->pack->zipFile);
            Z_FreeInternal(searchpath->pack->fileList);
            Z_FreeInternal(searchpath->pack);
        }
        if (searchpath->dir != NULL)
            Z_FreeInternal(searchpath->dir);

        Z_FreeInternal(searchpath);
        searchpath = next;
    }
}
#endif

#if !defined(FILESYSTEM_SHUTDOWN_C_PIECE) || FILESYSTEM_SHUTDOWN_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00430730..0x004307ff and coduo_lnxded
 * 0x080654ae..0x08065604. Name and clearLookupLists contract: exact
 * same-module Mac symbol FS_Shutdown. Localization and client-only sound/case
 * teardown remain at the target service boundary. */
void FS_Shutdown(qboolean clearLookupLists)
{
    int32_t handle;

    MSS_StopSounds(MSS_STOP_PRESERVE_2D_AND_3D);
    SEH_Shutdown_StringEd();

    for (handle = 1; handle < FS_HANDLE_COUNT; handle++) {
        if (fs_handleFiles[handle].size)
            FS_FCloseFile(handle);
    }

    if (clearLookupLists != qfalse) {
        FS_ShutdownSearchPaths(fs_searchpaths);
        FS_ShutdownFileLists(fs_dirFileLists);
        fs_lookupSearchpaths = NULL;
        fs_lookupDirFileLists = NULL;
    } else {
        if (fs_lookupSearchpaths != fs_searchpaths)
            FS_ShutdownSearchPaths(fs_searchpaths);
        if (fs_lookupDirFileLists != fs_dirFileLists)
            FS_ShutdownFileLists(fs_dirFileLists);
    }

    fs_searchpaths = NULL;
    fs_dirFileLists = NULL;

    Cmd_RemoveCommand("path");
    Cmd_RemoveCommand("fullpath");
    Cmd_RemoveCommand("dir");
    Cmd_RemoveCommand("fdir");
    Cmd_RemoveCommand("touchFile");
}
#endif
