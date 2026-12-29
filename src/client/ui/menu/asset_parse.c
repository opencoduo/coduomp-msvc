#include "../module/ui_functions.h"

#include <string.h>


// Source: uo_ui_mp_x86.dll 0x40008ce0..0x40009292
// Role name: Asset_Parse; UI_ParseMenu dispatches its assetGlobalDef block here.
qboolean Asset_Parse(int32_t sourceHandle, int32_t loadMode)
{
    pc_token_t token;
    const char *name;

    if (!trap_PC_ReadToken(sourceHandle, &token) ||
        Q_stricmp(token.string, "{") != 0) {
        return qfalse;
    }

    for (;;) {
        memset(&token, 0, sizeof(token));
        if (!trap_PC_ReadToken(sourceHandle, &token)) {
            return qfalse;
        }
        if (Q_stricmp(token.string, "}") == 0) {
            return qtrue;
        }

        if (Q_stricmp(token.string, "font") == 0) {
            int pointSize;

            if (!PC_String_Parse(sourceHandle, &name) ||
                !PC_Int_Parse(sourceHandle, &pointSize)) {
                return qfalse;
            }
            trap_R_RegisterFont(name, pointSize, &uiInfo.uiDC.textFont,
                                (intptr_t)loadMode);
            uiInfo.uiDC.textFontRegistered = qtrue;
            continue;
        }

        if (Q_stricmp(token.string, "smallFont") == 0) {
            int pointSize;

            if (!PC_String_Parse(sourceHandle, &name) ||
                !PC_Int_Parse(sourceHandle, &pointSize)) {
                return qfalse;
            }
            trap_R_RegisterFont(name, pointSize, &uiInfo.uiDC.smallFont,
                                (intptr_t)loadMode);
            continue;
        }

        if (Q_stricmp(token.string, "bigFont") == 0) {
            int pointSize;

            if (!PC_String_Parse(sourceHandle, &name) ||
                !PC_Int_Parse(sourceHandle, &pointSize)) {
                return qfalse;
            }
            trap_R_RegisterFont(name, pointSize, &uiInfo.uiDC.bigFont,
                                (intptr_t)loadMode);
            continue;
        }

        if (Q_stricmp(token.string, "extraBigFont") == 0) {
            int pointSize;

            if (!PC_String_Parse(sourceHandle, &name) ||
                !PC_Int_Parse(sourceHandle, &pointSize)) {
                return qfalse;
            }
            trap_R_RegisterFont(name, pointSize,
                                &uiInfo.uiDC.extraBigFont,
                                (intptr_t)loadMode);
            continue;
        }

        if (Q_stricmp(token.string, "boldFont") == 0) {
            int pointSize;

            if (!PC_String_Parse(sourceHandle, &name) ||
                !PC_Int_Parse(sourceHandle, &pointSize)) {
                return qfalse;
            }
            trap_R_RegisterFont(name, pointSize, &uiInfo.uiDC.boldFont,
                                (intptr_t)loadMode);
            continue;
        }

        if (Q_stricmp(token.string, "consoleFont") == 0) {
            int pointSize;

            if (!PC_String_Parse(sourceHandle, &name) ||
                !PC_Int_Parse(sourceHandle, &pointSize)) {
                return qfalse;
            }
            trap_R_RegisterFont(name, pointSize,
                                &uiInfo.uiDC.consoleFont,
                                (intptr_t)loadMode);
            continue;
        }

        if (Q_stricmp(token.string, "gradientbar") == 0) {
            if (!PC_String_Parse(sourceHandle, &name)) return qfalse;
            uiInfo.uiDC.gradientBar =
                trap_R_RegisterShaderNoMip(name, loadMode);
            continue;
        }

        if (Q_stricmp(token.string, "menuEnterSound") == 0) {
            if (!PC_String_Parse(sourceHandle, &name)) return qfalse;
            uiInfo.uiDC.menuEnterSound = trap_S_RegisterSound(name);
            continue;
        }

        if (Q_stricmp(token.string, "menuExitSound") == 0) {
            if (!PC_String_Parse(sourceHandle, &name)) return qfalse;
            uiInfo.uiDC.menuExitSound = trap_S_RegisterSound(name);
            continue;
        }

        if (Q_stricmp(token.string, "itemFocusSound") == 0) {
            if (!PC_String_Parse(sourceHandle, &name)) return qfalse;
            uiInfo.uiDC.itemFocusSound = trap_S_RegisterSound(name);
            continue;
        }

        if (Q_stricmp(token.string, "menuBuzzSound") == 0) {
            if (!PC_String_Parse(sourceHandle, &name)) return qfalse;
            uiInfo.uiDC.menuBuzzSound = trap_S_RegisterSound(name);
            continue;
        }

        if (Q_stricmp(token.string, "cursor") == 0) {
            if (!PC_String_Parse(sourceHandle,
                                 &uiInfo.uiDC.cursorName)) {
                return qfalse;
            }
            uiInfo.uiDC.cursor =
                trap_R_RegisterShaderNoMip(uiInfo.uiDC.cursorName,
                                           loadMode);
            continue;
        }

        if (Q_stricmp(token.string, "fadeClamp") == 0) {
            if (!PC_Float_Parse(sourceHandle,
                                &uiInfo.uiDC.menuFadeClamp)) {
                return qfalse;
            }
            continue;
        }

        if (Q_stricmp(token.string, "fadeCycle") == 0) {
            if (!PC_Int_Parse(sourceHandle,
                              &uiInfo.uiDC.menuFadeCycle)) {
                return qfalse;
            }
            continue;
        }

        if (Q_stricmp(token.string, "fadeAmount") == 0) {
            if (!PC_Float_Parse(sourceHandle,
                                &uiInfo.uiDC.menuFadeAmountOut)) {
                return qfalse;
            }
            continue;
        }

        if (Q_stricmp(token.string, "fadeInAmount") == 0) {
            if (!PC_Float_Parse(sourceHandle,
                                &uiInfo.uiDC.menuFadeAmountIn)) {
                return qfalse;
            }
            continue;
        }

        if (Q_stricmp(token.string, "shadowX") == 0) {
            if (!PC_Float_Parse(sourceHandle, &uiInfo.uiDC.shadowX)) {
                return qfalse;
            }
            continue;
        }

        if (Q_stricmp(token.string, "shadowY") == 0) {
            if (!PC_Float_Parse(sourceHandle, &uiInfo.uiDC.shadowY)) {
                return qfalse;
            }
            continue;
        }

        if (Q_stricmp(token.string, "shadowColor") == 0) {
            if (!PC_Color_Parse(sourceHandle,
                                uiInfo.uiDC.shadowColor)) {
                return qfalse;
            }
            uiInfo.uiDC.shadowFadeClamp =
                uiInfo.uiDC.shadowColor[3];
            continue;
        }
    }
}


// MARK_RECONSTRUCTED
