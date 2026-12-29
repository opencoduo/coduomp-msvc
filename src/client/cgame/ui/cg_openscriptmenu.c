// Source: uo_cgame_mp_x86.dll 0x3003a5b0..0x3003a80d

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>
#include <stdlib.h>

// CG_OpenScriptMenu (0x3003a5b0) — client-side "mr" (menu response) console-command
// handler. Dispatched by CG_ServerCommand (call site 0x3003b0a6) when the server
// forwards a request to open one of the 32 script-popup UI menus. Reads the requested
// menu index from console argv[1], validates it, resolves the menu-name config string,
// and drives the ui_newScriptMenu* / ui_waitingScriptMenu* cvars plus the
// UIMENU_SCRIPT_POPUP[_NO_MOUSE] menu — the open-side sibling of
// CG_CheckOpenWaitingScriptMenu (0x3003a810) and CG_CloseScriptMenu (0x3003a950).
//
// The body is pure string/parse/console-command work in the server-command band, next
// to the voice-chat handlers. The symbolized Mac cgame confirms the corresponding
// handler's source name CG_OpenScriptMenu.
//
// Behavior (proven from machine code):
//   - CG_Argv(1): copy console token 1 into g_textScratchBuffer, Q_atoi -> index.
//     (0x3003a5bd PUSH 0xd/1/&g_textScratchBuffer/0x400 CG_ARGV; 0x3003a5df Q_atoi.)
//   - If index < 0 || index >= CS_SCRIPTMENUS_COUNT (32): out-of-range error path
//     (0x3003a7d6): Com_Printf("Server tried to open a bad script menu index: %i\n",
//     index) then trap(CG_SEND_CONSOLE_COMMAND, va("cmd mr %i bad\n", index)); return.
//   - cfgIndex = index + CS_SCRIPTMENUS (LEA EDI,[ESI+0x535]); shared inlined
//     CG_ConfigString bounds check reports CG_Error(cg_configStringBadIndexFmt,
//     cfgIndex) when out of [0, MAX_CONFIGSTRINGS) and proceeds regardless.
//   - menuName = &cgs.gameState.stringData[cgs.gameState.stringOffsets[cfgIndex]].
//   - If menuName is empty (first byte 0): not-loaded path (0x3003a62d):
//     Com_Printf("Server tried to open a non-loaded script menu index: %i\n", index)
//     then trap(CG_SEND_CONSOLE_COMMAND, va("cmd mr %i bad\n", index)); return.
//   - noMouse flag: CG_Argc() > 2 && CG_Argv(2)[0] != 0  (0x3003a665..0x3003a69b).
//   - trap(CG_CVAR_SET, "ui_newScriptMenu", menuName)          (0x3003a6a0)
//   - trap(CG_CVAR_SET, "ui_newScriptMenuIndex", va("%i", index))   (0x3003a6ae)
//   - trap(CG_UI_IS_MENU_OPEN, noMouse ? "UIMENU_SCRIPT_POPUP_NO_MOUSE"
//                               : "UIMENU_SCRIPT_POPUP")  -> already open? (0x3003a6ca)
//     If it returns nonzero (menu already open) -> return (JNZ 0x3003a64f).
//   - Otherwise clear the new-menu cvars:
//       trap(CG_CVAR_SET, "ui_newScriptMenu", g_str_empty)        (0x3003a6ed)
//       trap(CG_CVAR_SET, "ui_newScriptMenuIndex", g_str_minus_one "-1") (0x3003a6ff)
//   - Read the currently-pending ui_waitingScriptMenu into a local buffer
//     (trap CG_CVAR_VARIABLE_STRING_BUFFER, 0x3003a711). If it is non-empty AND names a
//     DIFFERENT menu than this one (Q_stricmpn(menuName, waitingMenu, 0x1869f) != 0,
//     0x3003a733), release that pending menu: read ui_waitingScriptMenuIndex into a
//     local buffer (0x3003a74b) and emit
//     trap(CG_SEND_CONSOLE_COMMAND, va("cmd mr %s noop\n", waitingIndex)) (0x3003a762).
//     If the pending menu is the same one (compare == 0) it returns (JZ 0x3003a64f).
//   - Latch this request as the new pending menu (0x3003a77d):
//       trap(CG_CVAR_SET, "ui_waitingScriptMenu", menuName)
//       trap(CG_CVAR_SET, "ui_waitingScriptMenuIndex", va("%i", index))
//       trap(CG_CVAR_SET, "ui_waitingScriptMenuNoMouse", va("%i", noMouse))
//   - return.
//
// /GS-protected frame: 0x404 bytes of locals; __security_cookie is snapshotted into the
// frame at entry (0x3003a5b6/0x3003a5cb) and verified via __security_check_cookie
// (CALL 0x30061639) on every RET. Modeled here as ordinary local buffers.
//
// Trap ids (CG_TRAP enum): 0xd CG_ARGV, 0xc CG_ARGC, 0x9 CG_CVAR_SET,
// 0xb CG_CVAR_VARIABLE_STRING_BUFFER, 0x16 CG_SEND_CONSOLE_COMMAND, 0x7c CG_UI_IS_MENU_OPEN.
//
// The pending-menu name and index are both read into one 1024-byte frame
// buffer (0x3003a716 and 0x3003a750 address the same slot). Retail inlines the
// first CG_Argv(2) (its non-NULL result folds away) and calls the second
// (0x3003a691) for the first-character test.
void CG_OpenScriptMenu(void)
{
    char buffer[MAX_STRING_CHARS];
    const char *menuName;
    int index;
    int noMouse;

    noMouse = 0;
    index = atoi(CG_Argv(1));
    if (index < 0 || index >= CS_SCRIPTMENUS_COUNT) {
        Com_Printf(g_str_scriptMenuBadIndexFmt, index);
        trap_SendConsoleCommand(va(g_str_cmd_mr_bad_fmt, index));
        return;
    }

    menuName = CG_ConfigString(CS_SCRIPTMENUS + index);
    if (!menuName[0]) {
        Com_Printf(g_str_scriptMenuNotLoadedFmt, index);
        trap_SendConsoleCommand(va(g_str_cmd_mr_bad_fmt, index));
        return;
    }

    if (trap_Argc() > 2 && CG_Argv(2) && CG_Argv(2)[0]) {
        noMouse = 1;
    }

    trap_Cvar_Set(g_str_ui_newScriptMenu, menuName);
    trap_Cvar_Set(g_str_ui_newScriptMenuIndex, va("%i", index));
    if (noMouse) {
        if (trap_UI_Popup(g_str_UIMENU_SCRIPT_POPUP_NO_MOUSE)) {
            return;
        }
    } else if (trap_UI_Popup(g_str_UIMENU_SCRIPT_POPUP)) {
        return;
    }

    trap_Cvar_Set(g_str_ui_newScriptMenu, g_str_empty);
    trap_Cvar_Set(g_str_ui_newScriptMenuIndex, g_str_minus_one);

    trap_Cvar_VariableStringBuffer(g_str_ui_waitingScriptMenu, buffer, sizeof(buffer));
    if (buffer[0]) {
        if (!Q_stricmp(menuName, buffer)) {
            return;
        }
        trap_Cvar_VariableStringBuffer(g_str_ui_waitingScriptMenuIndex, buffer, sizeof(buffer));
        trap_SendConsoleCommand(va(g_str_cmd_mr_noop_fmt, buffer));
    }

    trap_Cvar_Set(g_str_ui_waitingScriptMenu, menuName);
    trap_Cvar_Set(g_str_ui_waitingScriptMenuIndex, va("%i", index));
    trap_Cvar_Set(g_str_ui_waitingScriptMenuNoMouse, va("%i", noMouse));
}
