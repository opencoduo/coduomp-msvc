#include <math.h>
#include <string.h>

#include "ui_functions.h"
#include "client/common/client_branding.h"

enum {
    UI_CONNECT_MESSAGE_LINE_SIZE = 60,
    UI_CONNECT_TEXT_SIZE = 256,
    UI_CONNECT_MESSAGE_WRAP_START = 40,
    UI_CONNECT_MESSAGE_WRAP_LIMIT = 58,
    UI_CONNECT_MESSAGE_START_Y = 265,
    UI_CONNECT_MESSAGE_LINE_HEIGHT = 22
};

/* Quake 3's connect-screen loading text (retail .bss 0x4005fc00, 1024
 * bytes). Retail keeps the object with no remaining reference; the dead
 * reference below keeps it here. */
static char lastLoadingText[1024];

// Source: uo_ui_mp_x86.dll 0x40010e30..0x400113ad
// Exact same-module PPC symbol: UI_DrawConnectScreen.
void UI_DrawConnectScreen(qboolean overlay)
{
    uiClientState_t state;
    menuDef_t *connectMenu = Menus_FindByName("Connect");
    char configInfo[MAX_STRING_CHARS];
    char downloadName[MAX_STRING_CHARS];
    char connectText[UI_CONNECT_TEXT_SIZE];
    char line[UI_CONNECT_MESSAGE_LINE_SIZE];
    const char *text = NULL;
    /* Quake 3's centerPoint/scale locals: constant-propagated to the same
     * pushes, but LTCG weighs the call sites before propagation, so the motd
     * site stays a call (0x4001111a) while the loop site inlines. */
    float centerPoint = 320.0f;
    float scale = 0.5f;

    if (!overlay && connectMenu != NULL) {
        Menu_Paint(connectMenu, qtrue);
    } else {
        UI_FillRect(0.0f, 0.0f, 640.0f, 96.0f, colorBlack);
    }

    trap_GetClientState(&state);
    if (state.connState < CA_LOADING) {
        if (Q_stricmp(state.servername, "localhost") == 0) {
            text = va("%s - %s",
                      UI_SafeTranslateString("GMI_EXE_CODUO_MULTIPLAYER"),
                      "1.51");
            Text_PaintCenter(centerPoint, 55.0f, 0, scale, colorWhite, text);
        } else if (Q_stricmp(state.servername, "Auto-Updater") == 0) {
            trap_Cvar_VariableStringBuffer("cl_downloadName", downloadName,
                                           sizeof(downloadName));
            if (downloadName[0] != '\0') {
                trap_Cvar_VariableStringBuffer("cl_updateversion",
                                               downloadName,
                                               sizeof(downloadName));
                strcpy(connectText, va(UI_SafeTranslateString("EXE_DOWNLOADINGUPDATE"), downloadName));
            } else {
                strcpy(connectText, va(UI_SafeTranslateString("EXE_CONNECTINGTO"), state.servername));
            }
            text = connectText;
            Text_PaintCenter(centerPoint, 55.0f, 0, scale, colorWhite, text);
        } else {
            strcpy(connectText, va(UI_SafeTranslateString("EXE_CONNECTINGTO"), state.servername));
            text = connectText;
            Text_PaintCenter(centerPoint, 55.0f, 0, scale, colorWhite, text);
        }
    } else if (Q_stricmp(state.servername, "Auto-Updater") != 0) {
        configInfo[0] = '\0';
        if (trap_GetConfigString(0, configInfo, sizeof(configInfo))) {
            text = UI_SafeTranslateString(UI_GetGameTypeDisplayName(
                Info_ValueForKey(configInfo, "g_gametype")));
            Text_PaintCenter(centerPoint, 55.0f, 0, scale, colorWhite, text);
            text = va("%s", Info_ValueForKey(configInfo, "mapname"));
            Text_PaintCenter(centerPoint, 85.0f, 0, scale, colorWhite, text);
        }
    }

    text = Info_ValueForKey(state.updateInfoString, "motd");
    Text_PaintCenter(centerPoint, 460.0f, 0, scale, colorWhite, text);

    if (state.connState < CA_CONNECTED) {
        /* Retail zeroes the output index and wrap flag and stores y before
         * the translation call (0x400110ba..0x400110c8). */
        int32_t outputIndex = 0;
        int32_t y = UI_CONNECT_MESSAGE_START_Y;
        qboolean wrapAtSpace = qfalse;
        const char *message = UI_SafeTranslateString(state.messageString);
        int32_t messageLength = (int32_t)strlen(message);
        int32_t inputIndex;

        for (inputIndex = 0; inputIndex < messageLength;
             ++inputIndex, ++outputIndex) {
            line[outputIndex] = message[inputIndex];
            if (outputIndex > UI_CONNECT_MESSAGE_WRAP_START &&
                inputIndex > 0) {
                wrapAtSpace = qtrue;
            }
            if (outputIndex < UI_CONNECT_MESSAGE_WRAP_LIMIT &&
                inputIndex != messageLength - 1 &&
                (!wrapAtSpace || message[inputIndex] != ' ')) {
                continue;
            }

            line[outputIndex + 1] = '\0';
            Text_PaintCenter(centerPoint, y, 0, scale, colorYellow, line);
            wrapAtSpace = qfalse;
            y += UI_CONNECT_MESSAGE_LINE_HEIGHT;
            outputIndex = -1;
        }
    }

    /* Mac/Q3 shape (Mac 0x1ce4..0x1e24): s starts NULL; ui_dl_running
     * selects the state switch or the download display, and both fall into
     * the common localhost test, which the NULL s skips (retail jumps
     * straight to the epilogue, 0x40011388). */
    text = NULL;
    if (trap_Cvar_VariableValue("ui_dl_running") == 0.0f) {
        if (0) {
            lastLoadingText[0] = '\0';
        }

        switch (state.connState) {
        case CA_CONNECTING:
            text = va(UI_SafeTranslateString("EXE_AWAITINGCONNECTION"), state.connectPacketCount);
            break;
        case CA_CHALLENGING:
            text = va(UI_SafeTranslateString("EXE_AWAITINGCHALLENGE"), state.connectPacketCount);
            break;
        case CA_CONNECTED:
            trap_Cvar_VariableStringBuffer("cl_downloadName", downloadName,
                                           sizeof(downloadName));
            if (downloadName[0] != '\0') {
                UI_DisplayDownloadInfo(0, downloadName, 320.0f, 55.0f, 0.3f);
                return;
            }
            text = UI_SafeTranslateString("EXE_AWAITINGGAMESTATE");
            break;
        default:
            return;
        }
    } else {
        trap_Cvar_VariableStringBuffer("cl_downloadName", downloadName,
                                       sizeof(downloadName));
        if (downloadName[0] != '\0') {
            UI_DisplayDownloadInfo(0, downloadName, 320.0f, 55.0f, 0.3f);
            return;
        }
    }

    if (text != NULL &&
        Q_stricmp(state.servername, "localhost") != 0) {
        Text_PaintCenter(centerPoint, 85.0f, 0, scale, colorWhite, text);
    }
}
