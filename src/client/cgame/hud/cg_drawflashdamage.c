#include "../client_recovered.h"
#include "../globals.h"

#include <math.h>
#include <stddef.h>

// Source: uo_cgame_mp_x86.dll 0x3001a8e0..0x3001a977
//
// CG_DrawFlashDamage — draw the red "took damage" full-screen flash overlay.
//
// DynaSink is a
// Windows networking API name, unrelated to this code; this function is a CoD HUD
// draw. Behavior + call graph resolve it: it gates on cg.snap, uses the
// cg.v_dmg_time/cg.v_dmg_pitch effect state (set to cg.time+500 on
// damage at 0x30034d1e), and paints a red full-screen rect via CG_FillRect. The
// same-module PPC bank lists cgame_mp!CG_DrawFlashDamage among the flash/blend
// draws; this matches its red-flash role (its sibling CG_DrawFlashFade is a
// separate function).
//
// Machine-code proof (entry ESP = E; after SUB ESP,0x14 the frame base is
// S = E-0x14; the 5 arg PUSHes then move ESP to S-0x14, and the color[] locals
// live at S+4..S+0x10):
//
//   MOV EAX,[cg.snap]; SUB ESP,0x14; TEST EAX,EAX; JZ  end   ; no snapshot -> skip
//   MOV EAX,[cg.v_dmg_time]; MOV ECX,[cg.time]
//   CMP EAX,ECX; JLE end                                     ; signed endTime<=now -> skip
//   SUB EAX,ECX; MOV [S+0],EAX; FILD [S+0]                   ; remaining = endTime-cg.time (int)
//   FMUL [0.002 = 1/500]        (0x3007bf28)                 ; remaining/500
//   FMUL [cg.v_dmg_pitch]  (0x3048af10)                 ; * scale (signed)
//   FABS
//   FCOM [5.0] (0x3007bde0); FNSTSW AX; TEST AH,0x41; JNZ keep
//     ; TEST AH,0x41 tests C3|C0 (ST0<=5.0); if set (<=5.0) keep, else clamp:
//   FSTP ST0; FLD [5.0]                                      ; f = min(f, 5.0)
// keep:
//   FMUL [0.2] (0x3007be10)                                  ; * 0.2
//   LEA EAX,[S+4]; PUSH EAX                                  ; &color  (CG_FillRect arg5)
//   PUSH 0x43f50000 (490.0f)                                 ; height
//   PUSH 0x44228000 (650.0f)                                 ; width
//   FMUL [0.7] (0x3007bf24)                                  ; * 0.7   (final alpha)
//   PUSH 0xc1200000 (-10.0f)                                 ; y
//   PUSH 0xc1200000 (-10.0f)                                 ; x
//   FSTP [S+0x10]                                            ; color[3] = alpha
//   MOV [S+4], 0x3e4ccccd (0.2f)                             ; color[0] = 0.2 (red)
//   MOV [S+8], 0                                             ; color[1] = 0.0 (green)
//   MOV [S+0xc], 0                                           ; color[2] = 0.0 (blue)
//   CALL CG_FillRect                                         ; fill (-10,-10,650,490,color)
//   ADD ESP,0x14 (caller-cleaned args); ADD ESP,0x14; RET
//
// Constants in natural form (raw hex kept above for traceability):
//   0.002f = 1/500 (window is 500 ms); 0.2f, 0.7f fade factors; 5.0f alpha cap.
//   Color is (0.2, 0.0, 0.0) — a dark red damage tint.
// The rect (-10,-10,650,490) covers the full virtual 640x480 screen with a 10px
// overscan, so the tint has no visible border.

void CG_DrawFlashDamage(void)
{
    vec4_t col;
    float redFlash;

    if (!cg.snap) {
        return;
    }

    // Signed CMP/JLE on the end time; the difference is FILDed and kept live in
    // st0 through fabs, the 5.0f clamp and both attenuation multiplies.
    if (cg.v_dmg_time > cg.time) {
        redFlash = (float)fabs(cg.v_dmg_pitch * ((cg.v_dmg_time - cg.time) / 500.0f));
        if (redFlash > 5.0f) {
            redFlash = 5.0f;
        }
        col[0] = 0.2f;
        col[1] = 0.0f;
        col[2] = 0.0f;
        col[3] = 0.7f * (redFlash / 5.0f);
        // Full virtual screen with a 10px overscan on every side.
        CG_FillRect(-10.0f, -10.0f, 650.0f, 490.0f, col);
    }
}
