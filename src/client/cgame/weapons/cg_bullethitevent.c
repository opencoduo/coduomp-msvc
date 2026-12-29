// Source: uo_cgame_mp_x86.dll 0x30048e60..0x3004905d
//
// CG_BulletHitEvent — the client-side bullet fire/impact event handler: it plays the
// surface impact sound and impact/blood effects at the hit point, then spawns the
// bullet tracer from the correct muzzle tag (a plain-weapon "tag_flash", or, for a
// vehicle-mounted weapon, "tag_altfire" / "tag_secondary_flash").
//
// NAME: the function names itself. Its sole CG_Printf argument (0x30049013) is
// the .rdata string at 0x3007a7f4, "CG_BulletHitEvent: unknown vehicle position\n"
// (dumped via objdump -s -j .rdata; referenced ONLY here), printed when a vehicle
// weapon reports a mount position that is neither 1 nor 2.
//
// 0x30085eec / 0x30085efc / 0x30085f00 IDENTITY: these are NOT a second syscall
// dispatcher. They are three .data slots holding const char* pointers into .rdata:
//   [0x30085eec] = 0x300772c0 -> "tag_flash"            (plain-weapon muzzle tag)
//   [0x30085efc] = 0x3007ac10 -> "tag_altfire"          (vehicle mount position 1)
//   [0x30085f00] = 0x3007abfc -> "tag_secondary_flash"  (vehicle mount position 2)
// Each is forwarded verbatim as the tagName argument to CG_BulletTrajectoryEffects. (The single
// runtime trap dispatcher used by this function is [0x30085e9c] = cgame_syscall.)
//
// Callees (identities reused per provisional-decl policy; call shapes re-derived from
// THIS body's bytes):
//   0x3002ca80 CG_PlaySoundAliasByName(void *channelObj, const char *soundName,
//     int entityNum): ECX=channelObj=&origin, EAX=soundName=surface bullet-sound handle,
//     pushed stack arg=0x3fe (the fixed local sound/loop number). Result discarded.
//   [0x30085e9c] cgame_syscall(CG_PLAY_EFFECT_ORIENTED=0xe8, qhandle_t effectHandle,
//     const vec3_t origin, const vec3_t dir): plays an oriented impact effect. Called
//     up to twice — the primary impact effect and the secondary (blood/debris) effect.
//   0x30048d60 CG_BulletTrajectoryEffects(int entityNum, vec3_t impactOrigin, int surfaceType,
//     const char *tagName, int weaponIndex) (Mac order): EAX=impactOrigin=origin, ESI=entityNum,
//     EDI=weaponIndex, stack=[surfaceType, tagName]; ADD ESP,8 (caller-cleaned).
//   0x3002b2b0 CG_Printf(const char *fmt, ...): the "unknown vehicle position"
//     diagnostic (single pushed const char*; ADD ESP,4).
//
// .rdata string constant (dumped via objdump -s -j .rdata; never guessed):
//   0x3007a7f4 = "CG_BulletHitEvent: unknown vehicle position\n"
//
// Globals:
//   0x30134cd8 bg_weaponInfos[]                — the weaponInfo_t* array; [weaponIndex] gives
//                                                the firing weapon record.
//   0x3044bf10 cgs.media.bulletSmallSurfaceSounds[23]/0x3044bf6c cgs.media.bulletLargeSurfaceSounds[23]
//                                              — per-surface bullet impact sound handles.
//   0x3044c274 cgs.media.impactEffects[22][24]        — per-(effectType,surface) impact effect
//                                                handles; the primary effect is read from
//                                                row `fxRow` and the secondary from row
//                                                `fxRow + 6` (base 0x3044c4b4 == +6 rows).
//   0x3044cab4 cgs.media.fleshImpactEffect     — the no-blood flesh impact effect.
//   0x3052ec8c cg_blood.integer                        — cg_blood.integer cvar mirror (0 == blood off).
//   0x3048c6e0 cg_entities[] (centity_t, stride 0x288); the head resolves the
//              linked vehicle entity through this typed base.
//
// ABI (proven from the two call sites 0x3002375e and 0x30045b72; both push 8 dwords and
// clean 0x20 after the call — plain cdecl, caller-cleaned). The eight ordered arguments:
//   arg0 fireEntityNum         [callee ESP+0x18] : firing entity number (indexes cg_entities)
//   arg1 origin                [callee ESP+0x1c] : impact/effect world origin & sound channel
//   arg2 effectDir1            [callee ESP+0x20] : direction for the primary impact effect
//   arg3 effectDir2            [callee ESP+0x24] : direction for the secondary impact effect
//   arg4 weaponIndex           [callee ESP+0x28] : index into bg_weaponInfos[]
//   arg5 surfaceType           [callee ESP+0x2c] : impacted surface type (0..22);
//                                                  forwarded to CG_BulletTrajectoryEffects
//   arg6 linkedEntitySlotPlus1 [callee ESP+0x30] : (linked-vehicle slot + 1), or 0; in/out
//                                                  scratch, also recomputed by the head
//   arg7 vehicleMountPos       [callee ESP+0x34] : vehicle weapon mount position (1/2), or 0
//                                                  to derive it from the firing entity

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>
#include <string.h>
#include "reference_static_assert.h"

/* cg_entities[] base (centity_t, stride 0x288) at 0x3048c6e0 — the same typed
 * view CG_BulletTrajectoryEffects/CG_CalcMuzzlePoint use. */

/* cg_tagFlashName / cg_tagAltfireName / cg_tagSecondaryFlashName (the .data pointer
 * slots at 0x30085eec/0x30085efc/0x30085f00) are declared in client_recovered.h. */

/* Fixed local sound/loop number used for the impact sound (0x3fe pushed at 0x30048f48). */
#define CG_LOCAL_SOUND_ENTITY 0x3fe

/* Firing weapon's low fire-mode/effect-class field (centity_t.stateFilter, +0x88):
 * its low three bits select the vehicle mount position when the caller passes 0. */
#define CG_FIRE_MODE_MASK 0x7

#define CG_BULLET_SURFACE_SOUND_COUNT \
    (sizeof(cgs.media.bulletSmallSurfaceSounds) / \
     sizeof(cgs.media.bulletSmallSurfaceSounds[0]))

REFERENCE_STATIC_ASSERT(cg_bullethitevent_92, CG_BULLET_SURFACE_SOUND_COUNT == sizeof(cgs.media.bulletLargeSurfaceSounds) / sizeof(cgs.media.bulletLargeSurfaceSounds[0])); /* "bullet surface sound rows differ in size" */
REFERENCE_STATIC_ASSERT(cg_bullethitevent_96, CG_BULLET_SURFACE_SOUND_COUNT <= CG_IMPACT_SURFACE_TYPES); /* "bullet sound domain exceeds impact effect domain" */

void CG_BulletHitEvent(int fireEntityNum, vec3_t origin, vec3_t effectDir1, vec3_t effectDir2, int weaponIndex,
                       int surfaceType, int linkedEntitySlotPlus1, int vehicleMountPos)
{
    centity_t *cent;
    centity_t *vehicle;
    weaponInfo_t *weap;
    const char *sound;
    qhandle_t effect;
    qhandle_t secondaryEffect;
    int num;
    int ammoType;

    cent = &cg_entities[fireEntityNum];
    vehicle = NULL;
    if (cent->currentValid) {
        if (cent->currentState.eType == ET_VEHICLE) {
            vehicle = &cg_entities[linkedEntitySlotPlus1 - 1];
        } else if ((cent->currentState.eFlags & 0x100000) && cent->currentState.vehicleEntityNum != 0x3ff
                   && !BG_AllowPlayerWeaponAtVehiclePos((cent->currentState.stateFilter >> 3) & CG_FIRE_MODE_MASK,
                                                        cent->currentState.stateFilter & CG_FIRE_MODE_MASK)) {
            vehicle = &cg_entities[cent->currentState.vehicleEntityNum];
            linkedEntitySlotPlus1 = cent->currentState.vehicleEntityNum + 1;
        }
    } else if (linkedEntitySlotPlus1) {
        vehicle = &cg_entities[linkedEntitySlotPlus1 - 1];
    }

    weap = (weaponInfo_t *)BG_GetInfoForWeapon(weaponIndex);
    ammoType = weap->ammoType;
    if (ammoType != 1 && ammoType) {
        sound = cgs.media.bulletLargeSurfaceSounds[surfaceType];
    } else {
        sound = cgs.media.bulletSmallSurfaceSounds[surfaceType];
    }
    effect = cgs.media.impactEffects[ammoType][surfaceType];
    secondaryEffect = cgs.media.impactEffects[ammoType + 6][surfaceType];
    if (!cg_blood.integer && surfaceType == 7) {
        effect = cgs.media.fleshImpactEffect;
        secondaryEffect = 0;
    }

    CG_PlaySoundAliasByName(CG_LOCAL_SOUND_ENTITY, origin, sound);
    if (effect) {
        trap_FX_PlayEffectID(effect, origin, effectDir1);
    }
    if (secondaryEffect) {
        trap_FX_PlayEffectID(secondaryEffect, origin, effectDir2);
    }

    if (vehicle) {
        if (!vehicle->currentValid || vehicle->currentState.eType != ET_VEHICLE) {
            return;
        }
        if (!vehicleMountPos) {
            vehicleMountPos = cent->currentState.stateFilter & CG_FIRE_MODE_MASK;
        }
        if (vehicleMountPos == 2) {
            num = linkedEntitySlotPlus1 ? linkedEntitySlotPlus1 - 1 : cent->currentState.vehicleEntityNum;
            CG_BulletTrajectoryEffects(num, origin, surfaceType, cg_muzzleTagNames[5], weaponIndex);
            return;
        }
        if (vehicleMountPos == 1) {
            num = linkedEntitySlotPlus1 ? linkedEntitySlotPlus1 - 1 : cent->currentState.vehicleEntityNum;
            CG_BulletTrajectoryEffects(num, origin, surfaceType, cg_muzzleTagNames[4], weaponIndex);
            return;
        }
        CG_Printf("CG_BulletHitEvent: unknown vehicle position\n");
        return;
    }

    if (weap->weaponType == 2 || weap->weaponType == 1) {
        return;
    }
    CG_BulletTrajectoryEffects(fireEntityNum, origin, surfaceType, cg_muzzleTagNames[0], weaponIndex);
}
