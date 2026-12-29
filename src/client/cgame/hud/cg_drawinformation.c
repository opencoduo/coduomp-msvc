// Source: uo_cgame_mp_x86.dll 0x3002a530..0x3002a9d8

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>

/*
 * CG_DrawInformation — draw the connection/loading information screen.
 *
 * The size-only PM_LadderMove guess is rejected: this function manages the
 * cl_serverload* cvars, draws the levelshot and loading text/progress, and forces
 * an UpdateScreen trap. The behavior matches the same-module PPC symbol
 * CG_DrawInformation. `force` is the sole cdecl stack argument.
 */

enum {
    LOADING_MAP_BUFFER_SIZE = 1024,
    LOADING_HUNK_BUFFER_SIZE = 64,
    LOADING_TEXT_DRAW_MODE = 3,
    LEVELSHOT_SHADER_SORT = 2
};

/* Pooled literals in retail (file-static consts joined the named const
 * group, which retail lacks). */
#define LOADING_TEXT_SCALE 0.5f
#define LOADING_TEXT_CENTER_X 640.0f
#define LOADING_GAMETYPE_Y 55.0f
#define LOADING_MAP_Y 85.0f
#define LOADING_WAITING_Y 435.0f

void CG_DrawInformation(qboolean force)
{
    char mapBuffer[LOADING_MAP_BUFFER_SIZE];
    const char *mapName;
    const char *serverInfo;
    qhandle_t levelshotShader;
    vec4_t textColor;

    if (cg.snap != NULL && force == qfalse) {
        return;
    }
    if (cg_updateScreenActive != 0) {
        return;
    }

    cg_updateScreenActive = 1;

    if (force == qfalse) {
        if (cl_serverloadmap.string[0] != '\0') {
            trap_Cvar_Set("cl_serverloadmap", "");
        }
        if (cg_serverloadgametype.string[0] != '\0') {
            trap_Cvar_Set("cl_serverloadgametype", "");
        }
        if (cg_serverloadwaiting.integer != 0) {
            trap_Cvar_Set("cl_serverloadwaiting", g_str_zero);
        }
    } else if (cg_serverloadwaiting.integer == 0) {
        trap_Cvar_Set(ui_scriptMenuAllowResponseCvarName, g_str_zero);
        CG_CloseScriptMenu();
        CG_CloseScriptMenu();
        trap_Cvar_Set(ui_scriptMenuAllowResponseCvarName, "1");
        trap_UI_CloseAllMenus();
        trap_MSS_StopSounds(0);
        trap_Cvar_Set("cl_serverloadwaiting", "1");
    }

    /* 0x3002a635..0x3002a63c resolves config string zero before the force
     * branch; the forced path does not consume it, but the target performs the
     * load unconditionally. */
    serverInfo = CG_ConfigString(CS_SERVERINFO);

    if (force != qfalse) {
        trap_Cvar_VariableStringBuffer("cl_serverloadmap", mapBuffer,
                                       LOADING_MAP_BUFFER_SIZE);
        mapName = mapBuffer;
    } else {
        mapName = Info_ValueForKey(serverInfo, mapNameInfoKey);
    }

    /* Q3 cg_info.c registers the levelshot through trap_R_RegisterShaderNoMip.
     * That wrapper calls back into this function, so LTCG inlines it here
     * (0x3002a684..0x3002a6b1) and keeps CG_DrawInformation out of line in
     * the wrapper's own body (0x3003dda2) and its inlined copies. */
    if (mapName != NULL && mapName[0] != '\0') {
        /* Q3 passes va() straight to the register call; where the wrapper is
         * not inlined (CG_DrawObjectiveInfo 0x30036b88) the sort argument is
         * pushed before va() runs. */
        levelshotShader = trap_R_RegisterShaderNoMip(va("levelshots/%s.tga", mapName), LEVELSHOT_SHADER_SORT);
    } else {
        levelshotShader = 0;
    }

    if (levelshotShader == 0) {
        levelshotShader = trap_R_RegisterShaderNoMip("menu/art/unknownmap", LEVELSHOT_SHADER_SORT);
    }

    if (force != qfalse) {
        textColor[0] = 0.75f;
        textColor[1] = 0.75f;
        textColor[2] = 0.75f;
        textColor[3] = 1.0f;
        trap_R_SetColor(textColor);
    } else {
        trap_R_SetColor(NULL);
    }

    CG_DrawPic(0, 0, 640, 480, levelshotShader);

    if (force != qfalse) {
        const char *gametypeToken;
        const char *gametypeText;
        const char *mapText;
        const char *waitingText;
        const char *waitingDisplay;
        const char *dots;
        float textWidth;
        float textX;
        float waitingWidth;

        /* 0x3002a75f: the forced path refills the gray text color before its
         * first text draw. */
        textColor[0] = 0.75f;
        textColor[1] = 0.75f;
        textColor[2] = 0.75f;
        textColor[3] = 1.0f;

        gametypeToken = trap_UI_GetGameTypeDisplayName(cg_serverloadgametype.string);
        gametypeText = CG_SafeTranslateString(gametypeToken);
        textWidth = (float)trap_R_Text_Width(gametypeText, 0, LOADING_TEXT_SCALE, 0);
        textX = (LOADING_TEXT_CENTER_X - textWidth) * 0.5f;
        trap_R_Text_Paint(textX, LOADING_GAMETYPE_Y, 0, LOADING_TEXT_SCALE, textColor, gametypeText, 0, 0, LOADING_TEXT_DRAW_MODE);

        mapText = trap_UI_GetMapDisplayName(cl_serverloadmap.string);
        textWidth = (float)trap_R_Text_Width(mapText, 0, LOADING_TEXT_SCALE, 0);
        textX = (LOADING_TEXT_CENTER_X - textWidth) * 0.5f;
        trap_R_Text_Paint(textX, LOADING_MAP_Y, 0, LOADING_TEXT_SCALE, textColor, mapText, 0, 0, LOADING_TEXT_DRAW_MODE);

        /* 0x3002a85a: imul 0x057619F1; sar edx,4 -> the "..." animation
         * advances every 750 ms. */
        switch ((trap_Milliseconds() / 750) & 3) {
        case 1:
            dots = ".";
            break;
        case 2:
            dots = "..";
            break;
        case 3:
            dots = "...";
            break;
        default:
            dots = "";
            break;
        }

        waitingText = CG_SafeTranslateString("CGAME_WAITINGFORSERVERLOAD");
        /* 0x3002a8ce: the float width is stored across the va call and
         * reloaded by 0x3002a8e0 FSUB. */
        waitingWidth = trap_R_Text_Width(waitingText, 0, LOADING_TEXT_SCALE, 0);
        waitingDisplay = va("%s%s", waitingText, dots);
        trap_R_Text_Paint((LOADING_TEXT_CENTER_X - waitingWidth) * 0.5f, LOADING_WAITING_Y, 0, LOADING_TEXT_SCALE, textColor, waitingDisplay, 0, 0, LOADING_TEXT_DRAW_MODE);
    } else {
        char hunkUsageString[LOADING_HUNK_BUFFER_SIZE];
        int32_t expectedHunkUsage;

        trap_Cvar_VariableStringBuffer("com_expectedhunkusage",
                                       hunkUsageString,
                                       LOADING_HUNK_BUFFER_SIZE);
        expectedHunkUsage = coduo_crt_atoi(hunkUsageString);
        /* 0x3002a93a..0x3002a952: the text color slots receive a 0.8 gray that
         * nothing reads (the progress bar takes no color). */
        textColor[0] = 0.8f;
        textColor[1] = 0.8f;
        textColor[2] = 0.8f;
        textColor[3] = 0.8f;

        if (expectedHunkUsage > 0) {
            /* 0x3002a968 FILD [hunkUsed]; 0x3002a96f FIDIV dword [expectedHunkUsage]
             * -- an INTEGER divide, so neither operand is rounded to float. The only
             * rounding is 0x3002a973 FST DWORD (an FST *keep*: it stores the rounded
             * copy while the 80-bit st(0) stays live), and 0x3002a977 FCOMP DWORD
             * 1.0f then compares the UNROUNDED value: the compiler reuses the
             * quotient still on the x87 stack. */
            float progress = (float)trap_hunkUsed() / expectedHunkUsage;

            if (progress > 1.0f) {
                progress = 1.0f;                 /* 0x3002a984 MOV [0x8],0x3f800000 */
            }
            CG_HorizontalPercentBar(200.0f, 468.0f, 240.0f, 10.0f,
                                   progress);
        }
    }

    trap_UpdateScreen();
    cg_updateScreenActive = (int32_t)((uint32_t)cg_updateScreenActive - 1u);
}
