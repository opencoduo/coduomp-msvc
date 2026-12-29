#include "filesystem.h"
#include "filesystem_path_security.h"
#include "filesystem_services.h"
#include "filesystem_unzip_state.h"
#include "qcommon/q_memory.h"

#include "reference_client_crt.h"
#include "qcommon/q_path.h"
#include "qcommon/q_string.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Com_Error(errorParm_t code, const char *format, ...);
void Com_Printf(const char *format, ...);

/*
 * Common read-open algorithm (retail loads __security_cookie: /GS unit):
 *
 *   CoDUOMP.exe   0x0042d760..0x0042def3
 *   coduo_lnxded  0x08061a74..0x0806252f
 *
 * Quake III's FS_FOpenFileRead with CoD's localized search paths, pure-pack
 * rejection, quiet flag and module reference bytes.  Retail (file in ECX)
 * has no path-safety or length validation: the reference-extension tests
 * read before short names (filename + l - 7), the stripped leading slashes
 * are the only normalization, and a found pack entry returns the archive's
 * uncompressed size unchecked.
 */
int FS_FOpenFileRead_Internal(const char *filename, int *file, qboolean uniqueFILE, qboolean quiet)
{
    searchpath_t *search;
    char netpath[MAX_OSPATH];
    pack_t *pak;
    fileInPack_t *pakFile;
    directory_t *dir;
    long hash;
    unz_s *zfi;
    FILE *temp;
    int l;
    pack_t *impurePak;
    const char *ext;

    FS_CheckFileSystemStarted();

    hash = 0;

    if (file == NULL) {
        // just wants to see if file is there
        for (search = fs_searchpaths; search; search = search->next) {
            if (!FS_UseSearchPath(search))
                continue;
            if (search->pack) {
                hash = FS_HashFileName(filename, search->pack->hashSize);
            }
            // is the element a pak file?
            if (search->pack && search->pack->hashTable[hash]) {
                // look through all the pak file elements
                pak = search->pack;
                pakFile = pak->hashTable[hash];
                do {
                    // case and separator insensitive comparisons
                    if (!FS_FilenameCompare(pakFile->name, filename)) {
                        // found it!
                        return qtrue;
                    }
                    pakFile = pakFile->next;
                } while (pakFile != NULL);
            } else if (search->dir) {
                dir = search->dir;

                FS_BuildOSPath_Internal(dir->path, dir->gamedir, filename, netpath, quiet);
                temp = fopen(netpath, "rb");
                if (!temp) {
                    continue;
                }
                fclose(temp);
                return qtrue;
            }
        }
        return qfalse;
    }

    // qpaths are not supposed to have a leading slash
    while (filename[0] == '/' || filename[0] == '\\')
        filename++;

    // make absolutely sure that it can't back up the path.
    // The searchpaths do guarantee that something will always
    // be prepended, so we don't need to worry about "c:" or "//limbo"
    if (strstr(filename, "..") || strstr(filename, "::")) {
        *file = 0;
        return -1;
    }

    //
    // search through the path, one element at a time
    //

    *file = FS_HandleForFile(quiet);
    fs_handleFiles[*file].uniqueObject = uniqueFILE;

    impurePak = NULL;
    for (search = fs_searchpaths; search; search = search->next) {
        if (!FS_UseSearchPath(search))
            continue;
        pak = search->pack;
        if (pak) {
            hash = FS_HashFileName(filename, pak->hashSize);
        }
        if (strstr(filename, ".bsp")) {
            if (pak && pak->hashTable[hash]) {
                Q_strncpyz(fs_levelgamedir, pak->pakGamename, sizeof(fs_levelgamedir));
            } else if (search->dir) {
                Q_strncpyz(fs_levelgamedir, search->dir->gamedir, sizeof(fs_levelgamedir));
            }
        }
        // is the element a pak file?
        if (pak && pak->hashTable[hash]) {
            // look through all the pak file elements
            pakFile = pak->hashTable[hash];
            do {
                // case and separator insensitive comparisons
                if (!FS_FilenameCompare(pakFile->name, filename)) {
                    // found it!
                    if (!search->localized && !FS_PakIsPure(pak)) {
                        impurePak = pak;
                        break;
                    }

                    // mark the pak as having been referenced and mark specifics on cgame and ui
                    // shaders, txt, arena files  by themselves do not count as a reference as
                    // these are loaded from all pk3s
                    // from every pk3 file..
                    l = strlen(filename);
                    if (!pak->generalReference) {
                        if (Q_stricmp(filename + l - 7, ".shader") != 0 &&
                            Q_stricmp(filename + l - 4, ".txt") != 0 &&
                            Q_stricmp(filename + l - 4, ".cfg") != 0 &&
                            Q_stricmp(filename + l - 7, ".config") != 0 &&
                            strstr(filename, "levelshots") == NULL &&
                            Q_stricmp(filename + l - 4, ".bot") != 0 &&
                            Q_stricmp(filename + l - 6, ".arena") != 0 &&
                            Q_stricmp(filename + l - 5, ".menu") != 0 &&
                            strstr(filename, "soundaliases") == NULL) {
                            pak->generalReference = qtrue;
                        }
                    }

                    // game, cgame and ui modules
                    if (!pak->gameModuleReference && FS_ShiftedStrStr(filename, "{usmgskesve~><4jrr", -6)) {
                        pak->gameModuleReference = qtrue;
                    }
                    if (!pak->cgameModuleReference && FS_ShiftedStrStr(filename, "wqaeicogaoraz:80fnn", -2)) {
                        pak->cgameModuleReference = qtrue;
                    }
                    if (!pak->uiModuleReference && FS_ShiftedStrStr(filename, "ztdzndrud}=;3iqq", -5)) {
                        pak->uiModuleReference = qtrue;
                    }

                    if (uniqueFILE) {
                        // open a new file on the pakfile
                        fs_handleFiles[*file].ioObject = unzReOpen(pak->pakFilename, pak->zipFile);
                        if (fs_handleFiles[*file].ioObject == NULL) {
                            if (quiet) {
                                FS_FCloseFile(*file);
                                *file = 0;
                                return -1;
                            }
                            Com_Error(ERR_FATAL, "\x15" "Couldn't reopen %s", pak->pakFilename);
                        }
                    } else {
                        fs_handleFiles[*file].ioObject = pak->zipFile;
                    }
                    Q_strncpyz(fs_handleFiles[*file].name, filename, sizeof(fs_handleFiles[*file].name));
                    fs_handleFiles[*file].zipArchive = pak;
                    zfi = (unz_s *)fs_handleFiles[*file].ioObject;
                    // in case the file was new
                    temp = zfi->file;
                    // set the file position in the zip file (also sets the current file info)
                    unzSetCurrentFileInfoPosition(pak->zipFile, pakFile->zipPosition);
                    // copy the file info into the unzip structure
                    if (zfi != pak->zipFile) {
                        Com_Memcpy(zfi, pak->zipFile, sizeof(unz_s));
                    }
                    // we copy this back into the structure
                    zfi->file = temp;
                    // open the file in the zip
                    unzOpenCurrentFile(fs_handleFiles[*file].ioObject);
                    fs_handleFiles[*file].zipRewindOffset = pakFile->zipPosition;

                    if (fs_debug->integer && !quiet) {
                        Com_Printf("FS_FOpenFileRead: %s (found in '%s')\n", filename, pak->pakFilename);
                    }
                    return zfi->cur_file_info.uncompressed_size;
                }
                pakFile = pakFile->next;
            } while (pakFile != NULL);
        } else if (search->dir) {
            // check a file in the directory tree

            // if we are running restricted, or if the filesystem is configured for pure (fs_numServerPaks)
            // the only files we will allow to come from the directory are .cfg files
            ext = FS_GetExtensionSubString(filename);
            if ((fs_restrict->integer || fs_numServerPaks) && !search->localized && !FS_PureIgnoresExtension(ext)) {
                continue;
            }

            dir = search->dir;

            FS_BuildOSPath_Internal(dir->path, dir->gamedir, filename, netpath, quiet);
            fs_handleFiles[*file].ioObject = fopen(netpath, "rb");
            if (!fs_handleFiles[*file].ioObject) {
                continue;
            }

            if (!search->localized && !FS_PureIgnoresExtension(ext)) {
                // this is the only file that comes from outside the pak, so the checksum is a fake one
                fs_fakeChkSum = rand() + 1;
            }

            Q_strncpyz(fs_handleFiles[*file].name, filename, sizeof(fs_handleFiles[*file].name));
            fs_handleFiles[*file].zipArchive = NULL;
            if (fs_debug->integer && !quiet) {
                Com_Printf("FS_FOpenFileRead: %s (found in '%s/%s')\n", filename, dir->path, dir->gamedir);
            }

            // if we are getting it from the cdpath, optionally copy it
            //  to the basepath
            if (fs_copyfiles->integer && !Q_stricmp(dir->path, fs_cdpath->string)) {
                char copypath[MAX_OSPATH];

                FS_BuildOSPath_Internal(fs_basepath->string, dir->gamedir, filename, copypath, quiet);
                FS_CopyFile(netpath, copypath);
            }

            return FS_filelength(*file);
        }
    }

    if (fs_debug->integer && !quiet) {
        Com_Printf("Can't find %s\n", filename);
    }
    *file = 0;
    if (impurePak) {
        Com_Error(ERR_DROP, va("EXE_UNPURECLIENTDETECTED\x15\n%s", impurePak->pakFilename));
    }
    return -1;
}
