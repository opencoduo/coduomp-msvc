// Source: uo_cgame_mp_x86.dll 0x3003c630..0x3003c742
//
// CG_UpdateShellShockCamera — advance the shellshock screen-blur displacement
// for the current frame. This is the third of the three per-frame sub-updates the
// shellshock dispatcher CG_UpdateShellShock (0x3003c750) fans out to, alongside the
// camera update (0x3003c230) and the mouse-input update
// CG_UpdateShellShockMouse (0x3003c530). It writes the screen-blur amount pair
// cg.shellshockScreenBlurX/Y (0x3048bff0/0x3048bff4) — the same vec2 CG_EndShellShock
// (0x3003c1d0) clears to 0 and the screen-blur draw pass (0x3003b670) reads.
//
// It is pure
// x87 float math that reads a blur-parameter block and a precomputed noise table and
// stores the two screen-blur components. The same-module PPC bank proves the
// CG_UpdateShellShockCamera source identity.
//
// ABI: EAX = duration, EDX = the shellshock parameter block, [ESP+0x18] = elapsed.
// Proven at the sole call site 0x3003c778 (`MOV ESI,elapsed`/`MOV EAX,EDI(duration)`/
// `MOV EDX,EBX(params)`; `PUSH ESI` supplies the stack arg). The caller passes the
// same params base (EBX) it hands the camera and blend updates, so EDX points at the
// same shellshock parameter block; this update reads its decoded first three fields
// (+0x00 int divisor, +0x04 float, +0x08 float). RET is a plain near return; the
// caller cleans the one pushed stack arg (cdecl).
// If remaining <= 0 (JG not
//     taken), both blur components are set to 0 and the function returns (c644..c65c).
//   * frac clamp (c65d..c677): p0 = params->blurDivisor (int, [EDX]). If
//     remaining < p0 then frac = (float)remaining / (float)p0 (FILD/FIDIV), else
//     frac = 1.0f (the FLD of 1.0f at 0x3007bce0 is kept). This is min(rem/p0, 1).
//   * intensity (c677..c68c): smoothstep(frac) * params->blurScale, where
//     smoothstep(t) = t*t*(3 - 2t): FADD ST,ST (2t), FSUBR 3.0f (0x3007be5c),
//     FMUL frac, FMUL frac, then FMUL [EDX+0x8]. Stored to a stack temp.
//   * phase (c68e..c695): (float)elapsed * params->blurRate ([EDX+0x4]).
//   * iphase (c699..c6ab): floor(phase) via the round-half trick — FLD the 0.5-ish
//     double at 0x3007bdb8 (0x3fdfffffff000000 ~= 0.4999999990686774), subtract from
//     phase in double precision, FISTP to int (x87 round-to-nearest => floor).
//   * w = phase - (float)iphase (c6b2..c6b6): the interpolation weight in [0,1).
//   * index = (duration*61 + iphase) & 0x7f (IMUL EAX,EAX,0x3d; ADD; AND 0x7f).
//   * table row (c6c1): LEA EAX,[index*8 + cg_shellshockRandomTable]; each row is an
//     (x,y) float pair (8 bytes), so this addresses row[index]; the two output blocks
//     read a 4-pair window row[index..index+3] (offsets +0..+0x1c).
//   * X block (c6c9..c700): cubic-interpolate the .x components of the 4-pair window
//     against w, multiply by intensity, store to cg.shellshockScreenBlurX.
//   * Y block (c702..c73c): same cubic on the .y components, store to
//     cg.shellshockScreenBlurY. The x87 stack is fully unwound (FSTP ST1/ST0 pops)
//     between and after the blocks.
//
// The cubic is evaluated in the exact operand order the x87 stream uses. For window
// points a,b,c,d (the two inner points b,c bracket the sample) and weight w:
//     A = (d - c) + b - a
//     B = (a - b) - A
//     C = B + A*w
//     D = C*w + (c - a)
//     result = D*w + b
// (= A*w^3 + B*w^2 + (c-a)*w + b), a cubic passing through b at w=0 and c at w=1.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* The Mac cgame (CG_PerturbCamera there) calls CG_EndShellShockCamera
 * (Windows CG_EndShellShockCamera 0x3003c1b0) and CG_CubicInterpolate
 * (0x3003b4d0) on the .x and .y components of the four-pair window; both
 * bodies stay uncalled here because every site inlines them. The helper
 * boundary lets the epilogue POP ESI move ahead of both cubics (0x3c6c8). */

void CG_UpdateShellShockCamera(const shellshock_t *params, int32_t duration, int32_t elapsed)
{
    int32_t remaining;
    float frac;
    float intensity;
    float phase;
    int32_t iphase;
    float w;
    const float (*row)[2];

    remaining = duration - elapsed;
    if (remaining <= 0) {
        CG_EndShellShockCamera();
        return;
    }

    frac = 1.0f;
    if (remaining < params->blurDivisor) {
        frac = (float)remaining / params->blurDivisor;
    }
    intensity = params->blurScale * (frac * frac * (3.0f - 2.0f * frac));

    phase = elapsed * params->blurRate;
    iphase = Script_BiasedRoundToInt(phase);
    w = phase - iphase;
    row = &cg_shellshockRandomTable[(duration * 61 + iphase) & 127];

    cg.shellshockScreenBlurX = CG_CubicInterpolate(w, row[0][0], row[1][0], row[2][0], row[3][0]) * intensity;
    cg.shellshockScreenBlurY = CG_CubicInterpolate(w, row[0][1], row[1][1], row[2][1], row[3][1]) * intensity;
}


