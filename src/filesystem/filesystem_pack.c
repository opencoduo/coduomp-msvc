#include "filesystem.h"
#include "filesystem_path_security.h"
#include "filesystem_services.h"

#include "qcommon/q_checksum.h"
#include "qcommon/q_memory.h"
#include "qcommon/q_string.h"

#include <stdint.h>
#include <string.h>
#include "zlib/unzip.h"

enum {
    FS_MAX_FILEHASH_SIZE = 1024
};

void Com_Printf(const char *format, ...);

/* Source: CoDUOMP.exe 0x0042e970..0x0042ede5 (the Quake 3 FS_LoadZipFile;
 * LTCG inlines the unzip catalog walkers). Retail checks only for a missing
 * archive and trusts the central directory; see the stock tree for the
 * validated loader. The four LittleLong calls are coduo_lnxded's (0x080635ee..0x08063835, the files unit's
 * static 0x08065fc7) and Mac's (four lwbrx); the unit's LittleLong static is retail 0x0042c8a0. */
pack_t *FS_LoadZipFile(const char *zipfile, const char *basename)
{
    fileInPack_t *buildBuffer;
    pack_t *pack;
    unzFile uf;
    int err;
    unz_global_info gi;
    char filename_inzip[FS_PACK_NAME_SIZE];
    unz_file_info file_info;
    uLong i;
    int len;
    long hash;
    int fs_numHeaderLongs;
    int *fs_headerLongs;
    char *namePtr;
    int hashSize;

    fs_numHeaderLongs = 0;

    uf = unzOpen(zipfile);
    err = unzGetGlobalInfo(uf, &gi);

    if (err != UNZ_OK)
        return NULL;

    fs_packFiles += gi.number_entry;

    len = 0;
    unzGoToFirstFile(uf);
    for (i = 0; i < gi.number_entry; i++) {
        err = unzGetCurrentFileInfo(uf, &file_info, filename_inzip, sizeof(filename_inzip), NULL, 0, NULL, 0);
        if (err != UNZ_OK)
            break;
        len += strlen(filename_inzip) + 1;
        unzGoToNextFile(uf);
    }

    buildBuffer = Z_MallocInternal((gi.number_entry * sizeof(fileInPack_t)) + len);
    namePtr = ((char *)buildBuffer) + gi.number_entry * sizeof(fileInPack_t);
    fs_headerLongs = Z_MallocInternal(gi.number_entry * sizeof(int));

    /* get the hash table size from the number of files in the zip
     * because lots of custom pk3 files have less than 32 or 64 files */
    for (hashSize = 1; hashSize <= FS_MAX_FILEHASH_SIZE; hashSize <<= 1) {
        if (hashSize > gi.number_entry)
            break;
    }

    pack = Z_MallocInternal(sizeof(pack_t) + hashSize * sizeof(fileInPack_t *));
    pack->hashSize = hashSize;
    pack->hashTable = (fileInPack_t **)(((char *)pack) + sizeof(pack_t));
    for (hashSize = 0; hashSize < pack->hashSize; hashSize++)
        pack->hashTable[hashSize] = NULL;

    Q_strncpyz(pack->pakFilename, zipfile, sizeof(pack->pakFilename));
    Q_strncpyz(pack->pakBasename, basename, sizeof(pack->pakBasename));

    /* strip .pk3 if needed */
    if (strlen(pack->pakBasename) > 4 && !Q_stricmp(pack->pakBasename + strlen(pack->pakBasename) - 4, ".pk3"))
        pack->pakBasename[strlen(pack->pakBasename) - 4] = 0;

    pack->zipFile = uf;
    pack->numFiles = gi.number_entry;
    unzGoToFirstFile(uf);

    for (i = 0; i < gi.number_entry; i++) {
        int j;

        err = unzGetCurrentFileInfo(uf, &file_info, filename_inzip, sizeof(filename_inzip), NULL, 0, NULL, 0);
        if (err != UNZ_OK)
            break;
        if (file_info.uncompressed_size > 0)
            fs_headerLongs[fs_numHeaderLongs++] = LittleLong(file_info.crc);
        Q_strlwr(filename_inzip);
        hash = FS_HashFileName(filename_inzip, pack->hashSize);
        buildBuffer[i].name = namePtr;
        strcpy(buildBuffer[i].name, filename_inzip);
        for (j = strlen(namePtr) - 1; j >= 0; j--) {
            if (namePtr[j] == '/' || namePtr[j] == '\\')
                break;
        }
        buildBuffer[i].data.name = namePtr + j + 1;
        namePtr += strlen(filename_inzip) + 1;
        /* store the file position in the zip */
        unzGetCurrentFileInfoPosition(uf, (unsigned long *)&buildBuffer[i].zipPosition);
        buildBuffer[i].next = pack->hashTable[hash];
        pack->hashTable[hash] = &buildBuffer[i];
        unzGoToNextFile(uf);
    }

    pack->checksum = Com_BlockChecksum(fs_headerLongs, 4 * fs_numHeaderLongs);
    pack->pureChecksum = Com_BlockChecksumKey(fs_headerLongs, 4 * fs_numHeaderLongs, LittleLong(fs_checksumFeed));
    pack->checksum = LittleLong(pack->checksum);
    pack->pureChecksum = LittleLong(pack->pureChecksum);

    Z_FreeInternal(fs_headerLongs);

    pack->fileList = buildBuffer;
    return pack;
}
