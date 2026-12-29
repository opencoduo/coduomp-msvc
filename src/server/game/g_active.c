/*
 * Retail game g_active translation unit (0x2001a2a0..0x2001cd00): functions in
 * retail address order.
 */
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include "recovered_game.h"
#include "game_globals.h"
#include "scr_vm.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "reference_crt.h"
#include "g_public.h"
#include "entity_dispatch_private.h"
#include "qcommon/info.h"
#include "level_locals.h"

/* ---- declarations of the former client_frame.c ---- */
/* GENTITY_OFFSET_* constants replaced by struct field access:
 * CLIENT_SOUND -> ent->s.clientSound, CLIENTINFO_FIELD_6C -> ent->s.clientInfo.leanAmount,
 * ENTITY_STATE_WEAPON -> ent->s.weapon, CLIENTINFO_FIELD_D8 -> ent->s.clientInfoLeanFraction,
 * LINKED_STATE_0C -> ent->s.pos.trType, LINKED_STATE_30 -> ent->s.apos.trType,
 * INTERMISSION_FLAGS -> ent->svFlags, VEHICLE_OWNER -> ent->passEntityNum,
 * BOUNDS_MIN -> ent->mins, BOUNDS_MAX -> ent->maxs, CONTENTS -> ent->scriptContents,
 * ABS_MIN_X/Y/Z -> ent->absMin[0/1/2], ABS_MAX_X/Y/Z -> ent->absMax[0/1/2],
 * PAIN_EVENT_TIME -> ent->painEventTime, TOUCH -> ent->touch,
 * CONTROLLER -> ent->controller, CLIENTINFO_DOBJ_DIRTY -> ent->dobjDirty,
 * INTERMISSION_BYTE -> ent->takeDamage. */
/* CLIENT_OFFSET_* constants replaced by struct field access:
 * DAMAGE_EVENT -> client->ps.damageEvent, DAMAGE_YAW_BYTE -> client->ps.damageYaw,
 * DAMAGE_PITCH_BYTE -> client->ps.damagePitch, DAMAGE_COUNT -> client->ps.damageCount,
 * DAMAGE_ALPHA -> client->ps.aimSpreadScale, DAMAGE_FEEDBACK_MAX_HEALTH -> client->normalMaxHealth,
 * EVENTS -> client->ps.events, EVENT_PARMS -> client->ps.eventParms,
 * CLIENTINFO_BASE_MODEL -> client->baseModelIndex,
 * CLIENTINFO_ATTACH_MODELS -> client->attachModelIndices,
 * CLIENTINFO_ATTACH_TAGS -> client->attachTagIndices,
 * CLIENTEND_NONPVS_FRIENDLY_CLIENT -> client->nonpvsFriendlyClient,
 * CLIENTEND_NONPVS_TANK_CLIENT -> client->nonpvsTankClient,
 * CLIENTEND_TURRET_ENTITY -> client->ps.viewLockedEntityNum,
 * SPECTATOR_BUTTONS_SOURCE -> client->command.buttons,
 * SPECTATOR_WBUTTONS_SOURCE -> client->command.wbuttons,
 * SPECTATOR_BUTTONS -> client->currentButtons,
 * SPECTATOR_OLD_BUTTONS -> client->oldButtons,
 * FLAME_ACTIVE_FLAGS/SPECTATOR_WBUTTONS -> client->spectatorWbuttons,
 * SPECTATOR_OLD_WBUTTONS -> client->oldWbuttons,
 * SPECTATE_TEAM_DENY_MASK -> client->spectateTeamDenyMask,
 * DAMAGE_TAKEN -> client->damageTaken, DAMAGE_FROM -> client->damageFrom,
 * DAMAGE_FROM_WORLD -> client->damageFromWorld, DAMAGE_TIME -> client->damageTime,
 * DAMAGE_ROLL -> client->damageRoll, DAMAGE_PITCH -> client->damagePitch,
 * EVENT_SEQUENCE -> client->ps.eventIndex. */
#define CLIENT_IMPACT_TRACE_MODE 1
#define TOUCH_TRIGGERS_TRACE_MODE 1
#define TOUCH_TRIGGERS_SCRIPT_SYSTEM 1
#define TOUCH_TRIGGERS_BOUNDS_XY 40.0f
#define TOUCH_TRIGGERS_BOUNDS_Z 52.0f
#define TOUCH_TRIGGERS_CONTENTS_MASK MASK_TRIGGER
#define DO_TOUCH_TRIGGERS_VEHICLE_CONTENTS_MASK CONTENTS_TRIGGER_TOUCH_VEHICLE
#define DO_TOUCH_TRIGGERS_CLIENT_CONTENTS_MASK CONTENTS_TRIGGER_TOUCH_CLIENT
#define RUNCLIENT_FIXED_LINK_MODE 2
#define INTERMISSION_ENTITY_FLAGS_CLEAR 0x00000002u
#define INTERMISSION_ENTITY_FLAGS_SET 0x00000001u
#define INTERMISSION_STANCE_FLAGS_CLEAR 0x00380000u
#define INTERMISSION_PS_FLAGS_CLEAR 0x00020200u
#define ARCHIVE_CLIENT_NONE -1
#define SPECTATOR_ARCHIVE_STEP_MS 50
#define SPECTATOR_ARCHIVE_HUDELEM_UPDATE_FLAGS 2u
#define SPECTATOR_ARCHIVE_PRESERVE_PS_FLAG 0x00010000u
#define SPECTATOR_CAN_FOLLOW_FLAG 0x00100000u
#define SPECTATOR_CAN_FOLLOW_TEAM_FLAG 0x00200000u
#define SPECTATOR_ARCHIVE_FLAGS_CLEAR 0x00300000u
#define STUCK_CLIENT_PUSH_FLAG 0x00000100u
#define STUCK_ENTITY_CAPSULE_FLAG 0x00000200u
#define STUCK_ENTITY_SKIP_FLAG 0x00100000u
#define STUCK_PM_TIME 300
#define STUCK_RANDOM_CARDINALITY 32768.0f
#define STUCK_SPEED_EPSILON 0.0001f /* original float32 0x38d1b717 */
#define CLIENTEND_ENTITY_FLAGS_NORMAL_CLEAR 0x00000001u
#define CLIENTEND_ENTITY_FLAGS_NORMAL_SET 0x00000002u
#define CLIENTEND_ENTITY_FLAGS_DEAD_CLEAR 0x00000002u
#define CLIENTEND_ENTITY_FLAGS_DEAD_SET 0x00000001u
#define CLIENTEND_STANCE_FLAGS_CLEAR 0x00300000u
#define CLIENTEND_PS_TIMED_FLAG 0x00040000u
#define CLIENTEND_PS_INACTIVE_FLAG 0x00000800u
#define CLIENTEND_PS_FRIENDLY_HAS_FLAG 0x00080000u
#define CLIENTEND_TURRET_PS_FLAGS 0x00006000u
#define CLIENTEND_VEHICLE_PITCH_THRESHOLD 20.0
#define CLIENTEND_DAMAGE_ALPHA_SCALE 255.0 /* stock 0x432ae loads a QWORD double const */
#define CLIENTEND_INACTIVE_THRESHOLD_MS 1000
#define CLIENTEND_NONPVS_NONE ENTITYNUM_NONE
#define CLIENTEND_NONPVS_ENTITY_MASK 0x3f
#define CLIENTEND_FRIENDLY_ENTITY_FLAG 0x00040000u
#define CLIENTEND_NONPVS_SCAN_CLIENTS 64
#define CLIENTEND_NONPVS_OFFSET_LIMIT_POS 1024
#define CLIENTEND_NONPVS_OFFSET_LIMIT_NEG -1022
#define CLIENTEND_NONPVS_OFFSET_CENTER 255
#define CLIENTEND_NONPVS_OFFSET_MASK 0x1ffu
#define CLIENTEND_NONPVS_X_SHIFT 6
#define CLIENTEND_NONPVS_Y_SHIFT 15
#define CLIENTEND_NONPVS_YAW_SHIFT 24
#define CLIENTEND_NONPVS_YAW_SCALE 0.7111111f /* original float32 0x3f360b61 */
#define SPECTATOR_FOLLOW_TEAM 4
#define SERVER_COMMAND_UNRELIABLE 0
#define INACTIVITY_GRACE_MS 60000
#define INACTIVITY_WARNING_MS 10000
#define INACTIVITY_SECONDS_TO_MS 1000
#define INACTIVITY_INPUT_BUTTON_MASK 0x01u
#define CLIENT_EVENTS_RING_MASK 0x03u
#define CLIENT_EVENTS_MAX_BACKLOG 4
#define CLIENT_EVENTS_DAMAGE_MIN 116
#define CLIENT_EVENTS_DAMAGE_MAX 138
#define CLIENT_EVENTS_DAMAGE_FULL_SCALE 1.1f
#define CLIENT_EVENTS_DAMAGE_PERCENT_SCALE 0.01f
#define CLIENT_EVENTS_PAIN_DELAY_MS 200
#define CLIENT_EVENTS_FALL_DAMAGE_MOD MOD_FALLING
#define CLIENT_EVENTS_WEAPON_RAISE 157
#define CLIENT_EVENTS_WEAPON_LOWER 158
#define CLIENT_EVENTS_FIRE_BEGIN 163
#define CLIENT_EVENTS_FIRE_LASTSHOT 164
#define CLIENT_EVENTS_FIRE_ALT 165
#define CLIENT_EVENTS_FIRE_LASTSHOT_ALT 166
#define CLIENT_EVENTS_MELEE 170
#define CLIENT_EVENTS_FIRE_MOUNTED 173
#define CLIENT_EVENTS_DETACH_WEAPON 202
#define CLIENT_EVENTS_DROP_WEAPON 203
#define CLIENT_EVENTS_SUICIDE 210
#define ENTITY_FLAG_GODMODE 0x00000001u
#define SUICIDE_DAMAGE 100000
#define DAMAGE_FEEDBACK_MAX_COUNT 127
#define DAMAGE_FEEDBACK_ALPHA_MAX 255.0f
#define DAMAGE_FEEDBACK_KICK_SCALE 0.2f
#define DAMAGE_FEEDBACK_KICK_MIN 5.0f
#define DAMAGE_FEEDBACK_KICK_MAX 90.0f
#define DAMAGE_FEEDBACK_BYTE_SCALE 256.0f
#define DAMAGE_FEEDBACK_DEGREES_PER_CIRCLE 360.0f
#define DAMAGE_FEEDBACK_EVENT_INTERVAL_MS 700
#define DAMAGE_FEEDBACK_TIME_BACKDATE_MS 20
#define FLAME_DAMAGE_WINDOW_MS 3000


int BG_PlayerTouchesItem(gclient_t *client, gentity_t *itemEnt, int time);
qboolean Cmd_FollowCycle_f(gentity_t *ent, int direction);
qboolean G_ClientCanSpectateTeam(gclient_t *client, int team);
void HudElem_UpdateClient(gclient_t *client, int clientNum,
                                 uint32_t updateFlags);
void G_Damage(gentity_t *target, gentity_t *inflictor,
                     gentity_t *attacker, const float *dir, const float *point,
                     int damage, int dflags, int mod, int hitLoc);
qboolean G_EntAttach(gentity_t *ent, const char *modelName,
                            const char *tagName, qboolean ignoreCollision);
qboolean G_EntDetach(gentity_t *ent, const char *modelName,
                            const char *tagName);
void G_SetFixedLink(gentity_t *ent, int mode);
void G_SetOrigin(gentity_t *ent, const float *origin);
int G_TagIndex(const char *tagName);
void G_SafeDObjFree(gentity_t *ent);
void BG_UpdatePlayerDObj(gentity_t *ent, const gentity_t *entState,
                         clientInfo_t *clientInfo,
                         uint8_t *dObjVersion);
void G_CheckForPreventFriendlyFire(gentity_t *ent);
void G_CheckForCursorHints(gentity_t *ent);
void G_AddEvent(gentity_t *ent, int event, int eventParm);

void FireWeapon(gentity_t *ent);
void FireWeaponMelee(gentity_t *ent);
gentity_t *Drop_Weapon(gentity_t *ent, int weapon, const char *tagName);
void turret_think_client(gentity_t *ent);
void G_DObjCalcPose(gentity_t *ent);
void StopFollowing(gentity_t *ent);
void ClientThink_real(gentity_t *ent, usercmd_t *command);

/* ---- declarations of the former client_spectator.c ---- */
void StopFollowing(gentity_t *ent);

#define SPECTATOR_FOLLOW_TEAM 4
#define SPECTATOR_BUTTON_STOP_FOLLOW_MASK 0x10u
#define SPECTATOR_BUTTON_FOLLOW_NEXT_MASK 0x01u
#define SPECTATOR_BUTTON_FOLLOW_PREV_MASK 0x20u
#define SPECTATOR_PM_FLAGS_ALLOWED 400
#define SPECTATOR_PMOVE_TRACEMASK 0x800011


/* ---- declarations of the former client_think.c ---- */
#pragma intrinsic(sqrt)

/* Values observed in the original ClientThink_real instruction stream. */
#define CLIENT_THINK_TIME_CLAMP_MAX 200
#define CLIENT_THINK_TIME_CLAMP_MIN (-1000)
#define CLIENT_THINK_CROUCH_MAX_Z bg_crouchMaxsZ
#define CLIENT_THINK_PRONE_MAX_Z 30.0f
#define CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED 200.0f
#define CLIENT_THINK_VEHICLE_DAMAGE 10
#define CLIENT_THINK_VEHICLE_DAMAGE_COOLDOWN_MS 500
#define CLIENT_THINK_ACTIVATE_BUTTON PM_BUTTON_ACTIVATE
#define CLIENT_THINK_VIEW_CLAMP_PITCH_DELTA 60.0f
#define CLIENT_THINK_VIEW_CLAMP_YAW_DELTA 70.0f
#define CLIENT_THINK_VEHICLE_KNOCKBACK_FLAG 0x00000200u
#define CLIENT_THINK_BUTTON_USE PM_BUTTON_ACTIVATE


/* ---- declarations of the former game_helpers.c ---- */
#define EVENT_RING_MASK 3
#define ACTIVATE_MAX_CANDIDATES 1024
#define ACTIVATE_SEARCH_XY 192.0f
#define ACTIVATE_SEARCH_Z 96.0f
#define ACTIVATE_MAX_DISTANCE 128.0f
#define ACTIVATE_MIN_DOT 0.76f
#define ACTIVATE_UNUSABLE_ITEM_PENALTY 10000.0f
#define ACTIVATE_OCCLUDED_PENALTY 100000.0f
#define ACTIVATE_ENTITY_CONTENTS 0x00200000u
#define ACTIVATE_VEHICLE_TRACE_MASK 0x02810011u
#define ACTIVATE_VIS_TRACE_MASK 0x00800011u
#define CURSOR_MOUNT_CONTENTS 0x00404000u
#define CURSOR_FLAG_WORLD_HINT 0x00000008u
#define CURSOR_PLAYERSTATE_WORLD_HINT_BLOCKED 0x00000010u
#define CURSOR_STANCE_FLAG 0x00000020u
#define CURSOR_HINT_OWNED_WEAPON_BASE 138
#define CURSOR_HINT_STRING_INHERIT 255
#define CURSOR_DOOR_HINT_FLAG 0x80u
#define PREVENT_FRIENDLY_FIRE_MASK 0x20000001u
#define PREVENT_FRIENDLY_FIRE_CONFIRM_MASK 0x22802001u
#define PLAYER_RECOIL_VIEWKICK_EVENT_MIN EV_FIRE_WEAPON
#define PLAYER_RECOIL_VIEWKICK_EVENT_MAX EV_FIRE_WEAPON_LASTSHOT

typedef struct activate_candidate_s {
    gentity_t *ent;        /* +0x0 */
    float score;           /* +0x4 */
} activate_candidate_t;

#if UINTPTR_MAX == 0xffffffffu
GAME_STATIC_ASSERT(activate_candidate_size,
                   sizeof(activate_candidate_t) == 0x8);
GAME_STATIC_ASSERT(activate_candidate_score_offset,
                   offsetof(activate_candidate_t, score) == 0x4);
#endif

void *trap_Hunk_AllocAlignInternal(size_t size, int alignment);
qboolean G_IsVehicleUsable(gentity_t *vehicle, gentity_t *player);
qboolean G_IsTurretUsable(gentity_t *turret, gentity_t *player);
void Use_BinaryMover(gentity_t *ent, gentity_t *other,
                            gentity_t *activator);
int G_CheckPointInsideTriggerMount(gentity_t *ent, const float *point,
                                          int *mountHintData);

/* Functions used before their definition in retail order. */
qboolean G_ClientCanSpectateTeam(gclient_t *client, int team);


int flameWeaponIndex = -1; /* uo_game_mp_x86.dll RVA 0x8690c */

static vmCvar_t sv_privateClients; /* DAT_000e0de0 */


/* 0x3f4d4 G_CheckFlameDamage */
void G_CheckFlameDamage(gentity_t *ent)
{
    if (flameWeaponIndex < 0) {
        flameWeaponIndex = BG_GetWeaponIndexForName("flamethrower_mp");
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if ((ent->client->spectatorWbuttons & 1) != 0 &&
        ent->client->flameDamageTime > level.time - FLAME_DAMAGE_WINDOW_MS) {
        gentity_t *inflictor = &g_entities[ent->client->flameDamageInflictor];

        if (inflictor->client != 0) {
            vec3_t dir;
            const weaponInfo_t *weaponInfo;

            dir[0] = ent->client->ps.psOrigin[0] - inflictor->client->ps.psOrigin[0];
            dir[1] = ent->client->ps.psOrigin[1] - inflictor->client->ps.psOrigin[1];
            dir[2] = ent->client->ps.psOrigin[2] - inflictor->client->ps.psOrigin[2];
            VectorNormalize(dir);

            weaponInfo = BG_GetInfoForWeapon(flameWeaponIndex);
            /*
             * RECOVERED(UO-GAME-UNK-0022): client flame active bit and weapon-info
             * flame damage offset remain source-name recovered.
             */
            G_Damage(ent, inflictor, inflictor, dir, inflictor->client->ps.psOrigin,
                     weaponInfo->flameDamage * (ent == inflictor ? 1 : 4), 0, MOD_FLAME, 0);
        }
    }
}

/* 0x3f65a P_DamageFeedback */
void P_DamageFeedback(gentity_t *ent)
{
    float kick;

    gclient_t *client = ent->client;
    int damageTaken;

    /*
     * RECOVERED(UO-GAME-UNK-0058): damage feedback now uses typed client fields; the
     * event id range and feedback constants remain preserved from static evidence.
     */
    if (client->ps.pmType >= PM_TYPE_DEAD) {
        return;
    }
    damageTaken = client->damageTaken;
    if (damageTaken <= 0 || client->normalMaxHealth <= 0) {
        return;
    }

    damageTaken = damageTaken * 100 / client->normalMaxHealth;
    if (damageTaken > DAMAGE_FEEDBACK_MAX_COUNT) {
        damageTaken = DAMAGE_FEEDBACK_MAX_COUNT;
    }

    client->ps.aimSpreadScale += damageTaken;
    if (client->ps.aimSpreadScale > DAMAGE_FEEDBACK_ALPHA_MAX) {
        client->ps.aimSpreadScale = DAMAGE_FEEDBACK_ALPHA_MAX;
    }

    kick = damageTaken * DAMAGE_FEEDBACK_KICK_SCALE;
    if (kick < DAMAGE_FEEDBACK_KICK_MIN) {
        kick = DAMAGE_FEEDBACK_KICK_MIN;
    } else if (kick > DAMAGE_FEEDBACK_KICK_MAX) {
        kick = DAMAGE_FEEDBACK_KICK_MAX;
    }

    if (client->damageFromWorld != 0) {
        client->damageRoll = 0.0f;
        client->damagePitch = -kick;
        client->ps.damagePitch = 0xff;
        client->ps.damageYaw = 0xff;
        client->damageFromWorld = 0;
    } else {
        vec3_t damageAngles;
        axis_t axis;

        vectoangles(client->damageFrom, damageAngles);
        AnglesToAxis(client->ps.viewAngles, axis);

        /* Windows keeps each dot and scaled kick live until its float store. */
        client->damageRoll = -kick * (axis[1][0] * client->damageFrom[0] + axis[1][1] * client->damageFrom[1] + axis[1][2] * client->damageFrom[2]);
        client->damagePitch = kick * (axis[0][0] * client->damageFrom[0] + axis[0][1] * client->damageFrom[1] + axis[0][2] * client->damageFrom[2]);
        /* The angle multiplier is the folded binary32 256/360 ratio. The
         * scaled angle reaches the CRT conversion without a float store. */
        client->ps.damagePitch = (int)(damageAngles[0] * (DAMAGE_FEEDBACK_BYTE_SCALE / DAMAGE_FEEDBACK_DEGREES_PER_CIRCLE));
        client->ps.damageYaw = (int)(damageAngles[1] * (DAMAGE_FEEDBACK_BYTE_SCALE / DAMAGE_FEEDBACK_DEGREES_PER_CIRCLE));
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (level.time > ent->painEventTime &&
        (ent->flags & ENTITY_FLAG_GODMODE) == 0) {
        /* Integer loads feed the divide and scale without a float store,
         * then the caller consumes the CRT conversion's low dword. */
        int healthPercent = (int)((float)client->ps.stats[STAT_HEALTH] / client->ps.stats[STAT_MAX_HEALTH] * 100.0f);

        if (healthPercent < 0) {
            healthPercent = 0;
        } else if (healthPercent > 100) {
            healthPercent = 100;
        }
        G_AddEvent(ent, EV_PAIN, healthPercent);
        ent->painEventTime = level.time + DAMAGE_FEEDBACK_EVENT_INTERVAL_MS;
    }

    client->ps.damageEvent++;
    client->damageTime = level.time - DAMAGE_FEEDBACK_TIME_BACKDATE_MS;
    client->ps.damageCount = damageTaken;
    client->damageTaken = 0;
}

/* 0x3f9a8 G_SetClientSound */
void G_SetClientSound(gentity_t *ent)
{
    ent->s.clientSound = 0;
}

/* 0x3f9ba ClientImpacts */
void ClientImpacts(gentity_t *ent, const pmove_t *trace)
{
    {
        int impactIndex = 0;
        for (; impactIndex < trace->numtouch; impactIndex++) {
            int previous;

            for (previous = 0; previous < impactIndex; previous++) {
                if (trace->impactEntityNums[previous] == trace->impactEntityNums[impactIndex]) {
                    break;
                }
            }

            if (previous == impactIndex) {
                gentity_t *other = &g_entities[trace->impactEntityNums[impactIndex]];

                if (Scr_IsSystemActive(1) != 0) {
                    Scr_AddEntity(other);
                    Scr_Notify(ent, scr_const_touch, 1);
                    Scr_AddEntity(ent);
                    Scr_Notify(other, scr_const_touch, 1);
                }

                if (other->touch != 0) {
                    other->touch(other, ent, CLIENT_IMPACT_TRACE_MODE);
                }
                if (ent->touch != 0) {
                    ent->touch(ent, other, CLIENT_IMPACT_TRACE_MODE);
                }
            }
        }
    }
}

/* 0x3fb15 G_TouchTriggers */
void G_TouchTriggers(gentity_t *ent)
{
    int touchCount;

    static vec3_t clientTriggerRange = {TOUCH_TRIGGERS_BOUNDS_XY, TOUCH_TRIGGERS_BOUNDS_XY, TOUCH_TRIGGERS_BOUNDS_Z};
    vec3_t queryMins;
    vec3_t queryMaxs;
    int touchList[MAX_GENTITIES];

    if (ent->client == 0 || ent->client->ps.pmType > PM_TYPE_LINKED) {
        return;
    }

    /*
     * RECOVERED(UO-GAME-UNK-0059): trigger query inflation and content mask are
     * preserved from the binary until broader collision/content definitions are
     * recovered.
     */
    queryMins[0] = ent->client->ps.psOrigin[0] - clientTriggerRange[0];
    queryMins[1] = ent->client->ps.psOrigin[1] - clientTriggerRange[1];
    queryMins[2] = ent->client->ps.psOrigin[2] - clientTriggerRange[2];
    queryMaxs[0] = ent->client->ps.psOrigin[0] + clientTriggerRange[0];
    queryMaxs[1] = ent->client->ps.psOrigin[1] + clientTriggerRange[1];
    queryMaxs[2] = ent->client->ps.psOrigin[2] + clientTriggerRange[2];

    touchCount = trap_EntitiesInBox(queryMins, queryMaxs, touchList,
                                        (int)MAX_GENTITIES,
                                        TOUCH_TRIGGERS_CONTENTS_MASK);

    queryMins[0] = ent->mins[0] + ent->client->ps.psOrigin[0];
    queryMins[1] = ent->mins[1] + ent->client->ps.psOrigin[1];
    queryMins[2] = ent->mins[2] + ent->client->ps.psOrigin[2];
    queryMaxs[0] = ent->maxs[0] + ent->client->ps.psOrigin[0];
    queryMaxs[1] = ent->maxs[1] + ent->client->ps.psOrigin[1];
    queryMaxs[2] = ent->maxs[2] + ent->client->ps.psOrigin[2];

    {
        int touchIndex = 0;
        for (; touchIndex < touchCount; touchIndex++) {
            gentity_t *other = &g_entities[touchList[touchIndex]];

            if (other->touch == 0 && ent->touch == 0) {
                continue;
            }

            if (other->s.eType == ET_ITEM) {
                if (!BG_PlayerTouchesItem(ent->client, other, level.time)) {
                    continue;
                }
            } else {
                if (!trap_EntityContact(queryMins, queryMaxs, other)) {
                    continue;
                }
            }

            if (Scr_IsSystemActive(TOUCH_TRIGGERS_SCRIPT_SYSTEM) != 0) {
                Scr_AddEntity(ent);
                Scr_Notify(other, scr_const_touch, 1);
                Scr_AddEntity(other);
                Scr_Notify(ent, scr_const_touch, 1);
            }

            if (other->touch != 0) {
                other->touch(other, ent, TOUCH_TRIGGERS_TRACE_MODE);
            }
        }
    }
}

/* 0x3fe31 G_EntityType */
int G_EntityType(int entityNum)
{
    if (g_entities[entityNum].linked == 0) {
        return -1;
    }
    return g_entities[entityNum].s.eType;
}

/* Windows RVA 0x1a880: spectator input, follow edges and free movement. */
/* Button mirrors, follow gates, movement context and origin copy-back agree;
 * constant team-mask inlining is included in the complete Windows body match. */
void SpectatorThink(gentity_t *ent, const usercmd_t *command)
{
    pmove_t pmove;
    gclient_t *client = ent->client;

    client->oldButtons = client->currentButtons;
    client->currentButtons = client->command.buttons;
    client->oldWbuttons = client->spectatorWbuttons;
    client->spectatorWbuttons = client->command.wbuttons;

    if (client->followClient < 0 &&
        G_ClientCanSpectateTeam(client, SPECTATOR_FOLLOW_TEAM) != 0 &&
        client->archiveClient >= 0 &&
        ((client->currentButtons & SPECTATOR_BUTTON_STOP_FOLLOW_MASK) !=
         (client->oldButtons & SPECTATOR_BUTTON_STOP_FOLLOW_MASK))) {
        StopFollowing(ent);
    }

    if ((client->currentButtons & SPECTATOR_BUTTON_FOLLOW_NEXT_MASK) != 0 &&
        ((client->oldButtons & SPECTATOR_BUTTON_FOLLOW_NEXT_MASK) == 0)) {
        Cmd_FollowCycle_f(ent, 1);
    } else if ((client->currentButtons & SPECTATOR_BUTTON_FOLLOW_PREV_MASK) != 0 &&
               ((client->oldButtons & SPECTATOR_BUTTON_FOLLOW_PREV_MASK) == 0)) {
        Cmd_FollowCycle_f(ent, -1);
    }

    if ((client->ps.playerStateFlags & PSF_FOLLOWING) == 0) {
        client->ps.pmType = PM_TYPE_SPECTATOR;
        if (G_ClientCanSpectateTeam(client, SPECTATOR_FOLLOW_TEAM)) {
            client->ps.speed = SPECTATOR_PM_FLAGS_ALLOWED;
        } else {
            client->ps.speed = 0;
        }

        memset(&pmove, 0, sizeof(pmove));
        pmove.ps = &client->ps;
        pmove.command = *command;
        pmove.traceMask = SPECTATOR_PMOVE_TRACEMASK;
        pmove.trace = trap_TraceCapsule;
        pmove.trace2 = trap_TraceCapsule;
        pmove.trace3 = trap_TraceCapsule;
        pmove.pointContents = trap_PointContents;
        pmove.entityType = G_EntityType;
        pmove.adsInputBlocked = G_IsInMatchTimeout();

        Pmove(&pmove);

        ent->currentOrigin[0] = client->ps.psOrigin[0];
        ent->currentOrigin[1] = client->ps.psOrigin[1];
        ent->currentOrigin[2] = client->ps.psOrigin[2];
        trap_UnlinkEntity(ent);
    }
}

/* 0x4013c ClientInactivityTimer */
qboolean ClientInactivityTimer(gclient_t *client)
{
    /*
     * RECOVERED(UO-GAME-UNK-0061): input byte offsets and inactivity deadline fields are
     * modeled from this call site until the full client input/session layout is named.
     */
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (g_inactivity.integer == 0) {
        client->inactivityTime = level.time + INACTIVITY_GRACE_MS;
        client->inactivityWarningSent = 0;
    } else if (client->command.forwardmove != 0 ||
               client->command.rightmove != 0 ||
               client->command.upmove != 0 ||
               (client->command.buttons &
                INACTIVITY_INPUT_BUTTON_MASK) != 0) {
        client->inactivityTime = level.time + g_inactivity.integer * INACTIVITY_SECONDS_TO_MS;
        client->inactivityWarningSent = 0;
    } else if (client->complaintDisabled == 0) {
        if (level.time > client->inactivityTime) {
            trap_DropClient((int)(client - level.clients), "GAME_DROPPEDFORINACTIVITY");
            return 0;
        }

        if (level.time > client->inactivityTime - INACTIVITY_WARNING_MS &&
            client->inactivityWarningSent == 0) {
            client->inactivityWarningSent = 1;
            trap_SendServerCommand((int)(client - level.clients), SERVER_COMMAND_UNRELIABLE,
                                   "c \"GAME_INACTIVEDROPWARNING\"");
        }
    }

    return 1;
}

/* 0x402c0 ClientSpectatorInactivityTimer */
qboolean ClientSpectatorInactivityTimer(gclient_t *client)
{
    /*
     * RECOVERED(UO-GAME-UNK-0061): spectator inactivity uses a parallel deadline/warning
     * pair and treats `spectatorActivityState` as additional spectator activity.
     */
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (client->spectatorInactivityTime < 0) {
        client->spectatorInactivityTime = level.time + INACTIVITY_GRACE_MS;
        client->spectatorInactivityWarning = 0;
    }

    if (sv_privateClients.handle == 0) {
        trap_Cvar_Register(&sv_privateClients, "sv_privateClients", "0", CVAR_SERVERINFO);
    } else {
        trap_Cvar_Update(&sv_privateClients);
    }

    if (g_inactivityspectator.integer == 0 ||
        client->sessionState != SESS_STATE_SPECTATOR ||
        client->ps.psClientNum < sv_privateClients.integer) {
        client->spectatorInactivityTime = level.time + INACTIVITY_GRACE_MS;
        client->spectatorInactivityWarning = 0;
    } else if (client->command.forwardmove != 0 ||
               client->command.rightmove != 0 ||
               client->command.upmove != 0 ||
               (client->command.buttons &
                INACTIVITY_INPUT_BUTTON_MASK) != 0 ||
               client->spectatorActivityState != 0) {
        client->spectatorInactivityTime = level.time + g_inactivityspectator.integer * INACTIVITY_SECONDS_TO_MS;
        client->spectatorInactivityWarning = 0;
    } else if (client->complaintDisabled == 0) {
        if (level.time > client->spectatorInactivityTime) {
            trap_DropClient((int)(client - level.clients), "GAME_DROPPEDFORINACTIVITY");
            return 0;
        }

        if (level.time > client->spectatorInactivityTime - INACTIVITY_WARNING_MS &&
            client->spectatorInactivityWarning == 0) {
            client->spectatorInactivityWarning = 1;
            trap_SendServerCommand((int)(client - level.clients), SERVER_COMMAND_UNRELIABLE,
                                   "c \"GAME_INACTIVEDROPWARNING\"");
        }
    }

    return 1;
}

/* 0x404e5 ClientIntermissionThink */
void ClientIntermissionThink(gentity_t *ent,
                             const usercmd_t *command)
{
    gclient_t *client = ent->client;
    (void)command;

    /*
     * RECOVERED(UO-GAME-UNK-0060): intermission uses the same current/old input mirrors
     * as spectator movement, but only updates the mirrors and performs no edge actions.
     */
    client->oldButtons = client->currentButtons;
    client->currentButtons = client->command.buttons;
    client->oldWbuttons = client->spectatorWbuttons;
    client->spectatorWbuttons = client->command.wbuttons;
}

/* 0x40543 G_DoTouchTriggers */
void G_DoTouchTriggers(gentity_t *ent, const float *origin)
{
    int touchCount;

    /* Retail keeps this const box unreferenced in .rdata (game 0x2006f740):
     * LTCG folds its reads into the pooled 40/52 literals. */
    static const vec3_t range = {TOUCH_TRIGGERS_BOUNDS_XY, TOUCH_TRIGGERS_BOUNDS_XY, TOUCH_TRIGGERS_BOUNDS_Z};
    vec3_t queryMins;
    vec3_t queryMaxs;
    int touchList[MAX_GENTITIES];
    int contentMask;

    if (ent->vehicle != 0) {
        contentMask = DO_TOUCH_TRIGGERS_VEHICLE_CONTENTS_MASK;
    } else if (ent->client != 0) {
        contentMask = DO_TOUCH_TRIGGERS_CLIENT_CONTENTS_MASK;
    } else {
        return;
    }

    /*
     * RECOVERED(UO-GAME-UNK-0059): this explicit-origin variant shares the trigger
     * query inflation and bounds offsets with `G_TouchTriggers`, but uses a different
     * contents mask based on vehicle/client ownership and capsule contact for
     * non-item candidates.
     */
    queryMins[0] = origin[0] - range[0];
    queryMins[1] = origin[1] - range[1];
    queryMins[2] = origin[2] - range[2];
    queryMaxs[0] = origin[0] + range[0];
    queryMaxs[1] = origin[1] + range[1];
    queryMaxs[2] = origin[2] + range[2];

    touchCount = trap_EntitiesInBox(queryMins, queryMaxs, touchList,
                                        (int)MAX_GENTITIES, contentMask);

    queryMins[0] = ent->mins[0] + origin[0];
    queryMins[1] = ent->mins[1] + origin[1];
    queryMins[2] = ent->mins[2] + origin[2];
    queryMaxs[0] = ent->maxs[0] + origin[0];
    queryMaxs[1] = ent->maxs[1] + origin[1];
    queryMaxs[2] = ent->maxs[2] + origin[2];

    {
        int touchIndex = 0;
        for (; touchIndex < touchCount; touchIndex++) {
            gentity_t *other = &g_entities[touchList[touchIndex]];

            if (other->touch == 0 && ent->touch == 0) {
                continue;
            }

            if (other->s.eType == ET_ITEM) {
                if (ent->client == 0 || !BG_PlayerTouchesItem(ent->client, other, level.time)) {
                    continue;
                }
            } else {
                if (!trap_EntityContactCapsule(queryMins, queryMaxs, other)) {
                    continue;
                }
            }

            if (Scr_IsSystemActive(TOUCH_TRIGGERS_SCRIPT_SYSTEM) != 0) {
                Scr_AddEntity(ent);
                Scr_Notify(other, scr_const_touch, 1);
                Scr_AddEntity(other);
                Scr_Notify(ent, scr_const_touch, 1);
            }

            if (other->touch != 0) {
                other->touch(other, ent, TOUCH_TRIGGERS_TRACE_MODE);
            }
        }
    }
}

/* 0x40860 ClientEvents */
void ClientEvents(gentity_t *ent, int oldEventSequence)
{
    gclient_t *client = ent->client;
    int sequence;
    const char *modelName;

    /*
     * RECOVERED(UO-GAME-UNK-0062): player-state event ring offsets and event ids are
     * preserved from the binary until the shared event enum/player-state layout is
     * recovered.
     */
    if (oldEventSequence < client->ps.eventIndex - CLIENT_EVENTS_MAX_BACKLOG) {
        oldEventSequence = client->ps.eventIndex - CLIENT_EVENTS_MAX_BACKLOG;
    }

    for (sequence = oldEventSequence; sequence < client->ps.eventIndex; sequence++) {
        int event = client->ps.events[sequence & CLIENT_EVENTS_RING_MASK];
        int eventParm =
            client->ps.eventParms
                [(uint32_t)sequence & CLIENT_EVENTS_RING_MASK];

        if (event >= CLIENT_EVENTS_DAMAGE_MIN &&
            event < CLIENT_EVENTS_DAMAGE_MAX + 1) {
            float damage;

            if (ent->s.eType != ET_PLAYER) {
                return;
            }

            if (eventParm >= 100) {
                damage = CLIENT_EVENTS_DAMAGE_FULL_SCALE;
            } else {
                damage = eventParm * CLIENT_EVENTS_DAMAGE_PERCENT_SCALE;
                if (damage == 0.0f) {
                    continue;
                }
            }
            damage *= client->ps.stats[STAT_MAX_HEALTH];
            ent->painEventTime = level.time + CLIENT_EVENTS_PAIN_DELAY_MS;
            G_Damage(ent, 0, 0, 0, 0, (int)damage, 0, CLIENT_EVENTS_FALL_DAMAGE_MOD, 0);
            continue;
        }

        switch (event) {
        case CLIENT_EVENTS_WEAPON_RAISE:
            modelName = ((weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon))->viewModel;
            if (modelName != NULL && *modelName != '\0') {
                G_EntAttach(ent, modelName, "", 0);
            }
            break;

        case CLIENT_EVENTS_WEAPON_LOWER:
            modelName = ((weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon))->viewModel;
            if (modelName != NULL && *modelName != '\0') {
                G_EntDetach(ent, modelName, "");
            }
            break;

        case CLIENT_EVENTS_DETACH_WEAPON:
            modelName = ((weaponInfo_t *)BG_GetInfoForWeapon(eventParm))->viewModel;
            if (modelName != NULL && *modelName != '\0') {
                G_EntDetach(ent, modelName, "");
            }
            break;

        case CLIENT_EVENTS_FIRE_BEGIN:
        case CLIENT_EVENTS_FIRE_LASTSHOT:
        case CLIENT_EVENTS_FIRE_ALT:
        case CLIENT_EVENTS_FIRE_LASTSHOT_ALT:
        case CLIENT_EVENTS_FIRE_MOUNTED:
            FireWeapon(ent);
            break;

        case CLIENT_EVENTS_MELEE:
            FireWeaponMelee(ent);
            break;

        case CLIENT_EVENTS_DROP_WEAPON:
            if (ent->client->ps.currentWeapon != 0 &&
                Com_BitCheck(ent->client->ps.weaponBits, ent->client->ps.currentWeapon) != 0) {
                Drop_Weapon(ent, ent->client->ps.currentWeapon,
                            "tag_weapon_right");
            }
            break;

        case CLIENT_EVENTS_SUICIDE:
            if (ent->client != 0 && (ent->flags & ENTITY_FLAG_GODMODE) == 0) {
                ent->health = 0;
                ent->client->ps.stats[STAT_HEALTH] = 0;
                player_die(ent, ent, ent, SUICIDE_DAMAGE, MOD_SUICIDE, 0, 0, 0);
            }
            break;

        default:
            break;
        }

    }
}

/* 0x40c1c G_SetClientContents */
void G_SetClientContents(gentity_t *ent)
{
    /*
     * Client contents are cleared for non-colliding client modes and otherwise use
     * the recovered body contents mask.
     */
    if (ent->client->noclip != 0) {
        ent->scriptContents = 0;
    } else if (ent->client->ufo != 0) {
        ent->scriptContents = 0;
    } else if (ent->client->sessionState == SESS_STATE_DEAD) {
        ent->scriptContents = 0;
    } else {
        ent->scriptContents = CONTENTS_BODY;
    }
}

/* ------------------------------------------------------------------ */
/*  0x40c91  ClientThink_real                                         */
/* ------------------------------------------------------------------ */

/*
 * Process client movement and actions for the current frame.
 *
 * This is the core client processing function that handles:
 *  - Session state routing (intermission, spectator, normal)
 *  - Time clamping and pmove_msec adjustment
 *  - Inactivity timer checks
 *  - Vehicle collision detection
 *  - Weapon sway and positioning calculations
 *  - Pmove execution for movement physics
 *  - Client events and trigger touches
 *  - Entity impacts and state updates
 *
 * RECOVERED(UO-GAME-UNK-0165): This function is extremely complex (4225 bytes).
 * The reconstruction identifies major sections and uses named constants.
 */
void ClientThink_real(gentity_t *ent, usercmd_t *command)
{
    gentity_t *vehicleUnlinkedForPmove = NULL;
    gclient_t *client = ent->client;
    int msec;
    pmove_t pm;
    int oldEventSequence;
    trace_t trace;
    vec3_t mins, maxs;
    vec3_t viewKickAngles;
    vec3_t muzzleAngles;
    bg_view_angle_state_t viewContext;
    pm_weapon_angle_state_t weaponContext;

    if (client->connectedState != CON_CONNECTED) {
        return;
    }

    /* Get command time and clamp to prevent large jumps */
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (command->commandTime > level.time + CLIENT_THINK_TIME_CLAMP_MAX) {
        command->commandTime = level.time + CLIENT_THINK_TIME_CLAMP_MAX;
    }
    if (command->commandTime < level.time + CLIENT_THINK_TIME_CLAMP_MIN) {
        command->commandTime = level.time + CLIENT_THINK_TIME_CLAMP_MIN;
    }

    /* Calculate msec delta from last command */
    msec = command->commandTime - client->ps.commandTime;

    /* Validate msec and check for client number mismatch */
    if (msec < 1 && client->ps.psClientNum == ent - g_entities) {
        return;
    }
    /* Clamp msec to maximum */
    if (CLIENT_THINK_TIME_CLAMP_MAX < msec) {
        msec = CLIENT_THINK_TIME_CLAMP_MAX;
    }

    /* Validate and adjust pmove_msec cvar */
    if (pmove_msec.integer < PMOVE_MSEC_MIN) {
        trap_Cvar_Set("pmove_msec", "8");
    } else if (PMOVE_MSEC_MAX < pmove_msec.integer) {
        trap_Cvar_Set("pmove_msec", "33");
    }

    /* Apply pmove_fixed timing if enabled */
    if (pmove_fixed.integer != 0 || client->pmoveFixed != 0) {
        command->commandTime = (command->commandTime + pmove_msec.integer - 1) / pmove_msec.integer * pmove_msec.integer;
    }

    /* Route to appropriate think handler based on session state */
    if (client->sessionState == SESS_STATE_INTERMISSION) {
        ClientIntermissionThink(ent, command);
        return;
    }

    /* Check spectator inactivity */
    if (ClientSpectatorInactivityTimer(client) == 0) {
        return;
    }
    if (client->sessionState == SESS_STATE_SPECTATOR) {
        SpectatorThink(ent, command);
        return;
    }

    /* Check general inactivity */
    if (ClientInactivityTimer(client) == 0) {
        return;
    }

    /* Save old event sequence for ClientEvents and link-time updates. */
    oldEventSequence = client->ps.eventIndex;

    /* Clear and initialize pmove structure */
    memset(&pm, 0, sizeof(pmove_t));

    /* Set up pmove fields */
    pm.command = *command;
    pm.ps = &client->ps;
    pm.oldCommand = client->oldPmoveCommand;
    pm.traceMask = (client->ps.pmType >= PM_TYPE_DEAD)
                       ? MASK_DEADSOLID
                       : MASK_PLAYERSOLID;
    pm.trace = trap_TraceCapsule;
    pm.trace2 = trap_TraceCapsule;
    pm.trace3 = trap_TraceCapsule;
    pm.pointContents = trap_PointContents;
    pm.entityType = G_EntityType;
    pm.adsInputBlocked = G_IsInMatchTimeout();
    pm.debugMove = g_debugMove.integer;
    if ((client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        gentity_t *controlledVehicle =
            &g_entities[ent->passEntityNum];
        const vehicle_state_t *vehicleState =
            (const vehicle_state_t *)controlledVehicle->vehicle;

        pm.viewClampTargetAngles[0] = vehicleState->viewClampTargetAngles[0];
        pm.viewClampTargetAngles[1] = vehicleState->viewClampTargetAngles[1];
        pm.viewClampTargetAngles[2] = vehicleState->viewClampTargetAngles[2];
        if (client->ps.vehicleType == 1 && client->ps.vehiclePosition == 3) {
            pm.viewClampMaxDeltas[1] = CLIENT_THINK_VIEW_CLAMP_YAW_DELTA;
            pm.viewClampMaxDeltas[0] = CLIENT_THINK_VIEW_CLAMP_PITCH_DELTA;
        }
    }
    pm.pmove_msec_min = client->pmoveFixed | pmove_fixed.integer;
    pm.pmove_msec_max = pmove_msec.integer;

    client->spectatorSnapshotOrigin[0] = client->ps.psOrigin[0];
    client->spectatorSnapshotOrigin[1] = client->ps.psOrigin[1];
    client->spectatorSnapshotOrigin[2] = client->ps.psOrigin[2];

    client->oldButtons = client->currentButtons;
    client->currentButtons = client->command.buttons;
    if ((client->ps.entityStateFlags & EF_IN_VEHICLE) == 0 &&
        ((const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon))->weaponClass ==
            WEAPCLASS_LMG &&
        (client->ps.playerStateFlags & PMF_ADS) != 0) {
        client->currentButtons &= ~CLIENT_THINK_BUTTON_USE;
    }
    client->latchedButtons = ~client->oldButtons & client->currentButtons;

    client->oldWbuttons = client->spectatorWbuttons;
    client->spectatorWbuttons = client->command.wbuttons;
    client->latchedWbuttons = ~client->oldWbuttons & client->spectatorWbuttons;

    /* Calculate view angles and weapon sway */
    {
        viewContext.ps = &client->ps;
        viewContext.viewKickStartTime = client->damageTime;
        viewContext.time = level.time;
        viewContext.viewKickPitch = client->damagePitch;
        viewContext.viewKickRoll = client->damageRoll;
        viewContext.speed = BG_GetSpeed(&client->ps, level.time);

        BG_CalculateViewAngles(&viewContext, viewKickAngles);
    }
    muzzleAngles[0] = client->ps.viewAngles[0] + viewKickAngles[0];
    muzzleAngles[1] = client->ps.viewAngles[1] + viewKickAngles[1];
    muzzleAngles[2] = client->ps.viewAngles[2] + viewKickAngles[2];
    BG_CalculateWeaponPosition_Sway(&client->ps,
                                    client->weaponPreviousViewAngles,
                                    client->weaponSwayOffsets,
                                    client->weaponSwayAngles,
                                    1.0f, msec);
    {
        weaponContext.ps = &client->ps;
        weaponContext.speed = viewContext.speed;
        weaponContext.frameTime = msec * 0.001f;
        weaponContext.moveOffset[0] = client->weaponMoveOffset[0];
        weaponContext.moveOffset[1] = client->weaponMoveOffset[1];
        weaponContext.moveOffset[2] = client->weaponMoveOffset[2];
        weaponContext.idleScale = client->weaponIdleScale;
        weaponContext.time = viewContext.time;
        weaponContext.viewKickStartTime = client->damageTime;
        weaponContext.viewKickPitch = client->damagePitch;
        weaponContext.viewKickYaw = client->damageRoll;
        weaponContext.recoilPitch = client->weaponRecoilAngles[0];
        weaponContext.recoilYaw = client->weaponRecoilAngles[1];
        weaponContext.recoilRoll = client->weaponRecoilAngles[2];
        weaponContext.recoilPitchVelocity = client->fireRecoilVelocity[0];
        weaponContext.recoilYawVelocity = client->fireRecoilVelocity[1];
        weaponContext.weaponRecoilState = client->weaponRecoilState;
        weaponContext.baseAngles[0] = client->weaponSwayAngles[0];
        weaponContext.baseAngles[1] = client->weaponSwayAngles[1];
        weaponContext.baseAngles[2] = client->weaponSwayAngles[2];

        /* 0x414c6 passes the same stack vector that received the view-kick
         * output; the weapon-angle call overwrites it in place. */
        BG_CalculateWeaponAngles(&weaponContext, viewKickAngles);
    }

    /* Handle ADS (aim-down-sight) angle composition */
    if (BG_IsAimDownSightWeapon(weaponContext.ps->currentWeapon) && weaponContext.ps->adsFraction != 0.0f) {
        axis_t axis1;
        axis_t axis2;
        axis_t result;
        AnglesToAxis(viewKickAngles, axis1);
        AnglesToAxis(muzzleAngles, axis2);
        MatrixMultiply(axis1, axis2, result);
        /* C99 multidimensional-array qualifier bridge; AxisToAngles
         * retains a read-only view of result. */
        AxisToAngles((const vec_t (*)[3])result, muzzleAngles);
    }

    /* Vehicle collision detection only runs while not linked into a vehicle. */
    if ((client->ps.entityStateFlags & EF_IN_VEHICLE) == 0) {
        /* Set up capsule bounds for player */
        mins[0] = client->ps.playerMins[0];
        mins[1] = client->ps.playerMins[1];
        mins[2] = client->ps.playerMins[2];
        maxs[0] = client->ps.playerMaxs[0];
        maxs[1] = client->ps.playerMaxs[1];
        maxs[2] = client->ps.playerMaxs[2];

        /* Adjust maxs based on stance */
        if ((int32_t)client->ps.playerStateFlags & (int)PMF_PRONE) {
            maxs[2] = CLIENT_THINK_PRONE_MAX_Z;
        } else if ((int32_t)client->ps.playerStateFlags & (int)PMF_DUCKED) {
            maxs[2] = CLIENT_THINK_CROUCH_MAX_Z;
        }

        /* Trace capsule from player position */
        trap_TraceCapsule(&trace, client->ps.psOrigin, mins, maxs, client->ps.psOrigin,
                        client->ps.psClientNum, pm.traceMask);

        if (trace.startsolid != 0 || trace.allsolid != 0) {
            if (g_entities[trace.entityNum].s.eType == ET_VEHICLE) {
                gentity_t *hitEnt = &g_entities[trace.entityNum];
                vec3_t away;
                vec3_t velocityDir;
                float playerSpeed;

                away[0] = client->ps.psOrigin[0] - hitEnt->currentOrigin[0];
                away[1] = client->ps.psOrigin[1] - hitEnt->currentOrigin[1];
                away[2] = client->ps.psOrigin[2] - hitEnt->currentOrigin[2];
                VectorNormalize(away);
                playerSpeed = VectorNormalize2(client->ps.velocity, velocityDir);
                away[2] = 0.0f;
                velocityDir[2] = 0.0f;

                /* The binary compares the full three-term dot (the z term
                 * is the zeroed products) straight from the x87 register
                 * against 0.8f (0x41723..0x41753); a float local would add
                 * a rounding it does not perform. */
                if (playerSpeed < 1.0f ||
                    away[0] * velocityDir[0] + away[1] * velocityDir[1] +
                            away[2] * velocityDir[2] >
                        0.8f) {
                    vehicleUnlinkedForPmove = hitEnt;
                    trap_UnlinkEntity(hitEnt);

                    if ((client->ps.playerStateFlags & PMF_PRONE) == 0 &&
                        playerSpeed < 1.0f) {
                        vehicle_state_t *vehicleState =
                            (vehicle_state_t *)hitEnt->vehicle;
                        float vehicleSpeed = sqrt((double)(vehicleState->velocity[0] * vehicleState->velocity[0] +
                                                           vehicleState->velocity[1] * vehicleState->velocity[1] +
                                                           vehicleState->velocity[2] * vehicleState->velocity[2]));

                        if (vehicleSpeed > 1.0f) {
                            float knockbackSpeed;

                            VEH_PlayerCollision(hitEnt, ent);
                            knockbackSpeed = sqrt((double)(client->ps.velocity[0] * client->ps.velocity[0] +
                                                           client->ps.velocity[1] * client->ps.velocity[1] +
                                                           client->ps.velocity[2] * client->ps.velocity[2]));
                            if (knockbackSpeed <
                                CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED) {
                                VectorNormalize(client->ps.velocity);
                                client->ps.velocity[0] *=
                                    CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED;
                                client->ps.velocity[1] *=
                                    CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED;
                                client->ps.velocity[2] *=
                                    CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED;
                            }
                        } else {
                            client->ps.velocity[0] =
                                away[0] * CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED;
                            client->ps.velocity[1] =
                                away[1] * CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED;
                            client->ps.velocity[2] =
                                away[2] * CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED;
                        }

                        client->ps.pmTime =
                            (int)CLIENT_THINK_VEHICLE_KNOCKBACK_SPEED;
                        client->ps.playerStateFlags |=
                            CLIENT_THINK_VEHICLE_KNOCKBACK_FLAG;
                    }
                }

                /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
                if ((client->ps.playerStateFlags & PMF_PRONE) != 0 &&
                    client->vehicleProneDamageTime <
                        level.time - CLIENT_THINK_VEHICLE_DAMAGE_COOLDOWN_MS) {
                    int oldHealth = ent->health;
                    VEH_PlayerDamage(ent, hitEnt, CLIENT_THINK_VEHICLE_DAMAGE);
                    /* If health didn't change, damage self (fallback) */
                    if (oldHealth == ent->health) {
                        VEH_PlayerDamage(ent, ent, CLIENT_THINK_VEHICLE_DAMAGE);
                    }
                }
            }
        }
    }

    /* Execute movement physics */
    client->weaponMoveOffset[0] = weaponContext.moveOffset[0];
    client->weaponMoveOffset[1] = weaponContext.moveOffset[1];
    client->weaponMoveOffset[2] = weaponContext.moveOffset[2];
    client->weaponIdleScale = weaponContext.idleScale;
    client->weaponRecoilAngles[0] = weaponContext.recoilPitch;
    client->weaponRecoilAngles[1] = weaponContext.recoilYaw;
    client->weaponRecoilAngles[2] = weaponContext.recoilRoll;
    client->fireRecoilVelocity[0] = weaponContext.recoilPitchVelocity;
    client->fireRecoilVelocity[1] = weaponContext.recoilYawVelocity;
    client->weaponRecoilState = weaponContext.weaponRecoilState;
    client->spectatorSnapshotAngle0 = muzzleAngles[0];
    client->spectatorSnapshotAngle1 = muzzleAngles[1];
    Pmove(&pm);
    if (vehicleUnlinkedForPmove != NULL) {
        trap_LinkEntity(vehicleUnlinkedForPmove);
    }

    if ((int32_t)ent->client->ps.playerStateFlags & (int)PMF_DUCKED) {
        ent->s.turretOverheatState = 1;
    } else {
        ent->s.turretOverheatState = 0;
    }

    if (ent->client->ps.eventIndex != oldEventSequence) {
        ent->lastThinkTime = level.time;
        ent->eventTime2 = level.time;
    }

    /* Convert player state to entity state */
    if (g_smoothClients.integer != 0) {
        BG_PlayerStateToEntityStateExtrapolate(
            &ent->client->ps, &ent->s, ent->client->ps.commandTime,
            qtrue);
    } else {
        BG_PlayerStateToEntityState(&ent->client->ps, &ent->s, qtrue);
    }

    ent->currentOrigin[0] = ent->s.pos.trBase[0];
    ent->currentOrigin[1] = ent->s.pos.trBase[1];
    ent->currentOrigin[2] = ent->s.pos.trBase[2];
    ent->mins[0] = pm.mins[0];
    ent->mins[1] = pm.mins[1];
    ent->mins[2] = pm.mins[2];
    ent->maxs[0] = pm.maxs[0];
    ent->maxs[1] = pm.maxs[1];
    ent->maxs[2] = pm.maxs[2];
    ent->clientSpawnResetByte = pm.waterlevel;
    ent->clientSpawnStateByte = pm.watertype;

    /* Process client events */
    ClientEvents(ent, oldEventSequence);

    /* Link entity to world */
    trap_LinkEntity(ent);

    /* Touch triggers unless noclip is active. */
    if (ent->client->noclip == 0) {
        G_TouchTriggers(ent);
    }

    /* Copy final origin and angles to entity */
    ent->currentOrigin[0] = ent->client->ps.psOrigin[0];
    ent->currentOrigin[1] = ent->client->ps.psOrigin[1];
    ent->currentOrigin[2] = ent->client->ps.psOrigin[2];
    ent->currentAngles[0] = ent->currentAngles[1] = ent->currentAngles[2] = 0.0f;
    ent->currentAngles[1] = ent->client->ps.viewAngles[1];  /* Yaw from view angles */

    /* Process entity impacts */
    ClientImpacts(ent, &pm);

    if (ent->client->ps.eventIndex != oldEventSequence) {
        ent->lastThinkTime = level.time;
    }

    /* Handle activate button */
    if ((client->latchedButtons & CLIENT_THINK_ACTIVATE_BUTTON) != 0) {
        Cmd_Activate_f(ent);
    }
}

/* 0x41d13 ClientThink */
void ClientThink(int clientNum)
{
    gentity_t *ent = &g_entities[clientNum];

    /* The original six dword loads/stores are the compiler's complete
     * usercmd_t assignment, including its two padding bytes. */
    ent->client->oldPmoveCommand = ent->client->command;

    trap_GetUsercmd(clientNum, &ent->client->command);
    ent->client->lastUsercmdTime = level.time;

    if (g_synchronousClients.integer == 0) {
        ClientThink_real(ent, &ent->client->command);
    }
}

/* 0x41dfc G_RunClient */
void G_RunClient(gentity_t *ent)
{
    if (g_synchronousClients.integer != 0) {
        ent->client->command.commandTime = level.time;
        ClientThink_real(ent, &ent->client->command);
    }

    if (ent->client->noclip != 0) {
        return;
    }

    /*
     * RECOVERED(UO-GAME-UNK-0065): linked clients are forced through fixed-link mode 2
     * and temporary pmType values 1/7 until the full entity link/client run loop is
     * recovered and these source-level names can be confirmed.
     */
    if (ent->linkInfo != 0) {
        ent->client->ps.pmType = ent->client->sessionState == SESS_STATE_DEAD
                             ? PM_TYPE_LINKED_DEAD
                             : PM_TYPE_LINKED;
        G_SetFixedLink(ent, RUNCLIENT_FIXED_LINK_MODE);
        G_SetOrigin(ent, ent->currentOrigin);
        ent->s.pos.trType = TR_INTERPOLATE;
        ent->s.apos.trType = TR_INTERPOLATE;
        trap_LinkEntity(ent);
        ent->client->ps.psOrigin[0] = ent->currentOrigin[0];
        ent->client->ps.psOrigin[1] = ent->currentOrigin[1];
        ent->client->ps.psOrigin[2] = ent->currentOrigin[2];
    } else if (ent->client->ps.pmType == PM_TYPE_LINKED ||
               ent->client->ps.pmType == PM_TYPE_LINKED_DEAD) {
        ent->client->ps.pmType = (pmType_t)(ent->client->ps.pmType - 1);
    }
}

/* 0x41f6b IntermissionClientEndFrame */
void IntermissionClientEndFrame(gentity_t *ent)
{
    gclient_t *client = ent->client;

    /*
     * RECOVERED(UO-GAME-UNK-0066): intermission end-frame clears several
     * still-unnamed entity/client flags while forcing the client into a passive
     * intermission presentation state.
     */
    ent->svFlags =
        (ent->svFlags & ~INTERMISSION_ENTITY_FLAGS_CLEAR) |
        INTERMISSION_ENTITY_FLAGS_SET;
    ent->takeDamage = 0;
    ent->scriptContents = 0;

    client->ps.playerStateFlags &= ~INTERMISSION_STANCE_FLAGS_CLEAR;
    client->ps.pmType = PM_TYPE_INTERMISSION;
    client->ps.entityStateFlags &= ~INTERMISSION_PS_FLAGS_CLEAR;
    client->ps.viewModelIndex = 0;
    ent->s.eType = ET_INVISIBLE;
}

/* Windows RVA 0x1bed0: spectator archive selection and end-frame state. */
/* Rewind/fallback, team gates, snapshot copy and preserved entity-state bit
 * follow the Windows body. Constant-mask inlining remains under comparison. */
void SpectatorClientEndFrame(gentity_t *ent)
{
    gclient_t *client = ent->client;
    playerState_t archivedPlayerState;
    clientState_t archiveMeta;

    /*
     * RECOVERED(UO-GAME-UNK-0068): spectator end-frame shares intermission-style entity
     * presentation setup, then may replace the client/player-state prefix with archived
     * follow data. Archive payload layout remains recovered.
     */
    ent->svFlags =
        (ent->svFlags & ~INTERMISSION_ENTITY_FLAGS_CLEAR) |
        INTERMISSION_ENTITY_FLAGS_SET;
    ent->takeDamage = 0;
    ent->scriptContents = 0;
    client->ps.playerStateFlags &= ~PSF_ACTIVE_PLAYER;
    ent->s.eType = ET_INVISIBLE;
    client->ps.viewModelIndex = 0;
    client->spectatorSnapshotAngle0 = 0;
    client->spectatorSnapshotAngle1 = 0;

    if (client->followClient >= 0) {
        client->archiveClient = client->followClient;

        for (;;) {
            if (client->archiveTime < 0) {
                client->archiveTime = 0;
            }

            if (trap_GetArchivedClientInfo(client->followClient, &client->archiveTime,
                                           &archivedPlayerState, &archiveMeta) &&
                G_ClientCanSpectateTeam(client, archiveMeta.team)) {
                goto useArchivedState;
            }

            if (client->archiveTime == 0) {
                client->followClient = ARCHIVE_CLIENT_NONE;
                client->archiveClient = ARCHIVE_CLIENT_NONE;
                break;
            }

            client->archiveTime -= SPECTATOR_ARCHIVE_STEP_MS;
        }
    }

    if (client->archiveClient < 0 &&
        G_ClientCanSpectateTeam(client, SPECTATOR_FOLLOW_TEAM) == 0) {
        Cmd_FollowCycle_f(ent, 1);
    }

    if (client->archiveClient >= 0 &&
        trap_GetArchivedClientInfo(client->archiveClient, &client->archiveTime,
                                   &archivedPlayerState, &archiveMeta) &&
        G_ClientCanSpectateTeam(client, archiveMeta.team)) {
        uint32_t preservedPsFlags;
    useArchivedState:
        preservedPsFlags =
            (client->ps.entityStateFlags & SPECTATOR_ARCHIVE_PRESERVE_PS_FLAG) |
            (archivedPlayerState.entityStateFlags & ~SPECTATOR_ARCHIVE_PRESERVE_PS_FLAG);

        memcpy(&client->ps, &archivedPlayerState, sizeof(archivedPlayerState));
        HudElem_UpdateClient(client, ent->s.number,
                             SPECTATOR_ARCHIVE_HUDELEM_UPDATE_FLAGS);
        client->ps.entityStateFlags = preservedPsFlags;
        client->ps.playerStateFlags &= ~PSF_ACTIVE_PLAYER;
        client->ps.playerStateFlags |= PSF_FOLLOWING;

        if (client->followClient >= 0) {
            client->ps.playerStateFlags &= ~SPECTATOR_ARCHIVE_FLAGS_CLEAR;
        } else {
            client->ps.playerStateFlags |= SPECTATOR_CAN_FOLLOW_FLAG;
            if (G_ClientCanSpectateTeam(client, SPECTATOR_FOLLOW_TEAM)) {
                client->ps.playerStateFlags |= SPECTATOR_CAN_FOLLOW_TEAM_FLAG;
            } else {
                client->ps.playerStateFlags &= ~SPECTATOR_CAN_FOLLOW_TEAM_FLAG;
            }
        }
    } else {
        StopFollowing(ent);
        client->ps.playerStateFlags &= ~SPECTATOR_CAN_FOLLOW_TEAM_FLAG;
        if (G_ClientCanSpectateTeam(client, TEAM_ALLIES) == 0 &&
            G_ClientCanSpectateTeam(client, TEAM_AXIS) == 0 &&
            G_ClientCanSpectateTeam(client, TEAM_FREE) == 0) {
            client->ps.playerStateFlags &= ~SPECTATOR_CAN_FOLLOW_FLAG;
        } else {
            client->ps.playerStateFlags |= SPECTATOR_CAN_FOLLOW_FLAG;
        }
    }
}

/* 0x424b0 G_ClientCanSpectateTeam */
qboolean G_ClientCanSpectateTeam(gclient_t *client, int team)
{
    /*
     * RESOLVED(UO-GAME-UNK-0012): spectateTeamDenyMask stores deny bits; a clear bit
     * means the client may spectate that archived-info team value.
     */
    return ((1 << team) & client->spectateTeamDenyMask) ? qfalse : qtrue;
}

/* 0x424ca GetFollowPlayerState */
qboolean GetFollowPlayerState(int clientNum, playerState_t *playerState)
{
    gclient_t *client = g_entities[clientNum].client;

    /*
     * RECOVERED(UO-GAME-UNK-0067): the follow-player snapshot copies the leading
     * player state, then clears its current HUD while preserving the archival HUD.
     */
    if ((client->ps.playerStateFlags & PSF_ACTIVE_PLAYER) == 0) {
        return qfalse;
    }

    memcpy(playerState, &client->ps, sizeof(*playerState));
    memset(playerState->hudCurrent, 0, sizeof(playerState->hudCurrent));
    return qtrue;
}

/* Windows RVA 0x1c160: stuck-client contact and reciprocal push. */
/* The Windows body checks active/session state, bounds and capsule geometry
 * before consuming two random samples and writing both players' push state. */
qboolean StuckInClient(gentity_t *ent)
{
    int entityNum;
    gentity_t *other;
    float dir[2], normal[2];
    float otherSpeed, entSpeed;

    /* Client contents, collision bounds and capsule flags select the contact
     * test. Keep the original scan order and the first accepted overlap. */
    if ((ent->client->ps.playerStateFlags & PSF_ACTIVE_PLAYER) == 0 ||
        ent->client->sessionState != SESS_STATE_PLAYING ||
        (ent->scriptContents != CONTENTS_BODY && ent->scriptContents != CONTENTS_STUCK_ALT)) {
        return 0;
    }

    for (other = g_entities, entityNum = 0; entityNum < level.maxclients; entityNum++, other++) {
    float vy;
    float vx;

        if (!other->linked ||
            (other->client->ps.playerStateFlags & PSF_ACTIVE_PLAYER) == 0 ||
            other->client->sessionState != SESS_STATE_PLAYING ||
            other == ent || !other->client || other->health <= 0 ||
            (other->scriptContents != CONTENTS_BODY && other->scriptContents != CONTENTS_STUCK_ALT) ||
            (other->s.eFlags & STUCK_ENTITY_SKIP_FLAG) != 0) {
            continue;
        }
        if (other->absMin[0] > ent->absMax[0] || other->absMax[0] < ent->absMin[0] ||
            other->absMin[1] > ent->absMax[1] || other->absMax[1] < ent->absMin[1] ||
            other->absMin[2] > ent->absMax[2] || other->absMax[2] < ent->absMin[2]) {
            continue;
        }

        if (ent->svFlags & STUCK_ENTITY_CAPSULE_FLAG) {
            if (other->svFlags & STUCK_ENTITY_CAPSULE_FLAG) {
                float dx = other->currentOrigin[0] - ent->currentOrigin[0];
                float dy = other->currentOrigin[1] - ent->currentOrigin[1];
                float radius = other->maxs[0] + ent->maxs[0];
                if (dx * dx + dy * dy > radius * radius) {
                    continue;
                }
            } else {
            float radius;

                dir[0] = other->currentOrigin[0] - ent->currentOrigin[0];
                dir[1] = other->currentOrigin[1] - ent->currentOrigin[1];
                normal[0] = dir[0];
                normal[1] = dir[1];
                VectorNormalize2D(normal);
                radius = ent->maxs[0] * -1.0f;
                dir[0] = normal[0] * radius + dir[0];
                dir[1] = normal[1] * radius + dir[1];
                if (fabs((double)dir[0]) > other->maxs[0] && fabs((double)dir[1]) > other->maxs[1]) {
                    continue;
                }
            }
        } else if (other->svFlags & STUCK_ENTITY_CAPSULE_FLAG) {
        float radius;

            dir[0] = ent->currentOrigin[0] - other->currentOrigin[0];
            dir[1] = ent->currentOrigin[1] - other->currentOrigin[1];
            normal[0] = dir[0];
            normal[1] = dir[1];
            VectorNormalize2D(normal);
            radius = other->maxs[0] * -1.0f;
            dir[0] = normal[0] * radius + dir[0];
            dir[1] = normal[1] * radius + dir[1];
            if (fabs((double)dir[0]) > ent->maxs[0] && fabs((double)dir[1]) > ent->maxs[1]) {
                continue;
            }
        }

        /* Each origin delta is stored as float before its random jitter. */
        dir[0] = other->currentOrigin[0] - ent->currentOrigin[0];
        dir[1] = other->currentOrigin[1] - ent->currentOrigin[1];
        /* The two CRT samples form exact binary fractions before addition. */
        dir[0] += 2.0f * ((float)rand() / STUCK_RANDOM_CARDINALITY) - 1.0f;
        dir[1] += 2.0f * ((float)rand() / STUCK_RANDOM_CARDINALITY) - 1.0f;
        VectorNormalize2D(dir);

        vy = other->client->ps.velocity[1];
        vx = other->client->ps.velocity[0];
        otherSpeed = (float)sqrt((double)(float)(vx * vx + vy * vy)) > 0.0f ? other->client->ps.speed : 0.0f;
        vy = ent->client->ps.velocity[1];
        vx = ent->client->ps.velocity[0];
        entSpeed = (float)sqrt((double)(float)(vx * vx + vy * vy)) > 0.0f ? ent->client->ps.speed : 0.0f;
        if (otherSpeed < STUCK_SPEED_EPSILON && entSpeed < STUCK_SPEED_EPSILON) {
            otherSpeed = other->client->ps.speed;
            entSpeed = ent->client->ps.speed;
        }
        other->client->ps.velocity[0] = dir[0] * otherSpeed;
        other->client->ps.velocity[1] = dir[1] * otherSpeed;
        other->client->ps.pmTime = STUCK_PM_TIME;
        other->client->ps.playerStateFlags |= STUCK_CLIENT_PUSH_FLAG;
        entSpeed = -entSpeed;
        ent->client->ps.velocity[0] = dir[0] * entSpeed;
        ent->client->ps.velocity[1] = dir[1] * entSpeed;
        ent->client->ps.pmTime = STUCK_PM_TIME;
        ent->client->ps.playerStateFlags |= STUCK_CLIENT_PUSH_FLAG;
        return 1;
    }
    return 0;
}

/* 0x42c26 G_PlayerController */
void G_PlayerController(gentity_t *ent, uint32_t *partBits)
{
    /*
     * RECOVERED(UO-GAME-UNK-0070): the typed BGS client-info overlay is shared with
     * G_UpdateClientInfo for model strings, tags, DObj setup, animation, and
     * controller output. DObj passes its four-word part-bit set through this
     * entity callback slot.
     */
    BG_Player_DoControllers(ent, &ent->s, partBits,
                            &bgs.clientinfo[ent->s.clientNum]);
}

/* 0x42c81 G_UpdateClientInfo */
void G_UpdateClientInfo(gentity_t *ent)
{
    gclient_t *client = ent->client;
    clientInfo_t *clientInfo = &bgs.clientinfo[ent->s.clientNum];
    const char *modelName;
    qboolean modelChanged = qfalse;

    /*
     * RECOVERED(UO-GAME-UNK-0070): this mirrors entity/client model and view state into
     * the bgs client-info record consumed by BG_UpdatePlayerDObj, BG_PlayerAnimation,
     * and G_PlayerController. The entity source words remain recovered because
     * multiple temp-entity/sound paths reuse the same offsets.
     */
    clientInfo->leanAmount =
        ent->s.clientInfo.leanAmount;
    clientInfo->leanFraction = ent->s.clientInfoLeanFraction;
    clientInfo->viewPitch = client->ps.viewAngles[0];
    clientInfo->viewYaw = client->ps.viewAngles[1];
    clientInfo->viewRoll = client->ps.viewAngles[2];

    modelName = G_ModelName(ent->modelIndex);
    client->baseModelIndex = ent->modelIndex;
    if (strcmp(clientInfo->modelName, modelName) != 0) {
        modelChanged = qtrue;
        Q_strncpyz(clientInfo->modelName, modelName,
                   CLIENT_INFO_MODEL_NAME_SIZE);
    }

    {
        int slot = 0;
        for (; slot < CLIENT_INFO_ATTACHMENT_COUNT; slot++) {
        const char *tagName;

            if (ent->attachModelIndex[slot] == 0) {
                /* Clearing an empty slot alone does not invalidate the cached DObj. */
                clientInfo->attachModelNames[slot][0] = '\0';
                clientInfo->attachTagNames[slot][0] = '\0';
                client->attachModelIndices[slot] = 0;
                client->attachTagIndices[slot] = 0;
                continue;
            }

            modelName = G_ModelName(ent->attachModelIndex[slot]);
            client->attachModelIndices[slot] = ent->attachModelIndex[slot];
            if (strcmp(clientInfo->attachModelNames[slot], modelName) != 0) {
                modelChanged = 1;
                Q_strncpyz(clientInfo->attachModelNames[slot], modelName,
                           CLIENT_INFO_MODEL_NAME_SIZE);
            }

            tagName = SL_ConvertToString(ent->attachTagIndex[slot]);
            client->attachTagIndices[slot] = G_TagIndex(tagName);
            if (strcmp(clientInfo->attachTagNames[slot], tagName) != 0) {
                modelChanged = 1;
                Q_strncpyz(clientInfo->attachTagNames[slot], tagName,
                           CLIENT_INFO_MODEL_NAME_SIZE);
            }
        }
    }

    if (modelChanged) {
        G_SafeDObjFree(ent);
    }

    BG_UpdatePlayerDObj(ent, ent, clientInfo, &ent->dobjDirty);
    BG_PlayerAnimation(&ent->s, clientInfo);
}

/* 0x42f59 ClientEndFrame */
void ClientEndFrame(gentity_t *ent)
{
    vec3_t leanOrigin;
    int nonPvsFriendly;
    int nonPvsTank;

    gclient_t *client = ent->client;

    /*
     * RECOVERED(UO-GAME-UNK-0071): the normal client end-frame path still uses several
     * player-state/client offsets whose final source names depend on broader
     * ClientEndFrame and ClientThink_real recovery.
     */
    ent->controller = NULL;
    client->ps.deltaTime = 0;

    if (client->connectedState != CON_CONNECTED) {
        return;
    }

    if (client->sessionState == SESS_STATE_INTERMISSION) {
        IntermissionClientEndFrame(ent);
        return;
    }

    if (client->sessionState == SESS_STATE_SPECTATOR) {
        SpectatorClientEndFrame(ent);
        return;
    }

    if (client->ps.psClientNum != ent->s.number) {
        vec3_t spawnOrigin;
        vec3_t spawnAngles;

        spawnOrigin[0] = client->ps.psOrigin[0];
        spawnOrigin[1] = client->ps.psOrigin[1];
        spawnOrigin[2] = client->ps.psOrigin[2];
        spawnAngles[0] = 0.0f;
        spawnAngles[1] = client->ps.viewAngles[1];
        spawnAngles[2] = 0.0f;
        ClientSpawn(ent, spawnOrigin, spawnAngles);
        return;
    }

    ent->svFlags &= ~CLIENTEND_ENTITY_FLAGS_NORMAL_CLEAR;
    ent->svFlags |= CLIENTEND_ENTITY_FLAGS_NORMAL_SET;
    ent->takeDamage = 1;
    client->ps.playerStateFlags &= ~CLIENTEND_STANCE_FLAGS_CLEAR;
    client->ps.playerStateFlags |= PSF_ACTIVE_PLAYER;
    client->ps.viewModelIndex = client->viewModelIndex;

    G_SetClientContents(ent);

    if ((ent->client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        vehicle_state_t *vehicle = g_entities[ent->passEntityNum].vehicle;
        if (vehicle != NULL) {
            vehicle_physics_state_t *physics = &vehicle->physicsState;

            if (physics != NULL) {
                if ((float)fabs((double)physics->angularVelocity[0]) < CLIENTEND_VEHICLE_PITCH_THRESHOLD) {
                    client->ps.vehicleMotion = 1;
                } else if (physics->angularVelocity[0] > 0.0f) {
                    client->ps.vehicleMotion = 2;
                } else if (physics->angularVelocity[0] < 0.0f) {
                    client->ps.vehicleMotion = 3;
                }
            }
        }
    }

    client->endFrameTransient46a4 = 0;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (client->pingEndTime <= level.time) {
        client->ps.entityStateFlags &= ~CLIENTEND_PS_TIMED_FLAG;
    }

    if (client->noclip != 0) {
        client->ps.pmType = PM_TYPE_NOCLIP;
    } else if (client->ufo != 0) {
        client->ps.pmType = PM_TYPE_UFO;
    } else if (client->sessionState == SESS_STATE_DEAD) {
        client->ps.pmType = ent->linkInfo != 0 ? PM_TYPE_LINKED_DEAD
                                            : PM_TYPE_DEAD;
        ent->svFlags &= ~CLIENTEND_ENTITY_FLAGS_DEAD_CLEAR;
        ent->svFlags |= CLIENTEND_ENTITY_FLAGS_DEAD_SET;
        ent->takeDamage = 0;
    } else {
        client->ps.pmType = ent->linkInfo != 0 ? PM_TYPE_LINKED
                                            : PM_TYPE_NORMAL;
    }

    /* Windows converts gravity through the CRT qword result before the
     * speed and damage-alpha stores. */
    client->ps.gravity = (int)g_gravity.value;
    client->ps.speed = client->maxSpeed;
    /* Windows folds the divisor into a binary64 reciprocal and stores the
     * scaled live result to float. */
    client->damageAlphaFraction = client->ps.aimSpreadScale / CLIENTEND_DAMAGE_ALPHA_SCALE;

    G_CheckForPreventFriendlyFire(ent);
    G_CheckForCursorHints(ent);
    G_CheckFlameDamage(ent);
    P_DamageFeedback(ent);

    if (level.time - client->lastUsercmdTime > CLIENTEND_INACTIVE_THRESHOLD_MS) {
        ent->s.eFlags |= CLIENTEND_PS_INACTIVE_FLAG;
    } else {
        ent->s.eFlags &= ~CLIENTEND_PS_INACTIVE_FLAG;
    }

    client->ps.stats[STAT_HEALTH] = ent->health;
    G_SetClientSound(ent);

    if (g_smoothClients.integer != 0) {
        BG_PlayerStateToEntityStateExtrapolate(
            &client->ps, &ent->s, client->ps.commandTime, qtrue);
    } else {
        BG_PlayerStateToEntityState(&client->ps, &ent->s, qtrue);
    }

    if (ent->health > 0 && StuckInClient(ent) != 0) {
        ent->scriptContents = CONTENTS_STUCK_ALT;
    }


    leanOrigin[0] = client->ps.psOrigin[0];
    leanOrigin[1] = client->ps.psOrigin[1];
    leanOrigin[2] = client->ps.psOrigin[2];
    leanOrigin[2] += client->ps.viewHeightCurrent;
    G_AddLean(ent, leanOrigin);

    nonPvsFriendly =
        G_GetNonPVSFriendlyInfo(
            ent, leanOrigin,
            client->nonpvsFriendlyClient);
    client->ps.compassFriendInfo = nonPvsFriendly;
    if (nonPvsFriendly != 0) {
        int friendlyClient = nonPvsFriendly & CLIENTEND_NONPVS_ENTITY_MASK;
        client->nonpvsFriendlyClient = friendlyClient;
        if ((g_entities[friendlyClient].s.eFlags &
             CLIENTEND_FRIENDLY_ENTITY_FLAG) != 0) {
            client->ps.entityStateFlags |= CLIENTEND_PS_FRIENDLY_HAS_FLAG;
        } else {
            client->ps.entityStateFlags &= ~CLIENTEND_PS_FRIENDLY_HAS_FLAG;
        }
    } else {
        client->nonpvsFriendlyClient = CLIENTEND_NONPVS_NONE;
    }

    nonPvsTank =
        G_GetNonPVSTankInfo(
            ent, leanOrigin,
            client->nonpvsTankClient);
    client->ps.compassTankInfo = nonPvsTank;
    if (nonPvsTank != 0) {
        client->nonpvsTankClient = nonPvsTank & CLIENTEND_NONPVS_ENTITY_MASK;
    } else {
        client->nonpvsTankClient = CLIENTEND_NONPVS_NONE;
    }

    if (ent->s.eType == ET_PLAYER) {
        ent->controller = G_PlayerController;
        G_UpdateClientInfo(ent);

        if ((client->ps.playerStateFlags & PSF_ACTIVE_PLAYER) != 0 &&
            (client->ps.entityStateFlags & CLIENTEND_TURRET_PS_FLAGS) != 0) {
            turret_think_client(
                &level.gentities[client->ps.viewLockedEntityNum]);
        }

        if ((client->ps.playerStateFlags & PSF_ACTIVE_PLAYER) != 0 &&
            (client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
            G_PlayerVehiclePositionAndBlend(ent);
        }

        if (g_debugLocDamage.integer != 0 && trap_DObjExists(ent) != 0) {
            G_DObjCalcPose(ent);
            trap_XModelDebugBoxes(ent);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x435cc  G_PlayerEvent                                            */
/* ------------------------------------------------------------------ */

void G_PlayerEvent(int entityNum, int event)
{
    vec3_t viewKick;
    gclient_t *client = g_entities[entityNum].client;

    switch (event) {
    case EV_FIRE_WEAPON:
    case EV_FIRE_WEAPONB:
    case EV_FIRE_WEAPONC:
    case EV_FIRE_WEAPON_LASTSHOT:
    case EV_FIRE_WEAPON_MG42:
        BG_WeaponFireRecoil(&client->ps, client->fireRecoilVelocity, viewKick);
        break;
    }
}
