/*
 * Retail game g_misc translation unit (0x2002d4b0..0x2002fa80): functions in
 * retail address order.
 */
/* Retail keeps one abs body, PM_FloatAbs (bg_pmove); Q_fabs users inline it. */
#define Q_fabs PM_FloatAbs
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
#include "recovered_game.h"
#include "g_public.h"
#include "game_globals.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "level_locals.h"
#include "scr_vm.h"

/* ---- declarations of the former entity_management.c ---- */
/* ------------------------------------------------------------------ */
/*  Constants                                                          */
/* ------------------------------------------------------------------ */

/* World and none occupy the top entity numbers; spawned entities stop before world. */
#define MAX_SPAWNED_ENTITIES ENTITYNUM_WORLD
#define PLAYER_CLONE_TOGGLE_S_FLAG 0x00000008u
#define CLIENT_ORIGIN_Z_SNAP_OFFSET 1.0f
#define CLIENT_TELEPORT_BIT 0x00000008u
#define TELEPORT_EXIT_EVENT 206
#define TELEPORT_ENTER_EVENT 207
#define TELEPORT_LAUNCH_SPEED 400.0f
#define TELEPORT_PM_TIME 160
#define TELEPORT_NO_LAUNCH_FLAGS EF_FORCED_STANCE_MASK
#define TELEPORT_KNOCKBACK_FLAG 0x00000200u
#define SOUND_BLEND_PITCH_SCALE 100.0f
#ifndef M_PI
#define M_PI 3.14159265358979323846 /* original double64 0x400921fb54442d18 */
#endif
#define SOUND_BLEND_PITCH_MAX 0.99f
#define TURRET_TAG_FLASH "tag_flash"
#define TURRET_TAG_PLAYER "tag_player"
#define TURRET_TAG_WEAPON "tag_weapon"
#define TURRET_TAG_AIM "tag_aim"
#define TURRET_TAG_AIM_ANIMATED "tag_aim_animated"
#define TURRET_TAG_BUTT "tag_butt"
#define TURRET_BULLET_MISS_EVENT_PARM 128
#define TURRET_STATE_REST_PITCH_RECOVERING_FLAG 0x00000100u
#define TURRET_STATE_REST_PITCH_CLAMP_FLAG 0x00000200u
#define TURRET_STATE_REST_PITCH_CLAMP_UP_FLAG 0x00000400u
#define TURRET_STATE_CLIENT_REFRESH_FLAG 0x00000800u
#define TURRET_CLIENT_STATE_TOGGLE_FLAG 0x00000008u
#define TURRET_CLIENT_FIRING_FLAG 0x00000200u
#define TURRET_CLIENT_CLEAR_PS_FLAGS EF_FORCED_STANCE_MASK
#define TURRET_CLIENT_THINK_MSEC 50
#define TURRET_FIRE_SOUND_SHOTS 3
#define TURRET_THINK_MSEC 50
#define TURRET_DEFAULT_TURN_RATE 200.0f
#define TURRET_FAST_REST_PITCH_RATE 360.0f
#define TURRET_OVERHEAT_THRESHOLD 1.0f
#define TURRET_OVERHEAT_CLEAR_THRESHOLD 0.5f
#define TURRET_INIT_PITCH_STEPS 30
#define TURRET_INIT_PITCH_RANGE -90.0f
#define TURRET_INIT_TRACE_CONTENTS 0x00000011
#define TARGET_LOCATION_CONFIGSTRING_BASE 53
#define TARGET_LOCATION_LINK_DELAY 200
#define TURRET_USE_MODE_DEFAULT 0
#define TURRET_USE_MODE_ALT 1
#define TURRET_USE_MODE_GUNNER 2
#define TURRET_USE_PS_FLAG_ALT 0x00004000u
#define TURRET_USE_PS_FLAG_GUNNER 0x00002000u
#define TURRET_USE_PS_FLAG_MASK      (TURRET_USE_PS_FLAG_ALT | TURRET_USE_PS_FLAG_GUNNER)
#define TURRET_STOP_USE_SELECTOR_ALT_BUTTON_FLAG 0x00000002
#define TURRET_STOP_USE_SELECTOR_GUNNER_BUTTON_FLAG 0x00000001
#define TURRET_STOP_USE_EVENT_DISABLED -1
#define TURRET_STOP_USE_EVENT_ALT 1
#define TURRET_STOP_USE_EVENT_GUNNER 2
#define TURRET_POSITION_BLEND_MSEC 1000.0f
#define TURRET_TRACE_CONTENTS MASK_PLAYERSOLID
#define TURRET_MAX_COUNT MAX_TURRETS
#define TURRET_DEFAULT_HEALTH 100
#define TURRET_STATE_INITIAL_FLAGS 3u
#define TURRET_CLIPMASK 1
#define TURRET_SCRIPT_CONTENTS 0x00200004u
#define TURRET_SV_FLAGS 0x00000080u
#define TURRET_ENTITY_LINK_USE_FLAG 0x00002000u
#define TURRET_BOUND_XY 32.0f
#define TURRET_BOUND_Z 56.0f
#define MISC_SPAWNER_THINK_MSEC 100

GAME_I386_LAYOUT_ASSERT(bg_static_animation_table_anim_tree_offset,
                      offsetof(bg_static_animation_table_t, animTreeHandle) ==
                      0x0a7ac8u);

int trap_XAnimGetNumChildren(scr_anim_t anim);
scr_anim_t trap_XAnimGetChildAt(scr_anim_t anim, int childIndex);
void trap_XAnimClearTreeGoalWeightsStrict(XAnimTree *tree, scr_anim_t anim,
                                          float blendTime);
void trap_XAnimSetGoalWeight(XAnimTree *tree, scr_anim_t anim, float weight,
                             float goalTime, float rate,
                             uint16_t notifyName, qboolean restart);
void trap_XAnimCalcAbsDelta(XAnimTree *tree, scr_anim_t anim, float *rot,
                            float *trans);

/* ------------------------------------------------------------------ */
/*  0x7975b  G_Spawn                                                  */
/* ------------------------------------------------------------------ */

/*
 * Allocate a new entity from the free list or entity array.
 *
 * First tries to reuse an entity from the free list. If the free list
 * is empty, allocates a new entity by extending the entity array.
 * Fails with G_Error if MAX_ENTITIES is reached.
 *
 * Returns pointer to the newly allocated and initialized entity.
 */
void G_InitGentity(gentity_t *ent);

/* ---- data of this retail unit (former game_globals.c) ---- */
static turret_state_t g_turretStates[MAX_TURRETS];



/* ------------------------------------------------------------------ */
/*  0x5a2d4  SP_info_camp                                             */
/* ------------------------------------------------------------------ */

void SP_info_camp(gentity_t *ent)
{
    G_SetOrigin(ent, ent->currentOrigin);
}

/* ------------------------------------------------------------------ */
/*  0x5a303  SP_info_null                                             */
/* ------------------------------------------------------------------ */

void SP_info_null(gentity_t *ent)
{
    G_FreeEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5a326  SP_info_notnull                                          */
/* ------------------------------------------------------------------ */

void SP_info_notnull(gentity_t *ent)
{
    G_SetOrigin(ent, ent->currentOrigin);
}

/* ------------------------------------------------------------------ */
/*  0x5a355  SP_light                                                 */
/* ------------------------------------------------------------------ */

void SP_light(gentity_t *ent)
{
    G_FreeEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5a378  TeleportPlayer                                           */
/* ------------------------------------------------------------------ */

void TeleportPlayer(gentity_t *ent, const float *origin, const float *angles)
{
    int wasLinked;
    gentity_t *temp;

    if (ent->client->sessionState == 0) {
        temp = G_TempEntity(ent->client->ps.psOrigin, TELEPORT_ENTER_EVENT);
        temp->s.clientNum = ent->s.clientNum;

        temp = G_TempEntity(origin, TELEPORT_EXIT_EVENT);
        temp->s.clientNum = ent->s.clientNum;
    }

    wasLinked = ent->linkedState;
    trap_UnlinkEntity(ent);

    ent->client->ps.psOrigin[0] = origin[0];
    ent->client->ps.psOrigin[1] = origin[1];
    ent->client->ps.psOrigin[2] = origin[2];
    ent->client->ps.psOrigin[2] += CLIENT_ORIGIN_Z_SNAP_OFFSET;

    /* Win32 RVA 0x2d636 uses OR, so the original launch branch is unreachable. */
    if (!(ent->client->ps.entityStateFlags | TELEPORT_NO_LAUNCH_FLAGS)) {
        AngleVectors(angles, ent->client->ps.velocity, NULL, NULL);
        ent->client->ps.velocity[0] *= TELEPORT_LAUNCH_SPEED;
        ent->client->ps.velocity[1] *= TELEPORT_LAUNCH_SPEED;
        ent->client->ps.velocity[2] *= TELEPORT_LAUNCH_SPEED;
        ent->client->ps.pmTime = TELEPORT_PM_TIME;
        ent->client->ps.playerStateFlags |= TELEPORT_KNOCKBACK_FLAG;
    }

    ent->client->ps.entityStateFlags ^= CLIENT_TELEPORT_BIT;
    SetClientViewAngle(ent, angles);
    BG_PlayerStateToEntityState(&ent->client->ps, &ent->s, qtrue);

    ent->currentOrigin[0] = ent->client->ps.psOrigin[0];
    ent->currentOrigin[1] = ent->client->ps.psOrigin[1];
    ent->currentOrigin[2] = ent->client->ps.psOrigin[2];

    if (wasLinked != 0) {
        trap_LinkEntity(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5a5e2  SP_misc_teleporter_dest                                  */
/* ------------------------------------------------------------------ */

void SP_misc_teleporter_dest(gentity_t *ent)
{
    (void)ent;
}

/* ------------------------------------------------------------------ */
/*  0x5a5e7  SP_sound_blend                                           */
/* ------------------------------------------------------------------ */

void SP_sound_blend(gentity_t *ent)
{
    ent->scriptContents = 0;
    ent->s.eType = ET_SOUND_BLEND;
    ent->s.pos.trType = TR_STATIONARY;
    ent->s.apos.trType = TR_STATIONARY;
    ent->s.tempEffectId = 0;
    ent->s.hintStringIndex = 0;
    ent->s.clientInfoLeanFraction = 0.0f;
    ent->s.vehicleEntityNum = ENTITYNUM_NONE;
    ent->svFlags |= SVF_LOOPED_FX;
}

/* ------------------------------------------------------------------ */
/*  0x5a65d  G_SpawnSoundBlend                                        */
/* ------------------------------------------------------------------ */


gentity_t *G_SpawnSoundBlend(void)
{
    gentity_t *ent = G_Spawn();

    Scr_SetString(&ent->scriptClassname,
                  scr_const_sound_blend);
    SP_sound_blend(ent);
    return ent;
}

/* ------------------------------------------------------------------ */
/*  0x5a6a9  G_SetSoundBlend                                          */
/* ------------------------------------------------------------------ */

void G_SetSoundBlend(gentity_t *ent, int soundAlias0, int soundAlias1,
                     float repeatDelay)
{
    if (soundAlias0 == 0 && soundAlias1 == 0) {
        trap_UnlinkEntity(ent);
        return;
    }

    ent->s.tempEffectId = (uint8_t)soundAlias0;
    ent->s.hintStringIndex = (uint8_t)soundAlias1;
    ent->s.loopedFx.repeatDelayMs = repeatDelay;
    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5a708  G_SetSoundBlendAndPitch                                  */
/* ------------------------------------------------------------------ */

void G_SetSoundBlendAndPitch(gentity_t *ent, int soundAlias0,
                             int soundAlias1, float volume, float pitch)
{
    float clampedVolume;

    if (soundAlias0 == 0 && soundAlias1 == 0) {
        trap_UnlinkEntity(ent);
        return;
    }

    ent->s.tempEffectId = (uint8_t)soundAlias0;
    ent->s.hintStringIndex = (uint8_t)soundAlias1;

    /* Historical seed annotation; the native reference below uses no shim.
     * 0x5a753: pitch*100.0f is a single float mul stored to double (exact, 48
     * bits); floor()+sign-flip and the final (float) cast are native.  The two
     * (encodedPitch - x) subtracts stay 80-bit and round to double -> shim.
     * PITCH_MAX loads as 0.99f-widened-to-double (0x3FEFAE1480000000), which
     * (long double)0.99f reproduces exactly. */
    clampedVolume = volume < SOUND_BLEND_PITCH_MAX ? volume : SOUND_BLEND_PITCH_MAX;
    ent->s.clientInfoLeanFraction = -floor((double)(pitch * SOUND_BLEND_PITCH_SCALE)) - clampedVolume;

    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5a7b7  SP_misc_model                                            */
/* ------------------------------------------------------------------ */

void SP_misc_model(gentity_t *ent)
{
    G_FreeEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5a7da  use_corona                                               */
/* ------------------------------------------------------------------ */

void use_corona(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)other;
    (void)activator;

    if (ent->linkedState != 0) {
        trap_UnlinkEntity(ent);
    } else {
        ent->activeState = 0;
        trap_LinkEntity(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5a820  SP_corona                                                */
/* ------------------------------------------------------------------ */

void SP_corona(gentity_t *ent)
{
    G_FreeEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5a843  G_IsInMatchTimeout                                       */
/* ------------------------------------------------------------------ */

int G_IsInMatchTimeout(void)
{
    return level.frameTime == 0;
}

/* ------------------------------------------------------------------ */
/*  0x5a868  G_InitTurrets                                            */
/* ------------------------------------------------------------------ */

void G_InitTurrets(void)
{
    int slot;

    for (slot = 0; slot < MAX_TURRETS; ++slot) {
        g_turretStates[slot].inUse = 0;
    }
}

/* ------------------------------------------------------------------ */
/*  0x5a8b0  G_CalcTurretMuzzlePoints                                 */
/* ------------------------------------------------------------------ */

qboolean G_CalcTurretMuzzlePoints(gentity_t *turret, gentity_t *fireEnt,
                                  weapon_muzzle_t *muzzle)
{
    DObjSkelMat flashMatrix;
    DObjSkelMat playerMatrix;
    vec3_t angles;
    vec3_t flashToPlayer;
    float distance;

    (void)fireEnt;

    if (G_DObjGetWorldTagMatrix(turret, TURRET_TAG_FLASH, &flashMatrix) == 0) {
        Com_Printf("Couldn't find %s on turret (entity %d, classname '%s').\n",
                   TURRET_TAG_FLASH, turret->s.number,
                   SL_ConvertToString(turret->scriptClassname));
        return qfalse;
    }

    if (G_DObjGetWorldTagMatrix(turret, TURRET_TAG_PLAYER, &playerMatrix) == 0) {
        Com_Printf("Couldn't find %s on turret (entity %d, classname '%s').\n",
                   TURRET_TAG_PLAYER, turret->s.number,
                   SL_ConvertToString(turret->scriptClassname));
        return qfalse;
    }

    angles[0] = turret->s.turret.pitch +
                turret->currentAngles[0];
    angles[1] = turret->s.turret.yaw + turret->currentAngles[1];
    angles[2] = 0.0f;
    AngleVectors(angles, muzzle->forward, muzzle->right, muzzle->up);

    muzzle->extraVector[0] = muzzle->forward[0];
    muzzle->extraVector[1] = muzzle->forward[1];
    muzzle->extraVector[2] = muzzle->forward[2];

    flashToPlayer[0] = flashMatrix.origin[0] - playerMatrix.origin[0];
    flashToPlayer[1] = flashMatrix.origin[1] - playerMatrix.origin[1];
    flashToPlayer[2] = flashMatrix.origin[2] - playerMatrix.origin[2];
    distance = VectorNormalize(flashToPlayer);
    muzzle->origin[0] = playerMatrix.origin[0] + muzzle->forward[0] * distance;
    muzzle->origin[1] = playerMatrix.origin[1] + muzzle->forward[1] * distance;
    muzzle->origin[2] = playerMatrix.origin[2] + muzzle->forward[2] * distance;

    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x5aaa9  G_FireTurret                                             */
/* ------------------------------------------------------------------ */

void G_FireTurret(gentity_t *turret, gentity_t *fireEnt, int damage)
{
    level_locals_t *lvl = &level;
    turret_state_t *turretState;
    weapon_muzzle_t muzzle;
    qboolean hit;

    if (lvl->matchTimeoutDuration != 0 ||
        lvl->matchTimeoutRecoveryEndTime != 0) {
        return;
    }

    turretState = turret->turretState;
    if (turretState->overheating != 0) {
        return;
    }

    if (fireEnt == &g_entities[ENTITYNUM_NONE]) {
        fireEnt = &g_entities[ENTITYNUM_WORLD];
    }
    if (G_CalcTurretMuzzlePoints(turret, fireEnt, &muzzle) == 0) {
        return;
    }

    muzzle.weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(turret->s.weapon);

    if (muzzle.weaponInfo->weaponType == WEAPTYPE_BULLET) {
        hit = Bullet_Fire(fireEnt, 0.0f, damage, &muzzle, turret);
        turretState->heat += muzzle.weaponInfo->turretHeatPerShot;
        G_AddEvent(turret, EV_FIRE_WEAPON_MG42,
                   (!hit) * TURRET_BULLET_MISS_EVENT_PARM);
    } else {
        Weapon_RocketLauncher_Fire(turret, 0.0f, &muzzle);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5ac06  G_PlayerTurretPositionAndBlend                             */
/* ------------------------------------------------------------------ */

void G_PlayerTurretPositionAndBlend(gentity_t *player, gentity_t *turret)
{
    int selectedTopIndex, clientNum, topChildCount, childCount;
    int previousChildIndex, childIndex;
    clientInfo_t *clientInfo;
    const bg_anim_slot_t *legs;
    const weaponInfo_t *weaponInfo;
    float turretYaw, targetForwardOffset, previousDeltaZ, previousSecondWeight;
    float yaw, selectedSecondWeight, blendFrames, selectedWeight;
    vec2_t deltaRotation;
    vec3_t deltaTranslation;
    matrix43_t turretAxis;
    float tagForwardOffset;
    matrix43_t yawTransform, combinedAxis;
    const DObjSkelMat *weaponTagMatrix, *aimTagMatrix;
    XAnimTree *animTree;
    XAnim *anims;
    scr_anim_t rootAnim, selectedFirstChildAnim, selectedSecondChildAnim, selectedAnim;
    vec3_t viewDelta, traceStart, traceEnd;
    trace_t trace;
    float weightDelta;

    clientNum = player->s.clientNum;
    clientInfo = &bgs.clientinfo[clientNum];
    legs = (const bg_anim_slot_t *)&clientInfo->legsYawAngle;

    /* Read the animation word and entry pointer from the legs-animation slot. */
    if (legs->animationWord == 0 ||
        legs->animation == NULL ||
        (legs->animation->flags & BG_ANIM_ENTRY_TURRET) == 0) {
        return;
    }

    weaponTagMatrix = G_DObjGetLocalTagMatrix(turret, TURRET_TAG_WEAPON);
    if (weaponTagMatrix == NULL) {
        Com_Printf("WARNING: aborting player positioning on turret since 'tag_weapon' does not exist\n");
        return;
    }

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(turret->s.weapon);
    animTree = clientInfo->animTree;
    anims = bgs.animationTable.animTreeHandle;
    rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
    rootAnim.animIndex = (uint16_t)(legs->animationWord & ~ANIM_TOGGLEBIT);
    turretYaw = vectosignedyaw(weaponTagMatrix->axis[0]);

    AnglesToAxis(turret->currentAngles, turretAxis.axis);
    turretAxis.origin[0] = turret->currentOrigin[0];
    turretAxis.origin[1] = turret->currentOrigin[1];
    turretAxis.origin[2] = turret->currentOrigin[2];

    viewDelta[0] = player->currentOrigin[0] - turretAxis.origin[0];
    viewDelta[1] = player->currentOrigin[1] - turretAxis.origin[1];
    viewDelta[2] = player->currentOrigin[2] - turretAxis.origin[2];
    tagForwardOffset = (float)((turretAxis.axis[2][1] * viewDelta[1] + turretAxis.axis[2][2] * viewDelta[2]) +
                               turretAxis.axis[2][0] * viewDelta[0]);
    targetForwardOffset = tagForwardOffset - weaponTagMatrix->origin[2];

    trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
    topChildCount = trap_XAnimGetNumChildren(rootAnim);
    previousDeltaZ = 0.0f;
    previousSecondWeight = 0.0f;
    previousChildIndex = 0;
    selectedSecondChildAnim.animIndex = 0;
    selectedSecondChildAnim.treeIndex = 0;
    if (topChildCount == 0) {
        Com_Error(ERR_DROP, COM_ERROR_MARKER "Player anim '%s' has no children",
                  trap_XAnimGetAnimName(rootAnim));
    }

    selectedTopIndex = 0;
    do {
        selectedAnim = trap_XAnimGetChildAt(rootAnim, selectedTopIndex);
        trap_XAnimSetGoalWeight(animTree, selectedAnim, 1.0f, 1.0f, 1.0f, 0, 0);
        childCount = trap_XAnimGetNumChildren(selectedAnim);
        if (childCount == 0) {
            Com_Error(ERR_DROP, COM_ERROR_MARKER "Player anim '%s' has no children",
                      trap_XAnimGetAnimName(selectedAnim));
        }

        selectedSecondWeight = (float)childCount * 0.5f - turretYaw / weaponInfo->animHorRotateInc;
        if (selectedSecondWeight < 0.0f) {
            selectedSecondWeight = 0.0f;
        } else if (selectedSecondWeight >= (float)(childCount - 1)) {
            selectedSecondWeight = (float)(childCount - 1);
        }
        childIndex = (int)selectedSecondWeight;
        selectedSecondWeight -= (float)childIndex;
        selectedFirstChildAnim = trap_XAnimGetChildAt(selectedAnim, childIndex);
        trap_XAnimSetGoalWeight(animTree, selectedFirstChildAnim, 1.0f - selectedSecondWeight,
                               1.0f, 1.0f, 0, 0);
        if (selectedSecondWeight != 0.0f) {
            selectedSecondChildAnim = trap_XAnimGetChildAt(selectedAnim, childIndex + 1);
            trap_XAnimSetGoalWeight(animTree, selectedSecondChildAnim, selectedSecondWeight,
                                   1.0f, 1.0f, 0, 0);
        }

        trap_XAnimCalcAbsDelta(animTree, selectedAnim, deltaRotation, deltaTranslation);
        if (deltaTranslation[2] >= targetForwardOffset) {
            break;
        }
        previousDeltaZ = deltaTranslation[2];
        previousChildIndex = childIndex;
        previousSecondWeight = selectedSecondWeight;
        ++selectedTopIndex;
    } while (selectedTopIndex < topChildCount);

    trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
    weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedFirstChildAnim) - (1.0f - selectedSecondWeight));
    blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / level.frameTime);
    trap_XAnimSetGoalWeight(animTree, selectedFirstChildAnim, 1.0f - selectedSecondWeight,
                           blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
    if (selectedSecondWeight != 0.0f) {
        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedSecondChildAnim) - selectedSecondWeight);
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / level.frameTime);
        trap_XAnimSetGoalWeight(animTree, selectedSecondChildAnim, selectedSecondWeight,
                               blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
    }

    if (selectedTopIndex == 0 || selectedTopIndex == topChildCount) {
        aimTagMatrix = G_DObjGetLocalTagMatrix(turret, TURRET_TAG_AIM);
        if (aimTagMatrix == NULL) {
            Com_Printf("WARNING: aborting player positioning on turret since 'tag_aim' does not exist\n");
            return;
        }
        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedAnim) - 1.0f);
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / level.frameTime);
        trap_XAnimSetGoalWeight(animTree, selectedAnim, 1.0f,
                               blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
    } else {
        selectedWeight =
            (targetForwardOffset - previousDeltaZ) /
            (deltaTranslation[2] - previousDeltaZ);

        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedAnim) - selectedWeight);
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / level.frameTime);
        trap_XAnimSetGoalWeight(animTree, selectedAnim, selectedWeight,
                               blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
        selectedAnim = trap_XAnimGetChildAt(rootAnim, selectedTopIndex - 1);
        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedAnim) - (1.0f - selectedWeight));
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / level.frameTime);
        trap_XAnimSetGoalWeight(animTree, selectedAnim, 1.0f - selectedWeight,
                               blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
        selectedFirstChildAnim = trap_XAnimGetChildAt(selectedAnim, previousChildIndex);
        weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedFirstChildAnim) - (1.0f - previousSecondWeight));
        blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / level.frameTime);
        trap_XAnimSetGoalWeight(animTree, selectedFirstChildAnim, 1.0f - previousSecondWeight,
                               blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
        if (previousSecondWeight != 0.0f) {
            selectedSecondChildAnim = trap_XAnimGetChildAt(selectedAnim, previousChildIndex + 1);
            weightDelta = (float)fabs(trap_XAnimGetWeight(animTree, selectedSecondChildAnim) - previousSecondWeight);
            blendFrames = weightDelta * (TURRET_POSITION_BLEND_MSEC / level.frameTime);
            trap_XAnimSetGoalWeight(animTree, selectedSecondChildAnim, previousSecondWeight,
                                   blendFrames > 0.0f ? 1.0f / blendFrames : 0.0f, 1.0f, 0, 0);
        }
    }

    trap_XAnimCalcAbsDelta(animTree, rootAnim, deltaRotation, deltaTranslation);
    VectorAngleMultiply(deltaTranslation, turretYaw);

    yawTransform.origin[0] = deltaTranslation[0] +
                             weaponTagMatrix->origin[0];
    yawTransform.origin[1] = deltaTranslation[1] +
                             weaponTagMatrix->origin[1];
    yawTransform.origin[2] = tagForwardOffset;
    yaw = RotationToYaw(deltaRotation) + turretYaw;
    YawToAxis(yaw, yawTransform.axis);
    MatrixMultiply43(&yawTransform, &turretAxis, &combinedAxis);

    player->client->ps.psOrigin[0] = combinedAxis.origin[0];
    player->client->ps.psOrigin[1] = combinedAxis.origin[1];
    player->client->ps.psOrigin[2] = combinedAxis.origin[2];

    /* Trace from turret height toward the proposed player position. */
    traceStart[0] = player->client->ps.psOrigin[0];
    traceStart[1] = player->client->ps.psOrigin[1];
    traceStart[2] = player->client->ps.psOrigin[2];
    traceEnd[0] = player->client->ps.psOrigin[0];
    traceEnd[1] = player->client->ps.psOrigin[1];
    traceEnd[2] = player->client->ps.psOrigin[2];
    traceStart[2] = turret->currentOrigin[2];
    trap_Trace(&trace, traceStart, NULL, NULL, traceEnd,
               player->s.number, TURRET_TRACE_CONTENTS);
    if (trace.fraction < 1.0f) {
        player->client->ps.psOrigin[2] = trace.endpos[2];
    }

    BG_PlayerStateToEntityState(&player->client->ps, &player->s, qtrue);
    player->currentOrigin[0] = player->client->ps.psOrigin[0];
    player->currentOrigin[1] = player->client->ps.psOrigin[1];
    player->currentOrigin[2] = player->client->ps.psOrigin[2];
    /* C99 multidimensional-array qualifier bridge; AxisToAngles retains a
     * read-only view of the composed axis. */
    AxisToAngles((const vec_t (*)[3])combinedAxis.axis,
                 player->currentAngles);
    trap_LinkEntity(player);
}

/* ------------------------------------------------------------------ */
/*  0x5b950  G_UpdateTurretClientAiming                               */
/* ------------------------------------------------------------------ */

void G_UpdateTurretClientAiming(gentity_t *turret, gentity_t *player)
{
    turret_state_t *turretState = turret->turretState;
    vec3_t deltaAngles;
    const weaponInfo_t *weaponInfo =
        (const weaponInfo_t *)BG_GetInfoForWeapon(turret->s.weapon);

    (void)weaponInfo;

    player->client->ps.viewLockedEntityNum = turret->s.number;
    AnglesSubtract(player->client->ps.viewAngles, turret->currentAngles,
                   deltaAngles);

    if (deltaAngles[0] < turretState->arcmin[0]) {
        turret->s.turret.pitch = turretState->arcmin[0];
    } else if (deltaAngles[0] > turretState->arcmax[0]) {
        turret->s.turret.pitch = turretState->arcmax[0];
    } else {
        turret->s.turret.pitch = deltaAngles[0];
    }
    if (deltaAngles[1] < turretState->arcmin[1]) {
        turret->s.turret.yaw = turretState->arcmin[1];
    } else if (deltaAngles[1] > turretState->arcmax[1]) {
        turret->s.turret.yaw = turretState->arcmax[1];
    } else {
        turret->s.turret.yaw = deltaAngles[1];
    }
    turret->s.turret.pitchCarry = 0.0f;

    turret->s.clientInfoLeanFraction = turretState->arcmax[0];
    turret->s.loopedFxForward[0] = turretState->arcmax[1];
    turret->s.loopedFxForward[1] = turretState->arcmin[0];
    turret->s.loopedFxForward[2] = turretState->arcmin[1];

    if ((turretState->flags & TURRET_STATE_CLIENT_REFRESH_FLAG) != 0) {
        turretState->flags &= ~TURRET_STATE_CLIENT_REFRESH_FLAG;
        turret->s.eFlags ^= TURRET_CLIENT_STATE_TOGGLE_FLAG;
    }
}

/* ------------------------------------------------------------------ */
/*  0x5bad3  G_FireTurretFromClient                                   */
/* ------------------------------------------------------------------ */

void G_FireTurretFromClient(gentity_t *turret, gentity_t *player)
{
    turret_state_t *turretState = turret->turretState;
    const weaponInfo_t *weaponInfo =
        (const weaponInfo_t *)BG_GetInfoForWeapon(turret->s.weapon);

    turretState->fireSoundTime = weaponInfo->fireTime * TURRET_FIRE_SOUND_SHOTS;
    if (player->client != NULL) {
        G_FireTurret(turret, player, turret->damage);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5bb49  G_RunClientTurret                                        */
/* ------------------------------------------------------------------ */

void G_RunClientTurret(gentity_t *turret, gentity_t *player)
{
    turret_state_t *turretState = turret->turretState;
    const weaponInfo_t *weaponInfo;

    G_UpdateTurretClientAiming(turret, player);
    G_PlayerTurretPositionAndBlend(player, turret);

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(turret->s.weapon);
    turret->s.eFlags &= ~TURRET_CLIENT_FIRING_FLAG;

    turretState->fireTimeRemaining -= TURRET_CLIENT_THINK_MSEC;
    if (turretState->fireTimeRemaining <= 0) {
        turretState->fireTimeRemaining = 0;
        if ((player->client->currentButtons & PM_BUTTON_FIRE) != 0 &&
            turretState->overheating == 0) {
            turretState->fireTimeRemaining = (int)weaponInfo->fireTime;
            G_FireTurretFromClient(turret, player);
            turret->s.eFlags |= TURRET_CLIENT_FIRING_FLAG;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x5bc29  G_UpdateTurretSound                                      */
/* ------------------------------------------------------------------ */

void G_UpdateTurretSound(gentity_t *turret)
{
    turret_state_t *turretState = turret->turretState;

    turret->s.clientSound = 0;
    if (turretState->fireSoundTime > 0) {
        turret->s.clientSound = turretState->sustainedFireLoopSound;
        turretState->fireSoundTime -= TURRET_CLIENT_THINK_MSEC;
        if ((turretState->fireSoundTime <= 0 &&
             turretState->sustainedFireStopSound != 0) ||
            G_IsInMatchTimeout() != 0) {
            turret->s.clientSound = 0;
            G_PlaySoundAlias(turret, turretState->sustainedFireStopSound);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x5bcc8  G_ClientStopUsingTurret                                  */
/* ------------------------------------------------------------------ */

void G_ClientStopUsingTurret(gentity_t *turret)
{
    turret_state_t *turretState = turret->turretState;
    gentity_t *player = &g_entities[turret->passEntityNum];

    turretState->fireSoundTime = 0;
    turret->s.clientSound = 0;
    if (turretState->stopUseEventType != TURRET_STOP_USE_EVENT_DISABLED) {
        if (turretState->stopUseEventType == TURRET_STOP_USE_EVENT_GUNNER) {
            G_AddEvent(player, EV_STANCE_FORCE_PRONE, 0);
        } else if (turretState->stopUseEventType == TURRET_STOP_USE_EVENT_ALT) {
            G_AddEvent(player, EV_STANCE_FORCE_CROUCH, 0);
        } else {
            G_AddEvent(player, EV_STANCE_FORCE_STAND, 0);
        }
        turretState->stopUseEventType = TURRET_STOP_USE_EVENT_DISABLED;
    }

    TeleportPlayer(player, turretState->stopUseOrigin, player->currentAngles);
    player->client->ps.entityStateFlags &= ~TURRET_CLIENT_CLEAR_PS_FLAGS;
    player->client->ps.viewLocked = 0;
    player->client->ps.viewLockedEntityNum = ENTITYNUM_NONE;
    player->activeState = 0;
    player->s.vehicleEntityNum = 0;

    turret->passEntityNum = ENTITYNUM_NONE;
    turret->activeState = 0;
    turretState->flags &= ~TURRET_STATE_CLIENT_REFRESH_FLAG;
    Scr_Notify(turret, scr_const_deactivated, 0);
}

/* ------------------------------------------------------------------ */
/*  0x5be63  turret_think_client                                      */
/* ------------------------------------------------------------------ */

void turret_think_client(gentity_t *turret)
{
    gentity_t *player = &g_entities[turret->passEntityNum];

    if (player->activeState == 1 &&
        player->client->sessionState == SESS_STATE_PLAYING) {
        G_RunClientTurret(turret, player);
        G_UpdateTurretSound(turret);
    } else {
        G_ClientStopUsingTurret(turret);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5bedf  G_TurretAimAtAngles                                      */
/* ------------------------------------------------------------------ */

qboolean G_TurretAimAtAngles(gentity_t *turret, const float *targetAngles,
                             qboolean useWeaponTurnRates)
{
    turret_state_t *turretState = turret->turretState;
    const weaponInfo_t *weaponInfo;
    float turnRates[2];
    float previousPitch;
    float targetPitch;
    float delta;
    qboolean arrived;
    int axisIndex;

    previousPitch = turret->s.turret.pitch;
    turret->s.turret.pitch +=
        turret->s.turret.pitchCarry;
    arrived = qtrue;

    if (useWeaponTurnRates != qfalse) {
        weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(
            turret->s.weapon);
        turnRates[0] = weaponInfo->turretPitchRate;
        weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(
            turret->s.weapon);
        turnRates[1] = weaponInfo->turretYawRate;
    } else {
        turnRates[0] = TURRET_DEFAULT_TURN_RATE;
        turnRates[1] = TURRET_DEFAULT_TURN_RATE;
    }

    if ((turretState->flags & TURRET_STATE_REST_PITCH_CLAMP_FLAG) != 0 &&
        (turretState->flags & TURRET_STATE_REST_PITCH_RECOVERING_FLAG) != 0 &&
        turnRates[0] < TURRET_FAST_REST_PITCH_RATE) {
        turnRates[0] = TURRET_FAST_REST_PITCH_RATE;
    }

    for (axisIndex = 0; axisIndex < 2; axisIndex++) {
        float *turretAngle = &turret->s.angles2[axisIndex];

        /* 0x5bfb9: stock multiplies by the single float constant 0x3d4ccccd
         * (rodata 0xa1584); the outer (float) cast pins the folded 50*0.001
         * product to that float value -- without it c99 excess precision
         * would multiply by the wider long double product. */
        turnRates[axisIndex] *= (float)((float)TURRET_THINK_MSEC * 0.001f);
        delta = AngleSubtract(targetAngles[axisIndex], *turretAngle);
        if (delta > turnRates[axisIndex]) {
            arrived = qfalse;
            delta = turnRates[axisIndex];
        } else if (delta < -turnRates[axisIndex]) {
            arrived = qfalse;
            delta = -turnRates[axisIndex];
        }
        *turretAngle += delta;
    }

    targetPitch = turret->s.turret.pitch;
    turret->s.turret.pitchCarry = targetPitch;

    if ((turretState->flags & TURRET_STATE_REST_PITCH_CLAMP_FLAG) != 0) {
        if ((turretState->flags &
             TURRET_STATE_REST_PITCH_CLAMP_UP_FLAG) == 0) {
            if (turret->s.turret.pitch > turretState->restPitchClamp) {
                targetPitch = turretState->restPitchClamp;
            } else {
                turretState->flags &=
                    ~TURRET_STATE_REST_PITCH_RECOVERING_FLAG;
            }
        } else if (turret->s.turret.pitch <
                   turretState->restPitchClamp) {
            targetPitch = turretState->restPitchClamp;
        } else {
            turretState->flags &=
                ~TURRET_STATE_REST_PITCH_RECOVERING_FLAG;
        }
    }

    delta = AngleSubtract(targetPitch, previousPitch);
    if (delta > turnRates[0]) {
        arrived = qfalse;
        delta = turnRates[0];
    } else if (delta < -turnRates[0]) {
        arrived = qfalse;
        delta = -turnRates[0];
    }
    turret->s.turret.pitch = previousPitch + delta;
    turret->s.turret.pitchCarry -= turret->s.turret.pitch;

    return arrived;
}

/* ------------------------------------------------------------------ */
/*  0x5c18e  G_TurretReturnToRest                                     */
/* ------------------------------------------------------------------ */

/* Win32 RVA 0x2ea30: two-angle target, rest-pitch versus zero pitch selection,
 * zero yaw store, useWeaponTurnRates passthrough, and aim call. */
void G_TurretReturnToRest(gentity_t *turret, qboolean useWeaponTurnRates)
{
    turret_state_t *turretState = turret->turretState;
    vec2_t targetAngles;

    if (useWeaponTurnRates != qfalse) {
        targetAngles[0] = 0.0f;
    } else {
        targetAngles[0] = turretState->restPitch;
    }
    targetAngles[1] = 0.0f;
    G_TurretAimAtAngles(turret, targetAngles, useWeaponTurnRates);
}

/* ------------------------------------------------------------------ */
/*  0x5c1f2  turret_think                                             */
/* ------------------------------------------------------------------ */

void turret_think(gentity_t *turret)
{
    turret_state_t *turretState = turret->turretState;
    const weaponInfo_t *weaponInfo;
    gentity_t *rider;

    turret->nextthink = level.time + TURRET_THINK_MSEC;
    if (turret->linkInfo != NULL) {
        G_GeneralLink(turret);
    }
    rider = &g_entities[turret->passEntityNum];

    if (turretState->heat >= TURRET_OVERHEAT_THRESHOLD) {
        turretState->overheating = 1;
        G_AddEvent(turret, EV_OVERHEATING, 0);
        Scr_Notify(turret, scr_const_overheating, 0);
        turret->s.turretOverheatState = 1;
    } else if (turretState->overheating != 0 &&
               turretState->heat <= TURRET_OVERHEAT_CLEAR_THRESHOLD) {
        /* Cooling releases the firing gate; the entity-state indicator stays latched. */
        turretState->overheating = 0;
    }

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(
        turret->s.weapon);
    if (turretState->heat > 0.0f) {
        turretState->heat -= weaponInfo->turretHeatDecay;
    } else {
        turretState->heat = 0.0f;
    }

    if (rider->client == NULL) {
        G_UpdateTurretSound(turret);
        turret->s.eFlags &= ~TURRET_CLIENT_FIRING_FLAG;
        G_TurretReturnToRest(turret, qfalse);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5c381  turret_think_init                                        */
/* ------------------------------------------------------------------ */

void turret_think_init(gentity_t *turret)
{
    turret_state_t *turretState = turret->turretState;
    matrix43_t entityAxis;
    vec3_t traceStart;
    vec3_t traceEnd;
    vec3_t tagDelta;
    vec3_t localEnd;
    vec3_t testAngles;
    axis_t pitchAxis;
    const DObjSkelMat *aimTag;
    const DObjSkelMat *buttTag;
    trace_t trace;
    int pitchStep;

    turret->think = turret_think;
    turret->nextthink = level.time + TURRET_THINK_MSEC;

    aimTag = G_DObjGetLocalTagMatrix(turret, TURRET_TAG_AIM);
    if (aimTag == NULL) {
        return;
    }

    buttTag = G_DObjGetLocalTagMatrix(turret, TURRET_TAG_BUTT);
    if (buttTag == NULL) {
        return;
    }

    AnglesToAxis(turret->currentAngles, entityAxis.axis);
    entityAxis.origin[0] = turret->currentOrigin[0];
    entityAxis.origin[1] = turret->currentOrigin[1];
    entityAxis.origin[2] = turret->currentOrigin[2];

    tagDelta[0] = buttTag->origin[0] - aimTag->origin[0];
    tagDelta[1] = buttTag->origin[1] - aimTag->origin[1];
    tagDelta[2] = buttTag->origin[2] - aimTag->origin[2];
    MatrixTransformVector43(aimTag->origin, &entityAxis, traceStart);

    for (pitchStep = 0; pitchStep <= TURRET_INIT_PITCH_STEPS;
         pitchStep++) {
        testAngles[0] = (float)pitchStep *
                        (TURRET_INIT_PITCH_RANGE /
                         (float)TURRET_INIT_PITCH_STEPS);
        testAngles[1] = 0.0f;
        testAngles[2] = 0.0f;
        AnglesToAxis(testAngles, pitchAxis);
        /* C99 multidimensional-array qualifier bridge; the pitch axis remains
         * read-only in MatrixTransformVector. */
        MatrixTransformVector(tagDelta,
                              (const vec_t (*)[3])pitchAxis,
                              localEnd);

        localEnd[0] += aimTag->origin[0];
        localEnd[1] += aimTag->origin[1];
        localEnd[2] += aimTag->origin[2];
        MatrixTransformVector43(localEnd, &entityAxis, traceEnd);

        trap_LocationalTrace(&trace, traceStart, traceEnd, turret->s.number,
                             TURRET_INIT_TRACE_CONTENTS,
                             bulletPriorityMap);
        if (trace.fraction < 1.0f) {
            turretState->restPitch = testAngles[0];
            return;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x5c5e9  turret_controller                                        */
/* ------------------------------------------------------------------ */

void turret_controller(gentity_t *turret, uint32_t *partBits)
{
    vec3_t tagAngles;

    tagAngles[1] = turret->s.turret.yaw;
    tagAngles[0] = turret->s.turret.pitch;
    tagAngles[2] = 0.0f;
    G_DObjSetControlTagAngles(turret, partBits, TURRET_TAG_AIM,
                              tagAngles);
    G_DObjSetControlTagAngles(turret, partBits, TURRET_TAG_AIM_ANIMATED,
                              tagAngles);

    tagAngles[0] = turret->s.turret.pitchCarry;
    tagAngles[1] = 0.0f;
    G_DObjSetControlTagAngles(turret, partBits, TURRET_TAG_FLASH,
                              tagAngles);
}

/* ------------------------------------------------------------------ */
/*  0x5c693  G_TurretPlayerFacingUseArc                               */
/* ------------------------------------------------------------------ */

static qboolean G_TurretPlayerFacingUseArc(gentity_t *turret,
                                           gentity_t *player)
{
    turret_state_t *turretState = turret->turretState;
    vec3_t forward;
    vec3_t delta;
    float yawBase;
    float yawCenter;
    float halfUseArc;
    float angleToPlayer;

    /* 0x5c6c0/0x5c6ef: stock rounds currentAngles[1]+rightArc and the
     * half-arc product to float locals before summing them for the
     * AngleNormalize180 argument, and reuses the SAME stored half-arc for
     * the final comparison (computed once, not twice). */
    yawBase = turret->currentAngles[1] + turretState->arcmin[1];
    /* Stock 0x5c6e2: (|rightArc|+|leftArc|)*0.5 kept 80-bit, one store -> shim;
     * yawBase and yawBase+halfUseArc are single adds (native). */
    halfUseArc = 0.5f *
                 (Q_fabs(turretState->arcmin[1]) + Q_fabs(turretState->arcmax[1]));
    yawCenter = AngleNormalize180(yawBase + halfUseArc);
    YawVectors(yawCenter, forward, NULL);
    VectorNormalize(forward);

    delta[0] = turret->currentOrigin[0] - player->currentOrigin[0];
    delta[1] = turret->currentOrigin[1] - player->currentOrigin[1];
    delta[2] = turret->currentOrigin[2] - player->currentOrigin[2];

    if (delta[2] < 0.0f &&
        turretState->useMode != TURRET_USE_MODE_GUNNER &&
        turretState->useMode != TURRET_USE_MODE_ALT) {
        return qfalse;
    }

    delta[2] = 0.0f;
    VectorNormalize(delta);
    /* Windows 0x2f0eb..0x2f166 keeps the dot product live until the float
     * Q_acos argument, then converts degrees using float pi and stores float. */
    angleToPlayer = 180.0f * Q_acos(forward[0] * delta[0] + forward[1] * delta[1] + forward[2] * delta[2]) / (float)M_PI;

    /* Stock branches to false only for an ordered angle greater than the
     * half-arc; an unordered Q_acos result follows the true path. */
    if (angleToPlayer > halfUseArc) {
        return qfalse;
    }
    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x5c80b  G_FreeTurret                                             */
/* ------------------------------------------------------------------ */

void G_FreeTurret(gentity_t *turret)
{
    if (g_entities[turret->passEntityNum].client != NULL) {
        G_ClientStopUsingTurret(turret);
    }

    turret->activeState = 0;
    turret->turretState->inUse = 0;
    turret->turretState = NULL;
}

/* ------------------------------------------------------------------ */
/*  0x5c888  G_IsTurretUsable                                         */
/* ------------------------------------------------------------------ */

qboolean G_IsTurretUsable(gentity_t *turret, gentity_t *player)
{
    if (turret->activeState != 0 ||
        turret->turretState == NULL ||
        turret->takeDamage == 0) {
        return qfalse;
    }

    if (G_TurretPlayerFacingUseArc(turret, player) == qfalse) {
        return qfalse;
    }

    if (player->client->ps.grenadeTimeLeft != 0) {
        return qfalse;
    }

    return player->client->ps.groundEntityNum != ENTITYNUM_NONE;
}

/* ------------------------------------------------------------------ */
/*  0x5c919  turret_use                                               */
/* ------------------------------------------------------------------ */

void turret_use(gentity_t *turret, gentity_t *other, gentity_t *activator)
{
    turret_state_t *turretState = turret->turretState;
    vec3_t angles;
    int axisIndex, playerFlags;

    (void)activator;

    other->activeState = 1;
    turret->activeState = 1;
    turret->passEntityNum = other->s.number;
    other->client->ps.viewLockedEntityNum = turret->s.number;
    turretState->flags |= TURRET_STATE_CLIENT_REFRESH_FLAG;

    turretState->stopUseOrigin[0] = other->currentOrigin[0];
    turretState->stopUseOrigin[1] = other->currentOrigin[1];
    turretState->stopUseOrigin[2] = other->currentOrigin[2];
    other->s.vehicleEntityNum = turret->s.number;

    playerFlags = other->client->ps.playerStateFlags;
    if (playerFlags & TURRET_STOP_USE_SELECTOR_GUNNER_BUTTON_FLAG) {
        turretState->stopUseEventType = TURRET_STOP_USE_EVENT_GUNNER;
    } else if (playerFlags & TURRET_STOP_USE_SELECTOR_ALT_BUTTON_FLAG) {
        turretState->stopUseEventType = TURRET_STOP_USE_EVENT_ALT;
    } else {
        turretState->stopUseEventType = 0;
    }
    if (turretState->useMode == TURRET_USE_MODE_GUNNER) {
        other->client->ps.entityStateFlags |= TURRET_USE_PS_FLAG_GUNNER;
        other->client->ps.entityStateFlags &= ~TURRET_USE_PS_FLAG_ALT;
    } else if (turretState->useMode == TURRET_USE_MODE_ALT) {
        other->client->ps.entityStateFlags |= TURRET_USE_PS_FLAG_ALT;
        other->client->ps.entityStateFlags &= ~TURRET_USE_PS_FLAG_GUNNER;
    } else {
        other->client->ps.entityStateFlags |= TURRET_USE_PS_FLAG_MASK;
    }

    turret->scriptMoverAngleTarget[0] = turret->currentAngles[0];
    turret->scriptMoverAngleTarget[1] = turret->currentAngles[1];
    turret->scriptMoverAngleTarget[2] = turret->currentAngles[2];

    for (axisIndex = 0; axisIndex < 2; axisIndex++) {
        turret->s.angles2[axisIndex] = AngleSubtract(other->client->ps.viewAngles[axisIndex], turret->currentAngles[axisIndex]);
        if (turret->s.angles2[axisIndex] > turretState->arcmax[axisIndex]) {
            turret->s.angles2[axisIndex] = turretState->arcmax[axisIndex];
        } else if (turret->s.angles2[axisIndex] < turretState->arcmin[axisIndex]) {
            turret->s.angles2[axisIndex] = turretState->arcmin[axisIndex];
        }
    }

    angles[0] = turret->s.turret.pitch +
                turret->currentAngles[0];
    angles[1] = turret->s.turret.yaw + turret->currentAngles[1];
    angles[2] = 0.0f;
    SetClientViewAngle(other, angles);

    Scr_AddEntity(activator);
    Scr_Notify(turret, scr_const_activated, 1);
}

/* ------------------------------------------------------------------ */
/*  0x5cc27  G_SpawnTurret                                            */
/* ------------------------------------------------------------------ */

void G_SpawnTurret(gentity_t *turret, const char *weaponName)
{
    turret_state_t *turretState = NULL;
    const weaponInfo_t *weaponInfo;
    int slot;

    for (slot = 0; slot < TURRET_MAX_COUNT; ++slot) {
        turretState = &g_turretStates[slot];
        if (!turretState->inUse) {
            break;
        }
    }
    if (slot == TURRET_MAX_COUNT) {
        Com_Error(ERR_DROP, COM_ERROR_MARKER "G_SpawnTurret: max number of turrets (%d) exceeded", TURRET_MAX_COUNT);
    }
    memset(turretState, 0, sizeof(*turretState));
    turret->turretState = turretState;
    turretState->inUse = 1;

    turret->s.weapon = BG_GetWeaponIndexForName(weaponName) & 0xff;
    if (turret->s.weapon == 0) {
        Com_Error(ERR_DROP,
                  COM_ERROR_MARKER
                  "bad weaponinfo '%s' specified for turret",
                  weaponName);
    }

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(turret->s.weapon);
    if (level.spawning == 0 && !IsItemRegistered(turret->s.weapon)) {
        Scr_Error(va("turret '%s' not precached", weaponName));
    }
    RegisterItem(turret->s.weapon, qtrue);

    turretState->fireTimeRemaining = 0;
    turretState->useMode = weaponInfo->stance;
    turretState->stopUseEventType = TURRET_STOP_USE_EVENT_DISABLED;
    turretState->fireSoundTime = 0;
    if (weaponInfo->loopFireSound != NULL && weaponInfo->loopFireSound[0] != '\0') {
        turretState->sustainedFireLoopSound = G_SoundAliasIndex(weaponInfo->loopFireSound);
    } else {
        turretState->sustainedFireLoopSound = 0;
    }
    if (weaponInfo->stopFireSound != NULL && weaponInfo->stopFireSound[0] != '\0') {
        turretState->sustainedFireStopSound = G_SoundAliasIndex(weaponInfo->stopFireSound);
    } else {
        turretState->sustainedFireStopSound = 0;
    }

    if (!G_SpawnFloat("rightarc", "", &turretState->arcmin[1])) {
        turretState->arcmin[1] = weaponInfo->turretRightArcDefault;
    }
    turretState->arcmin[1] *= -1.0f;
    if (turretState->arcmin[1] > 0.0f) {
        turretState->arcmin[1] = 0.0f;
    }
    if (!G_SpawnFloat("leftarc", "", &turretState->arcmax[1])) {
        turretState->arcmax[1] = weaponInfo->turretLeftArcDefault;
    }
    if (turretState->arcmax[1] < 0.0f) {
        turretState->arcmax[1] = 0.0f;
    }
    if (!G_SpawnFloat("toparc", "", &turretState->arcmin[0])) {
        turretState->arcmin[0] = weaponInfo->turretTopArcDefault;
    }
    turretState->arcmin[0] *= -1.0f;
    if (turretState->arcmin[0] > 0.0f) {
        turretState->arcmin[0] = 0.0f;
    }
    if (!G_SpawnFloat("bottomarc", "", &turretState->arcmax[0])) {
        turretState->arcmax[0] = weaponInfo->turretBottomArcDefault;
    }
    if (turretState->arcmax[0] < 0.0f) {
        turretState->arcmax[0] = 0.0f;
    }
    turretState->restPitch = TURRET_INIT_PITCH_RANGE;

    if (turret->health == 0) {
        turret->health = TURRET_DEFAULT_HEALTH;
    }
    if (G_SpawnInt("damage", "0", &turret->damage) == 0) {
        turret->damage = weaponInfo->flameDamage;
    }
    if (turret->damage < 0) {
        turret->damage = 0;
    }

    turretState->flags = TURRET_STATE_INITIAL_FLAGS;
    turret->clipmask = TURRET_CLIPMASK;
    turret->scriptContents = TURRET_SCRIPT_CONTENTS;
    turret->svFlags = TURRET_SV_FLAGS;
    turret->s.eType = ET_TURRET;
    turret->flags |= TURRET_ENTITY_LINK_USE_FLAG;

    G_DObjUpdate(turret);
    turret->mins[0] = -TURRET_BOUND_XY;
    turret->mins[1] = -TURRET_BOUND_XY;
    turret->mins[2] = 0.0f;
    turret->maxs[0] = TURRET_BOUND_XY;
    turret->maxs[1] = TURRET_BOUND_XY;
    turret->maxs[2] = TURRET_BOUND_Z;
    G_SetOrigin(turret, turret->currentOrigin);
    G_SetAngle(turret, turret->currentAngles);

    turret->s.turret.pitchCarry = 0.0f;
    turret->s.turret.yaw = 0.0f;
    turret->s.turret.pitch = 0.0f;
    turret->think = turret_think_init;
    turret->nextthink = level.time + MISC_SPAWNER_THINK_MSEC;
    turret->controller = turret_controller;
    turret->use = turret_use;
    turret->s.apos.trType = TR_LINEAR_STOP;
    turret->takeDamage = 1;
    trap_LinkEntity(turret);
}

/* ------------------------------------------------------------------ */
/*  0x5d16b  SP_turret                                                */
/* ------------------------------------------------------------------ */

void SP_turret(gentity_t *ent)
{
    const char *weaponName;

    if (G_SpawnString("weaponinfo", "", &weaponName) == 0) {
        Com_Error(ERR_DROP, COM_ERROR_MARKER "no weaponinfo specified for turret");
    }
    G_SpawnTurret(ent, weaponName);
}

/* ------------------------------------------------------------------ */
/*  0x5d1ce  misc_spawner_think                                       */
/* ------------------------------------------------------------------ */

void misc_spawner_think(gentity_t *ent)
{
    const char *spawnItemName = SL_ConvertToString(ent->spawnItem);
    gitem_t *item = BG_FindItem(spawnItemName);
    gentity_t *dropped = Drop_Item(ent, item, 0.0f, 0);

    if (dropped == NULL) {
        G_Printf("-----> WARNING <-------\n");
        G_Printf("misc_spawner used at %s failed to drop!\n",
                 vtos(ent->currentOrigin));
    }
}

/* ------------------------------------------------------------------ */
/*  0x5d265  misc_spawner_use                                         */
/* ------------------------------------------------------------------ */

void misc_spawner_use(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)other;
    (void)activator;

    ent->think = misc_spawner_think;
    ent->nextthink = (int32_t)(
        (uint32_t)level.time + (uint32_t)MISC_SPAWNER_THINK_MSEC);
    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5d2af  SP_misc_spawner                                          */
/* ------------------------------------------------------------------ */

void SP_misc_spawner(gentity_t *ent)
{
    if (ent->spawnItem == 0) {
        G_Printf("-----> WARNING <-------\n");
        G_Printf("misc_spawner at loc %s has no spawnitem!\n",
                 vtos(ent->currentOrigin));
        return;
    }

    ent->use = misc_spawner_use;
    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5d320  miscGunnerEnemyScan                                      */
/* ------------------------------------------------------------------ */

void miscGunnerEnemyScan(gentity_t *ent)
{
    gentity_t *candidate = g_entities;
    gentity_t *end = &g_entities[level.maxclients];

    while (candidate < end) {
        /* Windows 0x2fa38..0x2fa53 stores the distance and converted radius
         * as floats, then accepts below, equal and unordered comparisons. */
        if (candidate->linked != 0 &&
            candidate->health >= 0 &&
            !(VectorDistance(ent->currentOrigin,
                             candidate->currentOrigin) > ent->enemyScanRadius)) {
            vec3_t delta;
            vec3_t angles;

            delta[0] = candidate->currentOrigin[0] - ent->currentOrigin[0];
            delta[1] = candidate->currentOrigin[1] - ent->currentOrigin[1];
            delta[2] = candidate->currentOrigin[2] - ent->currentOrigin[2];
            vectoangles(delta, angles);
            ent->attacker = candidate;
            return;
        }

        candidate = &candidate[1];
    }
}
