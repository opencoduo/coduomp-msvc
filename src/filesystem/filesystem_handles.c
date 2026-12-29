#ifndef FILESYSTEM_HANDLES_C_DECLS
#define FILESYSTEM_HANDLES_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"
#include "qcommon/q_memory.h"
#include "filesystem_unzip_state.h"

#include <stdint.h>
#include <string.h>

enum {
    FS_REGULAR_HANDLE_FIRST = 1,
    FS_REGULAR_HANDLE_COUNT = 50,
    FS_UNIQUE_HANDLE_FIRST = 51,
    FS_UNIQUE_HANDLE_COUNT = 13
};
#endif /* FILESYSTEM_HANDLES_C_DECLS */

#if !defined(FILESYSTEM_HANDLES_C_PIECE) || FILESYSTEM_HANDLES_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042c9f0..0x0042ca78; coduo_lnxded
 * 0x0806080d..0x080608d3. Name and handle partitions: exact same-module Mac
 * symbol FS_HandleForFile. */
int32_t FS_HandleForFile(qboolean uniqueFile)
{
    int i;
    int first;
    int count;

    if (uniqueFile) {
        first = FS_UNIQUE_HANDLE_FIRST;
        count = FS_UNIQUE_HANDLE_COUNT;
    } else {
        first = FS_REGULAR_HANDLE_FIRST;
        count = FS_REGULAR_HANDLE_COUNT;
    }

    for (i = 0; i < count; i++) {
        if (fs_handleFiles[first + i].ioObject == NULL)
            return first + i;
    }

    for (i = 1; i < FS_HANDLE_COUNT; i++) {
        Com_Printf("FILE %2i: '%s'\n", i, fs_handleFiles[i].name);
    }

    Com_Error(ERR_DROP, "\x15" "FS_HandleForFile: none free");
    return -1;
}

/* Source: CoDUOMP.exe 0x0042ca80..0x0042ca8c; coduo_lnxded
 * 0x080608d4..0x080608eb. Name and return type: exact same-module Mac symbol
 * FS_FileForHandle. */
FILE *FS_FileForHandle(int32_t handle)
{
    return (FILE *)fs_handleFiles[handle].ioObject;
}

/* Source: CoDUOMP.exe 0x0042ca90..0x0042caab; coduo_lnxded
 * 0x080608ec..0x08060924. Name: exact same-module Mac symbol FS_ForceFlush.
 * This historical name changes the stream to unbuffered mode; it does not
 * perform fflush. */
void FS_ForceFlush(int32_t handle)
{
    (void)setvbuf(FS_FileForHandle(handle), NULL, _IONBF, 0);
}

/* Source: CoDUOMP.exe 0x0042cab0..0x0042cafe; coduo_lnxded
 * 0x08060925..0x080609d2. Name and stream behavior: exact same-module Mac
 * symbol FS_filelength.  Retail returns the open archive entry's
 * uncompressed size without validating it (0x0042cac6). */
int FS_filelength(int f)
{
    int pos;
    int end;
    FILE *h;

    FS_CheckFileSystemStarted();

    if (fs_handleFiles[f].zipArchive) {
        unz_s *zfi = (unz_s *)fs_handleFiles[f].ioObject;
        return zfi->cur_file_info.uncompressed_size;
    }

    h = fs_handleFiles[f].ioObject;
    pos = ftell(h);
    fseek(h, 0, SEEK_END);
    end = ftell(h);
    fseek(h, pos, SEEK_SET);
    return end;
}
#endif

#if !defined(FILESYSTEM_HANDLES_C_PIECE) || FILESYSTEM_HANDLES_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0042d0d0..0x0042d163. Name and ownership contract:
 * exact same-module Mac symbol FS_FCloseFile. Both engines close the current
 * archive entry, close a unique archive object, then clear the full handle.
 * The dedicated adapter additionally ends its streamed-file state first. The Mac body has that test too (`if
 * (streamed) Sys_EndStreamedFile(f)`); here it re-rolls FS_FOpenFileRead_Internal's loop-exit reloads (2 rows). */
void FS_FCloseFile(int32_t f)
{
    FS_CheckFileSystemStarted();

    if (fs_handleFiles[f].zipArchive) {
        unzCloseCurrentFile(fs_handleFiles[f].ioObject);
        if (fs_handleFiles[f].uniqueObject) {
            unzClose(fs_handleFiles[f].ioObject);
        }
        Com_Memset(&fs_handleFiles[f], 0, sizeof(fs_handleFiles[f]));
        return;
    }

    if (fs_handleFiles[f].ioObject) {
        fclose(fs_handleFiles[f].ioObject);
    }
    Com_Memset(&fs_handleFiles[f], 0, sizeof(fs_handleFiles[f]));
}
#endif

#if !defined(FILESYSTEM_HANDLES_C_PIECE) || FILESYSTEM_HANDLES_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00430fc0..0x00430ff4. Name and argument: exact
 * same-module Mac symbol FS_FTell. */
int32_t FS_FTell(int32_t handle)
{
    int pos;

    if (fs_handleFiles[handle].zipArchive) {
        pos = unztell(fs_handleFiles[handle].ioObject);
    } else {
        pos = ftell(fs_handleFiles[handle].ioObject);
    }
    return pos;
}

/* Source: CoDUOMP.exe 0x00431000..0x00431013. Name: exact same-module Mac
 * symbol FS_Flush. The stripped Linux reconstruction formerly called this
 * distinct operation FS_ForceFlush. */
void FS_Flush(int32_t handle)
{
    (void)fflush(FS_FileForHandle(handle));
}
#endif
