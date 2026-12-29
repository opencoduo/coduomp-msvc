// Source: uo_cgame_mp_x86.dll 0x30045ca0..0x30046487
//
// CG_AddPlayerWeapon — attach/render the held or first-person weapon. For the
// first-person (ps != NULL) path it builds the view-weapon refEntity (RT_MODEL,
// renderfx 0x8c, lightingOrigin from the player origin + viewHeightCurrent with a
// scaled lean/yaw deflection), advances the view DObj's animation by
// cg.frametime seconds plus an in-place trace-part begin/prep/flush pass,
// processes weapon notetracks, offsets the entity origin by the cg_gunX/Y/Z
// cvars along the refdef view axes, optionally submits it to the scene, commits
// the placement to cg.specialTagPlacement, publishes the tag_brass bone's world
// position to cg_brassEffectOrigin, and (for an actively-firing GAS weapon)
// emits flame chunks from the tag_flash bone's world position. The tail
// consumes the centity's weapon-fire effect latch and plays the muzzle-flash
// effect on the resolved tag ("tag_flash" via the cg_muzzleTagNames[0] slot).
// The world-player (ps == NULL) path only updates the looping flash sound and
// runs the latch/muzzle tail; its refEntity is built but never submitted.
// Item_ListBox_Paint was a UI size collision and is rejected by the
// DObj/weapon/centity data flow.

#include "../client_recovered.h"
#include "qcommon/fx_types.h"
#include "math/vector_macros.h"

#include <string.h>

enum {
    /* cent->currentState.stateFilter packs the vehicle type (bits 3..5) and
     * seat position (bits 0..2) tested when no playerState is supplied
     * (30045d4e..30045d66, BG_AllowPlayerWeaponAtVehiclePos inlined). */
    CG_WEAPON_POSE_TYPE_SHIFT = 3,
    CG_WEAPON_POSE_FIELD_MASK = 0x07
};

/* Retained trap veneers (module/ui_display_context_traps.c); LTCG inlines them. */

void CG_AddPlayerWeapon(refEntity_t *parent, playerState_t *ps, centity_t *cent, qboolean viewWeapon,
                        float viewOriginOffset)
{
    entityState_t *es;
    refEntity_t gun;
    DObjSkelMat tagMatrix;
    int partBits[4];
    matrix43_t placement;
    vec3_t flameAngles;
    const weaponInfo_t *weapon;
    cgWeaponInfo_t *weapInfo;
    DObjSkelMat *boneMatrix;
    int bone;
    int weaponNum;
    qboolean localFirstPerson;
    qboolean isPlayerView;

    es = &cent->currentState;
    localFirstPerson = (cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && es->number == cg.snap->ps.psClientNum;
    weaponNum = es->weapon;
    isPlayerView = ps != NULL;
    if (isPlayerView && cg.screenReadyState) {
        return;
    }

    if (es->eFlags & EF_RESTRICTED_MASK) {
        if (ps) {
            if (!BG_AllowPlayerWeaponAtVehiclePos(ps->vehicleType, ps->vehiclePosition)) {
                return;
            }
        } else if (!BG_AllowPlayerWeaponAtVehiclePos((es->stateFilter >> CG_WEAPON_POSE_TYPE_SHIFT) & CG_WEAPON_POSE_FIELD_MASK,
                                                     es->stateFilter & CG_WEAPON_POSE_FIELD_MASK)) {
            return;
        }
    }

    CG_RegisterWeapon(weaponNum);
    weapInfo = &cg_weapons[weaponNum];
    weapon = BG_GetInfoForWeapon(weaponNum);

    if (!ps) {
        CG_WeaponUpdateLoopingSound(cent);
    }

    memset(&gun, 0, sizeof(gun));
    VectorCopy(parent->lightingOrigin, gun.lightingOrigin);
    gun.shadowPlane = parent->shadowPlane;
    gun.renderfx = parent->renderfx;

    if (isPlayerView) {
        gun.shaderRGBA[0] = 255;
        gun.shaderRGBA[1] = 255;
        gun.shaderRGBA[2] = 255;
        gun.shaderRGBA[3] = 255;
        gun.dobj = weapInfo->viewDObjSelf;
        VectorCopy(ps->psOrigin, gun.lightingOrigin);
        gun.lightingOrigin[2] += ps->viewHeightCurrent;
        gun.reType = RT_MODEL;
        gun.renderfx = RF_LIGHTING_ORIGIN | RF_DEPTHHACK | RF_FIRST_PERSON;
        AddLeanToPosition(gun.lightingOrigin, ps->viewAngles[1], ps->leanFraction, 16.0f, 20.0f);

        {
            float frameTime;

            frameTime = cg.frametime;
            trap_DObjUpdateInfo(weapInfo->viewDObjSelf, frameTime * 0.001f);
        }

        memset(partBits, 0xff, sizeof(partBits));
        if (!trap_DObjCreateSkelForBones(weapInfo->viewDObjSelf, partBits)) {
            trap_DObjCalcAnim(weapInfo->viewDObjSelf, partBits);
            trap_DObjCalcSkel(weapInfo->viewDObjSelf, partBits);
        }

        CG_ProcessWeaponNoteTracks();

        VectorCopy(parent->origin, gun.origin);
        AxisCopy(parent->axis, gun.axis);
        {
            int i;

            for (i = 0; i < 3; i++) {
                gun.origin[i] += (cg_gun_x.value + viewOriginOffset) * cg.refdef.viewaxis[0][i];
                gun.origin[i] += cg.refdef.viewaxis[1][i] * cg_gun_y.value;
                gun.origin[i] += cg.refdef.viewaxis[2][i] * cg_gun_z.value;
            }
        }

        if (viewWeapon) {
            trap_R_AddRefEntityToScene(&gun);
        }

        VectorCopy(gun.origin, cg.specialTagPlacement.origin);
        AxisCopy(gun.axis, cg.specialTagPlacement.axis);

        bone = trap_DObjGetBoneIndex(weapInfo->viewDObjSelf, cg_brassEjectTagName);
        if (bone > -1) {
            boneMatrix = trap_DObjGetMatrixArray(weapInfo->viewDObjSelf) + bone;
            AxisCopy(gun.axis, placement.axis);
            VectorCopy(gun.origin, placement.origin);
            DObjSkel2MatrixMultiply43(boneMatrix, &placement, &tagMatrix);
            VectorCopy(tagMatrix.origin, cg_brassEffectOrigin);
        }

        if (weapon->weaponType == WEAPTYPE_GAS && (cg.predictedPlayerState.entityStateFlags & EF_FIRING)) {
            bone = trap_DObjGetBoneIndex(weapInfo->viewDObjSelf, cg_muzzleFlashTagName);
            if (bone > -1) {
                boneMatrix = trap_DObjGetMatrixArray(weapInfo->viewDObjSelf) + bone;
                AxisCopy(gun.axis, placement.axis);
                VectorCopy(gun.origin, placement.origin);
                DObjSkel2MatrixMultiply43(boneMatrix, &placement, &tagMatrix);
                if (cent->currentState.number == cg.snap->ps.psClientNum) {
                    VectorCopy(cg.predictedPlayerState.viewAngles, flameAngles);
                } else {
                    VectorCopy(cent->lerpAngles, flameAngles);
                }
                CG_FireFlameChunks(flameAngles, cent, tagMatrix.origin, 1.8f, 1, 0);
            }
        }
    }

    if (!cent->weaponEffectActive) {
        return;
    }
    if (localFirstPerson && !isPlayerView) {
        return;
    }
    cent->weaponEffectActive = qfalse;
    if (!viewWeapon) {
        return;
    }

    /* Mac CG_AddPlayerWeapon makes these two CG_WeaponFlash calls; Windows
     * inlines both (drawTagModel 0 folds the CG_FakeTrajectoryEffects call).
     * The callee delays this body, CG_Player and CG_AddPacketEntities by an
     * LTCG pass, so CG_AddPacketEntities follows CG_EntityEvent (float pool
     * 0x3007c3f8/0x3007c3fc). The world arm tests the world flash
     * effect before the call (Mac 0x584c4 has no such test): retail loads
     * cent->currentState.number only after that test's je (0x3004642d); the
     * inlined callee's repeated test folds into it. */
    if (isPlayerView) {
        CG_WeaponFlash(CG_WeaponDObjHandle(weaponNum), weaponNum, cg.specialTagPlacement.origin, qtrue, cg_muzzleTagNames[0], qfalse);
    } else if (cg_weapons[weaponNum].worldFlashEffect) {
        CG_WeaponFlash(cent->currentState.number, weaponNum, cent->lerpOrigin, qfalse, cg_muzzleTagNames[0], qfalse);
    }
}
