#ifndef FILESYSTEM_OPEN_WRAPPERS_C_DECLS
#define FILESYSTEM_OPEN_WRAPPERS_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"
#include "zlib/unzip.h"

enum {
    FS_BAD_MODE_SENTINEL = 6969
};
#endif /* FILESYSTEM_OPEN_WRAPPERS_C_DECLS */

#if !defined(FILESYSTEM_OPEN_WRAPPERS_C_PIECE) || FILESYSTEM_OPEN_WRAPPERS_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042df00..0x0042df10 and coduo_lnxded
 * 0x0806252f..0x08062557. */
int32_t FS_FOpenFileReadStream(const char *qpath, int32_t *handle,
                               qboolean uniqueFile)
{
    return FS_FOpenFileRead_Internal(qpath, handle, uniqueFile, qtrue);
}

/* Source: CoDUOMP.exe 0x0042df20..0x0042df3a and coduo_lnxded
 * 0x08062558..0x0806258a.  The Linux global previously reconstructed as
 * fs_loadStack is the same file-access latch used by Windows, not the whole-
 * file temporary-allocation stack. */
int32_t FS_FOpenFileRead(const char *qpath, int32_t *handle,
                         qboolean uniqueFile)
{
    fs_fileAccess = qtrue;
    return FS_FOpenFileRead_Internal(qpath, handle, uniqueFile, qfalse);
}

/* Source: CoDUOMP.exe 0x0042df40..0x0042df75 and coduo_lnxded
 * 0x0806258b..0x080625d0. The result tests the allocated handle rather than
 * the open return value in both targets. */
qboolean FS_TouchFile(const char *qpath)
{
    int32_t handle;

    (void)FS_FOpenFileRead(qpath, &handle, qfalse);
    if (handle == 0)
        return qfalse;

    FS_FCloseFile(handle);
    return qtrue;
}
#endif

#if !defined(FILESYSTEM_OPEN_WRAPPERS_C_PIECE) || FILESYSTEM_OPEN_WRAPPERS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00430e90..0x00430fa2 and coduo_lnxded
 * 0x08065d85..0x08065f42. Mode dispatch, result sentinel, handle bookkeeping,
 * and the null-output defect agree; FS_FTell retains target archive ownership. */
int32_t FS_FOpenFileByMode(const char *qpath, int32_t *f, fsMode_t mode)
{
    int r;
    qboolean sync;

    r = FS_BAD_MODE_SENTINEL;
    sync = qfalse;

    switch (mode) {
    case FS_READ:
        r = FS_FOpenFileRead(qpath, f, qtrue);
        break;
    case FS_WRITE:
        *f = FS_FOpenFileWrite(qpath);
        r = 0;
        if (*f == 0)
            r = -1;
        break;
    case FS_APPEND_SYNC:
        sync = qtrue;
    case FS_APPEND:
        *f = FS_FOpenFileAppend(qpath);
        r = 0;
        if (*f == 0)
            r = -1;
        break;
    default:
        Com_Error(ERR_FATAL, "\x15" "FSH_FOpenFile: bad mode");
        break;
    }

    if (!f)
        return r;

    if (*f) {
        if (fs_handleFiles[*f].zipArchive)
            fs_handleFiles[*f].position = unztell(fs_handleFiles[*f].ioObject);
        else
            fs_handleFiles[*f].position = ftell(fs_handleFiles[*f].ioObject);
        fs_handleFiles[*f].size = r;
        fs_handleFiles[*f].streamed = qfalse;
    }
    fs_handleFiles[*f].sync = sync;
    return r;
}
#endif
