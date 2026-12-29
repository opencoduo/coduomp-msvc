#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdint.h>

// Source: uo_cgame_mp_x86.dll 0x3001d9f0..0x3001db64
//
// CG_DebugCircleEx — draw a debug circle of `radius` around `center`, oriented in
// the plane PERPENDICULAR to a direction vector `dir`, as 16 CG_ADD_DEBUG_LINE
// (trap 0xca == 202) segments in `color`. Sits in the debug-draw cluster
// immediately after CG_DebugBox (0x3001d970) and before CG_DebugArc
// (0x3001db70); unlike CG_DebugArc (which sweeps a start..end ARC in a
// fixed plane), this variant builds an orthonormal frame around an arbitrary
// direction and draws the FULL closed 16-gon in the disc perpendicular to it.
// The body touches NO view-kick / weapon-movement globals
// (cg.viewKickAngles / cg.viewKickVel / cg.weaponPosition.weaponMovementAngles are never
// referenced), does no angle/velocity integration, and computes no view kick.
// It is pure vector-frame math feeding CG_ADD_DEBUG_LINE, exactly the debug-draw
// idiom of its two neighbors. Name role-derived from the same-module debug-draw
// cluster (CG_DebugBox / CG_DebugArc neighbors) plus the observed behavior.
// Exact spelling (Circle vs. CircleAxis vs. DebugCircle) is not binary-proven.
//
// i386 register+stack ABI (proven from the caller at 0x30007238 in
// FUN_30006e10 and from this body):
//   EAX = dir     (input direction; LEA EAX,[ESP+0xe4] at the call site)
//   EBX = center  (circle center vec3; LEA EBX,[ESP+0x20] at the call site)
//   stack arg0 (entry+0x04, [ESP+0x108]) = radius   (caller PUSHes 0x40c00000 = 6.0f)
//   stack arg1 (entry+0x08, [ESP+0x114]) = color    (caller PUSHes 0x30072014 = {1,0,0.25,0.25})
//   stack arg2 (entry+0x0c, [ESP+0x110]) = param    (caller PUSHes [0x30452e4c])
//   stack arg3 (entry+0x10, [ESP+0x10c]=EBP)         = flag  (caller PUSHes 0x1)
// EBX (center) and the stack args are never modified; they are forwarded to
// every trap call. Caller cleans the 4 stack dwords (ADD ESP,0x10). Modeled
// here as ordinary leading register parameters, as with CG_DebugBox.
//
// param and flag are forwarded verbatim as the trailing two CG_ADD_DEBUG_LINE
// args and are opaque here (duration/depth flags). Typed as int to match the
// sibling CG_DebugBox/CG_DebugArc `int param` / `int flag`.

/* One sixteenth of a turn, binary32 pi/8 (0x7bedc). */
#define CG_DEBUG_CIRCLE_ANGLE_STEP 0.39269909f

/* Both loops compare their index unsigned (`JB`): sizeof bounds. The FSINCOS
 * block is the inlined BG_SinCos (0x1190). The body is instruction-identical
 * to the game's G_DebugCircleEx (game 0x26ac0) apart from the trap: the same
 * block-scoped sine/cosine, stored angle and two VectorMA-style passes give
 * retail's slot order (cosine below sine) and product order. */
void CG_DebugCircleEx(const vec3_t center, const vec3_t dir, float radius, const float color[4], int param, int flag)
{
    vec3_t forward;
    vec3_t right;
    vec3_t up;
    vec3_t points[16];

    VectorNormalize2(dir, forward);
    PerpendicularVector(right, forward);
    CrossProduct(forward, right, up);

    {
        int i = 0;
        for (; i < sizeof(points) / sizeof(points[0]); i++) {
            float s;
            float c;
            float angle = (float)i;
            angle *= CG_DEBUG_CIRCLE_ANGLE_STEP;

            BG_SinCos(angle, &s, &c);
            s *= radius;
            c *= radius;

            points[i][0] = center[0] + up[0] * s;
            points[i][1] = center[1] + up[1] * s;
            points[i][2] = center[2] + up[2] * s;
            points[i][0] += right[0] * c;
            points[i][1] += right[1] * c;
            points[i][2] += right[2] * c;
        }
    }

    {
        int i = 0;
        for (; i < sizeof(points) / sizeof(points[0]); i++) {
            trap_AddDebugLine(points[i], points[(i + 1) & 15], color, param, flag);
        }
    }
}
