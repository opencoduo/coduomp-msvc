#ifndef FILESYSTEM_HOST_FILES_C_DECLS
#define FILESYSTEM_HOST_FILES_C_DECLS
#include "filesystem.h"
#include "filesystem_path_security.h"
#include "filesystem_services.h"

#include "qcommon/q_string.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <windows.h>

enum {
    FS_SAVE_PREFIX_LENGTH = 4
};
#endif /* FILESYSTEM_HOST_FILES_C_DECLS */

#if !defined(FILESYSTEM_HOST_FILES_C_PIECE) || FILESYSTEM_HOST_FILES_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042ccb0..0x0042cda7. Name: exact same-module Mac symbol FS_CopyFile (Mac 0xd6020, the
 * same OS-path body; its five Mac callers are retail's callers of 0x0042ccb0) and the Quake 3 FS_CopyFile, whose
 * diagnostics say "FS_Copyfiles" (rename; was FS_Copyfiles). The Linux body agrees on journal
 * exclusions, allocation, transfer sizes, error behavior, destination creation, and ownership. */
void FS_CopyFile(const char *fromOSPath, char *toOSPath)
{
    FILE *f;
    int len;
    unsigned char *buf;

    if (strstr(fromOSPath, "journal.dat") || strstr(fromOSPath, "journaldata.dat"))
        return;

    f = fopen(fromOSPath, "rb");
    if (!f)
        return;
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);

    buf = malloc(len);
    if (fread(buf, 1, len, f) != len)
        Com_Error(ERR_FATAL, "\x15Short read in FS_Copyfiles()\n");
    fclose(f);

    if (FS_CreatePath(toOSPath)) {
        free(buf);
        return;
    }

    f = fopen(toOSPath, "wb");
    if (!f) {
        free(buf);
        return;
    }
    if (fwrite(buf, 1, len, f) != len)
        Com_Error(ERR_FATAL, "\x15Short write in FS_Copyfiles()\n");
    fclose(f);
    free(buf);
}

/* Source: CoDUOMP.exe 0x0042cdb0..0x0042cf4a (no direct callers; no Mac body). Name: RtCW/ET FS_CopyFileOS(from,
 * to), the same body: both paths built under fs_homepath/fs_gamedir, then the FS_CopyFile journal check and copy
 * written inline (rename; was FS_CopyFile). */
void FS_CopyFileOS(const char *fromQPath, const char *toQPath)
{
    char fromOSPath[MAX_OSPATH];
    char toOSPath[MAX_OSPATH];
    FILE *f;
    int len;
    unsigned char *buf;

    FS_BuildOSPath(fs_homepath->string, fs_gamedir, fromQPath, fromOSPath);
    FS_BuildOSPath(fs_homepath->string, fs_gamedir, toQPath, toOSPath);

    if (strstr(fromOSPath, "journal.dat") || strstr(fromOSPath, "journaldata.dat")) {
        Com_Printf("Ignoring journal files\n");
        return;
    }

    f = fopen(fromOSPath, "rb");
    if (!f)
        return;
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);

    buf = malloc(len);
    if (fread(buf, 1, len, f) != len)
        Com_Error(ERR_FATAL, "\x15Short read in FS_Copyfiles()\n");
    fclose(f);

    if (FS_CreatePath(toOSPath)) {
        free(buf);
        return;
    }

    f = fopen(toOSPath, "wb");
    if (!f) {
        free(buf);
        return;
    }
    if (fwrite(buf, 1, len, f) != len)
        Com_Error(ERR_FATAL, "\x15Short write in FS_Copyfiles()\n");
    fclose(f);
    free(buf);
}

/* Source: CoDUOMP.exe 0x0042cf50..0x0042cf57. Name and direct CRT operation:
 * exact same-module Mac symbol FS_Remove; Linux agrees. */
void FS_Remove(const char *osPath)
{
    (void)remove(osPath);
}

/* Source: CoDUOMP.exe 0x0042cf60..0x0042cfdf. Name and root-path behavior:
 * exact same-module Mac symbol FS_FileExists; Linux agrees. */
qboolean FS_FileExists(const char *file)
{
    FILE *f;
    char testpath[MAX_OSPATH];

    FS_BuildOSPath(fs_homepath->string, fs_gamedir, file, testpath);

    f = fopen(testpath, "rb");
    if (f) {
        fclose(f);
        return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0042cfe0..0x0042d0c5. Name and fallback sequence:
 * exact same-module Mac symbol FS_Rename. Linux agrees on rename, remove
 * destination, retry rename, then copy/remove. */
void FS_Rename(const char *from, const char *to)
{
    char from_ospath[MAX_OSPATH];
    char to_ospath[MAX_OSPATH];

    FS_CheckFileSystemStarted();

    FS_BuildOSPath(fs_homepath->string, fs_gamedir, from, from_ospath);
    FS_BuildOSPath(fs_homepath->string, fs_gamedir, to, to_ospath);

    if (fs_debug->integer)
        Com_Printf("FS_Rename: %s --> %s\n", from_ospath, to_ospath);

    if (rename(from_ospath, to_ospath)) {
        FS_Remove(to_ospath);
        if (rename(from_ospath, to_ospath)) {
            // Failed, try copying it and deleting the original
            FS_CopyFile(from_ospath, to_ospath);
            FS_Remove(from_ospath);
        }
    }
}
#endif

#if !defined(FILESYSTEM_HOST_FILES_C_PIECE) || FILESYSTEM_HOST_FILES_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0042e050..0x0042e12b. Name and restricted save-path
 * role: exact same-module Mac symbol FS_Delete. Linux agrees on the four-byte
 * case-sensitive prefix gate and following separator test. */
qboolean FS_Delete(const char *filename)
{
    char ospath[MAX_OSPATH];

    FS_CheckFileSystemStarted();

    if (!filename || !filename[0])
        return qfalse;
    if (Q_strncmp(filename, "save", FS_SAVE_PREFIX_LENGTH))
        return qfalse;
    if (filename[FS_SAVE_PREFIX_LENGTH] == '/' || filename[FS_SAVE_PREFIX_LENGTH] == '\\') {
        FS_BuildOSPath(fs_homepath->string, fs_gamedir, filename, ospath);
        if (remove(ospath) != -1)
            return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0042e130..0x0042e1bb.
 * Evidence: repaired executable-gap boundary and exact same-module Mac symbol
 * FS_MakeReadOnly. Win32 toggles FILE_ATTRIBUTE_READONLY and deliberately
 * returns false when the bit already has the requested value; when it differs,
 * it ignores SetFileAttributesA's result and returns true.
 * The POSIX branch maps that semantic flag to the owner's write permission;
 * it is a platform replacement, not an inferred second original path. */
qboolean FS_MakeReadOnly(const char *qpath, qboolean makeReadOnly)
{
    char osPath[MAX_OSPATH];
    DWORD attributes;
    DWORD updatedAttributes;

    FS_CheckFileSystemStarted();

    FS_BuildOSPath(fs_homepath->string, fs_gamedir, qpath, osPath);

    attributes = GetFileAttributesA(osPath);
    updatedAttributes = attributes;
    if (makeReadOnly == qfalse)
        updatedAttributes &= ~FILE_ATTRIBUTE_READONLY;
    else
        updatedAttributes |= FILE_ATTRIBUTE_READONLY;
    if (updatedAttributes == attributes)
        return qfalse;
    (void)SetFileAttributesA(osPath, updatedAttributes);

    return qtrue;
}
#endif

#if !defined(FILESYSTEM_HOST_FILES_C_PIECE) || FILESYSTEM_HOST_FILES_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0043f3e0..0x0043f46e. Name and root-path behavior:
 * exact same-module Mac symbol FS_SV_FileExists. Both original bodies remove
 * the empty leaf's trailing separator before opening the host path. */
qboolean FS_SV_FileExists(const char *file)
{
    FILE *f;
    char testpath[MAX_OSPATH];

    FS_BuildOSPath(fs_homepath->string, file, "", testpath);
    testpath[strlen(testpath) - 1] = '\0';

    f = fopen(testpath, "rb");
    if (f) {
        fclose(f);
        return qtrue;
    }
    return qfalse;
}
#endif

#if !defined(FILESYSTEM_HOST_FILES_C_PIECE) || FILESYSTEM_HOST_FILES_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0043f7d0..0x0043f8c3. Name and path-root behavior:
 * exact same-module Mac symbol FS_SV_Rename. Linux agrees on the rename then
 * copy/remove fallback. */
void FS_SV_Rename(const char *from, const char *to)
{
    char from_ospath[MAX_OSPATH];
    char to_ospath[MAX_OSPATH];

    FS_CheckFileSystemStarted();

    FS_BuildOSPath(fs_homepath->string, from, "", from_ospath);
    FS_BuildOSPath(fs_homepath->string, to, "", to_ospath);
    from_ospath[strlen(from_ospath) - 1] = '\0';
    to_ospath[strlen(to_ospath) - 1] = '\0';

    if (fs_debug->integer)
        Com_Printf("FS_SV_Rename: %s --> %s\n", from_ospath, to_ospath);

    if (rename(from_ospath, to_ospath)) {
        // Failed, try copying it and deleting the original
        FS_CopyFile(from_ospath, to_ospath);
        FS_Remove(from_ospath);
    }
}
#endif
