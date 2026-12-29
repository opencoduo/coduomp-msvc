// Source: uo_cgame_mp_x86.dll 0x30047be0..0x30047d15

#include "client/cgame/client_recovered.h"
#include "qcommon/fx_types.h"
#include "client/cgame/globals.h"

/*
 * CG_EjectWeaponBrass (0x30047be0)
 *
 * Ejects the firing weapon's shell-casing ("brass") effect from the entity's
 * "tag_brass" bone. Called thiscall with `self` (the shared entityState-shaped
 * current/model record) in ECX and
 * a single cdecl stack arg `eventId` (the weapon-event id). Callers: CG_EntityEvent
 * (0x300230e6, event 0xa8 leg), the fire-effect path at 0x30023856, and
 * CG_FireWeapon (0x30048034).
 * The Mac CG_EjectWeaponBrass performs the matching weapon-DObj, tag_brass, and
 * effect-play sequence, resolving the source name.
 *
 * Effect selection (0x30047c22..): record = &cg_weapons[weaponModel]
 * (IMUL 0x1c4; ADD 0x30413580). If eventId == 0xa6 the eject handle is
 * record->lastShotEjectEffect (+0x170); otherwise record->shellEjectEffect
 * (+0x16c). A zero handle skips the play (JZ end in each leg).
 *
 * Object id for the tag resolve (0x30047c45.. and its 0xa6-less twin 0x30047cab..):
 *   objId = self->number, UNLESS this is the local player's own first-person view --
 *   cg.snap->ps.playerStateFlags has PSF_PLAYER_ENTITY_MASK set AND
 *   self->number == cg.snap->ps.psClientNum -- in which case objId = weaponModel + 0x400
 *   (the view-weapon DObj handle, so the brass ejects from the first-person model).
 *
 * Play:
 *   boltInfo.entityNum = objId; boltInfo.boneIndex is filled by
 *   cgame_syscall(CG_RESOLVE_TAG, objId, "tag_brass"); if that is < 0 the tag does
 *   not exist and the play is skipped, otherwise
 *   cgame_syscall(CG_PLAY_EFFECT_ON_TAG, effectHandle, &cg_brassEffectOrigin, 0,
 *                 &boltInfo) plays the eject effect on the resolved tag.
 *
 * The two legs (0xa6 vs. not) are identical except for which record field supplies
 * the handle and (in the 0xa6 leg) the extra `[ESP+0x14] == 0xa6` guard; both build
 * the same boltInfo/origin/dir arguments to the 0xe9 trap.
 *
 * Name: role name proven by the "tag_brass" tag literal (0x3007a8cc) plus the shared
 * CG_FireWeapon out-of-range error string.
 */

enum {
    CG_BRASS_ENTITY_TYPE_LIMIT = 16,
    CG_BRASS_LAST_SHOT_EVENT = 166
};

void CG_EjectWeaponBrass(entityState_t *self, int eventId)
{
    cgWeaponInfo_t *weaponInfo;
    sfx_bolt_info_t boltInfo;
    int weapon;

    if (!cg_brass.integer) {
        return;
    }
    if (self->eType >= CG_BRASS_ENTITY_TYPE_LIMIT) {
        return;
    }
    weapon = self->weapon;
    if (!weapon) {
        return;
    }
    if (weapon > BG_GetNumWeapons()) {
        CG_Error(cg_weaponIndexOutOfRangeErrorMessage);
        return;
    }

    weaponInfo = &cg_weapons[weapon];

    /* Retail 0x30047c43/0x30047ca1: the last-shot override is used only when it
     * is set and eventId is 0xa6; otherwise the shell effect, when set. Each leg
     * resolves the tag and reloads its handle after the syscall. */
    if (weaponInfo->lastShotEjectEffect && eventId == CG_BRASS_LAST_SHOT_EVENT) {
        if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && self->number == cg.snap->ps.psClientNum) {
            boltInfo.entityNum = CG_WeaponDObjHandle(weapon);
        } else {
            boltInfo.entityNum = self->number;
        }
        boltInfo.boneIndex = trap_FX_GetBoneIndex(boltInfo.entityNum, cg_brassEjectTagName);
        if (boltInfo.boneIndex < 0) {
            return;
        }
        trap_FX_PlayEntityEffectID(weaponInfo->lastShotEjectEffect, cg_brassEffectOrigin, 0, &boltInfo);
    } else if (weaponInfo->shellEjectEffect) {
        if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && self->number == cg.snap->ps.psClientNum) {
            boltInfo.entityNum = CG_WeaponDObjHandle(weapon);
        } else {
            boltInfo.entityNum = self->number;
        }
        boltInfo.boneIndex = trap_FX_GetBoneIndex(boltInfo.entityNum, cg_brassEjectTagName);
        if (boltInfo.boneIndex < 0) {
            return;
        }
        trap_FX_PlayEntityEffectID(weaponInfo->shellEjectEffect, cg_brassEffectOrigin, 0, &boltInfo);
    }
}
