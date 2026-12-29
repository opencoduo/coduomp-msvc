/* Retail cgame cg_syscalls translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
/*
 * Source address: uo_cgame_mp_x86.dll 0x30085e9c.
 *
 * The image initializes it to (cgame_syscall_t)-1; dllEntry replaces it with
 * its first argument, and syscall wrappers call through the same address.
 */
/* Source address: uo_cgame_mp_x86.dll 0x30085e9c. */
cgame_syscall_t cgame_syscall = (cgame_syscall_t)(intptr_t)-1;
#include "client/cgame/module/cgame_entry.c"
#include "client/cgame/module/ui_display_context_traps.c"
