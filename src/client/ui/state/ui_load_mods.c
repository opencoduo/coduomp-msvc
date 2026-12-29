#include "../module/ui_functions.h"

#include <string.h>

/* Retail UI_LoadMods (0xb720) calls the CRT _stricmp (0x4002ab15, the
 * locale-aware case-insensitive compare) for both directory compares. */

enum {
    UI_BASEGAME_BUFFER_SIZE = 64,
    UI_BASEGAME_COPY_SIZE = 63,
    UI_MOD_LIST_BUFFER_SIZE = 2048
};

// Source: uo_ui_mp_x86.dll 0x4000b720..0x4000b858
// Exact same-module PPC symbol: UI_LoadMods.
void UI_LoadMods(void)
{
    char basegame[UI_BASEGAME_BUFFER_SIZE];
    char dirlist[UI_MOD_LIST_BUFFER_SIZE];
    char *dirptr;
    char *descptr;
    int numdirs;
    int i;
    int dirlen;

    /* Retail (0xb720) clears the first byte before the bounded copy. */
    basegame[0] = '\0';
    Q_strncpyz(basegame, UI_Cvar_VariableString("fs_basegame"), sizeof(basegame));
    uiInfo.modCount = 0;
    numdirs = trap_FS_GetFileList("$modlist", "", dirlist, sizeof(dirlist));
    dirptr = dirlist;
    for (i = 0; i < numdirs; i++) {
        dirlen = strlen(dirptr) + 1;
        descptr = dirptr + dirlen;
        if (stricmp(dirptr, "main") && stricmp(dirptr, basegame)) {
            uiInfo.modList[uiInfo.modCount].directory = String_Alloc(dirptr);
            uiInfo.modList[uiInfo.modCount].description = String_Alloc(descptr);
            uiInfo.modCount++;
        }
        dirptr += dirlen + strlen(descptr) + 1;
        if (uiInfo.modCount >= UI_MAX_MODS) {
            break;
        }
    }
}
