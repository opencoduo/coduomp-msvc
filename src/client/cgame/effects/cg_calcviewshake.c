// Source: uo_cgame_mp_x86.dll 0x3001b550..0x3001b720
//
// CG_ShakeCamera — apply the aggregate camera-shake ("earthquake") to the current
// view for this frame. This is the read/apply end of the camera-shake trio:
//   - CG_StartShakeCamera (0x3001b420) registers sources into cg.shakeSources[4];
//   - CG_UpdateCameraShake (0x3001b390) scores one live source;
//   - this walks all four, takes the strongest surviving source's scaledAmplitude
//     (also merging an external amplitude cg.shakeExternAmplitude), then jitters the
//     view origin and drives three sinusoidal view-sway angles by that magnitude.
// This body does no widget/slider drawing: it reads
// cg.time and cg.shakeSources[], calls CG_UpdateCameraShake, and accumulates
// onto cg.refdef.vieworg and the effect spin-angle triple — camera-shake view math.
// Name is role-derived from that proven call graph; exact original symbol unproved.
//
// cdecl, no source args (operates on file-scope client globals); plain RET. The two
// callee-saved pushes (ESI/EDI) and the mid-body POP EDI/POP ESI (which restore them
// early, shifting ESP by 8 before the tail) are ABI bookkeeping, folded away here.
//
// x87 FIDELITY: the sway tail is transcribed close to one C op per FLD/FMUL/FADD/FSIN
// so the exact evaluation order is preserved. Constants are dumped from .rdata, never
// guessed.
//
// Callees: 0x3001b390 = CG_UpdateCameraShake (per-source scorer, ESI = source);
//          0x3005b879 = rand() (returns int in [0, 0x7fff]).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include <stdint.h>

#include <stdlib.h>

// .rdata float constants (all binary32 operands):
//   0x3007bf18 1/600, 0x3007bec0 1/32768, 0x3007bce0 1.0f, 0x3007bcec 0.0f,
//   0x3007bd88 PI, 0x3007bdf0 0.8f, 0x3007bf14 8*PI, 0x3007bf0c 15*PI,
//   0x3007bf08 12*PI, 0x3007bf10 18.0f, 0x3007bf00 16.0f, 0x3007bda4 10.0f.
#define CG_SHAKE_SOURCE_COUNT 4
#define CG_SHAKE_PI 3.14159274f
#define CG_SHAKE_TIME_SCALE 0.0016666667f
#define CG_SHAKE_ORIGIN_SCALE 0.8f
#define CG_SHAKE_PITCH_FREQUENCY 25.132741928100586f
#define CG_SHAKE_YAW_FREQUENCY 47.12389f
#define CG_SHAKE_ROLL_FREQUENCY 37.69911193847656f
#define CG_SHAKE_PITCH_SCALE 18.0f
#define CG_SHAKE_YAW_SCALE 16.0f
#define CG_SHAKE_ROLL_SCALE 10.0f

void CG_ShakeCamera(void)
{
    float maxAmplitude;
    float maxTimeFalloff;
    float timePhase;
    float scale;
    vec3_t offset;
    int i;

    maxTimeFalloff = 0;
    timePhase = cg.time * CG_SHAKE_TIME_SCALE;
    maxAmplitude = 0;

    for (i = 0; i < CG_SHAKE_SOURCE_COUNT; i++) {
        if (CG_UpdateCameraShake(&cg.shakeSources[i]) && cg.shakeSources[i].scaledAmplitude > maxAmplitude) {
            maxAmplitude = cg.shakeSources[i].scaledAmplitude;
            maxTimeFalloff = cg.shakeSources[i].timeFalloff;
        }
    }

    /* The external amplitude supplies both the amplitude and the falloff. */
    if (cg.shakeExternAmplitude > maxAmplitude) {
        maxTimeFalloff = maxAmplitude = cg.shakeExternAmplitude;
    }

    if (maxAmplitude <= 0) {
        cg.shakeSpinPhase = (2.0f * ((float)rand() / 32768.0f) - 1.0f) * CG_SHAKE_PI;
        return;
    }

    if (maxAmplitude > 1.0f) {
        maxAmplitude = 1.0f;
    }

    scale = maxAmplitude * CG_SHAKE_ORIGIN_SCALE;
    for (i = 0; i < 3; i++) {
        offset[i] = (2.0f * ((float)rand() / 32768.0f) - 1.0f) * scale;
    }
    cg.refdef.vieworg[0] += offset[0];
    cg.refdef.vieworg[1] += offset[1];
    cg.refdef.vieworg[2] += offset[2];

    cg.refdefViewAngles[0] += (float)sin(timePhase * CG_SHAKE_PITCH_FREQUENCY + cg.shakeSpinPhase) * maxAmplitude * maxTimeFalloff * CG_SHAKE_PITCH_SCALE;
    cg.refdefViewAngles[1] += (float)sin(timePhase * CG_SHAKE_YAW_FREQUENCY + cg.shakeSpinPhase) * maxAmplitude * maxTimeFalloff * CG_SHAKE_YAW_SCALE;
    cg.refdefViewAngles[2] += (float)sin(timePhase * CG_SHAKE_ROLL_FREQUENCY + cg.shakeSpinPhase) * maxAmplitude * maxTimeFalloff * CG_SHAKE_ROLL_SCALE;
}
