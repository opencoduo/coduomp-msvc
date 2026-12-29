#include "filesystem.h"
#include "filesystem_services.h"

#include "qcommon/com_sprintf.h"
#include "qcommon/q_string.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    FS_LOOSE_FILE_HASH_GROWTH_LIMIT = 1024,
    FS_DATA_LOOKUP_PATH_SIZE = 1024
};

/* Source: CoDUOMP.exe 0x00430000..0x004302f8 and coduo_lnxded
 * 0x08064ba4..0x08064f6c. Name and logical four-argument signature: exact
 * same-module Mac symbol FS_AddNonPackFileDirectory_Internal. The maintained
 * common path uses bounded formatting; target services retain case recovery
 * and the distinct loading-keepalive boundaries. */
void FS_AddNonPackFileDirectory_Internal(
    const char *base, const char *game, const char *path,
    const char *extension)
{
    char gamePath[MAX_OSPATH];
    char osPath[MAX_OSPATH];

    int32_t index;
    int32_t fileCount;
    char **files;
    int32_t namesLength;
    fs_dir_file_list_t *fileList;
    fs_dir_file_t *entries;
    char *nameCursor;
    sprintf(gamePath, "%s/%s", game, path);
    FS_BuildOSPath(base, gamePath, "", osPath);
    osPath[strlen(osPath) - 1] = '\0';

    files = Sys_ListFiles(osPath, extension, NULL, &fileCount, qfalse);

    namesLength = 0;
    for (index = 0; index < fileCount; ++index)
        namesLength += (int32_t)strlen(files[index]) + 1;

    /* coduo_lnxded 0x08064c9f: the file index doubles as the hash size, and
     * hashSize is stored before hashTable (retail 0x004300fc ECX copy). */
    for (index = 1; index <= FS_LOOSE_FILE_HASH_GROWTH_LIMIT; index <<= 1) {
        if (index > fileCount)
            break;
    }

    fileList = Z_MallocInternal(sizeof(*fileList) + index * sizeof(fileList->hashTable[0]));
    fileList->hashSize = index;
    fileList->hashTable = (fs_dir_file_t **)(fileList + 1);
    for (index = 0; index < fileList->hashSize; ++index)
        fileList->hashTable[index] = NULL;

    Q_strncpyz(fileList->path, path, sizeof(fileList->path));
    fileList->next = fs_dirFileLists;
    fs_dirFileLists = fileList;
    fileList->numFiles = fileCount;

    entries =
        Z_MallocInternal((size_t)fileCount * sizeof(*entries) +
                         (size_t)namesLength);
    nameCursor = (char *)(entries + fileCount);

    /* Retail indexes entries[index] without an element pointer, biasing its
     * induction pointer to the payload word (0x004301a0, 0x00430237). */
    for (index = 0; index < fileCount; ++index) {
        char *const name = Q_strlwr(files[index]);
        const uint32_t hash =
            FS_HashFileName(name, fileList->hashSize);

        entries[index].data.name = nameCursor;
        strcpy(nameCursor, name);
        nameCursor += strlen(name) + 1u;

        entries[index].next = fileList->hashTable[hash];
        entries[index].data.data.generic = NULL;
        entries[index].data.freeData = NULL;
        fileList->hashTable[hash] = &entries[index];
    }
    fileList->fileList = entries;

    Sys_FreeFileList(files);
    /* Mac calls the loading keepalive here; LTCG inlines the Windows body (retail 0x004302dc). */
    Sys_LoadingKeepAlive();
}

/* Source: CoDUOMP.exe 0x00430300..0x00430332 and coduo_lnxded
 * 0x08064f6d..0x08064fc4. Name and signature: exact same-module Mac symbol
 * FS_AddNonPackFileDirectory. Every active host directory contributes one
 * loose-file index for the requested relative path and extension. */
void FS_AddNonPackFileDirectory(const char *path, const char *extension)
{
    searchpath_t *searchpath;
    for (searchpath = fs_searchpaths;
         searchpath != NULL; searchpath = searchpath->next) {
        if (searchpath->pack == NULL) {
            directory_t *const directory = searchpath->dir;
            FS_AddNonPackFileDirectory_Internal(
                directory->path, directory->gamedir, path, extension);
        }
    }
}

/* Source: CoDUOMP.exe 0x00430340..0x004304b8 and coduo_lnxded
 * 0x08064fc5..0x08065180. Name and three-argument signature: exact
 * same-module Mac symbol FS_GetDataForFile. Pack hits return the common data
 * record beginning at basename, while loose hits already begin with the
 * equivalent name/payload/callback fields. */
fileData_t *FS_GetDataForFile(const char *base, const char *path,
                              const char *extension)
{
    char lookupPath[FS_DATA_LOOKUP_PATH_SIZE];

    searchpath_t *searchpath;
    fs_dir_file_list_t *list;

    sprintf(lookupPath, "%s/%s%s", base, path, extension);

    for (searchpath = fs_lookupSearchpaths;
         searchpath != NULL; searchpath = searchpath->next) {
        fileInPack_t *file;
        uint32_t hash;
        if (FS_UseSearchPath(searchpath) == qfalse)
            continue;

        if (!searchpath->pack)
            continue;

        hash = FS_HashFileName(lookupPath, searchpath->pack->hashSize);
        for (file = searchpath->pack->hashTable[hash]; file != NULL; file = file->next) {
            if (FS_FilenameCompare(file->name, lookupPath) == 0)
                return &file->data;
        }
    }

    sprintf(lookupPath, "%s%s", path, extension);
    for (list = fs_lookupDirFileLists;
         list != NULL; list = list->next) {
        uint32_t hash;
        fs_dir_file_t *file;
        if (coduo_crt_stricmp(list->path, base) != 0)
            continue;

        hash =
            FS_HashFileName(lookupPath, list->hashSize);
        for (file = list->hashTable[hash];
             file != NULL; file = file->next) {
            if (FS_FilenameCompare(file->data.name, lookupPath) == 0)
                return &file->data;
        }
    }

    return NULL;
}
