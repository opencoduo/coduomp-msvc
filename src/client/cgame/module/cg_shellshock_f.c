#include "../client_recovered.h"
#include "../globals.h"

#include <stdlib.h>
#include <stdint.h>

// Source: uo_cgame_mp_x86.dll 0x300174b0..0x3001758e
//
// CG_ShellShock_f: the console-command handler for "cg_shellshock". It is one of
// the "_f" command callbacks dispatched by CG_ConsoleCommand (0x300178c0); it
// takes no arguments and reads the command tokens through the trap_Arg* syscalls.
//
// Behavior (proven instruction-by-instruction):
//   - argc = trap_Argc().
//     * argc == 2: use the currently-loaded shellshock cvars; token 1 is the
//       <duration> in seconds.
//     * argc == 3: token 2 is a <filename?>; load "scripts/<filename>.shock"
//       first (CG_LoadShellShockCvars). If that load fails, do nothing further; if it
//       succeeds, fall through to the argc==2 body (token 1 = <duration>).
//     * otherwise: print the usage string and return.
//   - In the argc==2 body it reads token 1 into a 256-byte buffer via
//     trap_Argv(1, ...), converts it to seconds with atof, rounds
//     (seconds * 1000) to an integer millisecond duration, resolves the loaded
//     cg_shock_* cvars into the manual shellshock parameter block
//     cgs.shellshocks[0] (CG_SetShellShockParmsFromCvars), and arms the effect by
//     recording the current cg.time as cg.shellShockStartTime and the rounded
//     duration as cg.shellShockDuration. The scene reader (0x30042160) then plays
//     the manual shellshock from these three globals.
// The
// name is proven by the emitted usage string
// "USAGE: cg_shellshock <duration> <filename?>\n" (0x30076978), the optional
// CG_LoadShellShockCvars("scripts/%s.shock") call, and the arming of the shellshock
// start-time/duration globals consumed by the scene reader.
//
// /GS notes: this function owns a 256-byte stack buffer, so MSVC emits the
// stack-cookie prologue (MOV EAX,[__security_cookie]; MOV [ESP+0x120],EAX) and
// the __security_check_cookie epilogues. Those are compiler-generated protection
// code, not source statements; the source body is the argc dispatch below.
//
// Float->int millisecond idiom (0x3001753c..0x3001755b): the machine code does
//   FMUL float 1000.0        ; ST(0) = atof(token)*1000  (single precision)
//   FSTP float [ESP+0xc]     ; round the product to 32-bit float
//   FLD  float [ESP+0xc]
//   FADD double 9.3132257e-10 ; += 2^-30 nudge
//   FISTP dword [ESP+0x8]    ; store rounded-to-nearest int32 ms
// i.e. duration_ms = lrint((float)(atof(token) * 1000.0f) + 2^-30) under the
// default round-to-nearest FPU mode. This is the inlined Script_RoundToNearestInt.

/* 0x3007be88 .rdata: the seconds->milliseconds scale, a 32-bit float 1000.0. */
#define CG_MS_PER_SECOND 1000.0f

void CG_ShellShock_f(void)
{
    char token[256];
    float seconds;
    int duration;

    switch (trap_Argc()) {
    case 3:
        /* argv[2] names a "scripts/<name>.shock" file to load first. */
        trap_Argv(2, token, sizeof(token));
        if (!CG_LoadShellShockCvars(token)) {
            return;
        }
        /* fall through */
    case 2:
        trap_Argv(1, token, sizeof(token));
        seconds = atof(token);
        duration = Script_RoundToNearestInt(seconds * CG_MS_PER_SECOND);
        CG_SetShellShockParmsFromCvars(&cgs.shellshocks[0]);
        cg.shellShockStartTime = cg.time;
        cg.shellShockDuration = duration;
        break;
    default:
        CG_Printf("USAGE: cg_shellshock <duration> <filename?>\n");
        break;
    }
}
