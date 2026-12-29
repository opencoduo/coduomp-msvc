#include "../module/ui_functions.h"

#include <string.h>

enum {
    UI_MOVIE_LIST_BUFFER_SIZE = 4096,
    UI_MOVIE_EXTENSION_LENGTH = 4
};

// Source: uo_ui_mp_x86.dll 0x4000b860..0x4000b942
// Exact same-module PPC symbol: UI_LoadMovies.
void UI_LoadMovies(void)
{
    char movielist[UI_MOVIE_LIST_BUFFER_SIZE];
    char *moviename;
    int i, len;

    uiInfo.movieCount = trap_FS_GetFileList("video", "roq", movielist, sizeof(movielist));
    if (uiInfo.movieCount) {
        if (uiInfo.movieCount > UI_MAX_MOVIES) {
            uiInfo.movieCount = UI_MAX_MOVIES;
        }
        moviename = movielist;
        for (i = 0; i < uiInfo.movieCount; i++) {
            len = strlen(moviename);
            if (!Q_stricmp(moviename + len - 4, ".roq")) {
                moviename[len - 4] = '\0';
            }
            Q_strupr(moviename);
            uiInfo.movieList[i] = String_Alloc(moviename);
            moviename += len + 1;
        }
    }
}
