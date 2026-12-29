// Source: uo_cgame_mp_x86.dll 0x30046490..0x3004656b
//
// CG_OffsetLMG(float dist)
//
// Naming: the mechanical `# name CG_OffsetLMG` is a broad-corpus name backed
// only by a size match (win 0xdb / matched 0xdc) which the contract forbids
// trusting. The BEHAVIOR, however, does support a camera-perturbation role, so
// the name is kept as the best defensible symbol with the note below. What the
// machine code actually does, proven instruction by instruction:
//
//   1. AngleVectors(&cg.refdefViewAngles[0], fa, ra, ua) — builds an orthonormal
//      basis from the {pitch,yaw,roll} spin-angle triple stored at 0x30487ac8
//      (cg.refdefViewAngles[0] is spinAngles[0]; acc/ad0 are the yaw/roll
//      partners). Only the `forward` output (fa) is consumed; the `right`/`up`
//      outputs share the same stack scratch and are overwritten before use.
//   2. Slides the view origin along the current view-forward direction by `dist`:
//        P = cg.refdef.vieworg + dist * cg.refdef.viewaxis[0]
//      and stores P back into cg.refdef.vieworg. `dist` is the sole stack arg
//      (the one caller, 0x300468e2, pushes 0xc1980000 = -19.0f, i.e. a 19-unit
//      pull-back along forward — a third-person-style camera offset).
//   3. Recomputes the spin pitch as the pitch (Q3 `vectoangles`) of the forward
//      axis fa:
//        len   = sqrt(fa.x*fa.x + fa.y*fa.y)   (horizontal length)
//        if (len < 1.0f) len = 1.0f            (FCOM 1.0; FNSTSW; TEST AH,5; JP)
//        pitch = atan2(fa.z, len) * -57.2957763671875f   (radians -> -degrees)
//      and stores pitch back into cg.refdefViewAngles[0] (0x30487ac8).
//
// ABI: single float stack arg `dist` at [entry ESP+4]; the disassembler prints it
// as [ESP+0x34] before the three POPs and [ESP+0x28] after them — both resolve to
// the same slot. Caller cleans the arg (ADD ESP,0x4 at 0x300468f4), plain `RET`.
//
//  - FPATAN computes atan2(ST1, ST0); after the FXCH that is atan2(fa.z, len).
//  - The final scale is the .rdata constant at 0x3007be80
//    (bytes e0 2e 65 c2 = 0xc2652ee0 = -57.2957763671875f = -(180/pi)); combining
//    the negative constant with atan2 yields the standard vectoangles pitch,
//    pitch = -atan2(fa.z, len)*180/pi.
//  - 1.0f is the .rdata constant at 0x3007bce0 (bytes 00 00 80 3f).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>

#define PITCH 0
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

/*
 * Moves the view origin dist along the view axis and re-derives the view pitch
 * from the direction to the old origin plus the view-angle forward vector. The
 * frame reuses right/up as the end point and delta: 0x300464df stores only
 * up[2], and the right slots hold the sum and the delta.
 */
void CG_OffsetLMG(float dist)
{
    vec3_t right;
    vec3_t forward;
    vec3_t up;
    float len;

    AngleVectors(cg.refdefViewAngles, forward, right, up);
    VectorMA(cg.refdef.vieworg, dist, cg.refdef.viewaxis[0], up);
    VectorAdd(up, forward, right);
    VectorCopy(up, cg.refdef.vieworg);
    VectorSubtract(right, cg.refdef.vieworg, right);
    len = sqrt(right[0] * right[0] + right[1] * right[1]);
    if (len < 1) {
        len = 1;
    }
    cg.refdefViewAngles[PITCH] = (float)atan2(right[2], len) * -57.295776f;
}
