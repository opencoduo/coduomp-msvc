/*
 * Retail game g_client translation unit (0x2001d570..0x2001e6c0): functions in
 * retail address order.
 */
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "recovered_game.h"
#include "game_globals.h"
#include "game_functions.h"
#include "qcommon/info.h"
#include "scr_vm.h"
#include "g_syscalls.h"
#include "reference_crt.h"

/* ---- declarations of the former client_transform.c ---- */
#define CLIENT_ORIGIN_Z_SNAP_OFFSET 1.0f
#define CLIENT_ORIGIN_TELEPORT_BIT 0x00000008u
#define CLIENT_ANGLE_SHORT_SCALE 182.04444885253906f /* original float32 0x43360b61 */
#define CLIENT_ANGLE_SHORT_MASK 65535
#define CLIENT_PRONE_YAW_LIMIT 45.0f
#define CLIENT_PRONE_PITCH_UP_LIMIT 45.0f
#define CLIENT_PRONE_PITCH_DOWN_LIMIT -15.0f
#define CLIENT_PRONE_PITCH_DOWN_ADJUST 15.0f
#define CLIENT_NAME_DEFAULT "UnnamedPlayer"
#define CLIENT_BADINFO "\\name\\badinfo"
#define CLIENT_USERINFO_BUFFER_SIZE 1024
#define CLIENT_NAME_SIZE 32
int32_t ColorIndex(char value);
void trap_GetUserinfo(int clientNum, char *buffer, int bufferSize);
int trap_IsLocalClient(int clientNum);

/* ---- declarations of the former client_lifecycle.c ---- */
#define CLIENT_ARCHIVE_NONE -1
/* GENTITY_OFFSET_* replaced by struct field access:
 * CONNECT_FLAGS -> ent->svFlags, TOUCH -> ent->touch, USE -> ent->pain (at +0x224),
 * ENTITY_NUM -> ent->s.groundEntityNum, LINKED_STATE -> ent->linkedState,
 * BOUNDS_MIN -> ent->mins, BOUNDS_MAX -> ent->maxs, FLAGS -> ent->spawnflags,
 * CLIPMASK -> ent->clipmask, DIE -> ent->die.
 * MODEL_CLASSNAME offset (0x184) is ent->scriptClassname.
 * BYTE_17B/17C/17D -> ent->clientSpawnStateByte,
 * ent->clientSpawnResetByte, ent->takeDamage. */
#define PLAYERSTATE_CONNECT_FLAGS 0x10
#define USERINFO_BUFFER_SIZE 1024
#define CG_ATMOS_DEFAULT "-1"
#define PASSWORD_NONE "none"
#define INVALID_PASSWORD_MESSAGE "GAME_INVALIDPASSWORD"
/* GENTITY_OFFSET_ENTITY_NUM, LINKED_STATE, BOUNDS_MIN/MAX, MODEL_CLASSNAME,
 * FLAGS, CLIPMASK, DIE, BYTE_17B/17C/17D -- all replaced by struct fields. */
/* CLIENT_OFFSET_* replaced by gclient_t struct field access,
 * leanFraction -> client->ps.leanFraction, leanYaw -> client->ps.viewAngles[1]. */
#define CLIENT_SESSION_COPY_SIZE      (offsetof(gclient_t, archiveClient) - offsetof(gclient_t, sessionState))
#define CLIENT_SPAWN_PRESERVED_PS_FLAGS 0x00010008u
#define CLIENT_SPAWN_ACTIVE_PS_FLAG 0x00000010u
#define CLIENT_SPAWN_TURRET_FLAGS 0x00006000u
#define CLIENT_SPAWN_ORIGIN_TELEPORT_BIT 0x00000008u
#define CLIENT_SPAWN_STANCE_FLAG 0x00000800u
#define CLIENT_SPAWN_ENTITY_FLAGS 0x00002000u
#define CLIENT_SPAWN_VIEWHEIGHT_MODE 8
#define CLIENT_SPAWN_LEVELTIME_BACKDATE_MS 100
#define CLIENT_SECONDS_TO_MS 1000
#define CLIENT_DISCONNECT_TAIL_CLEAR_SIZE      (offsetof(gclient_t, spectatorActivityState) - offsetof(gclient_t, clientNum))
#define SERVER_COMMAND_RELIABLE 1
#define DISCONNECT_REASON "disconnect"
#define DISCONNECT_MENU_RESPONSE_VALUE "-1"
#define DISCONNECT_COMPLAINT_CANCEL "m -2"
#define PLAYER_SIZE_HALF_WIDTH 0.5f
#define LEAN_SIDE_SCALE 16.0f
#define LEAN_FORWARD_SCALE 20.0f

typedef char client_session_copy_size_check[
    (CLIENT_SESSION_COPY_SIZE == 276) ? 1 : -1];
typedef char client_disconnect_tail_clear_size_check[
    (CLIENT_DISCONNECT_TAIL_CLEAR_SIZE == 92) ? 1 : -1];

/* Literals: retail ClientSpawn stores them as immediates and keeps no
 * file-static float objects. */
#define CLIENT_WALK_SPEED_SCALE 0.4f
#define CLIENT_RUN_SPEED_SCALE 1.0f
#define CLIENT_SPRINT_SPEED_SCALE 1.6f
#define CLIENT_PRONE_SPEED_SCALE 0.15f
#define CLIENT_CROUCH_SPEED_SCALE 0.65f
#define CLIENT_STRAFE_SPEED_SCALE 0.8f
#define CLIENT_BACK_SPEED_SCALE 0.7f


void G_InitGentity(gentity_t *ent);
void G_FreeEntity(gentity_t *ent);
void G_ClientStopUsingTurret(gentity_t *ent);
void G_EntUnlink(gentity_t *ent);
void G_SetClientContents(gentity_t *ent);
void G_SetOrigin(gentity_t *ent, const float *origin);
void ClientUserinfoChanged(int clientNum);
void ClientEndFrame(gentity_t *ent);
void ClientThink_real(gentity_t *ent, usercmd_t *command);
void SetClientViewAngle(gentity_t *ent, const float *angle);
void trap_GetUserinfo(int clientNum, char *buffer, int bufferSize);
void trap_GetUsercmd(int clientNum, usercmd_t *command);
void trap_UnlinkEntity(gentity_t *ent);
void trap_Cvar_Set(const char *name, const char *value);
void Scr_PlayerConnect(gentity_t *ent);
void Scr_PlayerDisconnect(gentity_t *ent);
void Scr_AddString(const char *value);
void Scr_Notify(gentity_t *ent, uint16_t event, int paramCount);
void CalculateRanks(void);
void StopFollowing(gentity_t *ent);
void HudElem_ClientDisconnect(const gentity_t *ent);
void trap_SendServerCommand(int clientNum, int reliable,
                                   const char *command);
void player_die(gentity_t *self, gentity_t *inflictor, gentity_t *attacker,
                       int damage, int meansOfDeath, int weapon,
                       const float *dir, int hitLocation);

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

/* ---- data of this retail unit (former game_globals.c) ---- */
vec3_t playerMins = { -15.0f, -15.0f, 0.0f };
vec3_t playerMaxs = { 15.0f, 15.0f, 72.0f };



void SetClientOrigin(gentity_t *ent, const float *origin)
{
    ent->client->ps.psOrigin[0] = origin[0];
    ent->client->ps.psOrigin[1] = origin[1];
    ent->client->ps.psOrigin[2] = origin[2];
    ent->client->ps.psOrigin[2] += CLIENT_ORIGIN_Z_SNAP_OFFSET;
    ent->client->ps.entityStateFlags ^= CLIENT_ORIGIN_TELEPORT_BIT;

    BG_PlayerStateToEntityState(&ent->client->ps, &ent->s, qtrue);

    /* 0x442bc..0x442f5 reloads ent->client after the export call. */
    ent->currentOrigin[0] = ent->client->ps.psOrigin[0];
    ent->currentOrigin[1] = ent->client->ps.psOrigin[1];
    ent->currentOrigin[2] = ent->client->ps.psOrigin[2];
}

void SetClientViewAngle(gentity_t *ent, const float *angle)
{
    vec3_t angles;
    float delta;
    int axis;

    angles[0] = angle[0];
    angles[1] = angle[1];
    angles[2] = angle[2];

    if ((ent->client->ps.playerStateFlags & PMF_PRONE) != 0 &&
        (ent->client->ps.entityStateFlags & EF_RESTRICTED_MASK) == 0) {
        delta = AngleDelta(ent->client->ps.proneDirection, angles[1]);
        delta = AngleNormalize180(delta);
        if (delta > CLIENT_PRONE_YAW_LIMIT || delta < -CLIENT_PRONE_YAW_LIMIT) {
            if (delta > CLIENT_PRONE_YAW_LIMIT) {
                delta -= CLIENT_PRONE_YAW_LIMIT;
            } else {
                delta += CLIENT_PRONE_YAW_LIMIT;
            }
            ent->client->ps.deltaAngles[1] += (int)(delta * CLIENT_ANGLE_SHORT_SCALE) & CLIENT_ANGLE_SHORT_MASK;
            if (delta > 0.0f) {
                angles[1] = AngleNormalize360(ent->client->ps.proneDirection - CLIENT_PRONE_YAW_LIMIT);
            } else {
                angles[1] = AngleNormalize360(ent->client->ps.proneDirection + CLIENT_PRONE_YAW_LIMIT);
            }
        }

        delta = AngleDelta(ent->client->ps.proneTorsoPitch, angles[0]);
        delta = AngleNormalize180(delta);
        if (delta > CLIENT_PRONE_PITCH_UP_LIMIT || delta < CLIENT_PRONE_PITCH_DOWN_LIMIT) {
            if (delta > CLIENT_PRONE_PITCH_UP_LIMIT) {
                delta -= CLIENT_PRONE_PITCH_UP_LIMIT;
            } else {
                delta += CLIENT_PRONE_PITCH_DOWN_ADJUST;
            }
            ent->client->ps.deltaAngles[0] += (int)(delta * CLIENT_ANGLE_SHORT_SCALE) & CLIENT_ANGLE_SHORT_MASK;
            if (delta > 0.0f) {
                angles[0] = AngleNormalize180(ent->client->ps.proneTorsoPitch - CLIENT_PRONE_PITCH_UP_LIMIT);
            } else {
                angles[0] = AngleNormalize180(ent->client->ps.proneTorsoPitch + CLIENT_PRONE_PITCH_DOWN_ADJUST);
            }
        }
    }

    for (axis = 0; axis < 3; axis++) {
        ent->client->ps.deltaAngles[axis] = ((int)(angles[axis] * CLIENT_ANGLE_SHORT_SCALE) & CLIENT_ANGLE_SHORT_MASK) - ent->client->command.angles[axis];
    }

    ent->currentAngles[0] = angles[0];
    ent->currentAngles[1] = angles[1];
    ent->currentAngles[2] = angles[2];
    ent->client->ps.viewAngles[0] = ent->currentAngles[0];
    ent->client->ps.viewAngles[1] = ent->currentAngles[1];
    ent->client->ps.viewAngles[2] = ent->currentAngles[2];
}

void ClientCleanName(const char *source, char *dest, int destSize)
{
    char *start;
    int written;
    int visibleChars;
    int consecutiveSpaces;
    char ch;

    destSize--;
    *dest = '\0';
    written = 0;
    visibleChars = 0;
    start = dest;
    consecutiveSpaces = 0;

    for (ch = *source++; ch != '\0'; ch = *source++) {
        if (*start == '\0' && ch == ' ') {
            continue;
        }

        if (ch == '^') {
            if (*source == '\0') {
                break;
            }

            ch = ColorIndex(*source);
            if (ch == 0) {
                source++;
                continue;
            }

            if (written > destSize - 2) {
                break;
            }

            *dest++ = '^';
            *dest++ = *source++;
            written += 2;
            continue;
        }

        if (ch == ' ') {
            consecutiveSpaces++;
            if (consecutiveSpaces > 3) {
                continue;
            }
        } else {
            consecutiveSpaces = 0;
        }

        if (written > destSize - 1) {
            break;
        }

        *dest++ = ch;
        visibleChars++;
        written++;
    }

    *dest = '\0';

    if (*start == '\0' || visibleChars == 0) {
        /* The fallback copy uses the capacity after its initial decrement. */
        Q_strncpyz(start, CLIENT_NAME_DEFAULT, destSize);
    }
}

void ClientUserinfoChanged(int clientNum)
{
    gentity_t *ent = &g_entities[clientNum];
    gclient_t *client = ent->client;
    clientInfo_t *clientInfo;
    const char *value;
    char userinfo[CLIENT_USERINFO_BUFFER_SIZE];
    char oldName[CLIENT_USERINFO_BUFFER_SIZE];

    trap_GetUserinfo(clientNum, userinfo, sizeof(userinfo));
    if (Info_Validate(userinfo) == 0) {
        strcpy(userinfo, CLIENT_BADINFO);
    }

    client->complaintDisabled = trap_IsLocalClient(clientNum);

    value = Info_ValueForKey(userinfo, "cg_predictItems");
    client->predictItems = atoi(value) != 0;

    if (client->connectedState == CON_CONNECTED &&
        level.clientNameMode != SCRIPT_CLIENT_NAME_MODE_AUTO) {
        value = Info_ValueForKey(userinfo, "name");
        ClientCleanName(value, client->cleanName, CLIENT_NAME_SIZE);
    } else {
        Q_strncpyz(oldName, client->userInfoName, sizeof(oldName));
        value = Info_ValueForKey(userinfo, "name");
        ClientCleanName(value, client->userInfoName, CLIENT_NAME_SIZE);
        Q_strncpyz(client->cleanName, client->userInfoName,
                   CLIENT_NAME_SIZE);
    }

    value = Info_ValueForKey(userinfo, "handicap");
    client->handicap = atoi(value);
    if (client->handicap < 1 || client->handicap > 100) {
        client->handicap = 100;
    }

    clientInfo = &bgs.clientinfo[clientNum];
    clientInfo->clientNum = clientNum;
    Q_strncpyz(clientInfo->name, client->userInfoName,
               CLIENT_NAME_SIZE);

    if (clientInfo->team != client->sessionTeam) {
        if ((client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
            VEH_UnlinkPlayer(ent, 0);
        }
    }

    clientInfo->team = client->sessionTeam;
}

char *ClientConnect(int clientNum, uint16_t persistentValue)
{
    gentity_t *ent = &g_entities[clientNum];
    gclient_t *client = &level.clients[clientNum];
    clientInfo_t *clientInfo;
    XAnimTree *preservedAnimTree;
    char userinfo[USERINFO_BUFFER_SIZE];

    memset(client, 0, sizeof(*client));
    clientInfo = &bgs.clientinfo[clientNum];
    preservedAnimTree = clientInfo->animTree;
    memset(clientInfo, 0, sizeof(*clientInfo));
    clientInfo->animTree = preservedAnimTree;
    clientInfo->infoValid = 1;
    clientInfo->moduleState.pmType = PM_TYPE_LINKED;

    client->connectedState = CON_CONNECTING;
    client->pers = persistentValue;
    client->sessionTeam = TEAM_SPECTATOR;
    client->sessionState = SESS_STATE_SPECTATOR;
    client->archiveClient = CLIENT_ARCHIVE_NONE;
    client->followClient = CLIENT_ARCHIVE_NONE;
    client->sessionSquad = SESS_SQUAD_NONE;

    G_InitGentity(ent);
    ent->touch = 0;
    ent->pain = 0;
    ent->client = client;
    client->clientNum = clientNum;
    client->ps.psClientNum = clientNum;
    client->ps.entityStateFlags = PLAYERSTATE_CONNECT_FLAGS;
    ent->svFlags = SVF_CAPSULE;
    client->pendingComplaintClient = CLIENT_ARCHIVE_NONE;
    client->pendingComplaintTime = CLIENT_ARCHIVE_NONE;
    client->maxSpeed = g_speed.integer;

    ClientUserinfoChanged(clientNum);

    trap_GetUserinfo(clientNum, userinfo, sizeof(userinfo));
    trap_Cvar_Set("cg_atmos", CG_ATMOS_DEFAULT);

    if (client->complaintDisabled == 0) {
        const char *password = Info_ValueForKey(userinfo, "password");
        const char *requiredPassword = g_password.string;

        if (requiredPassword[0] != '\0' &&
            Q_stricmp(requiredPassword, PASSWORD_NONE) != 0 &&
            strcmp(requiredPassword, password) != 0) {
            G_FreeEntity(ent);
            return INVALID_PASSWORD_MESSAGE;
        }
    }

    Scr_PlayerConnect(ent);
    CalculateRanks();
    return 0;
}

void ClientBegin(int clientNum)
{
    level.clients[clientNum].connectedState =
        CON_CONNECTED;
    CalculateRanks();
    Scr_Notify(&g_entities[clientNum], scr_const_begin, 0);
}

/* Windows RVA 0x1de20: teardown, session preservation and spawn initialization.
 * Preserve the original spawn-count memory slot across the client reset. */
void ClientSpawn(gentity_t *ent, const float *origin, const float *angles)
{
    int clientNum = (int)(ent - g_entities);
    gclient_t *client = ent->client;
    uint8_t savedSession[CLIENT_SESSION_COPY_SIZE];
    uint32_t preservedPsFlags;
    volatile int32_t preservedSpawnCount;

    if ((client->ps.playerStateFlags & PSF_ACTIVE_PLAYER) != 0 &&
        (client->ps.entityStateFlags & CLIENT_SPAWN_TURRET_FLAGS) != 0) {
        G_ClientStopUsingTurret(
            &level.gentities[client->ps.viewLockedEntityNum]);
    }

    if ((client->ps.playerStateFlags & PSF_ACTIVE_PLAYER) != 0 &&
        (client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        VEH_UnlinkPlayer(ent, 0);
    }

    G_EntUnlink(ent);
    if (ent->linkedState != 0) {
        trap_UnlinkEntity(ent);
    }

    ent->s.groundEntityNum = ENTITYNUM_NONE;
    Scr_SetString(&ent->scriptClassname, scr_const_player);
    ent->clipmask = MASK_PLAYERSOLID;
    ent->svFlags |= 1u;
    ent->takeDamage = 0;
    G_SetClientContents(ent);
    ent->die = player_die;
    ent->clientSpawnResetByte = 0;
    ent->clientSpawnStateByte = 0;
    ent->flags = CLIENT_SPAWN_ENTITY_FLAGS;
    ent->mins[0] = playerMins[0];
    ent->mins[1] = playerMins[1];
    ent->mins[2] = playerMins[2];
    ent->maxs[0] = playerMaxs[0];
    ent->maxs[1] = playerMaxs[1];
    ent->maxs[2] = playerMaxs[2];

    preservedPsFlags = client->ps.entityStateFlags;
    memcpy(savedSession, &client->sessionState, sizeof(savedSession));
    preservedSpawnCount = client->ps.stats[STAT_SPAWN_COUNT];
    preservedPsFlags &= CLIENT_SPAWN_PRESERVED_PS_FLAGS;
    memset(client, 0, sizeof(*client));
    client->ps.stats[STAT_SPAWN_COUNT] = preservedSpawnCount + 1;
    client->ps.psClientNum = clientNum;
    memcpy(&client->sessionState, savedSession, sizeof(savedSession));
    client->clientNum = clientNum;
    client->ps.stats[STAT_MAX_HEALTH] = client->normalMaxHealth;
    client->ps.entityStateFlags = preservedPsFlags | CLIENT_SPAWN_ACTIVE_PS_FLAG;
    client->archiveClient = CLIENT_ARCHIVE_NONE;

    /* 0x45149..0x45162 recomputes this index from the client-array base,
     * rather than reusing the entity-array index captured at entry. */
    trap_GetUsercmd((int)(client - level.clients), &client->command);
    client->ps.entityStateFlags ^= CLIENT_SPAWN_ORIGIN_TELEPORT_BIT;

    client->ps.playerMins[0] = ent->mins[0];
    client->ps.playerMins[1] = ent->mins[1];
    client->ps.playerMins[2] = ent->mins[2];
    client->ps.playerMaxs[0] = ent->maxs[0];
    client->ps.playerMaxs[1] = ent->maxs[1];
    client->ps.playerMaxs[2] = ent->maxs[2];
    /* The binary stores the raw cvar integers (mov at 0x451fa..0x45218);
     * only ps.viewHeightCurrent below goes through fild/fstp. */
    client->ps.proneViewHeight = bg_viewheight_prone.integer;
    client->ps.crouchViewHeight = bg_viewheight_crouched.integer;
    client->ps.standViewHeight = bg_viewheight_standing.integer;
    client->ps.deadViewHeight = CLIENT_SPAWN_VIEWHEIGHT_MODE;
    client->ps.viewHeightTarget = bg_viewheight_standing.integer;
    client->ps.viewHeightCurrent = (float)bg_viewheight_standing.integer;
    client->ps.viewHeightLerpTime = 0;
    client->ps.viewHeightLerpPosAdj = 0.0f;

    client->ps.walkSpeedScale = CLIENT_WALK_SPEED_SCALE;
    client->ps.runSpeedScale = CLIENT_RUN_SPEED_SCALE;
    client->ps.sprintSpeedScale = CLIENT_SPRINT_SPEED_SCALE;
    client->ps.proneSpeedScale = CLIENT_PRONE_SPEED_SCALE;
    client->ps.crouchSpeedScale = CLIENT_CROUCH_SPEED_SCALE;
    client->ps.strafeSpeedScale = CLIENT_STRAFE_SPEED_SCALE;
    client->ps.backSpeedScale = CLIENT_BACK_SPEED_SCALE;
    client->ps.leanSpeedScale = CLIENT_WALK_SPEED_SCALE;
    client->ps.friction = CLIENT_RUN_SPEED_SCALE;
    client->ps.fatigueScale = CLIENT_RUN_SPEED_SCALE;

    G_SetOrigin(ent, origin);
    client->ps.psOrigin[0] = origin[0];
    client->ps.psOrigin[1] = origin[1];
    client->ps.psOrigin[2] = origin[2];
    client->ps.playerStateFlags |= CLIENT_SPAWN_STANCE_FLAG;
    SetClientViewAngle(ent, angles);

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    client->inactivityTime = g_inactivity.integer * CLIENT_SECONDS_TO_MS + level.time;
    client->spectatorInactivityTime = g_inactivityspectator.integer * CLIENT_SECONDS_TO_MS + level.time;
    client->inactivityWarningSent = 0;
    client->spectatorInactivityWarning = 0;
    client->latchedButtons = 0;
    client->latchedWbuttons = 0;
    client->command.commandTime = level.time;
    client->ps.commandTime = level.time - CLIENT_SPAWN_LEVELTIME_BACKDATE_MS;

    ClientEndFrame(ent);
    ClientThink_real(ent, &client->command);
    BG_PlayerStateToEntityState(&client->ps, &ent->s, qtrue);
}

void ClientDisconnect(int clientNum)
{
    gclient_t *client = &level.clients[clientNum];
    gentity_t *ent = &g_entities[clientNum];

    Scr_AddString(DISCONNECT_REASON);
    Scr_AddString(DISCONNECT_MENU_RESPONSE_VALUE);
    Scr_Notify(ent, scr_const_menuresponse, 2);

    {
        int index = 0;
        for (; index < level.maxclients; index++) {
            if (level.clients[index].connectedState != 0 &&
                level.clients[index].sessionState == SESS_STATE_SPECTATOR &&
                level.clients[index].archiveClient == clientNum) {
                StopFollowing(&g_entities[index]);
            }
        }
    }

    {
        int index = 0;
        for (; index < level.maxclients; index++) {
            if (level.clients[index].connectedState != 0 &&
                level.clients[index].pendingComplaintClient == clientNum) {
                level.clients[index].pendingComplaintClient = CLIENT_ARCHIVE_NONE;
                level.clients[index].pendingComplaintTime = 0;
                trap_SendServerCommand(index, SERVER_COMMAND_RELIABLE,
                                       DISCONNECT_COMPLAINT_CANCEL);
                break;
            }
        }
    }

    if ((ent->client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        VEH_UnlinkPlayer(ent, 0);
    }

    HudElem_ClientDisconnect(ent);
    Scr_PlayerDisconnect(ent);
    G_FreeEntity(ent);
    client->connectedState = (clientConnectedState_t)0;
    memset(&client->clientNum, 0, CLIENT_DISCONNECT_TAIL_CLEAR_SIZE);
    CalculateRanks();
}

void G_SetPlayerSize(void)
{
    /* The binary computes width * -0.5f and width * 0.5f as two separate
     * products (0x456b6/0x456de), storing element [1] before [0] each time;
     * value-identical to negating one product, form kept for
     * instruction-stream parity. */
    playerMins[0] = playerMins[1] =
        g_bounds_width.value * -PLAYER_SIZE_HALF_WIDTH;
    playerMaxs[0] = playerMaxs[1] =
        g_bounds_width.value * PLAYER_SIZE_HALF_WIDTH;
    playerMaxs[2] = g_bounds_height_standing.value;
}

void G_AddLean(gentity_t *ent, float *origin)
{
    gclient_t *client = ent->client;

    AddLeanToPosition(origin,
                      client->ps.viewAngles[1],  /* leanYaw at +0xec */
                      client->ps.leanFraction,  /* lean fraction at +0x44 */
                      LEAN_SIDE_SCALE, LEAN_FORWARD_SCALE);
}

/* 0x45762 G_GetNonPVSFriendlyInfo */
int G_GetNonPVSFriendlyInfo(gentity_t *ent, const float *origin, int lastClient)
{
    int startClient;

    team_t team = ent->client->sessionTeam;

    if (team == TEAM_FREE ||
        team == TEAM_SPECTATOR) {
        return 0;
    }

    startClient =
        lastClient == CLIENTEND_NONPVS_NONE
            ? 0
            : lastClient + 1;

    {
        int scan = 0;
        for (; scan < CLIENTEND_NONPVS_SCAN_CLIENTS; scan++) {
        gclient_t *candidateClient;
        int entityNum;
        float delta[2];
        int packedDelta[2];
        float scale[2];
        int yawByte;

            int clientNum = (startClient + scan) % CLIENTEND_NONPVS_SCAN_CLIENTS;
            gentity_t *candidate = &g_entities[clientNum];
            if (candidate->linked == 0) {
                continue;
            }
            candidateClient = candidate->client;

            if (candidateClient == 0 ||
                candidateClient->sessionState != 0 ||
                candidateClient->sessionTeam != team || ent == candidate ||
                trap_InSnapshot(origin, candidate->s.number) != 0) {
                continue;
            }

            entityNum = candidate->s.number;

            /* Windows 0x1e51f..0x1e551 retains X, stores Y as float, and converts
             * each biased sum through the CRT integer conversion. */

            delta[0] = candidate->currentOrigin[0] - origin[0];
            delta[1] = candidate->currentOrigin[1] - origin[1];

            packedDelta[0] = (int)(delta[0] + 0.5f);
            packedDelta[1] = (int)(delta[1] + 0.5f);

            scale[0] = 1.0f;
            scale[1] = 1.0f;

            /* Windows retains scale[0]; scale[1] has a float store at 0x1e5ba. */
            if (packedDelta[0] > CLIENTEND_NONPVS_OFFSET_LIMIT_POS) {
                scale[0] = (float)CLIENTEND_NONPVS_OFFSET_LIMIT_POS / packedDelta[0];
            } else if (packedDelta[0] < CLIENTEND_NONPVS_OFFSET_LIMIT_NEG) {
                scale[0] = (float)CLIENTEND_NONPVS_OFFSET_LIMIT_NEG / packedDelta[0];
            }

            if (packedDelta[1] > CLIENTEND_NONPVS_OFFSET_LIMIT_POS) {
                scale[1] = (float)CLIENTEND_NONPVS_OFFSET_LIMIT_POS / packedDelta[1];
            } else if (packedDelta[1] < CLIENTEND_NONPVS_OFFSET_LIMIT_NEG) {
                scale[1] = (float)CLIENTEND_NONPVS_OFFSET_LIMIT_NEG / packedDelta[1];
            }

            if (scale[0] < 1.0f || scale[1] < 1.0f) {
                /* Windows 0x1e5e7/0x1e614 keeps each scaled integer live until
                 * the CRT conversion, without a float product store. */
                if (scale[0] < scale[1]) {
                    packedDelta[1] = (int)(packedDelta[1] * scale[0]);
                } else if (scale[1] < scale[0]) {
                    packedDelta[0] = (int)(packedDelta[0] * scale[1]);
                }
            }

            if (packedDelta[0] > CLIENTEND_NONPVS_OFFSET_LIMIT_POS) {
                packedDelta[0] = CLIENTEND_NONPVS_OFFSET_LIMIT_POS;
            } else if (packedDelta[0] < CLIENTEND_NONPVS_OFFSET_LIMIT_NEG) {
                packedDelta[0] = CLIENTEND_NONPVS_OFFSET_LIMIT_NEG;
            }
            if (packedDelta[1] > CLIENTEND_NONPVS_OFFSET_LIMIT_POS) {
                packedDelta[1] = CLIENTEND_NONPVS_OFFSET_LIMIT_POS;
            } else if (packedDelta[1] < CLIENTEND_NONPVS_OFFSET_LIMIT_NEG) {
                packedDelta[1] = CLIENTEND_NONPVS_OFFSET_LIMIT_NEG;
            }

            /* Windows 0x1e658..0x1e691 keeps the yaw product live until conversion. */
            yawByte = (int)(candidate->currentAngles[1] * CLIENTEND_NONPVS_YAW_SCALE);
            return (int)(
                ((uint32_t)yawByte << CLIENTEND_NONPVS_YAW_SHIFT) |
                (((uint32_t)((packedDelta[1] + 2) / 4 + CLIENTEND_NONPVS_OFFSET_CENTER) & CLIENTEND_NONPVS_OFFSET_MASK) << CLIENTEND_NONPVS_Y_SHIFT) |
                (((uint32_t)((packedDelta[0] + 2) / 4 + CLIENTEND_NONPVS_OFFSET_CENTER) & CLIENTEND_NONPVS_OFFSET_MASK) << CLIENTEND_NONPVS_X_SHIFT) |
                ((uint32_t)entityNum & CLIENTEND_NONPVS_ENTITY_MASK));
        }
    }

    return 0;
}
