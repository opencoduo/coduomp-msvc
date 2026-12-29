#ifndef FILESYSTEM_READ_C_DECLS
#define FILESYSTEM_READ_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"
#include "zlib/unzip.h"

#include <stdint.h>
#include <string.h>

enum {
    FS_READ_UNIQUE_HANDLE_FIRST = 51
};
#endif /* FILESYSTEM_READ_C_DECLS */

#if !defined(FILESYSTEM_READ_C_PIECE) || FILESYSTEM_READ_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042e1c0..0x0042e28a and coduo_lnxded
 * 0x08062853..0x08062982. Name and signature: exact same-module Mac symbol
 * FS_Read. Archive handles forward to the target ZIP service. Plain streams
 * retry one zero-byte read, then return the partial count; a -1 result is
 * tolerated only for unique handles 51..63. */
int32_t FS_Read(void *buffer, int32_t len, int32_t f)
{
    int block, remaining;
    int read;
    unsigned char *buf;
    int tries;

    FS_CheckFileSystemStarted();

    if (!f)
        return 0;

    buf = (unsigned char *)buffer;

    if (fs_handleFiles[f].zipArchive == NULL) {
        remaining = len;
        tries = 0;
        while (remaining) {
            block = remaining;
            read = fread(buf, 1, block, fs_handleFiles[f].ioObject);
            if (read == 0) {
                // we might have been trying to read from a CD, which
                // sometimes returns a 0 read on windows
                if (!tries)
                    tries = 1;
                else
                    return len - remaining;
            }

            if (read == -1) {
                if (f >= FS_READ_UNIQUE_HANDLE_FIRST && f < FS_HANDLE_COUNT)
                    return -1;
                Com_Error(ERR_FATAL, "\x15" "FS_Read: -1 bytes read");
            }

            remaining -= read;
            buf += read;
        }
        return len;
    } else {
        return unzReadCurrentFile(fs_handleFiles[f].ioObject, buffer, len);
    }
}
#endif

#if !defined(FILESYSTEM_READ_C_PIECE) || FILESYSTEM_READ_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0043fa30..0x0043fa71 and coduo_lnxded
 * 0x0809d47e..0x0809d4df. Role name: FS_Read2, matching the recovered Linux
 * helper. Both bodies clear and restore the streamed-read guard; the target
 * service retains Windows' folded ordinary read versus Linux's stream-thread
 * dispatch. */
int32_t FS_Read2(void *buffer, int32_t byteCount, int32_t handle)
{
    FS_CheckFileSystemStarted();

    if (handle == 0)
        return 0;

    /* Quake 3 form, coduo_lnxded call set (FS_CheckFileSystemStarted, Sys_StreamedRead). */
    if (fs_handleFiles[handle].streamed) {
        int32_t bytesRead;

        fs_handleFiles[handle].streamed = qfalse;
        bytesRead = Sys_StreamedRead(buffer, byteCount, SYS_STREAMED_READ_ONE_RECORD, handle);
        fs_handleFiles[handle].streamed = qtrue;
        return bytesRead;
    }
    return FS_Read(buffer, byteCount, handle);
}
#endif
