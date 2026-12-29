// Source: uo_cgame_mp_x86.dll 0x30046a40..0x30046ba7

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawWeapSlotBinding (0x30046a40)
 *
 * Draws the "which key selects this weapon slot" hint for one entry of the
 * weapon-select HUD: it looks up the key currently bound to the slot's
 * "weaponslot <name>" command and emits two overlapping 2D draw elements
 * (cgame trap 54) that render the key label, then resets the 2D draw color
 * (trap 72 / trap_R_SetColor).
 *
 * That
 * is a server-side game_mp script command (script_objectives.c) taking no args and
 * mutating objective state; it was assigned purely by a byte-size match (win 0x167
 * vs corpus 0x168), which the naming rules forbid. This function does no objective
 * work: it formats va("weaponslot %s", bg_weaponSlotNames[slot]), resolves the bound
 * key string via BindingFromName, and issues cgame draw traps 54/54/72. It is a
 * client cgame HUD helper. The name below reflects that proven behavior; the exact
 * original CoD symbol is unresolved (no cgame syscall-id/name table recovered).
 *
 * ABI (i386), proven from the machine code and the sole caller at 0x30047320:
 *   - params  : a pointer in EDI to a small draw-params struct (only +0x0c is
 *               read, a float forwarded verbatim into both draw blocks); a slot
 *               index in ECX; and two stack floats. The caller sets EDI = &local,
 *               ECX = slot index, then pushes x then 8.0f (so x = stack arg 0,
 *               y = stack arg 1 = 8.0f at the observed call).
 *   - The body runs SUB ESP,0x30 / PUSH ESI at entry and unwinds with
 *     ADD ESP,0x54 / POP ESI / ADD ESP,0x30 / RET (caller-cleaned, no RET imm).
 *
 * Key-string lookup:
 *   name = bg_weaponSlotNames[slot]         (MOV EAX,[ECX*4 + 0x30084310])
 *   text = va(cg_weaponSlotCvarNameFormat, name)        (PUSH name; PUSH fmt; CALL va;
 *                                            ADD ESP,8 cleans only these two)
 *   key  = BindingFromName(text, 1)         (EAX = text in; the leftover PUSH 1 is
 *                                            firstKeyOnly; const char * out in EAX)
 *
 * The two trap-54 draws share the same fixed 10-dword shape (id + 9 args), proven
 * push-by-push:
 *   cgame_syscall(54, xBits, yBits, 5, 0.25f, &block, key, 6.0f, 0, 0)
 * with the float args forwarded as raw 32-bit words (the i386 code FSTPs each into
 * a stack slot and PUSHes the dword; CG_FloatBits reproduces that exactly).
 *
 *   draw 1 (0x30046afb): x = paramX + 1.0f
 *                        y = paramY + 1.0f - 4.0f + 9.6f  ( = paramY + 6.6f )
 *                        block = { 0.0f, 0.0f, 0.0f, params->f0c, 1,1,1,1 }
 *   draw 2 (0x30046b8d): x = paramX               (no +1.0 bias)
 *                        y = paramY - 4.0f + 9.6f  ( = paramY + 5.6f )
 *                        block = { 1.0f, 1.0f, 1.0f, params->f0c, 1,1,1,1 }
 *
 * The 8-dword block is the text colour (alpha params[3], read once at entry)
 * followed by the inlined CG_DrawStringExt default white colour, whose
 * initialisation retail keeps although the colour argument is never NULL.
 *
 * Float .rdata constants used (dumped at their exact addresses):
 *   0x3007bce0 = 1.0f, 0x3007be40 = 4.0f, 0x3007c080 = 9.600000381f
 * Immediate float words: 0x40c00000 = 6.0f, 0x3e800000 = 0.25f, 0x3f800000 = 1.0f.
 *
 * Final: cgame_syscall(72, params) — trap_R_SetColor (CG_R_SETCOLOR) with the EDI
 * pointer as its single argument, resetting/setting the 2D draw color after the
 * two draws (PUSH EDI; PUSH 0x48; CALL cgame_syscall; ADD ESP,8).
 */

/* Mac CG_DrawWeapSlotBinding: two CG_DrawStringExt calls (Mac
 * CG_DrawStringExt) with a 6x12 cell, no style and no 640 rescale, inlined here
 * as retail does (0.25f = 12/48 and 9.6f = 12*0.8f are folded). */
#define CG_WSHINT_CHAR_WIDTH 6.0f
#define CG_WSHINT_CHAR_HEIGHT 12.0f

/* Mac parameter order (slot r3, x f1, y f2, color r6; DrawWeaponSelect +0x7c4..0x7d4). */
void CG_DrawWeapSlotBinding(int32_t slot, float x, float y, const vec4_t color)
{
    vec4_t textColor;
    const char *binding;

    textColor[3] = color[3];
    binding = BindingFromName(va(cg_weaponSlotCvarNameFormat, BG_GetWeaponSlotNameForIndex(slot)), qtrue);

    textColor[0] = 0.0f;
    textColor[1] = 0.0f;
    textColor[2] = 0.0f;
    CG_DrawStringExt(textColor, 0, 1, x + 1.0f, y + 1.0f - 4.0f, (void *)binding, CG_WSHINT_CHAR_WIDTH,
                            CG_WSHINT_CHAR_HEIGHT, 0);

    textColor[0] = 1.0f;
    textColor[1] = 1.0f;
    textColor[2] = 1.0f;
    CG_DrawStringExt(textColor, 0, 1, x, y - 4.0f, (void *)binding, CG_WSHINT_CHAR_WIDTH,
                            CG_WSHINT_CHAR_HEIGHT, 0);

    trap_R_SetColor(color);
}
