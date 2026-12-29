// Source: uo_cgame_mp_x86.dll 0x30029f70..0x30029ffa

#include "../client_recovered.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "reference_static_assert.h"

/*
 * CG_DrawHudElemString — a member of the CG_R_TEXT_PAINT (cgame trap 54, a 2D
 * draw/text service) emitter family. It computes the vertically aligned text
 * baseline for a draw item, then hands the item to the engine via
 * cgame_syscall(54, ...). The exact name is anchored by the same-module Mac
 * traceback symbol order. Both callers (0x3002a351 and 0x3002a38b, inside
 * FUN_3002a310) build a cgAlignedDrawItem on the stack, load its address into EAX,
 * pass their own `this` object in EDX (the alignment context), and push a single
 * cdecl string-pointer word.
 *
 * ABI (register in/out): item pointer in EAX, align-context pointer in EDX; one
 * cdecl stack word (stringArg) follows. The function ends in a plain RET — it does
 * NOT clean the incoming stack arg; the caller (add esp,4 at 0x3002a35e /
 * 0x3002a390) cleans it. The in-body ADD ESP,0x38 unwinds this frame's
 * SUB ESP,0x10 plus the ten dwords pushed for the syscall.
 *
 * Machine-code proof of the aligned coordinate (x87, single precision throughout):
 *   30029f73 MOV [ESP],item->fontHeight        (spill float @ +0x28 into local L0)
 *   30029f79 MOV ECX, ctx->alignMode       (dword @ EDX+0x18)
 *   30029f7c SUB ECX,0 ; JZ  case TOP (0)
 *   30029f81 DEC ECX   ; JZ  case MIDDLE (1)
 *   30029f84 DEC ECX   ; JZ  case BOTTOM (2)
 *   default : FLD [0x3007bcec]  -> 0.0f          (floatZero)
 *   BOTTOM : FLD item->height ; FADD item->y ; FSUB L0
 *   MIDDLE : FLD item->height ; FSUB L0 ; FMUL 0.5f ; FADD item->y
 *   TOP    : FLD item->y
 *   merge  : FADD item->fontHeight
 * so the text baseline per mode is:
 *   TOP    : y + fontHeight
 *   MIDDLE : y + (height + fontHeight) * 0.5
 *   BOTTOM : y + height
 *   other  : fontHeight
 * (The FLD/FADD/FSUB operand at ESP is the item->fontHeight spill, because ESP has not
 *  moved between the spill at 30029f76 and these reads at 30029f95/30029f9d.)
 *
 * The coordinate is forwarded through a 32-bit syscall dword as its float bit
 * pattern (FSTP into the argument slot; no FILD/int conversion).
 *
 * Argument-vector proof (push order reversed = call order), frame base F = ESP
 * after SUB ESP,0x10; return addr @ F+0x10, first stack arg @ F+0x14:
 *   FSTP [F+0x8]                 coordinate bits -> scratch (via ESP+0xc after PUSH 3)
 *   PUSH 0x36                    -> arg0 = 54 (CG_R_TEXT_PAINT)
 *   PUSH item->xBits (EAX+0x0)   -> arg1
 *   PUSH coordBits   (F+0x8)     -> arg2
 *   PUSH item->font (EAX+0x20) -> arg3
 *   PUSH item->fontScaleBits (EAX+0x24) -> arg4
 *   PUSH &item->color[0] (EAX+0x30 via LEA) -> arg5 (RGBA color block address)
 *   PUSH stringArg   (F+0x14)    -> arg6
 *   PUSH item->fontWidthBits (EAX+0x2c) -> arg7
 *   PUSH 0x0                     -> arg8
 *   PUSH 0x3                     -> arg9
 *
 * Float constants: 0.5f lives at rdata 0x3007bce8 (floatOneHalf,
 * stored as a uint32 bit pattern shared 155x) and 0.0f at rdata 0x3007bcec
 * (floatZero, a widely shared zero dword read here as a float).
 * They are the CENTER-mode 0.5 scale and the default-mode 0.0 respectively; read
 * as floats via memcpy from the shared bit-pattern globals to preserve their
 * canonical rdata identity.
 */

/* Provenance offset asserts for the two provisional descriptor structs. The item
 * carries char* fields (label @ +0x10, text @ +0x18, added when
 * CG_DrawSingleHudElem was
 * reconstructed), so offsets past +0x10 only match the 32-bit target ABI; guard
 * those against 4-byte pointer width. */
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_80, offsetof(cgAlignedDrawItem, x) == 0x00); /* "item.x @ +0x00" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_81, offsetof(cgAlignedDrawItem, y) == 0x04); /* "item.y @ +0x04" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_82, offsetof(cgAlignedDrawItem, height) == 0x0c); /* "item.height @ +0x0c" */
#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ == 4
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_84, offsetof(cgAlignedDrawItem, font) == 0x20); /* "item.font @ +0x20" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_85, offsetof(cgAlignedDrawItem, fontScale) == 0x24); /* "item.fontScale @ +0x24" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_86, offsetof(cgAlignedDrawItem, fontHeight) == 0x28); /* "item.fontHeight @ +0x28" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_88, offsetof(cgAlignedDrawItem, fontWidth) == 0x2c); /* "item.fontWidth @ +0x2c" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_90, offsetof(cgAlignedDrawItem, color) == 0x30); /* "item.color @ +0x30" */
#endif
REFERENCE_STATIC_ASSERT(cg_drawhudelemstring_92, offsetof(hudElem_t, alignY) == 0x18); /* "hudElem.alignY @ +0x18" */

/* 0x30029f30..0x30029f64: alignment-only sibling used by the HUD setup path.
 *
 * Returns UNROUNDED st(0): every one of the four branches RETs straight off the
 * x87 stack with no FSTP (0x30029f3e/f44, 0x30029f45..f4f, 0x30029f50..f60,
 * 0x30029f61/f64) -- the house `long double` idiom for a raw-st0 return. A float
 * return type would insert a round-to-float at each `return` that the DLL does
 * not perform. CG_DrawHudElemClock (0x3002a000) inlines it through the
 * client_recovered.h prototype. */
// Source RVA: 0x30029f30
float CG_HudElemAlignY(const hudElem_t *elem, const cgAlignedDrawItem *item, float height)
{
    switch (elem->alignY) {
    case HUDELEM_ALIGN_START:
        return item->y;
    case HUDELEM_ALIGN_CENTER:
        return (item->height - height) * 0.5f + item->y;
    case HUDELEM_ALIGN_END:
        return item->height + item->y - height;
    default:
        return 0.0f;
    }
}

void CG_DrawHudElemString(hudElem_t *elem, cgAlignedDrawItem *item, const char *string)
{
    float y;

    y = CG_HudElemAlignY(elem, item, item->fontHeight) + item->fontHeight;
    trap_R_Text_Paint(item->x, y, item->font, item->fontScale, item->color, string, item->fontWidth, 0, 3);
}
