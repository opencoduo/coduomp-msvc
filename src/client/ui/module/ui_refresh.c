#include "ui_functions.h"
#include "ui_globals.h"

#include <stddef.h>

enum {
    UI_FPS_SAMPLE_COUNT = 4,
    UI_FPS_SAMPLE_MILLISECONDS = 4000,
    UI_CURSOR_HALF_SIZE = 16,
    UI_CURSOR_SIZE = 32
};

// Source: uo_ui_mp_x86.dll 0x40008a90..0x40008bf0
// Same-module PPC symbol/call graph: _UI_Refresh.
void _UI_Refresh(int32_t realtime)
{
    static int index;
    static int previousTimes[UI_FPS_SAMPLE_COUNT];
    uiInfo.uiDC.frameTime =
        realtime - uiInfo.uiDC.realTime;
    uiInfo.uiDC.realTime = realtime;
    previousTimes[index % UI_FPS_SAMPLE_COUNT] =
        uiInfo.uiDC.frameTime;
    index++;
    if (index > UI_FPS_SAMPLE_COUNT) {
        int i, total;

        total = 0;
        for (i = 0; i < UI_FPS_SAMPLE_COUNT; i++) {
            total += previousTimes[i];
        }
        if (!total) {
            total = 1;
        }
        uiInfo.uiDC.fps = UI_FPS_SAMPLE_MILLISECONDS / total;
    }

    UI_UpdateCvars();
    if (trap_Cvar_VariableValue("ui_dl_running") != 0.0f) {
        UI_DrawConnectScreen(qfalse);
        return;
    }

    if (Menu_Count() > 0) {
        Menu_PaintAll();
        UI_DoServerRefresh();
        UI_BuildServerStatus(qfalse);
        UI_BuildFindPlayerList(qfalse);
    }

    UI_SetColor(NULL);

    if (Menu_Count() > 0) {
        UI_DrawHandlePic((float)(uiInfo.uiDC.cursorx -
                                 UI_CURSOR_HALF_SIZE),
                         (float)(uiInfo.uiDC.cursory -
                                 UI_CURSOR_HALF_SIZE),
                         (float)UI_CURSOR_SIZE, (float)UI_CURSOR_SIZE,
                         uiInfo.uiDC.cursor);
    }
}
