// Source: uo_cgame_mp_x86.dll 0x3001b420..0x3001b543
//
// CG_StartShakeCamera — register a new active camera-shake ("earthquake") source.
// It builds a cg_shakeSource_t on the stack and REP MOVSDs it (9 dwords
// == 0x24) into a slot of the fixed 4-slot cg.shakeSources[] table at 0x3048b52c.
// That is the write side of the camera-shake trio whose evaluator
// (CG_UpdateCameraShake, 0x3001b390) and aggregate walker (0x3001b550)
// are already recovered; the struct/field names come from that proven trio.
//
// Client register/stack ABI (proven at all three call sites — 0x300237ee,
// 0x3002387f, 0x3002b0f4 — each does `add esp,0xc` after the call, i.e. 3 stack
// args + ECX): world origin vec3 in ECX; stack args (amplitude float, duration
// int, radius float). `duration` is FILD'd (int->float) into the shake source.
// The two callee-saved pushes (ESI/EDI) and the RET are ABI, not source.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* cg_shakeSource_t layout is asserted where it is consumed
 * (FUN_3001b390); not repeated here. */

/*
 * Retail discards CG_UpdateCameraShake's result (0x1b479). The first
 * free or expired slot takes the new shake; otherwise the weakest current
 * shake weaker than the new one is replaced, else the new shake is dropped.
 */
void CG_StartShakeCamera(float amplitude, int duration, const vec3_t origin, float radius)
{
    cg_shakeSource_t shake;
    float minAmplitude;
    int i;

    if (amplitude <= 0.0f) {
        return;
    }

    shake.amplitude = amplitude;
    shake.duration = duration;
    shake.origin[0] = origin[0];
    shake.startMsec = cg.time;
    shake.origin[1] = origin[1];
    shake.origin[2] = origin[2];
    shake.radius = radius;
    CG_UpdateCameraShake(&shake);

    for (i = 0; i < 4; i++) {
        if (cg.shakeSources[i].startMsec > cg.time || cg.shakeSources[i].startMsec + cg.shakeSources[i].duration <= cg.time) {
            cg.shakeSources[i] = shake;
            return;
        }
    }

    minAmplitude = shake.scaledAmplitude;
    if (cg.shakeSources[0].scaledAmplitude < minAmplitude) {
        i = 0;
        minAmplitude = cg.shakeSources[0].scaledAmplitude;
    }
    if (cg.shakeSources[1].scaledAmplitude < minAmplitude) {
        i = 1;
        minAmplitude = cg.shakeSources[1].scaledAmplitude;
    }
    if (cg.shakeSources[2].scaledAmplitude < minAmplitude) {
        i = 2;
        minAmplitude = cg.shakeSources[2].scaledAmplitude;
    }
    if (cg.shakeSources[3].scaledAmplitude < minAmplitude) {
        i = 3;
    }
    if (i == 4) {
        return;
    }

    cg.shakeSources[i] = shake;
}

