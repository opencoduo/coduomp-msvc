// Source: uo_cgame_mp_x86.dll 0x30021540..0x30021651
//
// CG_VehicleOwnerIcon — the CG_ProcessEntity (0x30022170) jump-table handler for
// currentState.eType == 15 (ESI = cent, register ABI). It draws this entity's
// rotating HUD head-icon as three time-staggered, trapezoidally-fading sprite
// "pulses". Each frame it:
//   1. registers (idempotently) the "gfx/hud/headicon" render material;
//   2. copies currentState.pos.trBase (+0x18) into the distinct +0x208
//      interpolated lerpOrigin block that the sprite builder reads as the world
//      origin; and
//   3. loops over three 500ms-offset phases across a 1500ms cycle, computing a
//      per-phase alpha and yaw and submitting one sprite each via
//      CG_CEntityFloatSprite (0x300213c0).
// This function performs no player-move / weapon / ammo work — it is a
// centity render handler that registers a HUD material and emits render sprites
// (trap_R_AddRefEntityToScene via the 0x300213c0 helper). Role name proven from the
// CG_ProcessEntity dispatch (eType 15) and the "gfx/hud/headicon" material.
//
// Machine-code facts pinned:
//  - 0x30021548/4d: PUSH 5, PUSH "gfx/hud/headicon@us_rank1.dds" (0x30077184),
//    CALL 0x3003db80, ADD ESP,8 ->
//    qhandle_t = trap_R_RegisterShader("gfx/hud/headicon@us_rank1.dds", 5). That
//    callee is the generic CG material-registration wrapper (already named for its
//    flame caller); this HUD-icon caller confirms it is generic, and it is reused
//    here as-is rather than aliased.
//  - 0x30021560..6c: cent->lerpOrigin[0..2] (+0x208/+0x20c/+0x210) =
//    cent->currentState.pos.trBase (+0x18/+0x1c/+0x20). Raw dword copy into the
//    block the sprite builder reads as its world origin.
//  - loop counter EDI: 0, 500, 1000 (< 1500, step 500). 0x30021635 ADD EDI,0x1f4;
//    0x3002163e CMP EDI,0x5dc; 0x30021644 JL.
//  - 0x30021574..85: signed division. ECX=cg.time; EAX=EDI+cg.time; CDQ; IDIV 1500
//    -> EDX = remainder (phaseRem). Stored [ESP+0x10].
//  - fade curve on phaseRem (trapezoid over the 1500ms cycle):
//      phaseRem <  500 : fade = phaseRem       * 0.002f     (ramp 0 -> 1)     [0x3007bf28]
//      phaseRem <= 1000: fade = 1.0f                                          [0x3f800000]
//      else            : fade = (1500 - phaseRem) * 0.002f  (ramp 1 -> 0)
//  - tail-off gate 0x300215cc..ed: if (cg.time > cent->currentState.iconFadeEndTime - 2000)
//      fade *= (float)(cent->currentState.iconFadeEndTime - cg.time) * 0.0005f  [0x3007c058], scaled
//      down as cg.time approaches iconFadeEndTime. (0xfffff830 == -2000.)
//  - 0x300215f1..fb: alphaScale = pow((double)fade, 1.5) (0x3006bb20 = MSVC _CIpow,
//    base in ST(1), exp 1.5 (double, 0x3007c278) in ST(0)).
//  - spin: `_ftol2` truncates phaseRem * 0.053333335f toward zero;
//          yaw: `_ftol2` truncates cent->currentState.iconBaseYaw - spin toward zero.
//  - 0x30021630: CG_CEntityFloatSprite(cent, material, yaw, 0, 180, (float)alphaScale)
//    cdecl, 6 args, ADD ESP,0x18.

#include <math.h>
#include <string.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

void CG_VehicleOwnerIcon(centity_t *cent)
{
    qhandle_t material;
    int i;
    int t;
    float f;

    material = trap_R_RegisterShader("gfx/hud/headicon@us_rank1.dds", 5);
    VectorCopy(cent->currentState.origin, cent->lerpOrigin);

    for (i = 0; i < 3; i++) {
        t = (cg.time + i * 500) % 1500;
        if (t < 500) {
            f = t * 0.002f;
        } else if (t > 1000) {
            f = (1500 - t) * 0.002f;
        } else {
            f = 1.0f;
        }
        if (cg.time > cent->currentState.iconFadeEndTime - 2000) {
            f = (cent->currentState.iconFadeEndTime - cg.time) * f * 0.0005f;
        }
        CG_CEntityFloatSprite(cent, material, cent->currentState.iconBaseYaw - (int)(t * 0.053333335f), 0, 180, pow(f, 1.5));
    }
}
