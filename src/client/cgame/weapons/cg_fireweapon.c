// Source: uo_cgame_mp_x86.dll 0x30047d20..0x30048044
//
// CG_FireWeapon — run one client weapon-fire event: choose the active weapon,
// apply local first-person recoil, play the muzzle effect and fire sound from the
// correct DObj/tag, arm the looping-fire sound lifetime, and eject brass.
// The embedded "CG_FireWeapon: ent->weapon > BG_GetNumWeapons()"
// diagnostic names this routine, and every side effect is a fire-event effect.
//
// Mac PowerPC parameter order (cent, model, event, muzzleTagIndex, packedWeapon).
// LTCG passes packedWeapon in EAX and the other four as caller-cleaned stack
// arguments. The byte cast on the local view seat reproduces retail's byte load
// (0x30047ea4).

#include "../client_recovered.h"
#include "../globals.h"
#include "math/vector_macros.h"

enum {
    CG_FIRE_EVENT_ALT = 0xa4,
    CG_FIRE_EVENT_SECONDARY = 0xa5,
    CG_FIRE_EVENT_LAST_SHOT = 0xa6,
    CG_FIRE_DRAW_TAG_MODEL = 0x80,
    CG_TURRET_MUZZLE_POSE_MASK = 0x38,
    CG_TURRET_MUZZLE_POSE = 0x08,
    CG_TURRET_SEAT_MASK = 0x07,
    CG_TURRET_SEAT_GUNNER = 0x03,
    CG_LOCAL_VIEW_WEAPON_MODE = 2,
    CG_FIRE_LOOP_TAIL_MS = 51
};

void CG_FireWeapon(centity_t *cent, entityState_t *model, int32_t event, int32_t muzzleTagIndex,
                   uint32_t packedWeapon)
{
    int32_t drawTagModel;
    cgWeaponInfo_t *weaponVisual;
    int32_t weaponIndex;
    entityState_t *effectState;
    qboolean localViewEffect;
    const char *sound;
    struct DObj_s *dobj;
    vec3_t soundOrigin;
    DObjSkelMat tagMatrix;

    /* A positive packed value (bit 7 cleared) overrides the model's weapon.
     * Each arm indexes with its source expression before storing weaponIndex,
     * which keeps weaponIndex memory-resident and model in EBP as retail. */
    drawTagModel = (packedWeapon >> 7) & 1;
    if ((int32_t)(packedWeapon & ~CG_FIRE_DRAW_TAG_MODEL) > 0) {
        weaponVisual = &cg_weapons[packedWeapon & ~CG_FIRE_DRAW_TAG_MODEL];
        weaponIndex = packedWeapon & ~CG_FIRE_DRAW_TAG_MODEL;
    } else {
        if (!model->weapon) {
            return;
        }
        if (model->weapon > BG_GetNumWeapons()) {
            CG_Error(cg_weaponIndexOutOfRangeErrorMessage);
            return;
        }
        weaponVisual = &cg_weapons[model->weapon];
        weaponIndex = model->weapon;
    }

    /* Gas weapons only stamp their fire time. */
    if (BG_GetInfoForWeapon(weaponIndex)->weaponType == WEAPTYPE_GAS) {
        cent->gasFireTime = cg.time;
        return;
    }

    cent->weaponEffectActive = qtrue;

    /* Local first-person fire applies the weapon recoil. */
    if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && model->number == cg.snap->ps.psClientNum) {
        BG_WeaponFireRecoil(&cg.predictedPlayerState, cg.weaponRecoilAngles, cg.viewKickVel);
    }

    /* Turrets use the indexed tag directly. A vehicle-mounted non-gunner pose
     * plays on the vehicle entity, and vehicle events on the model record.
     * Ordinary player weapons leave the latched effect to CG_AddPlayerWeapon. */
    if (model->eType == ET_TURRET) {
        CG_WeaponFlash(model->number, weaponIndex, cent->lerpOrigin, cg.snap->ps.viewLockedEntityNum == model->number,
                       cg_muzzleTagNames[muzzleTagIndex], drawTagModel);
    } else {
        localViewEffect = qfalse;
        effectState = NULL;
        if (model->number < MAX_CLIENTS_IN_SNAPSHOT && (model->eFlags & EF_IN_VEHICLE) &&
            !BG_AllowPlayerWeaponAtVehiclePos((model->poseType >> 3) & CG_TURRET_SEAT_MASK,
                                              model->poseType & CG_TURRET_SEAT_MASK)) {
            localViewEffect = cg.snap->ps.viewLockedEntityNum == model->number;
            if (cg_entities[model->vehicleEntityNum].currentValid) {
                effectState = &cg_entities[model->vehicleEntityNum].currentState;
            }
        } else if (cent->currentState.eType == ET_VEHICLE) {
            effectState = model;
            if (cg.snap->ps.viewLockedEntityNum == model->number) {
                localViewEffect = ((unsigned char)cg_entities[cg.snap->ps.psClientNum].currentState.stateFilter & 7) ==
                                  CG_LOCAL_VIEW_WEAPON_MODE;
            }
        }
        if (effectState) {
            /* One call per case: MSVC hoists the common drawTagModel push
             * above the switch (SUB/DEC dispatch) and merges the tails after
             * the tag push, together with the turret call. */
            switch (event) {
            case CG_FIRE_EVENT_ALT:
                CG_WeaponFlash(effectState->number, weaponIndex, cent->lerpOrigin, localViewEffect,
                                     cg_muzzleTagNames[4], drawTagModel);
                break;
            case CG_FIRE_EVENT_SECONDARY:
                CG_WeaponFlash(effectState->number, weaponIndex, cent->lerpOrigin, localViewEffect,
                                     cg_muzzleTagNames[5], drawTagModel);
                break;
            default:
                CG_WeaponFlash(effectState->number, weaponIndex, cent->lerpOrigin, localViewEffect,
                                     cg_muzzleTagNames[muzzleTagIndex], drawTagModel);
                break;
            }
        }
    }

    /* A looping fire sound arms the centity timer for fireTime plus a tail. */
    if (weaponVisual->loopFireSound) {
        cent->flashSoundLifetime = BG_GetInfoForWeapon(weaponIndex)->fireTime + CG_FIRE_LOOP_TAIL_MS;
    }

    sound = weaponVisual->fireSound;
    if (weaponVisual->lastShotSound && event == CG_FIRE_EVENT_LAST_SHOT) {
        sound = weaponVisual->lastShotSound;
    }
    if (sound) {
        /* Mac CG_FireWeapon: a trajectory fallback in each arm (retail
         * cross-jumps them into one block). */
        if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && model->number == cg.snap->ps.psClientNum) {
            if (weaponVisual->viewDObjSelf &&
                CG_DObjGetViewModelTagMatrix(weaponVisual->viewDObjSelf, cg_muzzleFlashTagName, &tagMatrix)) {
                VectorCopy(tagMatrix.origin, soundOrigin);
            } else {
                BG_EvaluateTrajectory(&model->pos, cg.time, soundOrigin);
            }
        } else {
            dobj = trap_GetDObj(model->number);
            if (dobj && CG_DObjGetWorldTagMatrix(cent, dobj, cg_muzzleFlashTagName, &tagMatrix)) {
                VectorCopy(tagMatrix.origin, soundOrigin);
            } else {
                BG_EvaluateTrajectory(&model->pos, cg.time, soundOrigin);
            }
        }
        CG_PlaySoundAliasByName(model->number, soundOrigin, sound);
    }

    /* Bolt-action weapons suppress automatic brass ejection here. */
    if (!BG_GetInfoForWeapon(weaponIndex)->raiseEnabled) {
        CG_EjectWeaponBrass(model, event);
    }
}
