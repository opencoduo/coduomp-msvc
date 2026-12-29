#ifndef FILESYSTEM_UNZIP_STATE_H
#define FILESYSTEM_UNZIP_STATE_H

#include "zlib/unzip.h"

#include <stdio.h>

/* The private unzip 0.15 archive state, the layout of unzip.c's unz_s.
 * Quake III's unzip.h exposes it to files.c; retail FS_filelength
 * (0x0042cac6) and FS_FOpenFileRead_Internal (0x0042dd54, 0x0042dddb)
 * read its file pointer and cur_file_info.uncompressed_size (+0x44)
 * directly and copy all 0x80 bytes. */
typedef struct {
    FILE *file;
    unz_global_info gi;
    uLong byte_before_the_zipfile;
    uLong num_file;
    uLong pos_in_central_dir;
    uLong current_file_ok;
    uLong central_pos;
    uLong size_central_dir;
    uLong offset_central_dir;
    unz_file_info cur_file_info;
    uLong offset_curfile;
    void *pfile_in_zip_read;
} unz_s;

#endif
