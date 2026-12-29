// Source: uo_cgame_mp_x86.dll 0x30038430..0x300384b7
//
// CG_ParseWolfinfo — register the "config value" cvars from the gameState
// config-string table exactly once.
//
// The body has nothing to do with a
// rectangle parse: it loops over config strings and issues trap_Cvar_Set
// (cgame_syscall id 9) name/value pairs, guarded by an init-once flag. The name
// is the Mac PowerPC traceback symbol, whose body makes the same calls.
//
// Machine-code shape:
//   - 0x30038430  guard: MOV EAX,[cgs.localServer]; TEST; JNZ ret.
//   - EDI is the value config-string index, initialized to 0x115 (277 =
//     CS_CONFIGVALUE_VALUES) and incremented each iteration.
//   - EBX is a walk cursor initialized to &cgs.gameState.stringOffsets[277]
//     (0x30440e54) and stepped by 4 (one int32 offset slot) each iteration, so
//     [EBX]      == cgs.gameState.stringOffsets[EDI]        (value cfg offset)
//     [EBX-0x200]== cgs.gameState.stringOffsets[EDI-0x80]   (name  cfg offset)
//     (0x200/4 == 0x80 == 128 == CS_CONFIGVALUE_VALUES - CS_CONFIGVALUE_NAMES).
//   - Each config-string pointer is formed as
//     &cgs.gameState.stringData[cgs.gameState.stringOffsets[cfg]] (data base
//     0x30442a00), which is the inlined CG_ConfigString body, including its
//     out-of-range CG_Error("CG_ConfigString: bad index: %i", cfg)
//     (bounds [0,0x800); the error is emitted but execution falls through).
//   - Stops at the first empty (leading-NUL) name string; otherwise runs the
//     full 128-entry range. Loop condition at 0x300384ab: continue while
//     (EDI - 0x115) < 0x80 (signed), i.e. up to CS_CONFIGVALUE_COUNT iterations.
//
// Callee-cleanup / register-arg details are i386 ABI, recorded here, not source.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

void CG_ParseWolfinfo(void)
{
    int i;
    const char *name;

    /* 0x30038430: run-once guard. */
    if (cgs.localServer != 0) {
        return;
    }

    /* 0x3003843b..0x300384b1: copy each named config value into its cvar until
     * the first empty name. Both CG_ConfigString calls are inlined. */
    for (i = 0; i < CS_CONFIGVALUE_COUNT; i++) {
        name = CG_ConfigString(CS_CONFIGVALUE_NAMES + i);
        if (!name[0]) {
            break;
        }
        trap_Cvar_Set(name, CG_ConfigString(CS_CONFIGVALUE_VALUES + i));
    }
}
