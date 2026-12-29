#include "filesystem.h"
#include "filesystem_services.h"

#include <string.h>

extern cvar_t *com_journal;
extern int32_t com_journalDataFile;

/* Source: CoDUOMP.exe 0x0042e600..0x0042e88f and coduo_lnxded
 * 0x08062eb0..0x080631f7. Config journaling, temporary-memory ownership,
 * allocation-stack updates, reads, terminators, and returns agree. The
 * dedicated initialized-state assertion remains at its target service
 * boundary. */
int32_t FS_ReadFile(const char *qpath, void **buffer)
{
    int32_t h;
    char *buf;
    qboolean isConfig;
    int len;

    FS_CheckFileSystemStarted();

    if (!qpath || !qpath[0])
        Com_Error(ERR_FATAL, "\x15" "FS_ReadFile with empty name\n");

    buf = NULL; // quiet compiler warning

    // if this is a .cfg file and we are playing back a journal, read
    // it from the journal file
    if (strstr(qpath, ".cfg")) {
        isConfig = qtrue;
        if (com_journal && com_journal->integer == 2) {
            int r;

            Com_DPrintf("Loading %s from journal file.\n", qpath);
            r = FS_Read(&len, sizeof(len), com_journalDataFile);
            if (r != sizeof(len)) {
                if (buffer != NULL)
                    *buffer = NULL;
                return -1;
            }
            // if the file didn't exist when the journal was created
            if (!len) {
                if (buffer == NULL)
                    return 1; // hack for old journal files
                *buffer = NULL;
                return -1;
            }
            if (buffer == NULL)
                return len;

            buf = Hunk_AllocateTempMemoryInternal(len + 1);
            *buffer = buf;

            r = FS_Read(buf, len, com_journalDataFile);
            if (r != len)
                Com_Error(ERR_FATAL, "EXE_ERR_JOURNAL_FILE_READ");

            fs_loadStack++;

            // guarantee that it will have a trailing 0 for string operations
            buf[len] = 0;

            return len;
        }
    } else {
        isConfig = qfalse;
    }

    // look for it in the filesystem or pack files
    len = FS_FOpenFileRead(qpath, &h, qfalse);
    if (h == 0) {
        if (buffer)
            *buffer = NULL;
        // if we are journalling and it is a config file, write a zero to the journal file
        if (isConfig && com_journal && com_journal->integer == 1) {
            Com_DPrintf("Writing zero for %s to journal file.\n", qpath);
            len = 0;
            FS_Write(&len, sizeof(len), com_journalDataFile);
            FS_Flush(com_journalDataFile);
        }
        return -1;
    }

    if (!buffer) {
        if (isConfig && com_journal && com_journal->integer == 1) {
            Com_DPrintf("Writing len for %s to journal file.\n", qpath);
            FS_Write(&len, sizeof(len), com_journalDataFile);
            FS_Flush(com_journalDataFile);
        }
        FS_FCloseFile(h);
        return len;
    }

    fs_loadStack++;

    buf = Hunk_AllocateTempMemoryInternal(len + 1);
    *buffer = buf;

    FS_Read(buf, len, h);

    // guarantee that it will have a trailing 0 for string operations
    buf[len] = 0;
    FS_FCloseFile(h);

    // if we are journalling and it is a config file, write it to the journal file
    if (isConfig && com_journal && com_journal->integer == 1) {
        Com_DPrintf("Writing %s to journal file.\n", qpath);
        FS_Write(&len, sizeof(len), com_journalDataFile);
        FS_Write(buf, len, com_journalDataFile);
        FS_Flush(com_journalDataFile);
    }
    return len;
}
