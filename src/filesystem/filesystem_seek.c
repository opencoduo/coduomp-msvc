#include "filesystem.h"
#include "filesystem_services.h"
#include "zlib/unzip.h"

#include <stdio.h>
#include <stdint.h>

enum {
    FS_ZIP_SEEK_BUFFER_SIZE = 65536
};

/* Source: CoDUOMP.exe 0x0042e3b0..0x0042e5f5 and coduo_lnxded
 * 0x08062ad4..0x08062eb0. Name and signature: exact same-module Mac symbol
 * FS_Seek. The original offset is one signed 32-bit word throughout. Archive
 * backward movement reopens the saved member and forward movement consumes
 * decompressed bytes. Target services retain the Windows recursive streamed
 * seek versus Linux stream-thread dispatch and each ZIP implementation. */
int32_t FS_Seek(int32_t f, int32_t offset, int32_t origin)
{
    int _origin;
    char foo[FS_ZIP_SEEK_BUFFER_SIZE];

    FS_CheckFileSystemStarted();

    if (fs_handleFiles[f].streamed) {
        fs_handleFiles[f].streamed = qfalse;
        FS_Seek(f, offset, origin);
        fs_handleFiles[f].streamed = qtrue;
    }

    if (fs_handleFiles[f].zipArchive) {
        int currentPosition;
        int remainder;
        int bytesRead;

        if (offset == 0 && origin == FS_SEEK_ORIGIN_SET) {
            // set the file position in the zip file (also sets the current file info)
            unzSetCurrentFileInfoPosition(fs_handleFiles[f].ioObject, fs_handleFiles[f].zipRewindOffset);
            return unzOpenCurrentFile(fs_handleFiles[f].ioObject);
        }
        if (offset == 0 && origin == FS_SEEK_ORIGIN_CURRENT)
            return 0;

        currentPosition = unztell(fs_handleFiles[f].ioObject);
        if (origin == FS_SEEK_ORIGIN_CURRENT) {
            if (offset < 0) {
                unzSetCurrentFileInfoPosition(fs_handleFiles[f].ioObject, fs_handleFiles[f].zipRewindOffset);
                unzOpenCurrentFile(fs_handleFiles[f].ioObject);
                remainder = offset + currentPosition;
            } else {
                remainder = offset;
            }
        } else if (origin == FS_SEEK_ORIGIN_END) {
            if (FS_filelength(f) + offset < currentPosition) {
                unzSetCurrentFileInfoPosition(fs_handleFiles[f].ioObject, fs_handleFiles[f].zipRewindOffset);
                unzOpenCurrentFile(fs_handleFiles[f].ioObject);
                remainder = FS_filelength(f) + offset;
            } else {
                remainder = offset - currentPosition + FS_filelength(f);
            }
        } else if (origin == FS_SEEK_ORIGIN_SET) {
            if (offset < currentPosition) {
                unzSetCurrentFileInfoPosition(fs_handleFiles[f].ioObject, fs_handleFiles[f].zipRewindOffset);
                unzOpenCurrentFile(fs_handleFiles[f].ioObject);
                remainder = offset;
            } else {
                remainder = offset - currentPosition;
            }
        } else {
            return -1;
        }

        while (remainder) {
            if (remainder < FS_ZIP_SEEK_BUFFER_SIZE) {
                bytesRead = FS_Read(foo, remainder, f);
                remainder = 0;
            } else {
                bytesRead = FS_Read(foo, FS_ZIP_SEEK_BUFFER_SIZE, f);
                remainder -= FS_ZIP_SEEK_BUFFER_SIZE;
            }
            if (!bytesRead)
                return -1;
        }
        return 0;
    } else {
        FILE *file;

        file = fs_handleFiles[f].ioObject;
        switch (origin) {
        case FS_SEEK_ORIGIN_CURRENT:
            _origin = SEEK_CUR;
            break;
        case FS_SEEK_ORIGIN_END:
            _origin = SEEK_END;
            break;
        case FS_SEEK_ORIGIN_SET:
            _origin = SEEK_SET;
            break;
        default:
            return 0;
        }
        return fseek(file, offset, _origin);
    }
}
