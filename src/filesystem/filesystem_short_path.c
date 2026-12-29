#include "filesystem.h"
#include "filesystem_path_security.h"
#include "filesystem_services.h"

/* Source: CoDUOMP.exe 0x0042df80..0x0042e044 and coduo_lnxded
 * 0x080625d1..0x080626b4. Both bodies consider active directory search paths,
 * probe the host file, and return "gamedir/qpath" through va storage. Native
 * case recovery and client host-path hardening remain target services. */
char *FS_ShortOSFilePath(const char *qpath)
{
    searchpath_t *search;
    directory_t *dir;
    char osPath[MAX_OSPATH];
    FILE *file;

    for (search = fs_searchpaths; search; search = search->next) {
        if (!FS_UseSearchPath(search))
            continue;
        dir = search->dir;
        if (!dir)
            continue;

        FS_BuildOSPath(dir->path, dir->gamedir, qpath, osPath);
        file = fopen(osPath, "rb");
        if (file) {
            fclose(file);
            return va("%s/%s", dir->gamedir, qpath);
        }
    }

    return NULL;
}
