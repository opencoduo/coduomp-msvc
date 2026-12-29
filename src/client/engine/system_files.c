#include "compat/coduo_posix.h"
#include "q_shared.h"
#include "platform/crt_boundary.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>


#include <io.h>
#include <direct.h>

enum {
    SYS_LISTFILES_MAX_COUNT = 4095,
    SYS_LISTFILES_STACK_CAPACITY = SYS_LISTFILES_MAX_COUNT + 1
};

/* NOT_FROM_ORIGINAL_SOURCE: native writable-data path used on modern Unix
 * targets. The retail Windows executable has no per-user filesystem root. */

/* Source: CoDUOMP.exe 0x004688f0..0x004688f7.
 * Name and signature: exact same-module Mac symbol Sys_Mkdir. */
void Sys_Mkdir(const char *path)
{
    _mkdir(path);
}

/* Source: CoDUOMP.exe 0x00468900..0x0046891e.
 * Name and signature: exact same-module Mac symbol Sys_Cwd. The final byte is
 * cleared unconditionally, matching the original bounded CRT call. */
const char *Sys_Cwd(void)
{
    /* Quake 3 Sys_Cwd's static: win_files region 1 at 0x009cd948..0x009cda47. The two default-path
     * accessors whose bodies inline Sys_Cwd use this same buffer. */
    static char cwd[MAX_OSPATH];

    _getcwd(cwd, sizeof(cwd) - 1);
    cwd[sizeof(cwd) - 1u] = '\0';
    return cwd;
}

/* Source: CoDUOMP.exe 0x00468920..0x00468925.
 * Name: exact same-module Mac symbol Sys_DefaultCDPath. */
const char *Sys_DefaultCDPath(void)
{
    return "";
}

/* Source: CoDUOMP.exe 0x00468930..0x0046894e.
 * Name and role: established engine platform API. The Windows compiler inlined
 * Sys_Cwd, producing the same shared-buffer body at both addresses. */
const char *Sys_DefaultBasePath(void)
{
    return Sys_Cwd();
}

/* Source: CoDUOMP.exe 0x00468950..0x00468952.
 * Name: exact same-module Mac symbol Sys_DefaultHomePath. The recovered
 * Windows behavior remains NULL. Modern native Unix targets replace that
 * unsafe installation-directory fallback with the platform's per-user
 * application-data directory. */
const char *Sys_DefaultHomePath(void)
{
    return NULL;
}

/* Source: CoDUOMP.exe 0x00468960..0x0046897e.
 * Name: exact same-module Mac symbol Sys_DefaultInstallPath. The Windows
 * compiler inlined Sys_Cwd here as well. */
const char *Sys_DefaultInstallPath(void)
{
    return Sys_Cwd();
}

/* Source: CoDUOMP.exe 0x00468980..0x00468b36.
 * Name: exact same-module Mac symbol
 * Sys_ListFilteredFiles(char const *, char *, char *, char **, int *).
 * Unlike Quake 3 and the Linux server, the Windows body does not recurse:
 * its only calls are Com_sprintf, _findfirst/_findnext/_findclose,
 * Q_stricmpn, Com_FilterPath and CopyString (0x00468a20..0x00468b11).
 * Subdirectories other than ".", ".." and "CVS" are filtered and listed
 * like files. */
void Sys_ListFilteredFiles(const char *basedir, const char *subdirs,
                           const char *filter, char **list,
                           int32_t *numfiles)
{
    char search[MAX_OSPATH];
    char filename[MAX_OSPATH];
    intptr_t findhandle;
    struct _finddata_t findinfo;

    if (*numfiles >= SYS_LISTFILES_MAX_COUNT)
        return;

    if (strlen(subdirs))
        Com_sprintf(search, sizeof(search), "%s\\%s\\*", basedir, subdirs);
    else
        Com_sprintf(search, sizeof(search), "%s\\*", basedir);

    findhandle = _findfirst(search, &findinfo);
    if (findhandle == -1)
        return;

    do {
        if (findinfo.attrib & _A_SUBDIR) {
            if (!Q_stricmp(findinfo.name, ".") || !Q_stricmp(findinfo.name, "..") || !Q_stricmp(findinfo.name, "CVS"))
                continue;
        }
        if (*numfiles >= SYS_LISTFILES_MAX_COUNT)
            break;
        if (subdirs)
            Com_sprintf(filename, sizeof(filename), "%s\\%s", subdirs, findinfo.name);
        else
            Com_sprintf(filename, sizeof(filename), "%s", findinfo.name);
        if (!Com_FilterPath(filter, filename, qfalse))
            continue;
        list[*numfiles] = CopyStringInternal(filename);
        (*numfiles)++;
    } while (_findnext(findhandle, &findinfo) != -1);

    _findclose(findhandle);
}

/* Source: CoDUOMP.exe 0x00468b40..0x00468d8c.
 * Name: exact same-module Mac symbol Sys_ListFiles. */
char **Sys_ListFiles(const char *directory, const char *extension,
                     const char *filter, int32_t *numfiles,
                     qboolean wantsubs)
{
    char search[MAX_OSPATH];
    int nfiles;
    char **listCopy;
    char *list[SYS_LISTFILES_STACK_CAPACITY];
    struct _finddata_t findinfo;
    intptr_t findhandle;
    int flag;
    int i;

    if (filter) {
        nfiles = 0;
        Sys_ListFilteredFiles(directory, "", filter, list, &nfiles);

        list[nfiles] = 0;
        *numfiles = nfiles;

        if (!nfiles)
            return NULL;

        listCopy = Z_MallocInternal((nfiles + 1) * sizeof(*listCopy));
        for (i = 0; i < nfiles; i++)
            listCopy[i] = list[i];
        listCopy[i] = NULL;

        return listCopy;
    }

    if (!extension)
        extension = "";

    /* Passing a slash as the extension finds directories. */
    if (extension[0] == '/' && extension[1] == 0) {
        extension = "";
        flag = 0;
    } else {
        flag = _A_SUBDIR;
    }

    Com_sprintf(search, sizeof(search), "%s\\*%s", directory, extension);

    nfiles = 0;

    findhandle = _findfirst(search, &findinfo);
    if (findhandle == -1) {
        *numfiles = 0;
        return NULL;
    }

    /* Retail copies the name before the count test (0x00468cf8..0x00468d0f). */
    do {
        if ((!wantsubs && flag ^ (findinfo.attrib & _A_SUBDIR)) || (wantsubs && findinfo.attrib & _A_SUBDIR)) {
            if (findinfo.attrib & _A_SUBDIR) {
                if (!Q_stricmp(findinfo.name, ".") || !Q_stricmp(findinfo.name, "..") || !Q_stricmp(findinfo.name, "CVS"))
                    continue;
            }
            list[nfiles] = CopyStringInternal(findinfo.name);
            nfiles++;
            if (nfiles == SYS_LISTFILES_MAX_COUNT)
                break;
        }
    } while (_findnext(findhandle, &findinfo) != -1);

    list[nfiles] = 0;

    _findclose(findhandle);

    *numfiles = nfiles;

    if (!nfiles)
        return NULL;

    listCopy = Z_MallocInternal((nfiles + 1) * sizeof(*listCopy));
    for (i = 0; i < nfiles; i++)
        listCopy[i] = list[i];
    listCopy[i] = NULL;

    return listCopy;
}

/* Source: CoDUOMP.exe 0x00468d90..0x00468dbb.
 * Name and ownership contract: exact same-module Mac symbol
 * Sys_FreeFileList. Every owned string is released before the pointer array. */
void Sys_FreeFileList(char **list)
{
    int32_t i;

    if (!list)
        return;

    for (i = 0; list[i]; i++)
        Z_FreeInternal(list[i]);
    Z_FreeInternal(list);
}
