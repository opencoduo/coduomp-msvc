#include "../module/ui_functions.h"

#include <stdio.h>
#include <string.h>

enum {
    UI_ARENA_PATH_SIZE = 128
};


// Source: uo_ui_mp_x86.dll 0x400081f0..0x400085a0
// Same-module PPC symbol: UI_LoadArenas.
void UI_LoadArenas(void)
{
    int numdirs;
    char filename[UI_ARENA_PATH_SIZE];
    char dirlist[1024];
    char *dirptr;
    int i, n, j;
    int dirlen;
    char *type;
    char *p;
    char *token;
    /* The arena directory named once, before the listing call (same
     * code; retail emits "mp" ahead of ".arena"). */
    const char *arenaDir = "mp";

    ui_arenaInfoCount = 0;
    uiInfo.mapCount = 0;
    numdirs = trap_FS_GetFileList(arenaDir, ".arena", dirlist, sizeof(dirlist));
    dirptr = dirlist;
    for (i = 0; i < numdirs; i++, dirptr += dirlen + 1) {
        dirlen = strlen(dirptr);
        sprintf(filename, "%s/%s", arenaDir, dirptr);
        UI_LoadArenasFromFile(filename);
    }

    if (UI_OutOfMemory()) {
        /* "anough" is the original retail spelling (typo) at rodata 0x40032a9c. */
        trap_Print("^3WARNING: not anough memory in pool to load all arenas\n");
    }

    for (n = 0; n < ui_arenaInfoCount; n++) {
        uiInfo.mapList[uiInfo.mapCount].cinematic = -1;
        uiInfo.mapList[uiInfo.mapCount].mapName = String_Alloc(Info_ValueForKey(ui_arenaInfos[n], "map"));
        uiInfo.mapList[uiInfo.mapCount].displayName = String_Alloc(Info_ValueForKey(ui_arenaInfos[n], "longname"));
        uiInfo.mapList[uiInfo.mapCount].imageShader = -1;
        uiInfo.mapList[uiInfo.mapCount].imageName = String_Alloc(va("levelshots/%s", uiInfo.mapList[uiInfo.mapCount].mapName));
        type = (char *)Info_ValueForKey(ui_arenaInfos[n], "gametype");
        if (type && *type) {
            uiInfo.mapList[uiInfo.mapCount].typeBits = 0;
            Com_BeginParseSession(va(".arena files : %s", uiInfo.mapList[uiInfo.mapCount].mapName));
            p = type;
            while (1) {
                token = Com_Parse(&p);
                if (!token || !token[0]) {
                    break;
                }
                for (j = 0; j < uiInfo.numGameTypes; j++) {
                    if (!Q_stricmp(token, uiInfo.gameTypes[j].gameType)) {
                        uiInfo.mapList[uiInfo.mapCount].typeBits |= 1 << j;
                    }
                }
            }
            Com_EndParseSession();
        } else {
            uiInfo.mapList[uiInfo.mapCount].typeBits = -1;
        }
        uiInfo.mapCount++;
        if (uiInfo.mapCount >= UI_MAX_MAPS) {
            break;
        }
    }
}
