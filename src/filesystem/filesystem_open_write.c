#ifndef FILESYSTEM_OPEN_WRITE_C_DECLS
#define FILESYSTEM_OPEN_WRITE_C_DECLS
#include "filesystem.h"
#include "filesystem_path_security.h"
#include "filesystem_services.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#endif /* FILESYSTEM_OPEN_WRITE_C_DECLS */

#if !defined(FILESYSTEM_OPEN_WRITE_C_PIECE) || FILESYSTEM_OPEN_WRITE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042d170..0x0042d25f. Name: exact same-module Mac
 * symbol FS_FOpenFileWrite. The Linux dedicated body performs the same handle,
 * path, create, fopen, name, and sync operations after its standard
 * initialized-state assertion. */
int32_t FS_FOpenFileWrite(const char *filename)
{
    char ospath[MAX_OSPATH];
    int32_t f;

    FS_CheckFileSystemStarted();

    f = FS_HandleForFile(qfalse);
    fs_handleFiles[f].zipArchive = NULL;

    FS_BuildOSPath(fs_homepath->string, fs_gamedir, filename, ospath);

    if (fs_debug->integer) {
        Com_Printf("FS_FOpenFileWrite: %s\n", ospath);
    }

    if (FS_CreatePath(ospath)) {
        return 0;
    }

    fs_handleFiles[f].ioObject = fopen(ospath, "wb");

    Q_strncpyz(fs_handleFiles[f].name, filename, sizeof(fs_handleFiles[f].name));

    fs_handleFiles[f].sync = qfalse;
    if (!fs_handleFiles[f].ioObject) {
        f = 0;
    }
    return f;
}

/* Source: CoDUOMP.exe 0x0042d260..0x0042d34f. Name: exact same-module Mac
 * symbol FS_FOpenTextFileWrite. The Linux dedicated body has the same
 * operation order and differs only at the standard target services. */
int32_t FS_FOpenTextFileWrite(const char *filename)
{
    char ospath[MAX_OSPATH];
    int32_t f;

    FS_CheckFileSystemStarted();

    f = FS_HandleForFile(qfalse);
    fs_handleFiles[f].zipArchive = NULL;

    FS_BuildOSPath(fs_homepath->string, fs_gamedir, filename, ospath);

    if (fs_debug->integer) {
        Com_Printf("FS_FOpenFileWrite: %s\n", ospath);
    }

    if (FS_CreatePath(ospath)) {
        return 0;
    }

    fs_handleFiles[f].ioObject = fopen(ospath, "wt");

    Q_strncpyz(fs_handleFiles[f].name, filename, sizeof(fs_handleFiles[f].name));

    fs_handleFiles[f].sync = qfalse;
    if (!fs_handleFiles[f].ioObject) {
        f = 0;
    }
    return f;
}

/* Source: CoDUOMP.exe 0x0042d350..0x0042d439. Name: exact same-module Mac
 * symbol FS_FOpenFileAppend. The Linux dedicated body agrees on the recovered
 * algorithm and its placement of the handle name before path construction. */
int32_t FS_FOpenFileAppend(const char *filename)
{
    char ospath[MAX_OSPATH];
    int32_t f;

    FS_CheckFileSystemStarted();

    f = FS_HandleForFile(qfalse);
    fs_handleFiles[f].zipArchive = NULL;

    Q_strncpyz(fs_handleFiles[f].name, filename, sizeof(fs_handleFiles[f].name));

    FS_BuildOSPath(fs_homepath->string, fs_gamedir, filename, ospath);

    if (fs_debug->integer) {
        Com_Printf("FS_FOpenFileAppend: %s\n", ospath);
    }

    if (FS_CreatePath(ospath)) {
        return 0;
    }

    fs_handleFiles[f].ioObject = fopen(ospath, "ab");
    fs_handleFiles[f].sync = qfalse;
    if (!fs_handleFiles[f].ioObject) {
        f = 0;
    }
    return f;
}
#endif

#if !defined(FILESYSTEM_OPEN_WRITE_C_PIECE) || FILESYSTEM_OPEN_WRITE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0043f470..0x0043f588. Name and root-path behavior:
 * exact same-module Mac symbol FS_SV_FOpenFileWrite. The Linux dedicated body
 * agrees: this variant writes below fs_homepath, not fs_gamedir. */
int32_t FS_SV_FOpenFileWrite(const char *filename)
{
    char ospath[MAX_OSPATH];
    int32_t f;

    FS_CheckFileSystemStarted();

    FS_BuildOSPath(fs_homepath->string, filename, "", ospath);
    ospath[strlen(ospath) - 1] = '\0';

    f = FS_HandleForFile(qfalse);
    fs_handleFiles[f].zipArchive = NULL;

    if (fs_debug->integer) {
        Com_Printf("FS_SV_FOpenFileWrite: %s\n", ospath);
    }

    if (FS_CreatePath(ospath)) {
        return 0;
    }

    Com_DPrintf("writing to: %s\n", ospath);
    fs_handleFiles[f].ioObject = fopen(ospath, "wb");

    Q_strncpyz(fs_handleFiles[f].name, filename, sizeof(fs_handleFiles[f].name));

    fs_handleFiles[f].sync = qfalse;
    if (!fs_handleFiles[f].ioObject) {
        f = 0;
    }
    return f;
}

/* Source: CoDUOMP.exe 0x0043f590..0x0043f7c2. Name and search order: exact
 * same-module Mac symbol FS_SV_FOpenFileRead. Both authoritative engines
 * search homepath, a distinct basepath, then cdpath. */
int32_t FS_SV_FOpenFileRead(const char *filename, int32_t *fp)
{
    char ospath[MAX_OSPATH];
    int32_t f;

    FS_CheckFileSystemStarted();

    f = FS_HandleForFile(qfalse);
    fs_handleFiles[f].zipArchive = NULL;

    Q_strncpyz(fs_handleFiles[f].name, filename, sizeof(fs_handleFiles[f].name));

    // search homepath
    FS_BuildOSPath(fs_homepath->string, filename, "", ospath);
    // remove trailing slash
    ospath[strlen(ospath) - 1] = '\0';

    if (fs_debug->integer)
        Com_Printf("FS_SV_FOpenFileRead (fs_homepath): %s\n", ospath);

    fs_handleFiles[f].ioObject = fopen(ospath, "rb");
    fs_handleFiles[f].sync = qfalse;
    if (!fs_handleFiles[f].ioObject) {
        // If fs_homepath == fs_basepath, don't bother
        if (Q_stricmp(fs_homepath->string, fs_basepath->string)) {
            // search basepath
            FS_BuildOSPath(fs_basepath->string, filename, "", ospath);
            ospath[strlen(ospath) - 1] = '\0';

            if (fs_debug->integer)
                Com_Printf("FS_SV_FOpenFileRead (fs_basepath): %s\n", ospath);

            fs_handleFiles[f].ioObject = fopen(ospath, "rb");
            fs_handleFiles[f].sync = qfalse;

            if (!fs_handleFiles[f].ioObject)
                f = 0;
        }
    }

    if (!fs_handleFiles[f].ioObject) {
        // search cd path
        FS_BuildOSPath(fs_cdpath->string, filename, "", ospath);
        ospath[strlen(ospath) - 1] = '\0';

        if (fs_debug->integer)
            Com_Printf("FS_SV_FOpenFileRead (fs_cdpath) : %s\n", ospath);

        fs_handleFiles[f].ioObject = fopen(ospath, "rb");
        fs_handleFiles[f].sync = qfalse;

        if (!fs_handleFiles[f].ioObject)
            f = 0;
    }

    *fp = f;
    if (f)
        return FS_filelength(f);

    return 0;
}
#endif
