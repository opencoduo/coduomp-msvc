#ifndef FILESYSTEM_LIST_C_DECLS
#define FILESYSTEM_LIST_C_DECLS
#include "filesystem.h"
#include "filesystem_path_security.h"
#include "filesystem_services.h"

#include "qcommon/q_string.h"

#include <stdint.h>
#include <string.h>

enum {
    FS_UNIQUE_STRING_LIST_STACK_CAPACITY = 4096,
    FS_MOD_DESCRIPTION_SIZE = FS_PACK_NAME_SIZE,
    FS_MOD_DESCRIPTION_READ_LIMIT = 48
};

#define FS_MOD_DESCRIPTION_FILE "description.txt"
#define FS_PK3_EXTENSION ".pk3"
#define FS_MAIN_GAME_DIR "main"
#define FS_MAIN_GAME_DESCRIPTION "CoD:United Offensive Multiplayer"
#endif /* FILESYSTEM_LIST_C_DECLS */

#if !defined(FILESYSTEM_LIST_C_PIECE) || FILESYSTEM_LIST_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042eeb0..0x0042f310; coduo_lnxded
 * 0x08063988..0x08063efb. Name and signature: exact same-module Mac symbol
 * FS_ListFilteredFiles. The original declarations are a 4096-pointer result
 * scratch list plus MAX_QPATH and MAX_OSPATH character arrays. */
char **FS_ListFilteredFiles(const char *path, const char *extension,
                            const char *filter, int32_t *fileCount)
{
    qboolean listFolders;
    searchpath_t *search;
    int32_t pathLength;
    int32_t extensionLength;
    char *list[FS_UNIQUE_STRING_LIST_STACK_CAPACITY];
    int32_t i;
    int32_t count;
    char directory[MAX_OSPATH];
    int32_t pathDepth;
    char **result;
    pack_t *pack;
    fileInPack_t *buildBuffer;

    FS_CheckFileSystemStarted();

    if (path == NULL) {
        *fileCount = 0;
        return NULL;
    }
    if (extension == NULL)
        extension = "";
    if (path[0] == '/' || path[0] == '\\')
        ++path;

    listFolders =
        Q_stricmp(extension, "/") == 0 ? qtrue : qfalse;
    pathLength = (int32_t)strlen(path);
    if (pathLength != 0 &&
        (path[pathLength - 1] == '\\' ||
         path[pathLength - 1] == '/')) {
        --pathLength;
    }
    extensionLength = (int32_t)strlen(extension);

    count = 0;

    FS_ReturnPath(path, directory, &pathDepth);
    if (path[0] != '\0')
        ++pathDepth;

    for (search = fs_searchpaths;
         search != NULL; search = search->next) {
        char osPath[MAX_OSPATH];
        int32_t hostFileCount;
        char **hostFiles;
        char *name;
        if (FS_UseSearchPath(search) == qfalse)
            continue;

        pack = search->pack;
        if (pack != NULL) {
            if (search->localized == qfalse &&
                FS_PakIsPure(pack) == qfalse) {
                continue;
            }

            buildBuffer = pack->fileList;
            for (i = 0; i < pack->numFiles; ++i) {
                int32_t filenameDepth;
                int32_t filenameBaseLength;
                int32_t packNameLength;
                int32_t temp;
                const char *const packName = buildBuffer[i].name;

                if (filter != NULL) {
                    if (Com_FilterPath(filter, packName, qfalse) != qfalse)
                        count = FS_AddFileToList(packName, list, count);
                    continue;
                }

                filenameBaseLength =
                    FS_ReturnPath(packName, directory, &filenameDepth);
                if (filenameDepth != pathDepth ||
                    pathLength > filenameBaseLength ||
                    (pathLength > 0 && packName[pathLength] != '/') ||
                    Q_stricmpn(packName, path, pathLength) != 0) {
                    continue;
                }

                packNameLength = (int32_t)strlen(packName);
                if (packNameLength < extensionLength ||
                    Q_stricmp(packName + packNameLength - extensionLength,
                              extension) != 0) {
                    continue;
                }

                /* unique the match; temp includes the '/' (Quake III form,
                 * 0x0042f0fa) */
                temp = pathLength;
                if (pathLength)
                    temp++;
                if (listFolders) {
                    char strippedName[MAX_QPATH];

                    strcpy(strippedName, packName + temp);
                    strippedName[strlen(strippedName) - 1] = '\0';
                    count = FS_AddFileToList(strippedName, list, count);
                } else {
                    count = FS_AddFileToList(packName + temp, list, count);
                }
            }
        } else if (search->dir) {
            /* scan for files in the filesystem; retail reloads search->dir
             * for the path build (0x0042f1d7) */
            if ((fs_restrict->integer != 0 || fs_numServerPaks != 0) &&
                Q_stricmp(extension, "svg") != 0) {
                continue;
            }

            FS_BuildOSPath(search->dir->path, search->dir->gamedir,
                           path, osPath);

            hostFiles = Sys_ListFiles(
                osPath, extension, filter, &hostFileCount, listFolders);
            for (i = 0; i < hostFileCount; ++i) {
                /* unique the match */
                name = hostFiles[i];
                count = FS_AddFileToList(name, list, count);
            }
            Sys_FreeFileList(hostFiles);
        }
    }

    *fileCount = count;
    if (count == 0)
        return NULL;

    result = Z_MallocInternal(
        ((size_t)count + 1u) * sizeof(*result));
    /* Retail 0x0042f2df copies with an element loop (one rep movsd) and
     * terminates at the final index. */
    for (i = 0; i < count; ++i)
        result[i] = list[i];
    result[i] = NULL;
    return result;
}

/* Source: CoDUOMP.exe 0x0042f320..0x0042f339; coduo_lnxded
 * 0x08063efc..0x08063f24. Name: exact same-module Mac symbol FS_ListFiles. */
char **FS_ListFiles(const char *path, const char *extension,
                    int32_t *fileCount)
{
    return FS_ListFilteredFiles(path, extension, NULL, fileCount);
}

/* Source: CoDUOMP.exe 0x0042f340..0x0042f370; coduo_lnxded
 * 0x08063f25..0x08063f7f. Name: exact same-module Mac symbol
 * FS_FreeFileList. */
void FS_FreeFileList(char **files)
{
    int32_t index;

    FS_CheckFileSystemStarted();

    if (files == NULL)
        return;
    for (index = 0; files[index] != NULL; ++index)
        Z_FreeInternal(files[index]);
    Z_FreeInternal(files);
}

/* Source: CoDUOMP.exe 0x0042f380..0x0042f469; coduo_lnxded
 * 0x08063f80..0x0806407c. Name and signature: exact same-module Mac symbol
 * FS_GetFileList. */
int32_t FS_GetFileList(const char *path, const char *extension, char *listbuf, int32_t bufsize)
{
    int nFiles, i, nTotal, nLen;
    char **pFiles = NULL;

    *listbuf = 0;
    nFiles = 0;
    nTotal = 0;

    if (Q_stricmp(path, "$modlist") == 0)
        return FS_GetModList(listbuf, bufsize);

    pFiles = FS_ListFiles(path, extension, &nFiles);

    for (i = 0; i < nFiles; i++) {
        nLen = strlen(pFiles[i]) + 1;
        if (nTotal + nLen + 1 < bufsize) {
            strcpy(listbuf, pFiles[i]);
            listbuf += nLen;
            nTotal += nLen;
        } else {
            nFiles = i;
            break;
        }
    }

    FS_FreeFileList(pFiles);

    return nFiles;
}
#endif

#if !defined(FILESYSTEM_LIST_C_PIECE) || FILESYSTEM_LIST_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0043fb80..0x0043fb9b. The Mac traceback table has no
 * distinct symbol; this is the retained helper for the common concatenation
 * body below. */
static int Sys_CountFileListEntries(char **list)
{
    int i = 0;

    if (list) {
        while (*list) {
            list++;
            i++;
        }
    }
    return i;
}

/* Source: CoDUOMP.exe 0x0043fba0..0x0043fcb0; coduo_lnxded
 * 0x08075335..0x08075463. Name and ownership contract: exact same-module Mac
 * symbol Sys_ConcatenateFileLists. Input arrays surrender only their pointer
 * storage; their strings transfer into the result. */
char **Sys_ConcatenateFileLists(char **list0, char **list1, char **list2)
{
    int totalLength = 0;
    char **cat = NULL, **dst, **src;

    totalLength += Sys_CountFileListEntries(list0);
    totalLength += Sys_CountFileListEntries(list1);
    totalLength += Sys_CountFileListEntries(list2);

    /* Create new list. */
    dst = cat = Z_MallocInternal((totalLength + 1) * sizeof(char *));

    /* Copy over lists. */
    if (list0) {
        for (src = list0; *src; src++, dst++)
            *dst = *src;
    }
    if (list1) {
        for (src = list1; *src; src++, dst++)
            *dst = *src;
    }
    if (list2) {
        for (src = list2; *src; src++, dst++)
            *dst = *src;
    }

    // Terminate the list
    *dst = NULL;

    // Free our old lists.
    // NOTE: not freeing their content, it's been merged in dst and still being used
    if (list0)
        Z_FreeInternal(list0);
    if (list1)
        Z_FreeInternal(list1);
    if (list2)
        Z_FreeInternal(list2);

    return cat;
}

/* Source: CoDUOMP.exe 0x0043fcc0..0x00440171; coduo_lnxded
 * 0x08075464..0x0807596a. Name and signature: exact same-module Mac symbol
 * FS_GetModList. */
int32_t FS_GetModList(char *listbuf, int32_t bufsize)
{
    int nMods, i, j, nTotal, nLen, nPaks, nPotential, nDescLen;
    char **pFiles = NULL;
    char **pPaks = NULL;
    char *name;
    char descPath[MAX_OSPATH];
    char osPath[MAX_OSPATH];
    int32_t descHandle;

    int dummy;
    char **pFiles0 = NULL;
    char **pFiles1 = NULL;
    char **pFiles2 = NULL;
    qboolean bDrop = qfalse;

    *listbuf = 0;
    nMods = nPotential = nTotal = 0;

    pFiles0 = Sys_ListFiles(fs_homepath->string, NULL, NULL, &dummy, qtrue);
    pFiles1 = Sys_ListFiles(fs_basepath->string, NULL, NULL, &dummy, qtrue);
    if (fs_cdpath->string && strlen(fs_cdpath->string))
        pFiles2 = Sys_ListFiles(fs_cdpath->string, NULL, NULL, &dummy, qtrue);
    // we searched for mods in the three paths
    // it is likely that we have duplicate names now, which we will cleanup below
    pFiles = Sys_ConcatenateFileLists(pFiles0, pFiles1, pFiles2);
    nPotential = Sys_CountFileListEntries(pFiles);

    for (i = 0; i < nPotential; i++) {
        name = pFiles[i];
        // ignore duplicate mod directories
        if (i != 0) {
            bDrop = qfalse;
            for (j = 0; j < i; j++) {
                if (Q_stricmp(pFiles[j], name) == 0) {
                    // this one can be dropped
                    bDrop = qtrue;
                    break;
                }
            }
        }
        if (bDrop)
            continue;
        // we drop "." and ".."
        if (Q_stricmpn(name, ".", 1)) {
            // now we need to find some .pk3 files to validate the mod
            // we didn't keep the information when we merged the directory names, as to what OS Path it was found under
            //   so it could be in base path, cd path or home path
            //   we will try each three of them here (yes, it's a bit messy)
            FS_BuildOSPath(fs_basepath->string, name, "", osPath);
            nPaks = 0;
            pPaks = Sys_ListFiles(osPath, FS_PK3_EXTENSION, NULL, &nPaks, qfalse);
            Sys_FreeFileList(pPaks); // we only use Sys_ListFiles to check wether .pk3 files are present

            /* Try on cd path */
            if (nPaks <= 0) {
                FS_BuildOSPath(fs_cdpath->string, name, "", osPath);
                nPaks = 0;
                pPaks = Sys_ListFiles(osPath, FS_PK3_EXTENSION, NULL, &nPaks, qfalse);
                Sys_FreeFileList(pPaks);
            }

            /* try on home path */
            if (nPaks <= 0) {
                FS_BuildOSPath(fs_homepath->string, name, "", osPath);
                nPaks = 0;
                pPaks = Sys_ListFiles(osPath, FS_PK3_EXTENSION, NULL, &nPaks, qfalse);
                Sys_FreeFileList(pPaks);
            }

            if (nPaks > 0) {
                nLen = strlen(name) + 1;
                // nLen is the length of the mod path
                // we need to see if there is a description available
                descPath[0] = '\0';
                strcpy(descPath, name);
                strcat(descPath, "/" FS_MOD_DESCRIPTION_FILE);
                nDescLen = FS_SV_FOpenFileRead(descPath, &descHandle);
                if (nDescLen > 0 && descHandle) {
                    FILE *file;
                    file = FS_FileForHandle(descHandle);
                    Com_Memset(descPath, 0, sizeof(descPath));
                    nDescLen = fread(descPath, 1, FS_MOD_DESCRIPTION_READ_LIMIT, file);
                    if (nDescLen >= 0)
                        descPath[nDescLen] = '\0';
                    FS_FCloseFile(descHandle);
                } else if (!Q_stricmp(name, FS_MAIN_GAME_DIR)) {
                    strcpy(descPath, FS_MAIN_GAME_DESCRIPTION);
                } else {
                    strcpy(descPath, name);
                }
                nDescLen = strlen(descPath) + 1;

                if (nTotal + nLen + 1 + nDescLen + 1 < bufsize) {
                    strcpy(listbuf, name);
                    listbuf += nLen;
                    strcpy(listbuf, descPath);
                    listbuf += nDescLen;
                    nTotal += nLen + nDescLen;
                    nMods++;
                } else {
                    break;
                }
            }
        }
    }
    Sys_FreeFileList(pFiles);

    return nMods;
}
#endif
