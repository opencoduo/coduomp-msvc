#include "../module/ui_functions.h"

enum {
    UI_CINEMATIC_DISABLED = -2,
    UI_PREVIEW_CINEMATIC_FLAGS = 10
};

// Source: uo_ui_mp_x86.dll 0x40009cf0..0x40009d8b
// Exact same-module PPC symbol: UI_DrawPreviewCinematic.
void UI_DrawPreviewCinematic(const rectDef_t *rect)
{
    if (uiInfo.previewMovie > UI_CINEMATIC_DISABLED) {
        uiInfo.previewMovie = trap_CIN_PlayCinematic(va("%s.roq", uiInfo.movieList[uiInfo.movieIndex]), 0, 0, 0, 0, UI_PREVIEW_CINEMATIC_FLAGS);
        if (uiInfo.previewMovie >= 0) {
            trap_CIN_RunCinematic(uiInfo.previewMovie);
            trap_CIN_SetExtents(uiInfo.previewMovie, rect->x, rect->y, rect->w, rect->h);
            trap_CIN_DrawCinematic(uiInfo.previewMovie);
        } else {
            uiInfo.previewMovie = UI_CINEMATIC_DISABLED;
        }
    }
}
