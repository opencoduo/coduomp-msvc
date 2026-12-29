#include "../client_recovered.h"

#include <stdlib.h>

// Source: uo_cgame_mp_x86.dll 0x3003b510..0x3003b5f0
//
// CG_PoissonDiskSample (role name) — generate ONE random 2D point inside the unit
// disk that lies at least `minDist` away from a given reference point, by polar
// rejection sampling. Returns the point in *out (two floats, x then y). The point
// is (r*cos t, r*sin t) with radius r = rand()/32768 in [0,1) and angle
// t = PI*(2*rand()/32768 - 1) in [-PI, PI); the (radius, angle) pair is redrawn
// until the squared distance from `ref` is >= minDist*minDist.
//
// The caller at 0x3003b5f0 uses this to fill a 128-entry table of {x, y} points
// (each new point is separated by >= 0.5 from the previous one), then prints them
// with Com_Printf("\t{%f, %f},\n", ...). That is the classic blue-noise / Poisson
// disk offset table CoD bakes for soft-edge / jittered filter kernels.
//
// The exact original CoD symbol is
// not proven (no syscall-id table, no string names it), so a proven-role name is
// used with this uncertainty note. The server bank's Q_random/Q_crandom are related
// PRNG primitives but do not match this two-rand polar-rejection shape, so they are
// not adopted.
//
// ---- Register/stack ABI (frame base E = ESP after `SUB ESP,0x20`) -----------------
//   ESI   = out, float[2] out-parameter (register argument; written at [ESI],[ESI+4]).
//   EDI   = ref, const float[2] reference point (register argument; read [EDI],[EDI+4]).
//   [E+0x24] = arg0 = minDist (float; the incoming stack argument). NOTE the body
//              reuses this stack slot as scratch for cos(angle) after loading minDist
//              (minDist^2 is cached in a local before the reuse), and the caller
//              cleans the single dword arg (`ADD ESP,4`), i.e. plain cdecl with two
//              register pointer params.
//   0x3003b52e `MOV EDI,EDI` is a 2-byte hot-patch NOP (no effect on EDI).
//   The reference pair is the first parameter: with (ref, out) order the LTCG
//   register assignment places out in ESI and ref in EDI, as the caller shows.
//
// The two `CALL 0x3005b879` are rand() (the statically-linked MSVC CRT PRNG returning
// [0,32767]).
//
// 0x3003b55d..0x3003b572 is BG_SinCos inlined (register saves, FSINCOS, cosine
// then sine stores through its pointer arguments): cos to [E+0x24], sin to [E+0x00].
// The unit is compiled with /Op: each (float)rand() is stored and reloaded, the
// divides by 32768 stay FDIVs, and the loop test is the NaN-aware TEST AH,5/JNP.
//
// Loop exit test (0x3003b5dd..0x3003b5e6): `FCOMP distSq(threshold)` sets C0/C2/C3;
// `TEST AH,0x5` isolates C0|C2, `JNP` re-enters the loop while PF=0. For the ordered
// case C2=0, so PF reflects C0: distSq_point < minDist^2 -> C0=1 -> PF=0 -> loop
// (reject, too close); distSq_point >= minDist^2 -> C0=0 -> PF=1 -> fall through
// (accept). i.e. keep sampling while the point is closer than minDist to ref.

void CG_PoissonDiskSample(const vec2_t ref, vec2_t out, float minDist)
{
    float minDistSq;
    float angle;
    float sinA;
    float cosA;
    float radius;
    float x;
    float y;
    vec2_t delta;

    minDistSq = minDist * minDist;
    do {
        angle = ((float)rand() / 32768.0f * 2.0f - 1.0f) * 3.14159265f;
        BG_SinCos(angle, &sinA, &cosA);
        radius = (float)rand() / 32768.0f;
        x = radius * cosA;
        out[0] = x;
        y = radius * sinA;
        out[1] = y;
        delta[0] = x - ref[0];
        delta[1] = y - ref[1];
    } while (delta[1] * delta[1] + delta[0] * delta[0] < minDistSq);
}
