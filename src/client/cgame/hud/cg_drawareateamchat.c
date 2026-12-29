#include "../client_recovered.h"

#include <stdint.h>
#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x300319a0..0x300319f6
//
// One handler of a three-member cgame trap-54 emitter family
//   0x30031940 / 0x300319a0 (this) / 0x30031a00
// dispatched by the command-table trampolines at 0x3003235c/0x3003237e/0x30032391,
// each of which materialises a small context object on its own stack (LEA EAX,
// [ESP+0x18]) and calls the handler with EAX = &ctx and three console/command
// words pushed as (word0, word1, word2). The three siblings are identical in
// shape and differ only in which static 256-byte string buffer they pass as the
// pointer argument (this one passes the buffer at 0x305384e0; the 0x30031940
// sibling passes 0x30538600 and the 0x30031a00 sibling passes 0x30538700).
// Retail UO's CG_AREA_TEAMCHAT owner-draw id and the matching same-module macOS
// symbol establish the original function name CG_DrawAreaTeamChat.
//
// The handler reads two fields from the context object, forms a single-precision
// sum of them, and forwards everything to cgame trap 54 (CG_R_TEXT_PAINT); it returns
// nothing (bare RET, no EAX set).
//
// Register-argument ABI: the context pointer arrives in EAX; word0/word1/word2 are
// the three stack dwords (caller-cleaned, ADD ESP,0xc at the call site).
//
// The trap receives the float sum as a raw 32-bit pattern (FSTP to a stack dword
// that is then PUSHed as an integer word), exactly as the variadic cgame_syscall
// ABI carries floats; we reproduce that by punning the float to its bit pattern.

/*
 * Caller-observed layout of the small context object built by the dispatcher
 * trampolines for the trap-54 handler family. Only the three fields this handler
 * reads are modelled (word0 at +0, coord_lo at +0x4, coord_hi at +0xc); the
 * object is larger (the dispatcher writes several adjacent slots). Exact source
 * type name unresolved.
 */
/* Uses the shared rectDef_t type from client_recovered.h (same layout). */

void CG_DrawAreaTeamChat(rectDef_t *rect, int32_t font, float scale, const vec4_t color)
{
    /* trap_R_Text_Paint is inlined: its float x/y/scale/adjust slots are
     * copied through stack words before the ten pushes. */
    trap_R_Text_Paint(rect->x, rect->h + rect->y, font, scale, color, cg_hudEmitScratchBuffer, 0, 0, 0);
}
