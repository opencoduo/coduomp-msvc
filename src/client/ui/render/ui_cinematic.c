#include "../module/ui_functions.h"
#include "../module/ui_globals.h"
#include <stdlib.h>

enum {
    UI_CINEMATIC_PLAY_FLAGS = 10,
    UI_CURRENT_MAP_CINEMATIC_HANDLE = -244,
    UI_SERVER_MAP_CINEMATIC_HANDLE = -246,
    UI_NO_CINEMATIC = -1
};

// Source: uo_ui_mp_x86.dll 0x4000f7d0..0x4000f80b
// Exact same-module PPC symbol: UI_PlayCinematic.
int32_t UI_PlayCinematic(const char *name, float x, float y, float width,
                         float height)
{
    return trap_CIN_PlayCinematic(name, (int32_t)x, (int32_t)y,
                                  (int32_t)width, (int32_t)height,
                                  UI_CINEMATIC_PLAY_FLAGS);
}

// Source: uo_ui_mp_x86.dll 0x4000f810..0x4000f890
// Exact same-module PPC symbol: UI_StopCinematic.
void UI_StopCinematic(int32_t handle)
{
    if (handle >= 0) {
        trap_CIN_StopCinematic(handle);
    } else {
        handle = abs(handle);
        if (handle == -UI_CURRENT_MAP_CINEMATIC_HANDLE) {
            if (uiInfo.mapList[ui_currentMap.integer].cinematic >= 0) {
                trap_CIN_StopCinematic(uiInfo.mapList[ui_currentMap.integer].cinematic);
                uiInfo.mapList[ui_currentMap.integer].cinematic = UI_NO_CINEMATIC;
            }
        } else if (handle == -UI_SERVER_MAP_CINEMATIC_HANDLE) {
            if (uiInfo.serverStatus.currentServerCinematic >= 0) {
                trap_CIN_StopCinematic(uiInfo.serverStatus.currentServerCinematic);
                uiInfo.serverStatus.currentServerCinematic = UI_NO_CINEMATIC;
            }
        }
    }
}

// Source: uo_ui_mp_x86.dll 0x4000f890..0x4000f8d4
// Exact same-module PPC symbol: UI_DrawCinematic.
void UI_DrawCinematic(int32_t handle, float x, float y, float width,
                      float height)
{
    trap_CIN_SetExtents(handle, (int32_t)x, (int32_t)y, (int32_t)width,
                        (int32_t)height);
    trap_CIN_DrawCinematic(handle);
}

// Source: uo_ui_mp_x86.dll 0x4000f8e0..0x4000f8f1
// Exact same-module PPC symbol: UI_RunCinematicFrame.
void UI_RunCinematicFrame(int32_t handle)
{
    trap_CIN_RunCinematic(handle);
}
