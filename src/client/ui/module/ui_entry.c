#include "../abi/ui_module_abi.h"
#include "ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x400410ac.
ui_syscall_t ui_syscall = (ui_syscall_t)(intptr_t)-1;

// Source: uo_ui_mp_x86.dll 0x4001d220..0x4001d22a
UI_EXPORT void UI_ABI_CDECL dllEntry(ui_syscall_t systemCall)
{
    ui_syscall = systemCall;
}
