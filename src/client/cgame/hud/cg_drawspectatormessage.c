// Source: uo_cgame_mp_x86.dll 0x3001bd50..0x3001bed8
//
// CG_DrawSpectatorMessage — draw the spectator "follow" key-hint HUD: up to
// three bottom-of-screen text lines that tell a spectator who is following a player
// which keys advance to the next/previous player and which stops following. Each
// line is "<localized label>: <bound key(s)>" (built with va(label, keyString)),
// drawn white at x=240, font scale 0.2083, stacked down y=416/426/436 via the 2D
// text-draw trap trap_R_Text_Paint (id 54).
//
// Gates (both must pass or the function returns immediately):
//   1. cg_descriptiveText.integer (.data 0x3052f6ac) — a cvar-integer mirror read
//      as a boolean enable flag. `if (!cg_descriptiveText.integer) return;`
//      (MOV EAX,[0x3052f6ac]; TEST EAX,EAX; JZ end at 0x3001bd53/bd58/bd7a).
//   2. cg.snap->ps.playerStateFlags (cg.snap = 0x30459160, field +0x18) must carry
//      at least one of the follow bits: `if (!(flags & 0x300000)) return;`
//      (TEST [EAX+0x18],0x300000; JZ end at 0x3001bd85/bd8c).
//
// After the gates it refreshes the UI key-binding cache (Controls_GetConfig,
// 0x30056790) so the key strings it is about to render reflect the live bindings.
//
// The three lines (each guarded by a distinct playerState flag bit):
//   A. flags & 0x100000  -> label CGAME_FOLLOWNEXTPLAYER, key of "+attack",       y=416
//   B. flags & 0x100000  -> label CGAME_FOLLOWPREVIOUSPLAYER, key of "toggle cl_run", y=426
//      (lines A+B share the 0x100000 branch; if it runs, the running y for line C
//       is advanced to 436, otherwise line C keeps y=416.)
//   C. flags & 0x200000  -> label CGAME_FOLLOWSTOP, key of "toggle cl_run" (or, if
//      that is unbound, "+speed"), y = running y (436 if A/B ran, else 416).
//
// Per-line key lookup (GetKeyBindingLocalizedString, 0x30056b40; register-split ABI
// EAX=&outStr, ECX=command): it fills `keyStr` with the human-readable name of the
// key(s) bound to the command and returns the bound-key count. When the command is
// unbound (count == 0) the machine code overwrites the outStr slot with the command
// literal itself (MOV [ESP],cmd), so the hint falls back to showing the raw command
// token rather than an empty/garbage string. Line C additionally treats a fully
// unbound pair (both "toggle cl_run" and "+speed" return 0) as "skip line C".
//
// The label is localized via CG_SafeTranslateString_Internal("cgame", "CGAME_FOLLOW..."), and
// va(label, keyStr) formats the label (a printf-style format string with one %s
// slot) against the bound key name. The result is drawn with trap_R_Text_Paint's 9-word
// vector (x, y, 0, scale, &color, text, 0, 0, style=3) where &color points at the
// 4-float white RGBA {1,1,1,1} built on the stack at entry.
//
// Name from the Mac symbol. The gate
// global 0x3052f6ac is renamed cg_descriptiveText.integer (its sole DLL reference
// is this read); the exact cvar name is unproven.
//
// Float precision: every coordinate/scale/color constant is a raw 32-bit float
// immediate forwarded verbatim to the variadic trap; passed through CG_FloatBits so
// the bit pattern is reproduced exactly (no double promotion), matching the family.
//   0x43700000 = 240.0f (x)   0x43d00000 = 416.0f   0x43d50000 = 426.0f
//   0x43da0000 = 436.0f       0x3e555555 = 0.20833333f (scale)  0x3f800000 = 1.0f
//
// ABI: plain __cdecl, void(void). SUB ESP,0x18 reserves the frame (outStr slot at
// [ESP+0], the running y at [ESP+4], and the 4-float white color at [ESP+8..0x14]);
// each draw block pushes 8 bytes of va args + 0x24 of trap args and balances them
// with ADD ESP,0x2c (va is cdecl caller-clean); ADD ESP,0x18 / RET closes the frame.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

// Text style/flags constant passed as trap_R_Text_Paint's final word for every line.
#define FOLLOW_HINT_TEXT_STYLE 3

/* Retail 0x3001bd50 (raw-equal). Mac CG_DrawSpectatorMessage: the same
 * Controls_GetConfig, key lookups, CG_SafeTranslateString, va and
 * trap_R_Text_Paint calls, and Mac CG_Draw2D calls it after the scoreboard
 * test, where retail CG_Draw2D calls 0x3001bd50. */
void CG_DrawSpectatorMessage(void)
{
    float color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    char *str;
    const char *label;
    const char *text;
    float y;
    /* The bound commands named first (same code; retail emits the four
     * command strings ahead of the three labels). */
    const char *nextCommand = "+attack";
    const char *previousCommand = "+melee";
    const char *stopCommand = "toggle cl_run";
    const char *stopAltCommand = "+speed";

    if (!cg_descriptiveText.integer) {
        return;
    }
    if (!(cg.snap->ps.playerStateFlags & 0x300000)) {
        return;
    }

    Controls_GetConfig();

    y = 416.0f;
    if (cg.snap->ps.playerStateFlags & 0x100000) {
        if (!GetKeyBindingLocalizedString(nextCommand, &str)) {
            str = (char *)nextCommand;
        }
        label = CG_SafeTranslateString("CGAME_FOLLOWNEXTPLAYER");
        text = va(label, str);
        trap_R_Text_Paint(240.0f, 416.0f, 0, 0.20833333f, color, text, 0, 0, FOLLOW_HINT_TEXT_STYLE);
        if (!GetKeyBindingLocalizedString(previousCommand, &str)) {
            str = (char *)previousCommand;
        }
        label = CG_SafeTranslateString("CGAME_FOLLOWPREVIOUSPLAYER");
        text = va(label, str);
        trap_R_Text_Paint(240.0f, 426.0f, 0, 0.20833333f, color, text, 0, 0, FOLLOW_HINT_TEXT_STYLE);
        y = 436.0f;
    }

    if (cg.snap->ps.playerStateFlags & 0x200000) {
        if (!GetKeyBindingLocalizedString(stopCommand, &str) && !GetKeyBindingLocalizedString(stopAltCommand, &str)) {
            return;
        }
        label = CG_SafeTranslateString("CGAME_FOLLOWSTOP");
        text = va(label, str);
        trap_R_Text_Paint(240.0f, y, 0, 0.20833333f, color, text, 0, 0, FOLLOW_HINT_TEXT_STYLE);
    }
}
