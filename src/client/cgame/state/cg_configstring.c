// Source: uo_cgame_mp_x86.dll 0x3002c990..0x3002c9bd
//
// CG_ConfigString(int index) — return the config string for a gameState index.
//
// This is not a server script
// string allocator: the machine code passes the exact format string
// "CG_ConfigString: bad index: %i" (cg_configStringBadIndexFmt @0x30077d90) to
// the cgame error emitter on an out-of-range index, then indexes the cgame
// gameState_t config-string tables. That is the id-Tech/CoD CG_ConfigString
// accessor. Name resolved by behavior + the referenced error string, not size.
//
// Note the bounds check only *reports* an out-of-range index via
// CG_Error and then falls through to the (unbounded) table lookup —
// the ADD/MOV are reached on every path. This matches the original Q3/CoD
// CG_ConfigString, which relies on Com_Error to not return.
//
// 0x30440a00 = cgs.gameState.stringOffsets[2048] (int32 byte-offsets),
// 0x30442a00 = cgs.gameState.stringData (packed string heap); their 0x2000-byte
// separation proves MAX_CONFIGSTRINGS == 2048. The layout and dimensions come
// from the shared game_state_types.h boundary included by globals.h; the
// function declarations remain in client_recovered.h.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

const char *CG_ConfigString(int index)
{
    // TEST ESI,ESI / JL  ;  CMP ESI,0x800 / JL  — both compares are signed.
    // Out of [0, MAX_CONFIGSTRINGS) reports the bad index, then still proceeds
    // to the lookup (fallthrough), exactly as the machine code does.
    if (index < 0 || index >= MAX_CONFIGSTRINGS) {
        CG_Error(cg_configStringBadIndexFmt, index);
    }

    // MOV EAX,[ESI*4 + 0x30440a00] ; ADD EAX,0x30442a00
    return &cgs.gameState.stringData[cgs.gameState.stringOffsets[index]];
}
