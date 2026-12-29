#ifndef FILESYSTEM_CATALOG_CORE_C_DECLS
#define FILESYSTEM_CATALOG_CORE_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"

#include "qcommon/q_string.h"

#include <stdint.h>
#include <string.h>

enum {
    FS_UNIQUE_STRING_LIST_LIMIT = 4095
};
#endif /* FILESYSTEM_CATALOG_CORE_C_DECLS */

#if !defined(FILESYSTEM_CATALOG_CORE_C_PIECE) || FILESYSTEM_CATALOG_CORE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042c8b0..0x0042c8bd.
 * Name: exact same-module Mac symbol FS_Initialized. */
qboolean FS_Initialized(void)
{
    return fs_searchpaths != NULL ? qtrue : qfalse;
}

/* Source: CoDUOMP.exe 0x0042c8c0, retained uncalled one-instruction body.
 * Name: same-module Mac symbol FS_CheckFileSystemStarted (empty there too). */
void FS_CheckFileSystemStarted(void)
{
}
#endif

#if !defined(FILESYSTEM_CATALOG_CORE_C_PIECE) || FILESYSTEM_CATALOG_CORE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0042c920..0x0042c950.
 * Name and search-path policy: exact same-module Mac symbol FS_UseSearchPath.
 * Localized paths require enabled localized assets and the active language
 * on every host. */
qboolean FS_UseSearchPath(const searchpath_t *searchpath)
{
    if (searchpath->localized && fs_skipLocalized->integer)
        return qfalse;
    if (searchpath->localized && searchpath->language != cl_language->integer)
        return qfalse;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0042c960..0x0042c98a.
 * Name and signature: exact same-module Mac symbol FS_LanguageHasAssets. */
qboolean FS_LanguageHasAssets(int32_t language)
{
    const searchpath_t *searchpath;
    for (searchpath = fs_searchpaths;
         searchpath != NULL; searchpath = searchpath->next) {
        if (searchpath->localized && searchpath->language == language) {
            return qtrue;
        }
    }
    return qfalse;
}
#endif

#if !defined(FILESYSTEM_CATALOG_CORE_C_PIECE) || FILESYSTEM_CATALOG_CORE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0042edf0..0x0042ee4a.
 * Name and signature: exact same-module Mac symbol FS_ReturnPath. */
int32_t FS_ReturnPath(const char *zname, char *zpath, int32_t *depth)
{
    int len, at, newdep;

    newdep = 0;
    zpath[0] = 0;
    len = 0;
    at = 0;

    while (zname[at] != 0) {
        if (zname[at] == '/' || zname[at] == '\\') {
            len = at;
            newdep++;
        }
        at++;
    }
    strcpy(zpath, zname);
    zpath[len] = 0;
    if (len + 1 == at)
        newdep--;
    *depth = newdep;

    return len;
}

/* Source: CoDUOMP.exe 0x0042ee50..0x0042eea6.
 * Name and signature: exact same-module Mac symbol FS_AddFileToList. */
int32_t FS_AddFileToList(const char *text, char **list, int32_t count)
{
    int32_t index;
    if (count == FS_UNIQUE_STRING_LIST_LIMIT)
        return count;

    for (index = 0; index < count; ++index) {
        if (Q_stricmp(text, list[index]) == 0)
            return count;
    }

    list[count] = CopyStringInternal(text);
    return count + 1;
}
#endif

#if !defined(FILESYSTEM_CATALOG_CORE_C_PIECE) || FILESYSTEM_CATALOG_CORE_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0042f930..0x0042f966.
 * Name and insertion contract: exact same-module Mac symbol FS_AddSearchPath. */
void FS_AddSearchPath(searchpath_t *searchpath)
{
    searchpath_t *insertAfter;
    if (searchpath->localized == qfalse || fs_searchpaths == NULL) {
        searchpath->next = fs_searchpaths;
        fs_searchpaths = searchpath;
        return;
    }

    insertAfter = fs_searchpaths;
    while (insertAfter->next != NULL &&
           insertAfter->next->localized == qfalse) {
        insertAfter = insertAfter->next;
    }
    searchpath->next = insertAfter->next;
    insertAfter->next = searchpath;
}
#endif

#if !defined(FILESYSTEM_CATALOG_CORE_C_PIECE) || FILESYSTEM_CATALOG_CORE_C_PIECE == 5
/* Source: CoDUOMP.exe 0x004304c0..0x004305a2.
 * Name and half-open range contract: exact same-module Mac symbol
 * FS_ClearDataForFiles. */
void FS_ClearDataForFiles(const void *rangeStart, const void *rangeEnd)
{
    searchpath_t *search;
    fs_dir_file_list_t *list;
    int32_t hash;
    fileInPack_t *packFile;
    fs_dir_file_t *dirFile;

    for (search = fs_lookupSearchpaths; search; search = search->next) {
        if (!search->pack)
            continue;
        for (hash = 0; hash < search->pack->hashSize; hash++) {
            for (packFile = search->pack->hashTable[hash]; packFile; packFile = packFile->next) {
                if (packFile->data.data.generic >= rangeStart && packFile->data.data.generic < rangeEnd) {
                    if (packFile->data.freeData) {
                        packFile->data.freeData(&packFile->data);
                        packFile->data.freeData = NULL;
                    }
                    packFile->data.data.generic = NULL;
                }
            }
        }
    }

    for (list = fs_lookupDirFileLists; list; list = list->next) {
        for (hash = 0; hash < list->hashSize; hash++) {
            for (dirFile = list->hashTable[hash]; dirFile; dirFile = dirFile->next) {
                if (dirFile->data.data.generic >= rangeStart && dirFile->data.data.generic < rangeEnd) {
                    if (dirFile->data.freeData) {
                        dirFile->data.freeData(&dirFile->data);
                        dirFile->data.freeData = NULL;
                    }
                    dirFile->data.data.generic = NULL;
                }
            }
        }
    }
}
#endif

#if !defined(FILESYSTEM_CATALOG_CORE_C_PIECE) || FILESYSTEM_CATALOG_CORE_C_PIECE == 6
/* Source: CoDUOMP.exe 0x00430630..0x00430663.
 * Name and ownership: exact same-module Mac symbol FS_ShutdownFileLists. */
void FS_ShutdownFileLists(fs_dir_file_list_t *list)
{
    while (list != NULL) {
        fs_dir_file_list_t *const next = list->next;
        Z_FreeInternal(list->fileList);
        Z_FreeInternal(list);
        list = next;
    }
}

/* Source: CoDUOMP.exe 0x00430670..0x004306aa.
 * Name: exact same-module Mac symbol FS_RefreshLookupCache. */
void FS_RefreshLookupCache(void)
{
    if (fs_lookupSearchpaths != fs_searchpaths) {
        FS_ShutdownSearchPaths(fs_lookupSearchpaths);
        fs_lookupSearchpaths = fs_searchpaths;
    }
    if (fs_lookupDirFileLists != fs_dirFileLists) {
        FS_ShutdownFileLists(fs_lookupDirFileLists);
        fs_lookupDirFileLists = fs_dirFileLists;
    }
}

/* Source: CoDUOMP.exe 0x004306b0..0x004306ed.
 * Name and ownership: exact same-module Mac symbol FS_ShutdownServerPakNames. */
void FS_ShutdownServerPakNames(void)
{
    int32_t index;
    for (index = 0; index < fs_numServerPaks; ++index) {
        if (fs_serverPakNames[index] != NULL)
            Z_FreeInternal(fs_serverPakNames[index]);
        fs_serverPakNames[index] = NULL;
    }
    fs_numServerPaks = 0;
}

/* Source: CoDUOMP.exe 0x004306f0..0x0043072d.
 * Name and ownership: exact same-module Mac symbol
 * FS_ShutdownServerReferencedPaks. */
void FS_ShutdownServerReferencedPaks(void)
{
    int32_t index;
    for (index = 0;
         index < fs_numServerReferencedPaks; ++index) {
        if (fs_serverReferencedPakNames[index] != NULL)
            Z_FreeInternal(fs_serverReferencedPakNames[index]);
        fs_serverReferencedPakNames[index] = NULL;
    }
    fs_numServerReferencedPaks = 0;
}
#endif
