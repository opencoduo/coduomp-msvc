#ifndef FILESYSTEM_WRITE_C_DECLS
#define FILESYSTEM_WRITE_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    MAXPRINTMSG = 4096
};
#endif /* FILESYSTEM_WRITE_C_DECLS */

#if !defined(FILESYSTEM_WRITE_C_PIECE) || FILESYSTEM_WRITE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042e290..0x0042e333 and coduo_lnxded
 * 0x08062983..0x08062a7e. Name and signature: exact same-module Mac symbol
 * FS_Write. */
int32_t FS_Write(const void *buffer, int32_t len, int32_t h)
{
    int block, remaining;
    int written;
    unsigned char *buf;
    int tries;
    FILE *f;

    FS_CheckFileSystemStarted();

    if (!h)
        return 0;

    f = fs_handleFiles[h].ioObject;
    buf = (unsigned char *)buffer;

    remaining = len;
    tries = 0;
    while (remaining) {
        block = remaining;
        written = fwrite(buf, 1, block, f);
        if (written == 0) {
            if (!tries) {
                tries = 1;
            } else {
                Com_Printf("FS_Write: 0 bytes written\n");
                return 0;
            }
        }

        if (written == -1) {
            Com_Printf("FS_Write: -1 bytes written\n");
            return 0;
        }

        remaining -= written;
        buf += written;
    }
    if (fs_handleFiles[h].sync)
        fflush(f);
    return len;
}

/* Source: CoDUOMP.exe 0x0042e340..0x0042e3ae. Name and signature: exact
 * same-module Mac symbol FS_Printf. */
void FS_Printf(int32_t h, const char *fmt, ...)
{
    va_list argptr;
    char msg[MAXPRINTMSG];

    va_start(argptr, fmt);
    vsprintf(msg, fmt, argptr);
    va_end(argptr);

    FS_Write(msg, strlen(msg), h);
}
#endif

#if !defined(FILESYSTEM_WRITE_C_PIECE) || FILESYSTEM_WRITE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0042e910..0x0042e967. Name and signature: exact
 * same-module Mac symbol FS_WriteFile. */
void FS_WriteFile(const char *qpath, const void *buffer,
                  int32_t byteCount)
{
    int32_t handle;

    FS_CheckFileSystemStarted();

    if (qpath == NULL || buffer == NULL)
        Com_Error(ERR_FATAL, "\x15" "FS_WriteFile: NULL parameter");

    handle = FS_FOpenFileWrite(qpath);
    if (handle == 0) {
        Com_Printf("Failed to open %s\n", qpath);
        return;
    }

    (void)FS_Write(buffer, byteCount, handle);
    FS_FCloseFile(handle);
}
#endif
