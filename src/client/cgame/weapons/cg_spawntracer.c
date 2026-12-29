// Source: uo_cgame_mp_x86.dll 0x30048d60..0x30048e5e
//
// CG_BulletTrajectoryEffects — probabilistically spawn a bullet tracer for one shot.
// This function contains no
// anim-script state machine. Its machine code proves cgame tracer/muzzle-flash work:
//   - it reads the tracer-chance floats cg_tracerChance.value (0x30456208) /
//     cg_tracerChanceLMG.value (0x30455908) and gates on chance > 0.0;
//   - it resolves a model muzzle tag ("tag_flash"-family, passed as tagName) into a
//     world point via CG_CalcMuzzlePoint (0x30048b60, itself reconstructed);
//   - it rolls rand() (0x3005b879, returning 0..0x7fff) against
//     chance*32768 to decide whether to draw;
//   - it spawns a moving tracer (0x30048a00) or a line tracer (0x30048260) and emits a
//     bullet whiz-by sound test (0x300480f0).
// It sits in the 0x30048xxx tracer cluster next to CG_AddMovingTracer /
// CG_DrawTracer / CG_CalcMuzzlePoint. Role name from behavior; exact CoD
// symbol unproven.
//
// ABI (proven from the three call sites 0x30048fea / 0x3004904f / 0x30049097 and this
// body): mixed register/stack, caller-cleaned (RET, no imm; callers ADD ESP,8):
//   EAX -> impactOrigin (vec3*, the bullet impact world point; copied to EBX)
//   ESI -> entityNum   (client/entity number of the shooter)
//   EDI -> weaponIndex (index into bg_weaponInfos[])
//   stack arg0 [callee ESP+0x20] -> surfaceType (int; value 7 selects the
//                                    direct-polygon tracer path)
//   stack arg1 [callee ESP+0x28] -> tagName (const char*, the muzzle tag name)
// The register/stack split is an i386 calling-convention detail; the five arguments are
// recovered here in the Mac PowerPC parameter order (entityNum, impactOrigin,
// surfaceType, tagName, weaponIndex), which also gives CG_BulletHitEvent its
// retail register plan.

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>

enum { CG_TRACER_DIRECT_SURFACE_TYPE = 7 };

/* cg_entities[] base (centity_t, stride 0x288) at 0x3048c6e0, accessed through
 * the same typed view CG_CalcMuzzlePoint uses. */

void CG_BulletTrajectoryEffects(int entityNum, vec3_t impactOrigin, int surfaceType, const char *tagName,
                                int weaponIndex)
{
    vec3_t muzzle;
    float chance;
    int r;
    const weaponInfo_t *weapon;

    /* 30048d60: no tracers at all unless the default spawn chance is positive. */
    if (cg_tracerChance.value <= 0.0f) {
        return;
    }

    /* 30048d7d: bail if the muzzle tag could not be resolved. */
    if (!CG_CalcMuzzlePoint(entityNum, muzzle, tagName)) {
        return;
    }

    /* 30048d98: the local player's own shot in first-person view only tests the
     * whiz-by sound. */
    if (cg_entities[entityNum].currentState.eType == ET_VEHICLE ||
        (cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK)) {
        if (entityNum == cg.snap->ps.psClientNum) {
            CG_WhizbySound(muzzle, impactOrigin);
            return;
        }
    }

    /* 30048dc3: LMG/HMG/UMG ammo types use the machine-gun chance. */
    chance = cg_tracerChance.value;
    weapon = (weaponInfo_t *)BG_GetInfoForWeapon(weaponIndex);
    if (weapon) {
        if (weapon->ammoType == WEAPON_AMMO_TYPE_LMG ||
            weapon->ammoType == WEAPON_AMMO_TYPE_HMG ||
            weapon->ammoType == WEAPON_AMMO_TYPE_UMG) {
            chance = cg_tracerChanceLMG.value;
        }
    }

    /* 30048df8: roll the spawn probability. */
    r = rand();
    if (!((float)r < chance * 32768.0f)) {
        CG_WhizbySound(muzzle, impactOrigin);
        return;
    }

    /* 30048e18: surface type 7 draws a moving tracer polygon from muzzle to impact;
     * every other value spawns a line-tracer local entity. */
    if (surfaceType == CG_TRACER_DIRECT_SURFACE_TYPE) {
        CG_Tracer(muzzle, impactOrigin, 0, weaponIndex);
    } else {
        CG_SpawnTracer(muzzle, impactOrigin, weaponIndex);
    }

    CG_WhizbySound(muzzle, impactOrigin);
}
