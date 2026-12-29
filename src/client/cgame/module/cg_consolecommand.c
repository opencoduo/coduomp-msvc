// Source: uo_cgame_mp_x86.dll 0x300178c0..0x3001791b

#include "../client_recovered.h"

#include <stddef.h>
#include <stdint.h>

/*
 * CG_ConsoleCommand — dispatch a console command directed at the cgame module.
 *
 * The engine hands cgame a command line; this routine fetches token 0 (the
 * command word) and looks it up case-insensitively in cg_consoleCommands[]. On a
 * match it runs the registered handler (if any) and reports the command handled;
 * otherwise it reports not-handled so the engine can try elsewhere.
 *
 * Name: same-module PPC bank cgame_mp!CG_ConsoleCommand. Its neighbor CG_InitConsoleCommands
 * (0x30017920) registers/removes the same table's commands via the engine.
 *
 * Machine-code trace (0x300178c0..0x3001791a):
 *   push esi                              ; save
 *   push 0x400 / push buf / push 0 / push 0xd
 *   call [cgame_syscall]                  ; trap_Argv(0, g_textScratchBuffer, 1024)
 *   mov  ecx,[cg_consoleCommands[0].name] ; first command name
 *   add  esp,0x10 ; xor esi,esi           ; i = 0
 *   test ecx,ecx ; jz  ret0               ; empty table -> return qfalse
 * loop (0x300178e4):
 *   mov  eax,99999 ; mov edx,buf ; call Q_stricmpn   ; inlined Q_stricmp(cmd(EDX), name(ECX))
 *   test eax,eax ; jz  found                          ; match -> handle it
 *   mov  ecx,[cg_consoleCommands[i+1].name]           ; next name (base+8, pre-inc esi)
 *   inc  esi
 *   test ecx,ecx ; jnz loop                           ; NULL name terminates
 *   xor  eax,eax ; pop esi ; ret                       ; return qfalse
 * found (0x30017907):
 *   mov  esi,[cg_consoleCommands[i].function]          ; handler (base+4, post-inc esi)
 *   test esi,esi ; jz  skip
 *   call esi                                           ; run handler (no args)
 * skip (0x30017914):
 *   mov  eax,1 ; pop esi ; ret                         ; return qtrue
 *
 * The pre-increment name load uses base+8 (0x30071788) with the not-yet-incremented
 * index and the post-increment handler load uses base+4 (0x30071784) with the
 * incremented index; both resolve to the same table entry i, so this is a plain
 * for-scan over cg_consoleCommands[]. Q_stricmpn's limit of 99999 makes it a full
 * (unbounded) case-insensitive string compare; == 0 means the names are equal.
 */
qboolean CG_ConsoleCommand(void)
{
    const char *cmd;
    int i;

    cmd = CG_Argv(0);

    for (i = 0; cg_consoleCommands[i].name; i++) {
        if (!Q_stricmp(cmd, cg_consoleCommands[i].name)) {
            if (cg_consoleCommands[i].function) {
                cg_consoleCommands[i].function();
            }
            return qtrue;
        }
    }

    return qfalse;
}
