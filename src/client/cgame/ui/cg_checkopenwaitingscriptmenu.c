#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>

// Source: uo_cgame_mp_x86.dll 0x3003a810..0x3003a946
//
// CG_CheckOpenWaitingScriptMenu — poll the "ui_waitingScriptMenu" cvar and, if a
// script menu is pending, promote it into the active "ui_newScriptMenu" cvars, then
// ask the UI whether the corresponding popup menu is already open and clear the
// appropriate cvar set.
//
// The
// same-module (cgame_mp) PPC name bank lists CG_CheckOpenWaitingScriptMenu right
// beside the already-reconstructed CG_CloseScriptMenu (0x3003a950) and the sibling
// CG_OpenScriptMenu in the script-menu cluster; the behavior here — reading
// ui_waitingScriptMenu, copying it into ui_newScriptMenu, and gating on a
// popup-menu open query — matches that name, so it is adopted.
//
// All cvar/menu access goes through the cgame VM syscall pointer *0x30085e9c
// (cgame_syscall), via the existing wrappers:
//   trap_Cvar_VariableStringBuffer(name, buf, size)  -> trap id 0xb
//   trap_Cvar_Set(name, value)                       -> trap id 9
//   trap_UI_Popup(menuName) -> int               -> trap id 124 (0x7c)
//   Q_atoi(string) -> int                            -> call 0x3005b6ce (thunk)
//
// A single 0x400-byte stack scratch buffer at [ESP+0x00] is reused for every
// trap_Cvar_VariableStringBuffer read (each LEA lands back at the frame base after
// the intervening pushes). The MSVC /GS stack cookie ([0x30081650] snapshotted at
// [ESP+0x400], checked via __security_check_cookie at 0x30061639 on both return
// paths) is an ABI detail, not source-level behavior, and is omitted.
//
// The caller at 0x3003b470 does `push ecx; call 0x3003a810`, but this function reads
// no incoming stack argument (it immediately allocates its own 0x404 frame), so it
// takes no parameters.

void CG_CheckOpenWaitingScriptMenu(void)
{
    char value[MAX_STRING_CHARS];
    int isOpen;

    trap_Cvar_VariableStringBuffer(g_str_ui_waitingScriptMenu, value, sizeof(value));
    if (value[0]) {
        trap_Cvar_Set(g_str_ui_newScriptMenu, value);
        trap_Cvar_VariableStringBuffer(g_str_ui_waitingScriptMenuIndex, value, sizeof(value));
        trap_Cvar_Set(g_str_ui_newScriptMenuIndex, value);
        trap_Cvar_VariableStringBuffer(g_str_ui_waitingScriptMenuNoMouse, value, sizeof(value));

        if (coduo_crt_atoi(value)) {
            isOpen = trap_UI_Popup(g_str_UIMENU_SCRIPT_POPUP_NO_MOUSE);
        } else {
            isOpen = trap_UI_Popup(g_str_UIMENU_SCRIPT_POPUP);
        }
        if (isOpen) {
            /* The popup is open: clear the waiting cvars. */
            trap_Cvar_Set(g_str_ui_waitingScriptMenu, g_str_empty);
            trap_Cvar_Set(g_str_ui_waitingScriptMenuIndex, g_str_minus_one);
            trap_Cvar_Set(g_str_ui_waitingScriptMenuNoMouse, g_str_zero);
        } else {
            /* Not open yet: clear the new-menu cvars and keep waiting. */
            trap_Cvar_Set(g_str_ui_newScriptMenu, g_str_empty);
            trap_Cvar_Set(g_str_ui_newScriptMenuIndex, g_str_minus_one);
        }
    }
}
