#include <string.h>

#include "../module/ui_functions.h"

enum {
    UI_GAMETYPE_FILE_LIST_SIZE = 4096,
    UI_GAMETYPE_SUFFIX_LENGTH = 4,
    UI_GAMETYPE_MAX_LOADABLE = UI_MAX_GAMETYPES - 1,
};

// Source: uo_ui_mp_x86.dll 0x4000f530..0x4000f765
// Exact same-module PPC symbol: UI_GetGameTypesList.
void UI_GetGameTypesList(void)
{
    char fileList[UI_GAMETYPE_FILE_LIST_SIZE];
    char *filename;
    char *fileText;
    int numFiles;
    int i;
    int len;

    uiInfo.numGameTypes = 0;
    uiInfo.numJoinGameTypes = 0;
    uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].gameType = String_Alloc("All");
    uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].displayName = "";
    uiInfo.numJoinGameTypes++;

    numFiles = trap_FS_GetFileList("maps/mp/gametypes", "gsc", fileList, sizeof(fileList));
    filename = fileList;
    for (i = 0; i < numFiles; i++) {
        len = strlen(filename);
        /* Mac (PPC 0x3754) advances past '_' scripts in their own arm. */
        if (filename[0] == '_') {
            filename += len + 1;
            continue;
        }
        /* Retail (0xf530) strips the suffix without a length check. */
        if (!Q_stricmp(filename + len - 4, ".gsc")) {
            filename[len - 4] = '\0';
        }
        if (uiInfo.numGameTypes == UI_MAX_GAMETYPES || uiInfo.numJoinGameTypes == UI_MAX_GAMETYPES) {
            Com_Printf("Too many game type scripts found! Only loading the first %i\n", UI_GAMETYPE_MAX_LOADABLE);
            break;
        }
        uiInfo.gameTypes[uiInfo.numGameTypes].gameType = String_Alloc(filename);
        uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].gameType = uiInfo.gameTypes[uiInfo.numGameTypes].gameType;
        fileText = GetMenuBuffer(va("maps/mp/gametypes/%s.txt", filename));
        if (!fileText) {
            uiInfo.gameTypes[uiInfo.numGameTypes].displayName = uiInfo.gameTypes[uiInfo.numGameTypes].gameType;
            uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].displayName = uiInfo.gameTypes[uiInfo.numGameTypes].displayName;
        } else {
            uiInfo.gameTypes[uiInfo.numGameTypes].displayName = String_Alloc(Com_Parse(&fileText));
            uiInfo.joinGameTypes[uiInfo.numJoinGameTypes].displayName = uiInfo.gameTypes[uiInfo.numGameTypes].displayName;
        }
        uiInfo.numGameTypes++;
        uiInfo.numJoinGameTypes++;
        filename += len + 1;
    }

    if (!uiInfo.numGameTypes) {
        Com_Error(ERR_FATAL, "\x15" "No game type scripts found in maps/mp/gametypes folder");
    }
}
