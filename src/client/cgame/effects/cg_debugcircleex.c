// Source: uo_cgame_mp_x86.dll 0x3001db70..0x3001dc8e
//
// CG_DebugArc — draw a debug circle/arc as a 16-point fan connected by 15
// debug lines. Around `center`, it lays down 16 points on a circle of the given
// `radius`, sweeping from `startAngle` to `endAngle`, then issues one
// CG_ADD_DEBUG_LINE (cgame trap 202) per adjacent point pair in `color`.
//
// The mechanical pre-hint `script_func_radiusdamage` is REJECTED: that name is a
// pure size match (win 0x11e == matched 0x11e) against a game_mp_uo server script
// builtin, and this function does no damage — it computes sin/cos ring points and
// calls the debug-line trap. It sits immediately after CG_DebugBox (0x3001d970)
// in the same debug-draw cluster; the same-module PPC bank (cgame_mp.dll) lists
// CG_DebugArc / CG_DebugArc / CG_DebugBox as neighbors. The explicit
// start/end angle range (the "Ex" arc bounds) plus the 16-point sin/cos ring name
// this the circle/arc variant CG_DebugArc. Name is role-derived from the PPC
// bank + behavior; exact spelling (Circle vs CircleEx vs Arc) not binary-proven.
//
// Register-arg ABI (this i386 build): `center` arrives in EAX (moved to ESI and
// read as center[0..2]); `flag` arrives in EBX. Neither is written by this
// function — EBX is forwarded unchanged as the last trap argument (the caller,
// 0x3000cd9a, sets EBX=1 just before the call). The remaining arguments come on
// the stack (radius, startAngle, endAngle, color, param); the call site cleans 5
// dwords (ADD ESP,0x14). Modeled as ordinary leading register parameters, exactly
// as CG_DebugBox (0x3001d970) models its EAX/EDX/EBX/EDI register args.
//
// Angle-range normalization (0x3001db76..0x3001dbcf):
//   angleStep = (endAngle - startAngle) * (1/15)    // 0x3007bed8 = 0.06666667
//   FST saves angleStep, FCOMP vs 0.0 (0x3007bcec), FNSTSW/TEST AH,5/JP.
//   The JP (parity) branch is the compiler's `fcom` "not below" test: it SKIPS the
//   recompute when angleStep >= 0 (or unordered). So the recompute runs only when
//   angleStep < 0.0 — i.e. endAngle < startAngle. It then folds startAngle by one
//   turn (startAngle -= 360.0, 0x3007bd54) so the sweep goes positive:
//   angleStep = (endAngle - startAngle) * (1/15).
//
// Point-build loop (0x3001dbf0..0x3001dc57, EDI = i = 0..15, 16 points):
//   angle = ((i * angleStep) + startAngle) * PI * (1/180)
//           // FMUL 0x3007bd88 (PI), FMUL 0x3007bed4 (1/180)
//   FSINCOS gives cos and sin of `angle`; the machine stores cos to a scratch slot
//   and sin to another, then:
//   pts[i].x = center[0] + radius * cos(angle)   // FMUL [ESP+0xe8]=radius; FADD [ESI]
//   pts[i].y = center[1] + radius * sin(angle)   // FADD [ESI+4]
//   pts[i].z = center[2]                          // MOV [ESI+8] copied verbatim
//
// Line loop (0x3001dc59..0x3001dc82, EDI = 15 down to 1, 15 lines): for each
//   adjacent pair, cgame_syscall(CG_ADD_DEBUG_LINE, &pts[k], &pts[k+1], color,
//   param, flag) — six pushed dwords cleaned by ADD ESP,0x18, matching CG_DebugBox.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"


/* Exact .rdata floats used by the point loop. The first divides the requested
 * angle range across 15 segments. The degree conversion is (x * pi) / 180;
 * MSVC emits the divide as FMUL by 1/180 (0x3007bed4) after FMUL pi
 * (0x3007bd88), where x * pi * (1/180) would fold into one constant. */
#define CG_DEBUG_CIRCLE_STEP_SCALE 0.06666667014360428f          /* 0x3007bed8 = 1/15 */
#define CG_DEBUG_CIRCLE_ANGLE_PI 3.1415927410125732f             /* 0x3007bd88 */

enum {
    CG_DEBUG_CIRCLE_POINTS = 16   /* CMP EDI,0x10 in the point-build loop */
};

/* The point loop's `CMP EDI,0x10; JB` is an unsigned sizeof bound; the
 * FSINCOS block is the inlined BG_SinCos (0x1190). */
void CG_DebugArc(const vec3_t center, float radius, float startAngle, float endAngle, const float color[4], int param, int flag)
{
    vec3_t pts[CG_DEBUG_CIRCLE_POINTS];
    float angleStep;
    int i;

    angleStep = (endAngle - startAngle) * CG_DEBUG_CIRCLE_STEP_SCALE;
    if (angleStep < 0.0f) {
        startAngle -= 360.0f;
        angleStep = (endAngle - startAngle) * CG_DEBUG_CIRCLE_STEP_SCALE;
    }

    /* Instruction-identical to the game's G_DebugArc (game 0x26c40) apart
     * from the trap: block-scoped sine/cosine and an explicitly narrowed
     * angle and point coordinates give retail's point-loop schedule. */
    for (i = 0; i < sizeof(pts) / sizeof(pts[0]); i++) {
        float s;
        float c;
        float angle = (float)(((startAngle + i * angleStep) * CG_DEBUG_CIRCLE_ANGLE_PI) / 180.0f);

        BG_SinCos(angle, &s, &c);
        pts[i][0] = (float)(center[0] + c * radius);
        pts[i][1] = (float)(center[1] + s * radius);
        pts[i][2] = center[2];
    }

    for (i = 0; i < CG_DEBUG_CIRCLE_POINTS - 1; i++) {
        trap_AddDebugLine(pts[i], pts[i + 1], color, param, flag);
    }
}




