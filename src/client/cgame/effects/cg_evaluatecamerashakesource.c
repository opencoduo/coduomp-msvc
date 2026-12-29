// Source: uo_cgame_mp_x86.dll 0x3001b390..0x3001b414
//
// CG_UpdateCameraShake — evaluate one active camera-shake ("earthquake")
// source for the current frame. Returns qtrue and writes the scaled amplitude
// and the raw time falloff back into the source while it is still live; returns
// qfalse when the elapsed time is out of range [0, duration).
//
// The source struct pointer arrives in ESI (client register/thiscall-style ABI;
// the two callers, the shake add path 0x3001b420 and the aggregate 0x3001b550,
// both load ESI with a cg_shakeSource_t and CALL here). RET with no immediate:
// no callee stack cleanup, caller-passed args are register-only.
//
// This
// reads cg.time and the view origin (cg.refdef.vieworg) and computes a distance-
// and time-attenuated shake magnitude; it is cgame camera-shake logic, not a
// pmove weapon routine. The name is role-derived from the shake trio call graph
// (see cg_shakeSource_t in client_recovered.h); exact original symbol unproved.

#include <stddef.h>

#include "client/cgame/client_recovered.h"
#include "reference_static_assert.h"

REFERENCE_STATIC_ASSERT(cg_evaluatecamerashakesource_25, offsetof(cg_shakeSource_t, startMsec) == 0x00); /* "shake startMsec @+0x00" */
REFERENCE_STATIC_ASSERT(cg_evaluatecamerashakesource_26, offsetof(cg_shakeSource_t, amplitude) == 0x04); /* "shake amplitude @+0x04" */
REFERENCE_STATIC_ASSERT(cg_evaluatecamerashakesource_27, offsetof(cg_shakeSource_t, duration) == 0x08); /* "shake duration @+0x08" */
REFERENCE_STATIC_ASSERT(cg_evaluatecamerashakesource_28, offsetof(cg_shakeSource_t, radius) == 0x0c); /* "shake radius @+0x0c" */
REFERENCE_STATIC_ASSERT(cg_evaluatecamerashakesource_29, offsetof(cg_shakeSource_t, origin) == 0x10); /* "shake origin @+0x10" */
REFERENCE_STATIC_ASSERT(cg_evaluatecamerashakesource_30, offsetof(cg_shakeSource_t, scaledAmplitude) == 0x1c); /* "shake scaledAmplitude @+0x1c" */
REFERENCE_STATIC_ASSERT(cg_evaluatecamerashakesource_31, offsetof(cg_shakeSource_t, timeFalloff) == 0x20); /* "shake timeFalloff @+0x20" */

qboolean CG_UpdateCameraShake(cg_shakeSource_t *source)
{
    int32_t delta;
    float dist;
    float distScale;
    float timeScale;

    delta = cg.time - source->startMsec;
    if (delta < 0 || delta >= source->duration) {
        return qfalse;
    }

    /* Retail calls VectorDistance (0x300495b0) with EAX = vieworg (second)
     * and ECX = &source->origin (first). */
    dist = VectorDistance(source->origin, cg.refdef.vieworg);
    distScale = 1.0f - dist / source->radius;
    timeScale = (1.0f - delta / source->duration) * source->amplitude;

    if (distScale >= 0.0f) {
        source->scaledAmplitude = distScale * timeScale;
    } else {
        source->scaledAmplitude = distScale / timeScale;
    }
    source->timeFalloff = timeScale;
    return qtrue;
}
