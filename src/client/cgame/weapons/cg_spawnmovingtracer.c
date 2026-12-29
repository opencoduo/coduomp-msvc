// Source: uo_cgame_mp_x86.dll 0x30048a00..0x30048b5f
//
// CG_Tracer — build the moving/animated bullet-tracer geometry for one
// shot, from the muzzle point (startOrigin, register EDI/EAX) toward the bullet
// impact point (endOrigin, register ECX), and hand two computed vec3 endpoints plus
// a width to the tracer polygon builder CG_DrawTracer (0x30048460).
// Its role
// comes from its sole caller CG_BulletTrajectoryEffects (0x30048d60, already
// reconstructed) — the direct-surface branch of that function calls this at 0x30048e28 —
// and is corroborated by the behavior: it reuses the same tracer-mode selection
// (bg_weaponInfos[idx]->ammoType in {3,4,5} -> mode A) and the same
// width/length twins as CG_AddMovingTracer, and it feeds CG_DrawTracer.
// The name is the Mac PowerPC traceback symbol (Q3 CG_Tracer).
//
// ABI (proven from this body + the caller's call site 0x30048e20..0x30048e2b, which is
// `XOR EDX,EDX; MOV ECX,impactOrigin; LEA EAX,&muzzle; PUSH weaponIndex; CALL; ADD ESP,4`):
//   register EAX -> startOrigin     (vec3*, muzzle point; copied into EDI at entry)
//   register ECX -> endOrigin       (vec3*, bullet impact point)
//   register EDX -> weaponInfoIndex (index into bg_weaponInfos[] used ONLY for tracer-mode
//                                    selection; the sole caller passes 0)
//   stack  arg0  -> weaponIndex     (int; only consulted in the near-shot gate below)
// caller-cleaned (RET, no imm; caller does ADD ESP,4). The register/stack split is an
// i386 calling-convention detail; recovered here as ordered C parameters with no
// calling-convention attribute (the syntax-only build does not require one).

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>
#include <stdlib.h>

/*
 * Exact .rdata float constants read by this function (dumped from the binary; do NOT
 * infer from neighbors):
 *   0x3007bff4 = 9.9999997e-07f  (1e-6 width/length lower bound)
 *   0x300715ec = 100.0f          (near-shot distance threshold)
 *   0x3007bec0 = 3.0517578e-05f  (1.0f/32768.0f, rand() -> [0,1) normalizer)
 *   0x3007bff0 = 60.0f           (distance bias in the tail-position scalar)
 *   0x300715c8 = 50.0f           (tail-position scalar base)
 * These are immutable .rdata pool constants; written here as natural float literals
 * with the source address noted, per the constant-form rules.
 */

void CG_Tracer(vec3_t startOrigin, vec3_t endOrigin,
                          int32_t weaponInfoIndex, int32_t weaponIndex)
{
    const weaponInfo_t *weapon;
    float tracerWidth;
    float tracerLength;
    vec3_t dir;
    float dist;
    float tailScalar;
    float headScalar;
    vec3_t tail;
    vec3_t head;

    /* Machine-gun ammo types use the LMG width/length pair. */
    weapon = (weaponInfo_t *)BG_GetInfoForWeapon(weaponInfoIndex);
    if (weapon && (weapon->ammoType == WEAPON_AMMO_TYPE_LMG || weapon->ammoType == WEAPON_AMMO_TYPE_HMG ||
                   weapon->ammoType == WEAPON_AMMO_TYPE_UMG)) {
        tracerWidth = cg_tracerwidthLmg.value;
        tracerLength = cg_tracerLengthLMG.value;
    } else {
        tracerWidth = cg_tracerWidth.value;
        tracerLength = cg_tracerLength.value;
    }

    if (tracerLength < 0.000001f) {
        return;
    }
    if (tracerWidth < 0.000001f) {
        return;
    }

    dir[0] = endOrigin[0] - startOrigin[0];
    dir[1] = endOrigin[1] - startOrigin[1];
    dir[2] = endOrigin[2] - startOrigin[2];
    dist = VectorNormalize(dir);
    if (dist < 100.0f && !weaponIndex) {
        return;
    }

    /* The tail offset is jittered along the ray; the head is clamped to the end. */
    /* Retail reads the named 50.0f object (0x300715c8) here, and the turret
     * view's later 50.0 literal resolves to it: CG_Tracer is the first
     * by-name user. The original name of the object is unknown. */
    tailScalar = bg_crouchMaxsZ + (float)(rand() * (1.0f / 32768.0f)) * (dist - 60.0f);
    headScalar = tailScalar + tracerLength;
    if (headScalar > dist) {
        headScalar = dist;
    }

    tail[0] = tailScalar * dir[0] + startOrigin[0];
    tail[1] = tailScalar * dir[1] + startOrigin[1];
    tail[2] = tailScalar * dir[2] + startOrigin[2];
    head[0] = dir[0] * headScalar + startOrigin[0];
    head[1] = dir[1] * headScalar + startOrigin[1];
    head[2] = dir[2] * headScalar + startOrigin[2];

    CG_DrawTracer(tail, head, tracerWidth);
}
