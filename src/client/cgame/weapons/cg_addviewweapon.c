// Source: uo_cgame_mp_x86.dll 0x30046570..0x30046a37
//
// CG_AddViewWeapon — build the local first-person weapon placement, advance its
// XModel animation, and hand it to CG_AddPlayerWeapon.  The mechanical
// BG_PlayerStateToEntityState assignment is a size-only false match.

#include <string.h>

#include "../client_recovered.h"
#include "../globals.h"

enum {
    CG_VIEW_WEAPON_RENDERFX = 12,
    CG_DRAW_GUN_HIDDEN = 0,
    CG_DRAW_GUN_ALWAYS = 2
};

#define CG_VIEW_WEAPON_PULLBACK_FLAG ((uint32_t)0x00000020u)
#define CG_MILLISECONDS_TO_SECONDS 0.001f
#define CG_VIEW_WEAPON_PULLBACK_DISTANCE (-19.0f)

#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

void CG_AddViewWeapon(playerState_t *ps)
{
    qboolean drawViewWeapon;
    float overlayFrac;
    cgWeaponInfo_t *wi;
    refEntity_t hand;
    axis_t viewAxis;
    axis_t offsetAxis;
    vec3_t angles;
    pm_weapon_angle_state_t state;
    float fovOffset;
    vec3_t gunOffset;

    drawViewWeapon = qtrue;

    if (ps->pmType == PM_TYPE_SPECTATOR || ps->pmType == PM_TYPE_INTERMISSION) {
        return;
    }
    if (ps->pmType >= PM_TYPE_DEAD) {
        CG_ResetWeaponAnimTrees(ps);
        return;
    }

    // no gun if in third person view
    if (cg.renderingThirdPerson) {
        return;
    }

    if (cg_drawGun.integer != CG_DRAW_GUN_ALWAYS &&
        (cg_drawGun.integer == CG_DRAW_GUN_HIDDEN || CG_GetWeapReticleZoom(&overlayFrac))) {
        drawViewWeapon = qfalse;
    }

    if (cg.viewWeaponSuppressed) {
        return;
    }

    if ((ps->entityStateFlags & EF_RESTRICTED_MASK) &&
        !BG_AllowPlayerWeaponAtVehiclePos(ps->vehicleType, ps->vehiclePosition)) {
        if (ps->currentWeapon > 0) {
            CG_WeaponRunXModelAnims(ps, &cg_weapons[ps->currentWeapon]);
        }
        return;
    }

    if (ps->currentWeapon > 0) {
        CG_RegisterWeapon(ps->currentWeapon);
        wi = &cg_weapons[ps->currentWeapon];
        CG_CalculateWeaponPosition_Sway();
        CG_CalculateWeaponPostion_PositionToADS();

        memset(&hand, 0, sizeof(hand));

        // set up gun position
        CG_CalculateWeaponPosition(hand.origin);
        AnglesToAxis(cg.refdefViewAngles, viewAxis);

        state.ps = ps;
        state.speed = cg.xyspeed;
        state.frameTime = cg.frametime * CG_MILLISECONDS_TO_SECONDS;
        state.moveOffset[0] = cg.weaponPosition.weaponPositionPrevAngles[0];
        state.moveOffset[1] = cg.weaponPosition.weaponPositionPrevAngles[1];
        state.moveOffset[2] = cg.weaponPosition.weaponPositionPrevAngles[2];
        state.idleScale = cg.weaponPosition.weaponPositionMoveScale;
        state.time = cg.time - ps->deltaTime;
        if (cg.damageDirLatestServerTime) {
            state.viewKickStartTime = cg.damageDirLatestServerTime - ps->deltaTime;
        } else {
            state.viewKickStartTime = 0;
        }
        state.viewKickPitch = cg.v_dmg_pitch;
        state.viewKickYaw = cg.v_dmg_roll;
        state.recoilPitch = cg.weaponPositionBaseAngles[0];
        state.recoilYaw = cg.weaponPositionBaseAngles[1];
        state.recoilRoll = cg.weaponPositionBaseAngles[2];
        state.recoilPitchVelocity = cg.weaponRecoilAngles[0];
        state.recoilYawVelocity = cg.weaponRecoilAngles[1];
        /* The third recoil float is copied through the +0x40 word as a dword. */
        memcpy(&state.weaponRecoilState, &cg.weaponRecoilAngles[2], sizeof(state.weaponRecoilState));
        state.baseAngles[0] = cg.weaponSwayAngles[0];
        state.baseAngles[1] = cg.weaponSwayAngles[1];
        state.baseAngles[2] = cg.weaponSwayAngles[2];

        BG_CalculateWeaponAngles(&state, angles);
        AnglesToAxis(angles, offsetAxis);
        MatrixMultiply(offsetAxis, viewAxis, hand.axis);

        if (BG_IsAimDownSightWeapon(ps->currentWeapon) && ps->adsFraction != 0.0f) {
            AxisToAngles(hand.axis, angles);
            cg.effectProjAnglePitch = AngleNormalize360(angles[0]);
            cg.effectProjAngleYaw = AngleNormalize360(angles[1]);
        } else {
            cg.effectProjAnglePitch = cg.refdefViewAngles[0];
            cg.effectProjAngleYaw = cg.refdefViewAngles[1];
        }

        /* Store the advanced weapon-position state back to its persistent globals. */
        cg.weaponPosition.weaponPositionPrevAngles[0] = state.moveOffset[0];
        cg.weaponPosition.weaponPositionPrevAngles[1] = state.moveOffset[1];
        cg.weaponPosition.weaponPositionPrevAngles[2] = state.moveOffset[2];
        cg.weaponPosition.weaponPositionMoveScale = state.idleScale;
        cg.weaponPositionBaseAngles[0] = state.recoilPitch;
        cg.weaponPositionBaseAngles[1] = state.recoilYaw;
        cg.weaponPositionBaseAngles[2] = state.recoilRoll;
        cg.weaponRecoilAngles[0] = state.recoilPitchVelocity;
        cg.weaponRecoilAngles[1] = state.recoilYawVelocity;
        memcpy(&cg.weaponRecoilAngles[2], &state.weaponRecoilState, sizeof(cg.weaponRecoilAngles[2]));

        CG_WeaponRunXModelAnims(ps, wi);

        hand.renderfx = CG_VIEW_WEAPON_RENDERFX;

        fovOffset = 0.0f;
        if ((cg.predictedPlayerState.playerStateFlags & CG_VIEW_WEAPON_PULLBACK_FLAG) &&
            BG_GetInfoForWeapon(cg.predictedPlayerState.currentWeapon)->weaponClass == WEAPCLASS_LMG) {
            fovOffset = CG_VIEW_WEAPON_PULLBACK_DISTANCE;
            CG_OffsetLMG(fovOffset);
        }

        /* The three gun offsets are read once into a local vector: retail keeps
         * x and y on the x87 stack and copies z to a frame slot (0x300468f7).
         * each element is reached only through its own pointer, so c2 gives
         * the scalarised elements symbol numbers above the viewaxis field symbols
         * (0xdc..0x144); the gun leaf then ranks first in all nine products
         * (retail `fld gun; fmul axis`, 0x3004690c..0x300469be). */
        {
            float *gunX = &gunOffset[0];
            float *gunY = &gunOffset[1];
            float *gunZ = &gunOffset[2];

            *gunX = cg_gun_x.value;
            *gunY = cg_gun_y.value;
            *gunZ = cg_gun_z.value;
            VectorMA(hand.origin, *gunX, cg.refdef.viewaxis[0], hand.origin);
            VectorMA(hand.origin, *gunY, cg.refdef.viewaxis[1], hand.origin);
            VectorMA(hand.origin, *gunZ, cg.refdef.viewaxis[2], hand.origin);
        }

        CG_AddPlayerWeapon(&hand, ps, &cg.predictedPlayerEntity, drawViewWeapon, fovOffset);
    } else {
        cg.effectProjAnglePitch = cg.refdefViewAngles[0];
        cg.effectProjAngleYaw = cg.refdefViewAngles[1];
        cg.adsViewOffset[0] = 0;
        cg.adsViewOffset[1] = 0;
        cg.adsViewOffset[2] = 0;
    }
}
