// Source: uo_cgame_mp_x86.dll 0x3001ce40..0x3001cf06

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>

/*
 * CG_DrawStringExt (0x3001ce40) — a fixed-arity cgame 2D-draw emitter that
 * issues the unresolved-service cgame trap 54 (CG_R_TEXT_PAINT) with the same 10-arg
 * draw frame as the sibling emitters CG_EmitTrap54Draw (0x3001cf10) and
 * CG_Trap54DrawElement (0x3001cff0). Compared with those, this variant adds two
 * caller-controlled behaviors carried in registers: an optional UnresolvedFunction_3001c4c0
 * screen-space rescale of the x / width / y coordinates (division by
 * cgs.screenXScale / cgs.screenYScale) and an optional default white color.
 *
 * Custom register+stack ABI (proven from the two call sites 0x3001ade1 and
 * 0x3002afc8, and from the entry instruction stream):
 *   EAX (reg)  : mode flag. NEG EAX; SBB EAX,EAX; AND EAX,3 maps it to
 *                (EAX == 0 ? 0 : 3) for the trailing trap argument (arg9).
 *   EDX (reg)  : adjust flag. TEST EDX,EDX selects the coordinate transform:
 *                EDX == 0 -> divide x / width / y by cgs.screenXScale/Yscale
 *                (the UnresolvedFunction_3001c4c0 rescale, inlined); EDX != 0 -> pass raw.
 *   ECX (reg)  : color. Nonzero -> use ECX as the vec4 color pointer (arg5);
 *                zero -> point arg5 at a local white {1,1,1,1} instead.
 *   [E+0x04] x      : x coordinate (rescaled by 1/screenXScale when EDX == 0).
 *   [E+0x08] y      : y coordinate; forms sum = height*0.8f + y.
 *   [E+0x0C] handle : opaque dword forwarded verbatim (arg6; a text/shader handle).
 *   [E+0x10] width  : width (rescaled by 1/screenXScale when EDX == 0), -> arg7.
 *   [E+0x14] height : height; feeds sum (height*0.8f) and the scale height/48.0f
 *                     (rescaled by 1/screenYScale when EDX == 0), -> arg4.
 *   [E+0x18] extra  : opaque dword forwarded verbatim (arg8).
 * (E = entry ESP; the SUB ESP,0x10 prologue allocates the local white color vec4
 * plus scratch. The trailing ADD ESP,0x38 unwinds the 10 pushed trap dwords and
 * the 0x10 prologue frame together, then a plain RET — no callee cleanup of the
 * caller stack args, matching both callers' own ADD ESP after the CALL.)
 *
 * Outgoing trap frame, proven by simulating the interleaved PUSH/MOV stores
 * (ascending memory = argument order, id first):
 *   arg0 = 54                         (PUSH 0x36)
 *   arg1 = x                          ([E+4], /screenXScale when EDX==0)
 *   arg2 = height*0.8f + y            (FLD [E+0x14]; FMUL 0.8f; FADD [E+8];
 *                                      /screenYScale when EDX==0)   (Z)
 *   arg3 = 5                          (PUSH 5)
 *   arg4 = height/48.0f               (FLD [E+0x14]; FMUL 1/48; /screenYScale
 *                                      when EDX==0)                 (Y)
 *   arg5 = &color                     (ECX, or &local white)
 *   arg6 = handle                     ([E+0xC], verbatim)
 *   arg7 = width                      ([E+0x10], /screenXScale when EDX==0) (X)
 *   arg8 = extra                      ([E+0x18], verbatim)
 *   arg9 = (EAX==0 ? 0 : 3)           (NEG/SBB/AND 3)
 *
 * All float arguments are forwarded to the variadic trap as their raw 32-bit
 * dword bit patterns (the i386 code FSTPs a 4-byte float then PUSHes/MOVes the
 * word, never promoting to double); CG_FloatBits reproduces that exactly.
 *
 * The x87 divide-by-scale idiom (FLD 1.0f; FDIV screenXScale; FMUL coord) computes
 * coord * (1.0f/scale), written as an explicit per-axis reciprocal. 1.0f is the
 * shared .rdata constant at 0x3007bce0. The 0.8f and 1/48 multipliers are the
 * .rdata constants at 0x3007bdf0 (0x3f4ccccd) and 0x3007bf04 (0x3caaaaab).
 *
 * That is a server-side vehicle path-init routine; this function has
 * no vehicle/path state, takes screen coordinates in a custom register+stack ABI,
 * and dispatches the cgame VM 2D-draw syscall (trap 54) through *0x30085e9c. The
 * match was a pure size collision (0xc6) with no behavioral basis (the contract
 * forbids size-based naming). The engine service behind trap 54 is unproven (no
 * cgame syscall-id table recovered), so the function and the trap keep honest
 * role/id names, matching the existing CG_EmitTrap54Draw documentation.
 */

/* Fixed CG_R_TEXT_PAINT draw parameters, proven from the pushed immediates. */
enum {
    CG_DRAW54_STYLE     = 5, /* PUSH 5  (arg3) style/font id                    */
    CG_DRAW54_MODE_ON   = 3, /* NEG/SBB/AND 3 result when the mode flag is set  */
    CG_DRAW54_MODE_OFF  = 0  /* result when the mode flag is zero               */
};

/* Q3 PASSFLOAT: its local temp gives the inlined copies (CG_DrawScriptUsage,
 * CG_DrawSoundOverlay) retail's per-argument store/reload schedule. */
void CG_DrawStringExt(const vec_t *color, int modeFlag, int adjustFlag,
                             float x, float y, void *handle,
                             float width, float height, int32_t extra)
{
    vec4_t whiteColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    float scale;
    float xScale;
    float yScale;

    /* 0.8f (0x3007bdf0) baseline offset; the /48.0f is emitted as the 1/48
     * multiply at 0x3007bf04. */
    y += height * 0.8f;
    scale = height / 48.0f;

    /* The screen rescale divides once per axis (1.0f / scale) and multiplies the
     * coordinates by the reciprocal. */
    if (!adjustFlag) {
        xScale = 1.0f / cgs.screenXScale;
        x *= xScale;
        yScale = 1.0f / cgs.screenYScale;
        y *= yScale;
        width *= xScale;
        scale *= yScale;
    }

    if (!color) {
        color = whiteColor;
    }

    /* Through the trap wrapper, as CG_DrawBigString (same inlined code);
     * the inlined wrapper also gives retail's LTCG compile pass (float pool). */
    trap_R_Text_Paint(x, y, CG_DRAW54_STYLE, scale, color, (const char *)handle, width, extra,
                      modeFlag ? CG_DRAW54_MODE_ON : CG_DRAW54_MODE_OFF);
}
