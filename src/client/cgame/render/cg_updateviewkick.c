// Source: uo_cgame_mp_x86.dll 0x3003f9f0..0x3003fb51
//
// CG_KickAngles — advance the persistent first-person view-kick spring.
//
// That name is REJECTED: the body never
// touches any flame/effect object. It centers a 3-component angular offset back
// toward zero using per-weapon "view-kick center speed" magnitudes and clamps
// the offset to +/-10 degrees. The weapon-info fields it multiplies by are the
// recovered-server weaponInfo_s::adsViewKickCenterSpeed (+0x404) and
// hipViewKickCenterSpeed (+0x44c); the name CG_KickAngles is the proven
// role (exact original source name unproven).
//
// Machine-code facts pinned:
//   - dt substep: min(cg.frametime, 5) * 0.001f, cg.frametime an int (FILD).
//     Outer loop peels 5 ms at a time (SUB ESI,5 ; JG) until <= 0.
//   - inner loop over the 3 vec components (ECX from 0x3048b064 to <0x3048b070,
//     step 4), touching cg.viewKickAngles[i] at [ECX] and cg.viewKickVel[i] at
//     [ECX-0xc].
//   - constants from .rdata: 0.001f@0x3007bd94, 0.0f@0x3007bcec, 1.0f@0x3007bce0,
//     0.5f@0x3007bce8, 2400.0f@0x3007bdac, -1.0f@0x3007bdb0, 0.06f@0x3007bda8,
//     10.0f@0x3007bda4, -10.0f@0x3007bda0, 10.0(double)@0x3007bd30.
//   - FUCOMPP/FCOMP + FNSTSW AX + TEST AH,{0x44,0x41,0x05,0x01} encode the
//     comparisons; the `>= 0` crossing test and the `fabs > 10.0` clamp test
//     send unordered values down the reset and keep paths respectively.

#include "client/cgame/client_recovered.h"

#include <math.h>

/* RTCW CG_KickAngles shape: 5 ms substeps, spring-centred kick angles. */
void CG_KickAngles(void)
{
    int t;
    int frametime;
    float ft;
    float idealCenterSpeed;
    float kickChange;
    int i;

    for (t = cg.frametime; t > 0; t -= 5) {
        if (t > 5) {
            frametime = 5;
        } else {
            frametime = t;
        }
        ft = frametime * 0.001f;

        for (i = 0; i < 3; i++) {
            if (cg.viewKickVel[i] || cg.viewKickAngles[i]) {
                if (cg.viewKickAngles[i]) {
                    idealCenterSpeed = (cg.viewKickAngles[i] > 0) ? -1.0f : 1.0f;
                    if (cg.predictedPlayerState.currentWeapon) {
                        if (cg.predictedPlayerState.adsFraction > 0.5f) {
                            idealCenterSpeed *= cg.currentWeaponInfo->adsViewKickCenterSpeed;
                        } else {
                            idealCenterSpeed *= cg.currentWeaponInfo->hipViewKickCenterSpeed;
                        }
                    } else {
                        idealCenterSpeed *= 2400.0f;
                    }
                    cg.viewKickVel[i] += idealCenterSpeed * ft;
                }

                kickChange = ft * cg.viewKickVel[i];
                if (kickChange * cg.viewKickAngles[i] < 0) {
                    kickChange *= 0.06f;
                }

                if ((cg.viewKickAngles[i] + kickChange) * cg.viewKickAngles[i] >= 0) {
                    cg.viewKickAngles[i] += kickChange;
                    if (!cg.viewKickAngles[i]) {
                        cg.viewKickVel[i] = 0;
                    } else if (fabs(cg.viewKickAngles[i]) > 10.0) {
                        cg.viewKickAngles[i] = (cg.viewKickAngles[i] > 0) ? 10.0f : -10.0f;
                        cg.viewKickVel[i] = 0;
                    }
                } else {
                    cg.viewKickAngles[i] = 0;
                    cg.viewKickVel[i] = 0;
                }
            }
        }
    }
}
