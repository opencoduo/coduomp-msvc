// Source: uo_cgame_mp_x86.dll 0x3003aa70..0x3003ab6d
//
// CG_ReverbCmd — the "cg_reverb"/"reverb"-style console command handler that
// forwards an environmental-reverb request to the engine sound system.
//
// A same-module PPC row
// (cgame_mp.dll!CG_ReverbCmd) corroborates the symbol.
//
// The three argv tokens are consumed in the order 2, 3, 1 (the exact push order
// of the trap_Argv id operands: 0x2 at 0x3003aa9f, 0x3 at 0x3003aac4, 0x1 at
// 0x3003aae9). Each trap_Argv overwrites g_textScratchBuffer, so argv[2] and
// argv[3] must be converted to float BEFORE the next token is fetched; only
// argv[1]'s raw string survives in the buffer to be handed to the trap as the
// reverb-preset name.
//
//   - argv[2] -> float, kept as its raw bit pattern (stored via FSTP float at
//     frame+0xc, then reloaded as an int32 with MOV ECX and forwarded to the
//     trap; the engine reinterprets arg 2 as a float). Modeled with CG_FloatBits.
//   - argv[3] -> float, multiplied by 1000.0f (.rdata 0x3007be88 = 0x447a0000;
//     the adjacent 0x3007be84 holds 0.85f, which this function does NOT load),
//     then rounded to
//     the nearest int with the pervasive x87 FISTP idiom (FADD double 2^-30 =
//     CG_FTOL_EPSILON at .rdata 0x3007be50, then FISTP). Negative results are
//     clamped to 0 (TEST EAX,EAX / JGE at 0x3003ab20..0x3003ab22; the JL arm does
//     XOR EAX,EAX). The >=0 arm at 0x3003ab28 re-rounds the identical value from
//     frame+0x8 (a duplicated-tail codegen of the same round) and yields the same
//     integer.
//   - argv[1] -> left in g_textScratchBuffer and passed as the trap's name arg.
//
// Final trap (0x3003ab60): cgame_syscall(0xdd, g_textScratchBuffer,
//   CG_FloatBits(argv2), roundedArgv3). The two RETs each restore the 0x1c-byte
// local frame (ADD ESP,0x1c) after cleaning their own pushed args (caller-clean).

#include "client/cgame/client_recovered.h"
#include "reference_client_crt.h"
#include "client/cgame/globals.h"

/* windef max: the rounding is evaluated again on the winning path (Q15). */
#define CG_REVERB_MAX(a, b) (((a) > (b)) ? (a) : (b))

void CG_ReverbCmd(void)
{
    int argc;
    float reverbLevel;
    float fadeTime;
    const char *roomType;

    argc = trap_Argc();
    if (argc != 4) {
        CG_Printf("ERROR: CG_ReverbCmd called with %i args (should be 4)\n", argc);
        return;
    }
    reverbLevel = atof(CG_Argv(2));
    fadeTime = atof(CG_Argv(3));
    roomType = CG_Argv(1);
    trap_MSS_SetEnvironmentEffects(roomType, reverbLevel,
                                   CG_REVERB_MAX(0, Script_RoundToNearestInt(fadeTime * 1000.0f)));
}
