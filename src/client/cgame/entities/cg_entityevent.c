// Source: uo_cgame_mp_x86.dll 0x30022810..0x30023684 (body, then the 0x48-entry
// jump table at 0x30023564)
//
// CG_EntityEvent: run the client-side sound and effect side effects for one
// entity event. The diagnostic strings name the function ("CG_EntityEvent:ZERO
// EVENT\n", "CG_EntityEvent:%s\n", "Unknown event: '%s'").
//
// ABI: cent in ECX, event in EAX, predicted on the stack. The step and landing
// ranges are an if-chain in retail order (run, jump, walk, prone, a dead second
// jump test, landing, landing pain); the remaining events are one switch whose
// case blocks follow retail's block order.
//
// Shape evidence: the gear-rattle sound of each step leg is the unreferenced
// retained CG_EquipmentSound 0x300226c0 inlined with constant flags (its
// direct CG_PlaySoundAliasByName body appears in every leg; calling
// CG_PlayEntitySoundAliasByName instead inlines only two legs). The separate
// MG42 fire case and the Q3-style separate EV_ITEM_POP/EV_ITEM_RESPAWN bodies
// are identical tails that MSVC merges after switch lowering: the extra lowering
// target selects retail's dense 0x48-entry table (51 targets selects a
// byte-index table), and pop before respawn gives respawn's register rotation
// with pop's entry inside respawn's tail. The wrong-client checks `return`:
// with `break` the step-view copy of the shared DPrintf block is kept instead of
// the stance-stand copy.

#include "../client_recovered.h"
#include "qcommon/fx_types.h"
#include "../globals.h"

#define SURF_TYPECOUNT 23           /* rows of the per-surface sound and effect tables */
#define CG_EVENT_ITEM_COUNT 134     /* EV_ITEM_PICKUP index bound */
#define STEP_TIME 100
#define MAX_STEP_CHANGE 24.0f
#define MIN_STEP_CHANGE -16.0f
#define STEP_CHANGE_SCALE 0.9f
#define STEP_EVENT_BIAS 128
#define FALL_VIEW_MIN_HEIGHT 12.0f
#define FALL_VIEW_HEIGHT_RANGE 26.0f
#define FALL_VIEW_SCALE 4.0f
#define MAX_FALL_VIEW_CHANGE 24
#define PROJECTILE_EXPLOSION_SMOKE 1
#define PROJECTILE_EXPLOSION_NONE 8
#define CG_EVENT_SOUND_NONE 8
#define CG_IMPACT_ROW_GRENADE_BOUNCE 12
#define CG_IMPACT_ROW_EXPLOSION 13
#define CG_IMPACT_ROW_SMOKE 14
#define CG_IMPACT_SURFACE_VEHICLE 23
#define ET_FLAGS_VEHICLE_OVERHEAT 0xc

void CG_EntityEvent(centity_t *cent, int event, int predicted)
{
    entityState_t *es;
    int eventParm;
    float *position;
    int clientNum;
    vec3_t dir;

    es = &cent->currentState;

    if (!event) {
        if (cg_debugEvents.integer)
            CG_Printf("CG_EntityEvent:ZERO EVENT\n");
        return;
    }

    eventParm = es->eventParm;
    position = cent->lerpOrigin;

    if (cg_debugEvents.integer)
        CG_Printf("ent:%3i  event:%3i ", es->number, event);
    if (cg_debugEvents.integer)
        CG_Printf("CG_EntityEvent:%s\n", cg_eventNamesPtr[event]);

    clientNum = es->clientNum;
    if (clientNum < 0 || clientNum >= MAX_CLIENTS)
        clientNum = 0;

    if (event >= EV_FOOTSTEP_RUN_DEFAULT && event < EV_FOOTSTEP_RUN_DEFAULT + SURF_TYPECOUNT) {
        if (cg_footsteps.integer)
            CG_PlayEntitySoundAliasByName(es->number, cgs.media.stepRunSurfaceSounds[event - EV_FOOTSTEP_RUN_DEFAULT]);
        CG_EquipmentSound(es->number, qfalse, qtrue);
        return;
    }
    if (event >= EV_JUMP_DEFAULT && event < EV_JUMP_DEFAULT + SURF_TYPECOUNT) {
        if (cg_footsteps.integer)
            CG_PlayEntitySoundAliasByName(es->number, cgs.media.stepSprintSurfaceSounds[event - EV_JUMP_DEFAULT]);
        CG_EquipmentSound(es->number, qtrue, qfalse);
        return;
    }
    if (event >= EV_FOOTSTEP_WALK_DEFAULT && event < EV_FOOTSTEP_WALK_DEFAULT + SURF_TYPECOUNT) {
        if (cg_footsteps.integer)
            CG_PlayEntitySoundAliasByName(es->number, cgs.media.stepWalkSurfaceSounds[event - EV_FOOTSTEP_WALK_DEFAULT]);
        CG_EquipmentSound(es->number, qfalse, qfalse);
        return;
    }
    if (event >= EV_FOOTSTEP_PRONE_DEFAULT && event < EV_FOOTSTEP_PRONE_DEFAULT + SURF_TYPECOUNT) {
        if (cg_footsteps.integer)
            CG_PlayEntitySoundAliasByName(es->number, cgs.media.stepProneSurfaceSounds[event - EV_FOOTSTEP_PRONE_DEFAULT]);
        CG_EquipmentSound(es->number, qfalse, qfalse);
        return;
    }
    /* Apparent original-source bug: this second jump-event range test is
     * unreachable (the test above returns for every jump event); it would play
     * the run row ungated. Retail keeps the dead block (0x300229a0). */
    if (event >= EV_JUMP_DEFAULT && event < EV_JUMP_DEFAULT + SURF_TYPECOUNT) {
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.stepRunSurfaceSounds[event - EV_JUMP_DEFAULT]);
        CG_EquipmentSound(es->number, qfalse, qtrue);
        return;
    }
    if (event >= EV_LANDING_DEFAULT && event < EV_LANDING_DEFAULT + SURF_TYPECOUNT) {
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.landSurfaceSounds[event - EV_LANDING_DEFAULT]);
        if (clientNum == cg.predictedPlayerState.psClientNum) {
            cg.landChange = -(float)eventParm;
            cg.landTime = cg.time;
        }
        return;
    }
    if (event >= EV_LANDING_PAIN_DEFAULT && event < EV_LANDING_PAIN_DEFAULT + SURF_TYPECOUNT) {
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.landSurfaceSounds[event - EV_LANDING_PAIN_DEFAULT]);
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundLandDamage);
        if (clientNum == cg.predictedPlayerState.psClientNum) {
            float fall;

            fall = (bg_fallDamageMaxHeight.value - bg_fallDamageMinHeight.value) * (eventParm * 0.01f) + bg_fallDamageMinHeight.value;
            if (fall <= FALL_VIEW_MIN_HEIGHT)
                return;
            eventParm = (int)(((fall - FALL_VIEW_MIN_HEIGHT) / FALL_VIEW_HEIGHT_RANGE + 1.0f) * FALL_VIEW_SCALE);
            if (eventParm > MAX_FALL_VIEW_CHANGE)
                eventParm = MAX_FALL_VIEW_CHANGE;
            else if (eventParm <= 0)
                return;
            cg.landChange = -(float)eventParm;
            cg.landTime = cg.time;
        }
        return;
    }

    switch (event) {
    case EV_FOLIAGE_SOUND:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundMovementFoliage);
        break;
    case EV_FATIGUE_SOUND:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundSprintBreathLast);
        break;
    case EV_FATIGUE_LAST_SOUND:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundFatigueBreath);
        break;
    case EV_STANCE_FORCE_STAND:
        if (clientNum != cg.predictedPlayerState.psClientNum) {
            Com_DPrintf("Event %s just for client %i was sent to other clients\n", cg_eventNamesPtr[event], clientNum);
            return;
        }
        if (!cl_stanceTemp.integer)
            trap_Cvar_SetVar(&cl_stance, g_str_zero);
        break;
    case EV_STANCE_FORCE_CROUCH:
        if (clientNum != cg.predictedPlayerState.psClientNum) {
            Com_DPrintf("Event %s just for client %i was sent to other clients\n", cg_eventNamesPtr[event], clientNum);
            return;
        }
        if (!cl_stanceTemp.integer)
            trap_Cvar_SetVar(&cl_stance, "1");
        break;
    case EV_STANCE_FORCE_PRONE:
        if (clientNum != cg.predictedPlayerState.psClientNum) {
            Com_DPrintf("Event %s just for client %i was sent to other clients\n", cg_eventNamesPtr[event], clientNum);
            return;
        }
        if (!cl_stanceTemp.integer)
            trap_Cvar_SetVar(&cl_stance, "2");
        break;
    case EV_STEP_VIEW:
        if (clientNum != cg.predictedPlayerState.psClientNum) {
            Com_DPrintf("Event %s just for client %i was sent to other clients\n", cg_eventNamesPtr[event], clientNum);
            return;
        }
        if (cg.demoPlayback || cg_nopredict.integer || cg_synchronousClients.integer)
            break;
        {
            float oldStep;
            int delta;
            int step;

            delta = cg.time - cg.stepTime;
            if (delta < STEP_TIME)
                oldStep = (float)(cg.stepChange * (STEP_TIME - delta) / STEP_TIME) * STEP_CHANGE_SCALE;
            else
                oldStep = 0;
            step = eventParm - STEP_EVENT_BIAS;
            cg.stepChange = oldStep + step;
            if (cg.stepChange > MAX_STEP_CHANGE)
                cg.stepChange = MAX_STEP_CHANGE;
            else if (cg.stepChange < MIN_STEP_CHANGE)
                cg.stepChange = MIN_STEP_CHANGE;
            cg.stepTime = cg.time;
        }
        break;
    case EV_WATER_TOUCH:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.watrInSound);
        break;
    case EV_WATER_LEAVE:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.watrOutSound);
        break;
    case EV_ITEM_PICKUP:
    case EV_ITEM_PICKUP_QUIET:
    case EV_AMMO_PICKUP:
        {
            int index;
            itemInfo_t *item;

            index = es->eventParm;
            if (index < 1 || index >= CG_EVENT_ITEM_COUNT)
                break;
            item = &cg_items[index];
            if (event == EV_ITEM_PICKUP)
                CG_PlayEntitySoundAliasByName(es->number, item->pickupSound);
            else if (event == EV_AMMO_PICKUP)
                CG_PlayEntitySoundAliasByName(es->number, item->pickupSoundAlt);
            if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && es->number == cg.snap->ps.psClientNum)
                CG_ItemPickup(index);
        }
        break;
    case EV_RELOAD:
        if (cg_weapons[es->weapon].reloadSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].reloadSound);
        else if (cg_weapons[es->weapon].reloadEmptySound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].reloadEmptySound);
        break;
    case EV_RELOAD_FROM_EMPTY:
        if (cg_weapons[es->weapon].reloadEmptySound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].reloadEmptySound);
        else if (cg_weapons[es->weapon].reloadSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].reloadSound);
        break;
    case EV_RELOAD_START:
        if (cg_weapons[es->weapon].reloadStartSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].reloadStartSound);
        break;
    case EV_RELOAD_END:
        if (cg_weapons[es->weapon].reloadEndSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].reloadEndSound);
        break;
    case EV_NOAMMO:
        if (!BG_WeaponIsClipOnly(es->weapon))
            CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundOutOfAmmo);
        if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && es->number == cg.snap->ps.psClientNum)
            CG_OutOfAmmoChange();
        break;
    case EV_DROPWEAPON:
        if (cg_weapons[es->weapon].putawaySound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].putawaySound);
        if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && es->number == cg.snap->ps.psClientNum)
            CG_OutOfAmmoChange();
        break;
    case EV_RAISE_WEAPON:
        if (cg_weapons[es->weapon].raiseSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].raiseSound);
        break;
    case EV_PUTAWAY_WEAPON:
        if (cg_weapons[es->weapon].putawaySound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].putawaySound);
        break;
    case EV_WEAPON_ALT:
        if (cg_weapons[es->weapon].altSwitchSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].altSwitchSound);
        break;
    case EV_DEPLOY_WEAPON:
        if (cg_weapons[es->weapon].deploySound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].deploySound);
        break;
    case EV_BREAKDOWN_WEAPON:
        if (cg_weapons[es->weapon].breakdownSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].breakdownSound);
        break;
    case EV_FIRE_QUADBARREL_1:
        if (predicted) {
            CG_FireWeapon(cent, es, event, 0, 0);
            CG_FireWeapon(cent, es, event, 1, 0);
        }
        break;
    case EV_FIRE_QUADBARREL_2:
        if (predicted) {
            CG_FireWeapon(cent, es, event, 2, 0);
            CG_FireWeapon(cent, es, event, 3, 0);
        }
        break;
    case EV_PULLBACK_WEAPON:
        if (cg_weapons[es->weapon].pullbackSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].pullbackSound);
        break;
    case EV_FIRE_WEAPON:
    case EV_FIRE_WEAPONB:
    case EV_FIRE_WEAPONC:
    case EV_FIRE_WEAPON_LASTSHOT:
        if (predicted)
            CG_FireWeapon(cent, es, event, 0, eventParm);
        break;
    case EV_FIRE_WEAPON_MG42:
        if (predicted)
            CG_FireWeapon(cent, es, event, 0, eventParm);
        break;
    case EV_RECHAMBER_WEAPON:
        if (predicted && cg_weapons[es->weapon].rechamberSound)
            CG_PlayEntitySoundAliasByName(es->number, cg_weapons[es->weapon].rechamberSound);
        break;
    case EV_EJECT_BRASS:
        if (predicted)
            CG_EjectWeaponBrass(es, event);
        break;
    case EV_MELEE_SWIPE:
        if (!BG_GetInfoForWeapon(es->weapon)->ricochet && BG_GetInfoForWeapon(es->weapon)->weaponType != WEAPTYPE_PROJECTILE)
            CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundMeleeSwingSmall);
        else
            CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundMeleeSwingLarge);
        break;
    case EV_MELEE_HIT:
        /* The decoded direction is unused (retail 0x30023148). */
        ByteToDir(es->eventParm, dir);
        CG_PlayEntitySoundAliasByName(es->vehicleEntityNum, cgs.media.soundMeleeHit);
        break;
    case EV_BULLET_TRACER:
        CG_SpawnTracer(es->origin, es->effectEndOrigin, es->eventParm);
        break;
    case EV_PLAYER_TELEPORT_IN:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.teleInSound);
        break;
    case EV_PLAYER_TELEPORT_OUT:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.teleOutSound);
        break;
    case EV_ITEM_POP:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.respawnSound);
        break;
    case EV_ITEM_RESPAWN:
        cent->miscTime = cg.time;
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.respawnSound);
        break;
    case EV_FLAMEBARREL_BOUNCE:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundFlameBarrelBounce);
        break;
    case EV_RAILTRAIL:
        CG_RailTrail(es->cursorHint, es->effectEndOrigin, es->origin);
        break;
    case EV_GRENADE_BOUNCE:
        {
            qhandle_t fx;

            ByteToDir(es->eventParm, dir);
            if (BG_GetInfoForWeapon(es->weapon)->cloth)
                CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, cgs.media.soundSatchelBounce);
            else
                CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, cgs.media.grenadeBounceSurfaceSounds[es->surfType]);
            fx = cgs.media.impactEffects[CG_IMPACT_ROW_GRENADE_BOUNCE][es->surfType];
            if (fx)
                trap_FX_PlayEffectID(fx, position, dir);
        }
        break;
    case EV_GRENADE_SPOON:
        CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, cgs.media.soundUsGrenadeLever);
        break;
    case EV_OVERHEATING:
        if (es->eType & ET_FLAGS_VEHICLE_OVERHEAT)
            CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, cgs.media.soundMgOverheatVehicle);
        else
            CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, cgs.media.soundMgOverheat);
        break;
    case EV_PROJECTILE_LAUNCH:
        if (es->eventParm != CG_EVENT_SOUND_NONE && cgs.media.shellFlashSounds[es->eventParm])
            CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, cgs.media.shellFlashSounds[es->eventParm]);
        break;
    case EV_PROJECTILE_INCOMING:
        if (es->eventParm != CG_EVENT_SOUND_NONE && cgs.media.barrageIncomingSounds[es->eventParm])
            CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, cgs.media.barrageIncomingSounds[es->eventParm]);
        break;
    case EV_PROJECTILE_EXPLODE:
    case EV_PROJECTILE_EXPLODE_NOMARKS:
        {
            int type;
            qhandle_t fx;
            const char *sound;
            sfx_bolt_info_t bolt;

            ByteToDir(es->eventParm, dir);
            type = es->scale;
            if (type != PROJECTILE_EXPLOSION_NONE) {
                if (type == PROJECTILE_EXPLOSION_SMOKE) {
                    bolt.entityNum = es->number;
                    bolt.boneIndex = trap_FX_GetBoneIndex(es->number, "g_body");
                    if (bolt.boneIndex >= 0)
                        trap_FX_PlayEntityEffectID(cgs.media.impactEffects[CG_IMPACT_ROW_SMOKE][es->surfType], position, NULL, &bolt);
                } else if ((es->eFlags & EF_IN_VEHICLE)
                           && (fx = cgs.media.impactEffects[CG_IMPACT_ROW_EXPLOSION + type][CG_IMPACT_SURFACE_VEHICLE]) != 0) {
                    trap_FX_PlayEffectID(fx, position, dir);
                } else {
                    fx = cgs.media.impactEffects[CG_IMPACT_ROW_EXPLOSION + type][es->surfType];
                    if (fx)
                        trap_FX_PlayEffectID(fx, position, dir);
                }
                /* The explosion sound rows are one contiguous [type][surface] table. */
                CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, (&cgs.media.grenadeExplodeSurfaceSounds)[type][es->surfType]);
            }
            if (cg_weapons[es->weapon].projectileExplosionEffect)
                trap_FX_PlayEffectID(cg_weapons[es->weapon].projectileExplosionEffect, position, dir);
            sound = cg_weapons[es->weapon].projectileExplosionSound;
            if (sound && sound[0])
                CG_PlaySoundAliasByName(ENTITYNUM_WORLD, position, sound);
        }
        break;
    case EV_SOUND_ALIAS:
        CG_PlaySoundAliasByName(es->number, es->origin, CG_ConfigString(CS_SOUNDS + es->eventParm));
        break;
    case EV_DEATH:
        CG_PlayEntitySoundAliasByName(es->number, cgs.media.soundDeath);
        break;
    case EV_OBITUARY:
        CG_Obituary(cent);
        break;
    case EV_DEBUG_LINE:
        CG_Beam(cent);
        break;
    case EV_PLAY_FX:
        CG_PlayFx(cent, NULL);
        break;
    case EV_PLAY_FX_DIR:
        ByteToDir(es->scale, dir);
        CG_PlayFx(cent, dir);
        break;
    case EV_PLAY_FX_ON_TAG:
        CG_PlayFxOnTag(cent, es->eventParm);
        break;
    case EV_EMPTYCLIP:
    case EV_FIRE_MELEE:
    case EV_MELEE_MISS:
    case EV_BULLET_HIT:
    case EV_BULLET_HIT_CLIENT_SMALL:
    case EV_BULLET_HIT_CLIENT_LARGE:
    case EV_PAIN:
    case EV_CROUCH_PAIN:
    case EV_EARTHQUAKE:
    case EV_REMOVE_WEAPON_ATTACHMENTS:
    case EV_GRENADE_SUICIDE:
        break;
    case EV_MOLOTOV_EXPLODE:
    case EV_MOLOTOV_EXPLODE_NOMARKS:
    case EV_BULLET:
    case EV_PLAY_FX_ON_PLAYER:
    case EV_STOP_ATTACHED_FX:
    default:
        CG_Error("Unknown event: '%s'", cg_eventNamesPtr[event]);
        break;
    }
}
