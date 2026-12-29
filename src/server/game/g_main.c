/*
 * Retail game g_main translation unit (0x2002ab50..0x2002d4b0): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "recovered_game.h"
#include "g_public.h"
#include "game_globals.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "scr_vm.h"
#include "level_locals.h"
#include "entity_dispatch_private.h"
#include "qcommon/info.h"
#include "reference_crt.h"
#include "bg_state.h"
#include "math/q_math.h"

extern gitem_t bg_itemlist[];

/* ---- declarations of the former server_main.c ---- */
/*
 * Global syscall function pointer.
 * Set by dllEntry during module initialization.
 * Used by all trap_* functions to call into the engine.
 */
#define GAME_SYSCALL_UNINITIALIZED ((game_syscall_t)-1)


/* ------------------------------------------------------------------ */
/*  Forward declarations for vmMain targets not in headers             */
/* ------------------------------------------------------------------ */

#define ENTITY_TEAM_SLAVE_FLAG 0x00000004u
#define FUNC_TRAMCAR_TEAMMASTER_SPAWNFLAG 0x00000008u
#define CVAR_NOTIFY_UNRELIABLE 0
#define UI_CVAR_BUFFER_SIZE 256
#define GAMETYPE_DEFAULT "dm"
#define GAME_LOG_DISPLAY_NAME "CoD:United Offensive"
#define GAME_LOG_DISPLAY_DATE "Dec 21 2004"
/* rodata 0xa1100: "e \"GAME_SERVER\x15: %s \x14GAME_CHANGEDTO\x15 %s\"" -
 * the marker before GAME_CHANGEDTO is 0x14, not 0x15. */
#define CVAR_CHANGE_COMMAND "e \"GAME_SERVER\x15: %s \x14GAME_CHANGEDTO\x15 %s\""
#define INITIAL_WINNER_CONFIGSTRING_VALUE "0"
#define CG_ATMOS_DEFAULT "-1"

enum {
    SERVERINFO_BUFFER_SIZE = 1024,
    INITIAL_RESERVED_ENTITY_COUNT =
        PLAYER_CLONE_ENTITYNUM_BASE + PLAYER_CLONE_COUNT
};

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

/* ---- declarations of the former game_frame.c ---- */
#define FRAME_MAX_CLIENTS 64
#define GENTITY_FLAG_SKIP_XANIM_UPDATE 0x4000u
#define VOTE_EXECUTE_DELAY_MS 3000


/* ---- declarations of the former entity_dispatch.c ---- */
#define ENTITY_TIMEOUT_MS 300
#define ENTITY_FIRST_DYNAMIC_INDEX      (PLAYER_CLONE_ENTITYNUM_BASE + PLAYER_CLONE_COUNT)
#define DROPPED_WEAPON_SLOT_COUNT 32
#define FUNC_ROTATING_UNLINKED_FLAG 0x04u
#define TRIGGER_RANDOM_RANGE 32768.0f
#define TRIGGER_DURATION_SCALE 1000.0f
#define MOVER_LIGHT_COMPONENT_MAX 255


/* ------------------------------------------------------------------ */
/*  0x616c5  G_RunMover                                               */
/* ------------------------------------------------------------------ */

/*
 * Per-frame update for mover entities (types 5 and 8).
 *
 * Movers are doors, platforms, rotators, and other brush-model entities.
 * If the mover has a link record, it applies the link transform.
 * Otherwise, if it has trajectory data, it calls G_MoverTeam to simulate
 * the movement. Always falls through to G_RunThink at the end.
 *
 * The entity-flag bit 2 path uses the engine link-state field and classname
 * const-string IDs to keep start-unlinked func_tramcar and func_rotating
 * movers out of the world.
 */
void G_MoverTeam(gentity_t *ent);

/* ------------------------------------------------------------------ */
/*  0x612f9  G_MoverTeam                                              */
/* ------------------------------------------------------------------ */

/*
 * Trajectory-based movement for mover entities (doors, platforms, etc).
 *
 * Evaluates position and angle trajectories, performs collision detection,
 * and updates entity positions. Handles linked entities and calls think
 * functions when trajectory times expire.
 *
 * RECOVERED(UO-GAME-UNK-0154): Entity offsets used:
 * - +0x00c: position trajectory
 * - +0x010: position trajectory time
 * - +0x030: angle trajectory
 * - +0x034: angle trajectory time
 * - +0x13c-+0x144: currentOrigin
 * - +0x148-+0x150: currentAngles
 * - +0x018-+0x020: s.pos.trBase (position base)
 * - +0x270: next linked entity
 * - +0x214: think function pointer
 * - +0x218: callback function pointer
 *
 * RECOVERED(UO-GAME-UNK-0155): G_MoverPush handles one mover push step,
 * including swept bounds collection, candidate filtering, and the special
 * crush-damage path for trajectory mode 4 movers.
 */
int G_SpawnVector(const char *key, const char *defaultValue, float *out);
void SetMoverState(gentity_t *ent, int moverState, int time);
void Reached_BinaryMover(gentity_t *ent);
void ReturnToPos1(gentity_t *ent);
void ReturnToPos1Rotate(gentity_t *ent);
void InitMover(gentity_t *ent);
void Use_BinaryMover(gentity_t *ent, gentity_t *other,
                            gentity_t *activator);
void Use_Func_Rotate(gentity_t *ent, gentity_t *other,
                     gentity_t *activator);
void Blocked_Door(gentity_t *ent, gentity_t *blocker);
void Blocked_DoorRotate(gentity_t *ent, gentity_t *blocker);
void G_Damage(gentity_t *target, gentity_t *inflictor, gentity_t *attacker,
                     const float *dir, const float *point, int damage, int flags,
                     int mod, int hitLocation);
gentity_t *G_Spawn(void);
void MatchTeam(gentity_t *ent, int moverState, int time);

#define MOVER_PUSH_MAX_ENTITIES 1024
#define MOVER_PUSH_QUERY_MASK MASK_MOVER_PUSH
#define MOVER_CRUSH_DAMAGE 99999
#define MOVER_ROTATE_GROUND_ONLY_FLAG 0x04000000u
#define MOVER_TRACE_DEFAULT_CONTENTS MASK_GRENADE_TRACE
#define MOVER_PUSH_STEP 4.0f
#define MOVER_ANGLE_SHORT_SCALE 182.04445f /* original float32 0x43360b61 */
#define BINARY_MOVER_SVFLAGS 0x80u
#define BINARY_MOVER_TEAM_SLAVE_FLAG 0x04u
#define BINARY_MOVER_TOGGLE_FLAG 0x80u
#define BINARY_MOVER_QUIET_FLAG 0x100u
#define BINARY_MOVER_SKIP_LINK_FLAG 0x01u
#define BINARY_MOVER_SPAWNFLAG_NO_REACHED 0x40u
#define BINARY_MOVER_START_DELAY_MS 50
#define BINARY_MOVER_SOUND_STARTUP_MS 4000
#define BINARY_MOVER_NO_AUTORETURN_WAIT -1000.0f
#define BINARY_MOVER_LINK_WAIT_SENTINEL -1.0f
#define BINARY_MOVER_LINK_ITEM_COUNT 1
#define DOOR_SPAWNFLAG_CRUSHER 0x04u
#define DOOR_BLOCKED_TEMP_EVENT 205
#define DOOR_ROTATE_FALLBACK_DAMAGE 99999
#define DOOR_TRIGGER_EXPAND_DISTANCE 120.0f
#define AUTO_DOOR_SPAWNFLAG_INIT_OPEN 0x01u
#define KEYED_MOVER_SPAWNFLAG_TRIGGER 0x08u
#define KEYED_MOVER_COMMAND_BLOCKED_FLAG 0x04u
#define KEYED_MOVER_FINISH_DELAY_MS 100
#define BINARY_MOVER_DEFAULT_SPEED 100.0f
#define DOOR_DEFAULT_SPEED 400.0f
#define DOOR_DEFAULT_WAIT_SECONDS 2.0f
#define DOOR_WAIT_SCALE 1000.0f
#define DOOR_DEFAULT_LIP 8.0f
#define DOOR_SPAWNFLAG_START_OPEN 0x01u
#define DOOR_SPAWNFLAG_TOGGLE 0x02u
#define DOOR_MOVER_HINT_FLAG 0x80u
#define DOOR_MOVER_STICKY_FLAG 0x100u
#define DOOR_HEALTH_DEFAULT "0"
#define DOOR_LOCKED_DEFAULT ""
#define DOOR_DMG_DEFAULT "2"
#define STATIC_PAIN_DAMAGE_POINT_FLAG 0x04u
#define STATIC_SPAWNFLAG_START_UNLINKED 0x01u
#define STATIC_SPAWNFLAG_PAIN_TIMER 0x02u
#define STATIC_DEFAULT_HEALTH 9999
#define STATIC_DEFAULT_ITEM_COUNT 4
#define STATIC_DEFAULT_PAIN_DELAY_MS 1000.0f
#define STATIC_PAIN_RANDOM_MS 1000
#define STATIC_PAIN_BASE_DELAY_MS 500.0f
#define STATIC_HEALTH_DEFAULT "0"
#define FUNC_ROTATING_SPAWNFLAG_START_ON 0x01u
#define FUNC_ROTATING_SPAWNFLAG_START_UNLINKED 0x02u
#define FUNC_ROTATING_SPAWNFLAG_Z_AXIS 0x04u
#define FUNC_ROTATING_SPAWNFLAG_X_AXIS 0x08u
#define FUNC_ROTATING_DEFAULT_SPEED 100.0f
#define FUNC_ROTATING_DEFAULT_DAMAGE 2
#define FUNC_BOBBING_SPAWNFLAG_X_AXIS 0x01u
#define FUNC_BOBBING_SPAWNFLAG_Y_AXIS 0x02u
#define FUNC_BOBBING_DEFAULT_SPEED "4"
#define FUNC_BOBBING_DEFAULT_HEIGHT "32"
#define FUNC_BOBBING_DEFAULT_DAMAGE "2"
#define FUNC_BOBBING_DEFAULT_PHASE "0"
#define FUNC_PENDULUM_DEFAULT_SPEED "30"
#define FUNC_PENDULUM_DEFAULT_DAMAGE "2"
#define FUNC_PENDULUM_DEFAULT_PHASE "0"
#define FUNC_PENDULUM_MIN_LENGTH 8.0f
#define FUNC_PENDULUM_GRAVITY_SCALE 3.0f
#define FUNC_PENDULUM_FREQ_SCALE 0.15915494f /* Windows binary32 0x3e22f983 */
#define FUNC_DOOR_ROTATING_SPAWNFLAG_START_OPEN 0x01u
#define FUNC_DOOR_ROTATING_SPAWNFLAG_TOGGLE 0x02u
#define FUNC_DOOR_ROTATING_SPAWNFLAG_Z_AXIS 0x04u
#define FUNC_DOOR_ROTATING_SPAWNFLAG_X_AXIS 0x08u
#define FUNC_DOOR_ROTATING_SPAWNFLAG_REVERSE 0x10u
#define FUNC_DOOR_ROTATING_SPAWNFLAG_SKIP_BLOCK_CHECK 0x20u
#define FUNC_DOOR_ROTATING_SPAWNFLAG_AXIS_MASK 0x0cu
#define FUNC_DOOR_ROTATING_SPAWNFLAG_NO_REACHED 0x40u
#define FUNC_DOOR_ROTATING_DEFAULT_SPEED 1000.0f
#define FUNC_DOOR_ROTATING_DEFAULT_YAW 90.0f
#define FUNC_DOOR_ROTATING_DEFAULT_WAIT 2.0f
#define FUNC_DOOR_ROTATING_WAIT_SCALE 1000.0f
#define FUNC_DOOR_ROTATING_LOCKED_DEFAULT ""
#define FUNC_DOOR_ROTATING_HEALTH_DEFAULT "0"
#define FUNC_DOOR_ROTATING_AXIS_ERROR      "Too many axis marked in func_door_rotating entity.  Only choose one axis of rotation. (defaulting to standard door rotation)"
#define TRIGGER_USE_HINTSTRING_INHERIT 255
#define TRIGGER_USE_HINTSTRING_LIMIT CS_HINTSTRINGS_COUNT
#define TRIGGER_USE_HINTSTRING_LIMIT_ERROR      COM_ERROR_MARKER "Too many different hintstring key values on trigger_use entities. Max allowed is %i"
#define TRIGGER_USE_HINT_TABLE_LIMIT 12u
#define TRIGGER_USE_ACTIVATE_CONTENTS 0x00200000u
#define TRIGGER_USE_SPAWNFLAG_TOGGLE 0x01u
#define KILLBOX_MAX_ENTITIES 1024
#define KILLBOX_DAMAGE 100000
#define TRIGGER_SVFLAGS 0x00000001u
#define TRIGGER_ENTITY_STATE_FLAG 0x00000002u
#define TRIGGER_FREE_DELAY_MS 100
#define TRIGGER_SPAWNFLAG_NO_PLAYER 0x08u
#define TRIGGER_SPAWNFLAG_SENTIENT_1 0x01u
#define TRIGGER_SPAWNFLAG_SENTIENT_2 0x02u
#define TRIGGER_SPAWNFLAG_SENTIENT_3 0x04u
#define TRIGGER_SPAWNFLAG_VEHICLE 0x10u
#define CONTENTS_TRIGGER_SENTIENT_1 0x00040000u
#define CONTENTS_TRIGGER_SENTIENT_2 0x00080000u
#define CONTENTS_TRIGGER_SENTIENT_3 0x00100000u
#define TRIGGER_DEFAULT_WAIT "0.5"
#define TRIGGER_DEFAULT_RANDOM "0"


#if UINTPTR_MAX == 0xffffffffu
GAME_STATIC_ASSERT(mover_push_record_size, sizeof(mover_push_record_t) == 0x20);
GAME_STATIC_ASSERT(mover_push_record_angles_offset,
                 offsetof(mover_push_record_t, angles) == 0x10);
GAME_STATIC_ASSERT(mover_push_record_yaw_offset,
                 offsetof(mover_push_record_t, yawDelta) == 0x1c);
#endif


/* Functions used before their definition in retail order. */
void G_ShutdownGame(int restart);
void G_RunFrame(int levelTimeIn);
void G_UpdateCvars(void);
void G_InitGame(int levelTimeIn, int randomSeed, int restart, int cvarRestartGate);
void G_LogPrintf(const char *format, ...);


/* ---- data of this retail unit (former game_globals.c) ---- */
/* Tentative definitions (COMMON), as retail: its .bss interleaves these with
 * the cvar commons in the linker's common order (g_entities between
 * g_filterBan and g_voiceChatsAllowed, level after g_complaintlimit).
 * COMMON is grouped by defining unit in reverse link order, hash-ordered
 * within a unit: the bg cvars, pm, pml, bg and bgs
 * live in their retail units' groups (bg_weapon_files.c,
 * bg_pmove_globals.c, bg_player_state.c, animation.c). */
level_locals_t level;
gentity_t g_entities[MAX_GENTITIES];
gclient_t g_clients[MAX_CLIENTS];
vmCvar_t g_cheats;
vmCvar_t g_night;
vmCvar_t g_obituary;
vmCvar_t g_gametype;
vmCvar_t g_maxclients;
vmCvar_t g_synchronousClients;
vmCvar_t g_intermissionDelay;
vmCvar_t g_log;
vmCvar_t g_logSync;
vmCvar_t g_password;
vmCvar_t g_banIPs;
vmCvar_t g_filterBan;
vmCvar_t g_dedicated;
vmCvar_t g_speed;
vmCvar_t g_gravity;
vmCvar_t g_knockback;
vmCvar_t g_weaponRespawn;
vmCvar_t g_weaponAmmoPools;
vmCvar_t g_maxDroppedWeapons;
vmCvar_t g_inactivity;
vmCvar_t g_inactivityspectator;
vmCvar_t g_debugMove;
vmCvar_t g_debugProneCheck;
vmCvar_t g_debugProneCheckDepthCheck;
vmCvar_t g_debugDamage;
vmCvar_t g_debugAlloc;
vmCvar_t g_debugBullets;
vmCvar_t g_motd;
vmCvar_t g_tracerChance;
vmCvar_t g_tracerChanceLMG;
vmCvar_t g_vehicleDrawPath;
vmCvar_t g_vehicleDebug;
vmCvar_t g_vehicleTexScrollScale;
vmCvar_t g_vehicleForceBulletDamage;
vmCvar_t g_vehicleForceGrenadeDamage;
vmCvar_t g_vehicleEnableCollisionDamage;
vmCvar_t g_vehicleTrafficStressTest;
vmCvar_t g_vehicleHorns;
vmCvar_t g_vehicleBurnTime;
vmCvar_t g_allowVote;
vmCvar_t g_allowVoteMapRestart;
vmCvar_t g_allowVoteMapRotate;
vmCvar_t g_allowVoteTypeMap;
vmCvar_t g_allowVoteMap;
vmCvar_t g_allowVoteGameType;
vmCvar_t g_allowVoteKick;
vmCvar_t g_allowVoteClientKick;
vmCvar_t g_allowVoteTempBanUser;
vmCvar_t g_allowVoteTempBanClient;
vmCvar_t g_allowVoteDrawFriend;
vmCvar_t g_allowVoteKillCam;
vmCvar_t g_allowVoteFriendlyFire;
vmCvar_t g_listEntity;
vmCvar_t ui_allowVote;
vmCvar_t ui_allowVoteMapRestart;
vmCvar_t ui_allowVoteMapRotate;
vmCvar_t ui_allowVoteTypeMap;
vmCvar_t ui_allowVoteMap;
vmCvar_t ui_allowVoteGameType;
vmCvar_t ui_allowVoteKick;
vmCvar_t ui_allowVoteClientKick;
vmCvar_t ui_allowVoteTempBanUser;
vmCvar_t ui_allowVoteTempBanClient;
vmCvar_t ui_allowVoteDrawFriend;
vmCvar_t ui_allowVoteKillCam;
vmCvar_t ui_allowVoteFriendlyFire;
vmCvar_t scr_drawfriend;
vmCvar_t scr_friendlyfire;
vmCvar_t scr_killcam;
vmCvar_t ui_drawfriend;
vmCvar_t ui_friendlyfire;
vmCvar_t ui_killcam;
vmCvar_t g_complaintlimit;
vmCvar_t g_voiceChatsAllowed;
vmCvar_t g_deadChat;
vmCvar_t g_developer;
vmCvar_t g_ScoresBanner_Allies;
vmCvar_t g_ScoresBanner_Axis;
vmCvar_t g_ScoresBanner_None;
vmCvar_t g_ScoresBanner_Spectators;
vmCvar_t g_TeamName_Allies;
vmCvar_t g_TeamName_Axis;
vmCvar_t g_TeamColor_Allies;
vmCvar_t g_TeamColor_Axis;
vmCvar_t g_smoothClients;
vmCvar_t pmove_fixed;
vmCvar_t pmove_msec;
vmCvar_t g_scriptMainMenu;
vmCvar_t g_bounds_width;
vmCvar_t g_bounds_height_standing;
vmCvar_t g_NoScriptSpam;
vmCvar_t g_debugShowHit;
vmCvar_t g_debugLocDamage;
vmCvar_t bg_debugAnim;
vmCvar_t bg_swingSpeed;
vmCvar_t g_useGear;
vmCvar_t g_languagewarnings;
vmCvar_t g_languagewarningsaserrors;
vmCvar_t g_dumpAnims;
vmCvar_t g_autoscreenshot;
vmCvar_t g_autodemo;
vmCvar_t g_timeoutsAllowed;
vmCvar_t g_timeoutBank;
vmCvar_t g_timeoutLength;
vmCvar_t g_timeoutRecovery;
vmCvar_t ui_timeoutsAllowed;
vmCvar_t ui_timeoutBank;
vmCvar_t ui_timeoutLength;
vmCvar_t ui_timeoutRecovery;
/* Exported by the retail module as zero-initialized storage. No maintained
 * game path currently consumes it; the symbol and initializer are retained
 * while W7 resolves the surrounding hidden-entity state. */
int g_numHidden;
game_cvar_table_t gameCvarTable[] = {
    { &g_cheats, "sv_cheats", "", 0, 0, 0 },
    { NULL, "gamename", "CoD:United Offensive", 68, 0, 0 },
    { NULL, "gamedate", "Dec 21 2004", 64, 0, 0 },
    { NULL, "sv_mapname", "", 68, 0, 0 },
    { &g_night, "sv_night", "0", 72, 0, 0 },
    { &g_obituary, "sv_obituary", "1", 8, 0, 0 },
    { &g_gametype, "g_gametype", "dm", 36, 0, 0 },
    { &g_maxclients, "sv_maxclients", "20", 37, 0, 0 },
    { &g_synchronousClients, "g_synchronousClients", "0", 8, 0, 0 },
    { &g_intermissionDelay, "g_intermissionDelay", "1000", 0, 0, 0 },
    { &g_log, "g_log", "games_mp.log", 1, 0, 0 },
    { &g_logSync, "g_logSync", "0", 1, 0, 0 },
    { &g_password, "g_password", "", 0, 0, 0 },
    { &g_banIPs, "g_banIPs", "", 1, 0, 0 },
    { &g_dedicated, "dedicated", "0", 0, 0, 0 },
    { &g_speed, "g_speed", "190", 0, 0, 1 },
    { &g_gravity, "g_gravity", "800", 0, 0, 1 },
    { &g_knockback, "g_knockback", "1000", 0, 0, 1 },
    { &g_weaponRespawn, "g_weaponrespawn", "5", 0, 0, 1 },
    { &g_weaponAmmoPools, "g_weaponAmmoPools", "0", 0, 0, 1 },
    { &g_maxDroppedWeapons, "g_maxDroppedWeapons", "16", 0, 0, 0 },
    { &g_inactivity, "g_inactivity", "0", 0, 0, 1 },
    { &g_inactivityspectator, "g_inactivityspectator", "0", 0, 0, 1 },
    { &g_debugMove, "g_debugMove", "0", 0, 0, 0 },
    { &g_debugProneCheck, "g_debugProneCheck", "0", 0, 0, 0 },
    { &g_debugProneCheckDepthCheck, "g_debugProneCheckDepthCheck", "1", 0, 0, 0 },
    { &g_debugDamage, "g_debugDamage", "0", 512, 0, 0 },
    { &g_debugAlloc, "g_debugAlloc", "0", 0, 0, 0 },
    { &g_debugBullets, "g_debugBullets", "0", 512, 0, 0 },
    { &g_motd, "g_motd", "", 0, 0, 0 },
    { &g_tracerChance, "g_tracerchance", "0.4", 1, 0, 0 },
    { &g_tracerChanceLMG, "g_tracerchancelmg", "0.7", 512, 0, 0 },
    { &g_vehicleDrawPath, "g_vehicleDrawPath", "0", 512, 0, 0 },
    { &g_vehicleDebug, "g_vehicleDebug", "0", 512, 0, 0 },
    { &g_vehicleTexScrollScale, "g_vehicleTexScrollScale", "0", 512, 0, 0 },
    { &g_vehicleForceBulletDamage, "g_vehicleForceBulletDamage", "0", 0, 0, 0 },
    { &g_vehicleForceGrenadeDamage, "g_vehicleForceGrenadeDamage", "0", 0, 0, 0 },
    { &g_vehicleEnableCollisionDamage, "g_vehicleEnableCollisionDamage", "0", 0, 0, 0 },
    { &g_vehicleTrafficStressTest, "g_vehicleTrafficStressTest", "0", 512, 0, 0 },
    { &g_vehicleHorns, "g_vehicleHorns", "1", 1, 0, 0 },
    { &g_vehicleBurnTime, "g_vehicleBurnTime", "10", 32, 0, 0 },
    { &g_allowVote, "g_allowVote", "1", 0, 0, 0 },
    { &g_allowVoteMapRestart, "g_allowVoteMapRestart", "1", 0, 0, 0 },
    { &g_allowVoteMapRotate, "g_allowVoteMapRotate", "1", 0, 0, 0 },
    { &g_allowVoteTypeMap, "g_allowVoteTypeMap", "1", 0, 0, 0 },
    { &g_allowVoteMap, "g_allowVoteMap", "1", 0, 0, 0 },
    { &g_allowVoteGameType, "g_allowVoteGameType", "1", 0, 0, 0 },
    { &g_allowVoteKick, "g_allowVoteKick", "0", 0, 0, 0 },
    { &g_allowVoteClientKick, "g_allowVoteClientKick", "0", 0, 0, 0 },
    { &g_allowVoteTempBanUser, "g_allowVoteTempBanUser", "0", 0, 0, 0 },
    { &g_allowVoteTempBanClient, "g_allowVoteTempBanClient", "0", 0, 0, 0 },
    { &g_allowVoteDrawFriend, "g_allowVoteDrawFriend", "0", 33, 0, 0 },
    { &g_allowVoteKillCam, "g_allowVoteKillCam", "0", 33, 0, 0 },
    { &g_allowVoteFriendlyFire, "g_allowVoteFriendlyFire", "0", 33, 0, 0 },
    { &g_listEntity, "g_listEntity", "0", 0, 0, 0 },
    { &ui_allowVote, "ui_allowVote", "1", 8, 0, 0 },
    { &ui_allowVoteMapRestart, "ui_allowVoteMapRestart", "1", 8, 0, 0 },
    { &ui_allowVoteMapRotate, "ui_allowVoteMapRotate", "1", 8, 0, 0 },
    { &ui_allowVoteTypeMap, "ui_allowVoteTypeMap", "1", 8, 0, 0 },
    { &ui_allowVoteMap, "ui_allowVoteMap", "1", 8, 0, 0 },
    { &ui_allowVoteGameType, "ui_allowVoteGameType", "1", 8, 0, 0 },
    { &ui_allowVoteKick, "ui_allowVoteKick", "0", 8, 0, 0 },
    { &ui_allowVoteClientKick, "ui_allowVoteClientKick", "0", 8, 0, 0 },
    { &ui_allowVoteTempBanUser, "ui_allowVoteTempBanUser", "0", 8, 0, 0 },
    { &ui_allowVoteTempBanClient, "ui_allowVoteTempBanClient", "0", 8, 0, 0 },
    { &ui_allowVoteDrawFriend, "ui_allowVoteDrawFriend", "0", 8, 0, 0 },
    { &ui_allowVoteKillCam, "ui_allowVoteKillCam", "0", 8, 0, 0 },
    { &ui_allowVoteFriendlyFire, "ui_allowVoteFriendlyFire", "0", 8, 0, 0 },
    { &scr_drawfriend, "scr_drawfriend", "0", 65, 0, 0 },
    { &scr_friendlyfire, "scr_friendlyfire", "0", 65, 0, 0 },
    { &scr_killcam, "scr_killcam", "1", 65, 0, 0 },
    { &ui_drawfriend, "ui_drawfriend", "0", 8, 0, 0 },
    { &ui_friendlyfire, "ui_friendlyfire", "0", 8, 0, 0 },
    { &ui_killcam, "ui_killcam", "1", 8, 0, 0 },
    { &g_complaintlimit, "g_complaintlimit", "3", 1, 0, 1 },
    { &g_voiceChatsAllowed, "g_voiceChatsAllowed", "4", 1, 0, 0 },
    { &g_deadChat, "g_deadChat", "0", 1, 0, 0 },
    { &g_developer, "developer", "0", 256, 0, 0 },
    { &g_ScoresBanner_Allies, "g_ScoresBanner_Allies", "gfx/hud/hud@mpflag_american.tga", 2048, 0, 0 },
    { &g_ScoresBanner_Axis, "g_ScoresBanner_Axis", "gfx/hud/hud@mpflag_german.tga", 2048, 0, 0 },
    { &g_ScoresBanner_None, "g_ScoresBanner_None", "gfx/hud/hud@mpflag_none.tga", 2048, 0, 0 },
    { &g_ScoresBanner_Spectators, "g_ScoresBanner_Spectators", "gfx/hud/hud@mpflag_spectator.tga", 2048, 0, 0 },
    { &g_TeamName_Allies, "g_TeamName_Allies", "GAME_ALLIES", 2048, 0, 0 },
    { &g_TeamName_Axis, "g_TeamName_Axis", "GAME_AXIS", 2048, 0, 0 },
    { &g_TeamColor_Allies, "g_TeamColor_Allies", "0.5 0.5 1", 2048, 0, 0 },
    { &g_TeamColor_Axis, "g_TeamColor_Axis", "1 0.5 0.5", 2048, 0, 0 },
    { &g_smoothClients, "g_smoothClients", "1", 0, 0, 0 },
    { &pmove_fixed, "pmove_fixed", "0", 8, 0, 0 },
    { &pmove_msec, "pmove_msec", "8", 8, 0, 0 },
    { &g_scriptMainMenu, "g_scriptMainMenu", "", 0, 0, 0 },
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    { &g_scriptMainMenu, "g_scriptMap", "", 0, 0, 0 },
    { &bg_viewheight_standing, "bg_viewheight_standing", "60", 2048, 0, 0 },
    { &bg_viewheight_crouched, "bg_viewheight_crouched", "40", 2048, 0, 0 },
    { &bg_viewheight_prone, "bg_viewheight_prone", "11", 2048, 0, 0 },
    { &bg_ladder_yawcap, "bg_ladder_yawcap", "100", 2048, 0, 0 },
    { &bg_prone_yawcap, "bg_prone_yawcap", "85", 2048, 0, 0 },
    { &bg_lmg_yawcap, "bg_lmg_yawcap", "55", 2048, 0, 0 },
    { &bg_nofatigue, "bg_nofatigue", "0", 2560, 0, 0 },
    { &bg_foliagesnd_minspeed, "bg_foliagesnd_minspeed", "40", 2048, 0, 0 },
    { &bg_foliagesnd_maxspeed, "bg_foliagesnd_maxspeed", "180", 2048, 0, 0 },
    { &bg_foliagesnd_slowinterval, "bg_foliagesnd_slowinterval", "1500", 2048, 0, 0 },
    { &bg_foliagesnd_fastinterval, "bg_foliagesnd_fastinterval", "500", 2048, 0, 0 },
    { &bg_foliagesnd_resetinterval, "bg_foliagesnd_resetinterval", "500", 2048, 0, 0 },
    { &bg_fallDamageMinHeight, "bg_fallDamageMinHeight", "256", 520, 0, 0 },
    { &bg_fallDamageMaxHeight, "bg_fallDamageMaxHeight", "480", 520, 0, 0 },
    { &bg_debugWeaponAnim, "bg_debugWeaponAnim", "0", 512, 0, 0 },
    { &bg_debugWeaponState, "bg_debugWeaponState", "0", 512, 0, 0 },
    { &bg_bobAmplitudeStanding, "cg_bobAmplitudeStanding", "0.007", 2048, 0, 0 },
    { &bg_bobAmplitudeDucked, "cg_bobAmplitudeDucked", "0.0075", 2048, 0, 0 },
    { &bg_bobAmplitudeProne, "cg_bobAmplitudeProne", "0.03", 2048, 0, 0 },
    { &bg_bobMax, "cg_bobMax", "8", 2048, 0, 0 },
    { &g_bounds_width, "g_bounds_width", "30", 512, 0, 0 },
    { &g_bounds_height_standing, "g_bounds_height_standing", "70", 512, 0, 0 },
    { &g_NoScriptSpam, "g_no_script_spam", "0", 0, 0, 0 },
    { &g_debugShowHit, "g_debugShowHit", "0", 512, 0, 0 },
    { &g_debugLocDamage, "g_debugLocDamage", "0", 512, 0, 0 },
    { &bg_debugAnim, "g_debuganim", "0", 512, 0, 0 },
    { &bg_swingSpeed, "bg_swingSpeed", "0.2", 512, 0, 0 },
    { &g_useGear, "g_useGear", "1", 33, 0, 0 },
    { &g_languagewarnings, "cl_languagewarnings", "0", 0, 0, 0 },
    { &g_languagewarningsaserrors, "cl_languagewarningsaserrors", "0", 0, 0, 0 },
    { &g_dumpAnims, "g_dumpAnims", "-1", 512, 0, 0 },
    { &g_autoscreenshot, "g_autoscreenshot", "0", 1, 0, 0 },
    { &g_autodemo, "g_autodemo", "0", 1, 0, 0 },
    { &g_timeoutsAllowed, "g_timeoutsallowed", "0", 37, 0, 0 },
    { &g_timeoutBank, "g_timeoutBank", "180000", 33, 0, 0 },
    { &g_timeoutLength, "g_timeoutlength", "90000", 33, 0, 0 },
    { &g_timeoutRecovery, "g_timeoutRecovery", "10000", 33, 0, 0 },
    { &ui_timeoutsAllowed, "ui_timeoutsAllowed", "180000", 8, 0, 0 },
    { &ui_timeoutBank, "ui_timeoutBank", "180000", 8, 0, 0 },
    { &ui_timeoutLength, "ui_timeoutLength", "90000", 8, 0, 0 },
    { &ui_timeoutRecovery, "ui_timeoutRecovery", "10000", 8, 0, 0 }
};
int gameCvarTableCount = (int)(sizeof(gameCvarTable) / sizeof(gameCvarTable[0]));

#pragma optimize("p", on)

/* ------------------------------------------------------------------ */
/*  0x56ac0  vmMain                                                   */
/* ------------------------------------------------------------------ */

/*
 * Main dispatch function called by the engine for all game module operations.
 * Routes commands to appropriate handler functions based on command ID.
 */
intptr_t vmMain(int32_t command, intptr_t arg0, intptr_t arg1, intptr_t arg2,
                intptr_t arg3, intptr_t arg4, intptr_t arg5, intptr_t arg6,
                intptr_t arg7, intptr_t arg8, intptr_t arg9, intptr_t arg10,
                intptr_t arg11)
{
    intptr_t result = 0;

    (void)arg4;
    (void)arg5;
    (void)arg6;
    (void)arg7;
    (void)arg8;
    (void)arg9;
    (void)arg10;
    (void)arg11;

    switch (command) {
    default:
        result = -1;
        break;

    case GAME_GET_API_VERSION:
        return GAME_API_VERSION;

    case GAME_INIT:
        G_InitGame((int)arg0, (int)arg1, (int)arg2, (int)arg3);
        break;

    case GAME_SHUTDOWN:
        G_ShutdownGame((int)arg0);
        break;

    case GAME_CLIENT_CONNECT:
        result = (intptr_t)ClientConnect((int)arg0, (int)(arg1 & 0xffff));
        break;

    case GAME_CLIENT_THINK:
        ClientThink((int)arg0);
        break;

    case GAME_GET_FOLLOW_PLAYER_STATE:
        result = GetFollowPlayerState((int)arg0, (playerState_t *)arg1);
        break;

    case GAME_CLIENT_USERINFO_CHANGED:
        ClientUserinfoChanged((int)arg0);
        break;

    case GAME_CLIENT_DISCONNECT:
        ClientDisconnect((int)arg0);
        break;

    case GAME_CLIENT_BEGIN:
        ClientBegin((int)arg0);
        break;

    case GAME_CLIENT_COMMAND:
        ClientCommand((int)arg0);
        break;

    case GAME_UPDATE_CVARS:
        G_UpdateCvars();
        break;

    case GAME_RUN_FRAME:
        G_RunFrame((int)arg0);
        break;

    case GAME_CONSOLE_COMMAND:
        result = ConsoleCommand();
        break;

    case GAME_SCRIPT_FAR_HOOK:
        result = (intptr_t)Scr_FarHook((script_callback_fn_t *)arg0);
        break;

    case GAME_DOBJ_CALC_POSE:
        G_DObjCalcPose(&level.gentities[(uint32_t)arg0]);
        break;

    case GAME_IS_VALID_WEAPON:
        if (arg0 < 0 || arg0 > BG_GetNumWeapons()) {
            result = 0;
        } else {
            result = 1;
        }
        break;

    case GAME_SET_MATCH_STATE:
        level.scriptExitParam = (int32_t)arg0;
        break;

    case GAME_GET_MATCH_STATE:
        result = level.scriptExitParam;
        break;

    case GAME_GET_CLIENT_STATE:
        result = (intptr_t)&level.clients[(uint32_t)arg0].clientNum;
        break;

    case GAME_GET_CLIENT_ARCHIVE_TIME:
        result = level.clients[(uint32_t)arg0].archiveTime;
        break;

    case GAME_SET_CLIENT_ARCHIVE_TIME:
        level.clients[(uint32_t)arg0].archiveTime = (int32_t)arg1;
        break;

    case GAME_GET_CLIENT_SCORE:
        /* Binary command reads gclient +0x4514, which is the score field. */
        result = level.clients[(uint32_t)arg0].score;
        break;

    case GAME_GET_FOG_OPAQUE_DIST_SQ_BITS:
        /*
         * Original case 0x17 loads the raw DWORD at level +0x2208
         * (fogOpaqueDistSq) into eax.  This return value crosses the engine
         * ABI as float bits, not as a numeric float-to-int conversion.
         */
        {
            uint32_t fogBits;

            memcpy(&fogBits, &level.fogOpaqueDistSq, sizeof(fogBits));
            result = (intptr_t)fogBits;
        }
        break;
    }

    return result;
}
#pragma optimize("", on)

void G_Printf(const char *format, ...)
{
    char buffer[MAX_STRING_CHARS];
    va_list args;

    va_start(args, format);
    /* The seed bounded this diagnostic; the reference restores the original
     * vsprintf operation into its fixed local buffer. */
    vsprintf(buffer, format, args);
    va_end(args);

    trap_Printf(buffer);
}

void G_DPrintf(const char *format, ...)
{
    char buffer[MAX_STRING_CHARS];
    va_list args;

    if (g_developer.integer == 0) {
        return;
    }

    va_start(args, format);
    /* The seed bounded this diagnostic; the reference restores the original
     * vsprintf operation into its fixed local buffer. */
    vsprintf(buffer, format, args);
    va_end(args);

    trap_Printf(buffer);
}

void G_Error(const char *format, ...)
{
    char buffer[MAX_STRING_CHARS];
    va_list args;

    va_start(args, format);
    /* The seed bounded this diagnostic; the reference restores the original
     * vsprintf operation into its fixed local buffer. */
    vsprintf(buffer, format, args);
    va_end(args);

    trap_Error(buffer);
}

void G_Error_Localized(const char *format, ...)
{
    char buffer[MAX_STRING_CHARS];
    va_list args;

    va_start(args, format);
    /* The seed bounded this diagnostic; the reference restores the original
     * vsprintf operation into its fixed local buffer. */
    vsprintf(buffer, format, args);
    va_end(args);

    trap_Error_Localized(buffer);
}

/* 0x56e4a FUN_00066e4a */
int G_CompareActivateEntScores(const void *lhs, const void *rhs)
{
    const activate_candidate_t *a = (const activate_candidate_t *)lhs;
    const activate_candidate_t *b = (const activate_candidate_t *)rhs;

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    return (int)(a->score - b->score);
}

/* ------------------------------------------------------------------ */
/*  0x56e85 G_GetActivateEnt                                          */
/* ------------------------------------------------------------------ */

int G_GetActivateEnt(gentity_t *ent, activate_candidate_t *candidates)
{
    /* Retail keeps this const box unreferenced in .rdata (game 0x2006fc48):
     * LTCG folds its reads into the pooled 192/96 literals. */
    static const vec3_t range = {ACTIVATE_SEARCH_XY, ACTIVATE_SEARCH_XY, ACTIVATE_SEARCH_Z};
    vec3_t forward;
    vec3_t muzzle;
    vec3_t searchMins;
    vec3_t searchMaxs;
    int entityNums[ACTIVATE_MAX_CANDIDATES];
    int entityCount;
    int candidateCount = 0;
    int unusableItemCount = 0;
    int occludedCount;
    int index;
    gentity_t *candidate;
    vec3_t center, direction;
    float distance, dot, baseScore;
    trace_t trace;
    DObjSkelMat tagMatrix;
    gclient_t *client = ent->client;

    AngleVectors(client->ps.viewAngles, forward, NULL, NULL);
    CalcMuzzlePoint(ent, muzzle);

    searchMins[0] = muzzle[0] - range[0];
    searchMins[1] = muzzle[1] - range[1];
    searchMins[2] = muzzle[2] - range[2];
    searchMaxs[0] = muzzle[0] + range[0];
    searchMaxs[1] = muzzle[1] + range[1];
    searchMaxs[2] = muzzle[2] + range[2];

    entityCount = trap_EntitiesInBox(searchMins, searchMaxs, entityNums,
                                     ACTIVATE_MAX_CANDIDATES,
                                     ACTIVATE_ENTITY_CONTENTS);
    for (index = 0; index < entityCount; index++) {
        candidate = &g_entities[entityNums[index]];

        if (ent == candidate ||
            (candidate->s.eType != ET_ITEM &&
             (candidate->scriptContents & ACTIVATE_ENTITY_CONTENTS) == 0)) {
            continue;
        }

        center[0] = candidate->absMin[0] + candidate->absMax[0];
        center[1] = candidate->absMin[1] + candidate->absMax[1];
        center[2] = candidate->absMin[2] + candidate->absMax[2];
        center[0] *= 0.5f;
        center[1] *= 0.5f;
        center[2] *= 0.5f;
        if (candidate->s.eType == ET_VEHICLE) {

            /* Stock 0x570xx..0x5712a: forward[k]*DIST kept 80-bit, + muzzle[k],
             * one store -> shim (mul+add). */
            center[0] = muzzle[0] + forward[0] * ACTIVATE_MAX_DISTANCE;
            center[1] = muzzle[1] + forward[1] * ACTIVATE_MAX_DISTANCE;
            center[2] = muzzle[2] + forward[2] * ACTIVATE_MAX_DISTANCE;
            trap_Trace(&trace, muzzle, vec3_origin, vec3_origin, center,
                       client->ps.psClientNum, ACTIVATE_VEHICLE_TRACE_MASK);
            if (trace.entityNum != candidate->s.number) {
                continue;
            }
            direction[0] = trace.endpos[0] - muzzle[0];
            direction[1] = trace.endpos[1] - muzzle[1];
            direction[2] = trace.endpos[2] - muzzle[2];
        } else {
            direction[0] = center[0] - muzzle[0];
            direction[1] = center[1] - muzzle[1];
            direction[2] = center[2] - muzzle[2];
        }

        distance = VectorNormalize(direction);
        if (distance > ACTIVATE_MAX_DISTANCE) {
            continue;
        }
        dot = direction[0] * forward[0] + direction[1] * forward[1] + direction[2] * forward[2];
        if (dot <= 0.0f || dot < ACTIVATE_MIN_DOT) {
            continue;
        }

        /* Stock 0x5727e..0x572a0: 1.0 - (dot-MIN)/(1.0-MIN), the divide kept
         * 80-bit through the outer subtract, one store -> shim. */
        baseScore = 1.0f - (dot - ACTIVATE_MIN_DOT) /
                    (1.0f - ACTIVATE_MIN_DOT);
        /* 0x572a0/0x572c2: the falloff factor is stored to a float32 slot
         * before the distance-scale multiply, which rounds again. */
        candidates[candidateCount].score = baseScore * (ACTIVATE_MAX_DISTANCE + ACTIVATE_MAX_DISTANCE);
        if (candidate->s.eType == ET_ITEM &&
            BG_CanItemBeGrabbed(&candidate->s, &ent->client->ps, 0) == 0) {
            candidates[candidateCount].score += ACTIVATE_UNUSABLE_ITEM_PENALTY;
            unusableItemCount++;
        }

        candidates[candidateCount].ent = candidate;
        candidates[candidateCount].score = distance + candidates[candidateCount].score;
        candidateCount++;
    }

    qsort(candidates, (size_t)candidateCount, sizeof(candidates[0]),
                G_CompareActivateEntScores);
    candidateCount -= unusableItemCount;
    occludedCount = 0;

    for (index = 0; index < candidateCount; index++) {
        candidate = candidates[index].ent;

        if (candidate->s.eType == ET_VEHICLE) {
            break;
        }

        center[0] = candidate->absMin[0] + candidate->absMax[0];
        center[1] = candidate->absMin[1] + candidate->absMax[1];
        center[2] = candidate->absMin[2] + candidate->absMax[2];
        center[0] *= 0.5f;
        center[1] *= 0.5f;
        center[2] *= 0.5f;
        if (candidate->s.eType == ET_TURRET) {

            if (G_DObjGetWorldTagMatrix(candidate, "tag_aim",
                                        &tagMatrix) != 0) {
                center[0] = tagMatrix.origin[0];
                center[1] = tagMatrix.origin[1];
                center[2] = tagMatrix.origin[2];
            }
        }

        trap_Trace(&trace, muzzle, vec3_origin, vec3_origin, center,
                   client->ps.psClientNum, ACTIVATE_VIS_TRACE_MASK);
        if (trace.entityNum != ENTITYNUM_WORLD) {
            break;
        }

        candidates[index].score += ACTIVATE_OCCLUDED_PENALTY;
        occludedCount++;
    }

    qsort(candidates, (size_t)candidateCount, sizeof(candidates[0]),
                G_CompareActivateEntScores);
    return candidateCount - occludedCount;
}

/* ------------------------------------------------------------------ */
/*  0x575bb G_CheckForCursorHints                                     */
/* ------------------------------------------------------------------ */

void G_CheckForCursorHints(gentity_t *ent)
{
    activate_candidate_t candidates[ACTIVATE_MAX_CANDIDATES];
    gclient_t *client = ent->client;
    int hint;
    int hintData;
    int hintString;
    int candidateCount = 0;
    const weaponInfo_t *weaponInfo;
    int weaponClass;
    int index;

    client->ps.serverCursorHint = CURSOR_HINT_OFF;
    client->ps.serverCursorHintVal = 0;
    client->ps.cursorHintEntNum = ENTITYNUM_NONE;

    if (ent->health <= 0 ||
        ent->activeState != 0) {
        return;
    }

    hint = CURSOR_HINT_OFF;
    hintData = 0;
    client->ps.serverCursorHint = CURSOR_HINT_OFF;
    client->ps.serverCursorHintVal = 0;
    hintString = -1;
    client->ps.serverCursorHintString = -1;
    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(ent->client->ps.currentWeapon);
    weaponClass = weaponInfo->weaponClass;
    if ((ent->client->ps.playerStateFlags & CURSOR_STANCE_FLAG) != 0 &&
        weaponClass == WEAPCLASS_LMG) {
        return;
    }
    /* Win32 0x2b4bd reloads the client pointer before this vehicle-state test. */
    if ((((const volatile gentity_t *)ent)->client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        return;
    }

    candidateCount = G_GetActivateEnt(ent, candidates);
    if (weaponClass == WEAPCLASS_LMG) {
        vec3_t yawAngles;
        vec3_t forward;
        vec3_t mountPoint;
        int mountHintData = 0;
        int contents;

        yawAngles[1] = ent->client->ps.viewAngles[1];
        yawAngles[0] = 0.0f;
        yawAngles[2] = 0.0f;
        AngleVectors(yawAngles, forward, NULL, NULL);
        /* Stock 0x577ca..0x577e0: forward[k]*15.0 kept 80-bit, + currentOrigin[k],
         * one store -> shim (mul+add). */
        mountPoint[0] = ent->currentOrigin[0] + forward[0] * 15.0f;
        mountPoint[1] = ent->currentOrigin[1] + forward[1] * 15.0f;
        mountPoint[2] = ent->currentOrigin[2] + forward[2] * 15.0f;
        /* 0x577e6-0x577f4: the +1.0f lift is a second float32 store on
         * the already-rounded mountPoint[2] (single add -> native). */
        mountPoint[2] += 1.0f;

        contents = trap_PointContents(mountPoint, PASS_ENTITY_NONE,
                                      CURSOR_MOUNT_CONTENTS);
        if (contents != 0 ||
            G_CheckPointInsideTriggerMount(ent, mountPoint, &mountHintData) != 0) {
            hint = CURSOR_HINT_LMG;
            hintData = mountHintData;
            weaponInfo = BG_GetInfoForWeapon(ent->client->ps.currentWeapon);
            if (weaponInfo->hintString[0] != '\0') {
                hintString = weaponInfo->hintStringIndex;
            }
        }

        client->ps.serverCursorHint = (cursorHint_t)hint;
        client->ps.serverCursorHintVal = hintData;
        client->ps.serverCursorHintString = hintString;
    }

    if (candidateCount == 0) {
        return;
    }
    for (index = 0; index < candidateCount; index++) {
        gentity_t *candidate = candidates[index].ent;

        client->ps.cursorHintEntNum = (uint16_t)candidate->s.number;
        if (candidate == NULL) {
            goto publish_hint;
        }

        if (candidate->s.number == ENTITYNUM_WORLD) {
            if ((client->ps.cursorHintFlags & CURSOR_FLAG_WORLD_HINT) != 0 &&
                (client->ps.playerStateFlags &
                 CURSOR_PLAYERSTATE_WORLD_HINT_BLOCKED) == 0) {
                hint = CURSOR_HINT_LADDER;
            }
            goto publish_hint;
        }

        if (candidate->client != NULL) {
            goto publish_hint;
        }

        if (candidate->s.eType == ET_GENERAL) {
            if (candidate->scriptClassname == scr_const_trigger_use) {
                hint = candidate->s.cursorHint;
                if (candidate->s.cursorHint != 0 &&
                    candidate->s.hintStringIndex != CURSOR_HINT_STRING_INHERIT) {
                    hintString = candidate->s.hintStringIndex;
                }
            }
        } else if (candidate->s.eType == ET_TURRET) {
            if (G_IsTurretUsable(candidate, ent) != 0) {
                const weaponInfo_t *turretWeaponInfo =
                    (const weaponInfo_t *)BG_GetInfoForWeapon(
                        candidate->s.weapon);

                hint = CURSOR_HINT_MG42;
                if (turretWeaponInfo->hintString[0] != '\0') {
                    hintString = turretWeaponInfo->hintStringIndex;
                }
            } else {
                continue;
            }
        } else if (candidate->s.eType == ET_VEHICLE) {
            if (G_IsVehicleUsable(candidate, ent) != 0) {
                const vehicle_state_t *vehicle =
                    (const vehicle_state_t *)candidate->vehicle;

                hint = CURSOR_HINT_ACTIVATE;
                hintString = vehicle->hintStringIndex;
            } else {
                continue;
            }
        } else if (candidate->s.eType == ET_ITEM) {
            int itemIndex = candidate->itemInfo - bg_itemlist;
            const gitem_t *itemInfo = &bg_itemlist[itemIndex];

            switch (itemInfo->type) {
            case IT_WEAPON: {
                int itemWeapon = itemInfo->weapon;
                if (Com_BitCheck(ent->client->ps.weaponBits, itemWeapon) != 0) {
                    hint = itemWeapon + CURSOR_HINT_OWNED_WEAPON_BASE;
                } else {
                    hint = itemWeapon + CURSOR_HINT_WEAPON_BASE;
                }
                break;
            }
            case IT_AMMO:
                hint = itemInfo->weapon + CURSOR_HINT_OWNED_WEAPON_BASE;
                break;
            case IT_HEALTH:
                hint = CURSOR_HINT_HEALTH;
                break;
            }
        } else if (candidate->s.eType == ET_MOVER) {
            if (candidate->scriptClassname == scr_const_func_door_rotating) {
                if (candidate->moverState == MOVER_STATE_ROTATE_POS1 ||
                    (candidate->moverState == MOVER_STATE_ROTATE_POS2 && (candidate->flags & CURSOR_DOOR_HINT_FLAG) != 0)) {
                    hint = CURSOR_HINT_DOOR;
                    if (candidate->doorLocked != 0) {
                        hint = CURSOR_HINT_DOOR_LOCKED;
                    }
                }
            } else if (candidate->scriptClassname == scr_const_func_door) {
                if (candidate->moverState == MOVER_STATE_DOOR_POS1 ||
                    (candidate->moverState == MOVER_STATE_DOOR_POS2 && (candidate->flags & CURSOR_DOOR_HINT_FLAG) != 0)) {
                    hint = CURSOR_HINT_DOOR;
                    if (candidate->doorLocked != 0) {
                        hint = CURSOR_HINT_DOOR_LOCKED;
                    }
                }
            }
        }

        if (candidate->s.cursorHint > CURSOR_HINT_OFF &&
            hint != CURSOR_HINT_OFF) {
            hint = candidate->s.cursorHint;
        }
        goto publish_hint;
    }

    /* Exhausting rejected candidates leaves the already-published hint alone. */
    return;

publish_hint:
    client->ps.serverCursorHint = (cursorHint_t)hint;
    client->ps.serverCursorHintVal = hintData;
    client->ps.serverCursorHintString = hintString;
    if (client->ps.serverCursorHint == CURSOR_HINT_OFF) {
        client->ps.cursorHintEntNum = ENTITYNUM_NONE;
    }
}

/* ------------------------------------------------------------------ */
/*  0x57c8b G_CheckForPreventFriendlyFire                             */
/* ------------------------------------------------------------------ */

void G_CheckForPreventFriendlyFire(gentity_t *ent)
{
    weapon_muzzle_t muzzle;
    int currentWeapon;
    const uint8_t *priorityMap;
    vec3_t end;
    trace_t trace;

    ent->client->lookAtEntity = NULL;
    if (ent->activeState != 0) {
        return;
    }

    CalcMuzzlePoints(ent, &muzzle);
    currentWeapon = ent->client->ps.currentWeapon;
    if (currentWeapon != 0 && BG_GetInfoForWeapon(currentWeapon)->ricochet != 0) {
        priorityMap = riflePriorityMap;
    } else {
        priorityMap = bulletPriorityMap;
    }

    /* Stock 0x57d25..0x57d64: forward[k]*8192.0 kept 80-bit, + origin[k],
     * one store -> shim (mul+add). */
    end[0] = muzzle.origin[0] + muzzle.forward[0] * 8192.0f;
    end[1] = muzzle.origin[1] + muzzle.forward[1] * 8192.0f;
    end[2] = muzzle.origin[2] + muzzle.forward[2] * 8192.0f;

    trap_LocationalTrace(&trace, muzzle.origin, end, ent->s.number,
                         PREVENT_FRIENDLY_FIRE_MASK, priorityMap);
    if (trace.entityNum >= ENTITYNUM_WORLD) {
        return;
    }

    trap_LocationalTrace(&trace, muzzle.origin, end, ent->s.number,
                         PREVENT_FRIENDLY_FIRE_CONFIRM_MASK, priorityMap);
    if (trace.entityNum < ENTITYNUM_WORLD) {
        gentity_t *hitEnt = &g_entities[trace.entityNum];

        if (hitEnt->scriptClassname == scr_const_trigger_friendlyfire) {
            ent->client->lookAtEntity = hitEnt;
            G_Trigger(hitEnt, ent);
        }
    }
}
#pragma optimize("p", on)

/* ------------------------------------------------------------------ */
/*  0x57e4f G_FindTeams                                               */
/* ------------------------------------------------------------------ */

void G_FindTeams(void)
{
    int teamCount = 0;
    int entityCount = 0;
    int i, j;
    gentity_t *ent, *candidate;

    for (i = 1, ent = &g_entities[1]; i < level.num_entities; i++, ent++) {
        if (ent->linked == 0 ||
            ent->teamName == 0 ||
            (ent->flags & ENTITY_TEAM_SLAVE_FLAG) != 0) {
            continue;
        }

        if (ent->scriptClassname == scr_const_func_tramcar) {
            if ((ent->spawnflags & FUNC_TRAMCAR_TEAMMASTER_SPAWNFLAG) == 0) {
                continue;
            }
            ent->teamMaster = ent;
        }

        teamCount++;
        entityCount++;

        for (j = i + 1, candidate = ent + 1; j < level.num_entities; j++, candidate++) {
            if (candidate->linked == 0 ||
                candidate->teamName == 0 ||
                (candidate->flags & ENTITY_TEAM_SLAVE_FLAG) != 0 ||
                ent->teamName != candidate->teamName) {
                continue;
            }

            entityCount++;
            candidate->teamChain = ent->teamChain;
            ent->teamChain = candidate;
            candidate->teamMaster = ent;
            candidate->flags |= ENTITY_TEAM_SLAVE_FLAG;

            if (candidate->scriptClassname == scr_const_func_tramcar) {
                trap_UnlinkEntity(candidate);
            }
        }
    }

    G_Printf("%i teams with %i entities\n", teamCount, entityCount);
}

/* ------------------------------------------------------------------ */
/*  0x58034 G_RegisterCvars                                           */
/* ------------------------------------------------------------------ */

void G_RegisterCvars(void)
{
    int i;

    for (i = 0; i < gameCvarTableCount; i++) {
        game_cvar_table_t *entry = &gameCvarTable[i];

        trap_Cvar_Register(entry->vmCvar, entry->cvarName,
                           entry->defaultString, entry->cvarFlags);
        if (entry->vmCvar != NULL) {
            entry->modificationCount = entry->vmCvar->modificationCount;
        }
    }

    if (Scr_IsValidGameType(g_gametype.string) == 0) {
        G_Printf("g_gametype %s is not a valid gametype, defaulting to dm\n",
                 g_gametype.string);
        trap_Cvar_Set("g_gametype", GAMETYPE_DEFAULT);
        trap_Cvar_Update(&g_gametype);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5810d G_UpdateCvars                                             */
/* ------------------------------------------------------------------ */

void G_UpdateCvars(void)
{
    int i;
    game_cvar_table_t *entry;

    for (i = 0, entry = gameCvarTable; i < gameCvarTableCount; i++, entry++) {
        if (entry->vmCvar != NULL) {
            trap_Cvar_Update(entry->vmCvar);
            if (entry->modificationCount != entry->vmCvar->modificationCount) {
                entry->modificationCount = entry->vmCvar->modificationCount;
                if (entry->trackChange != 0) {
                    trap_SendServerCommand(
                        SERVER_COMMAND_ALL_CLIENTS,
                        CVAR_NOTIFY_UNRELIABLE,
                        va(CVAR_CHANGE_COMMAND, entry->cvarName,
                           entry->vmCvar->string));
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x581cd G_SetUICvars                                              */
/* ------------------------------------------------------------------ */

void G_SetUICvars(void)
{
    char value[UI_CVAR_BUFFER_SIZE];

    trap_Cvar_VariableStringBuffer("g_allowvote", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowvote", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteMapRestart", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteMapRestart", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteMapRotate", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteMapRotate", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteTypeMap", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteTypeMap", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteMap", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteMap", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteGameType", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteGameType", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteKick", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteKick", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteClientKick", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteClientKick", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteTempBanUser", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteTempBanUser", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteTempBanClient", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteTempBanClient", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteDrawFriend", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteDrawFriend", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteKillCam", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteKillCam", value);
    trap_Cvar_VariableStringBuffer("g_allowVoteFriendlyFire", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_allowVoteFriendlyFire", value);
    trap_Cvar_VariableStringBuffer("scr_drawfriend", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_drawfriend", value);
    trap_Cvar_VariableStringBuffer("scr_friendlyfire", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_friendlyfire", value);
    trap_Cvar_VariableStringBuffer("scr_killcam", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_killcam", value);
    trap_Cvar_VariableStringBuffer("g_timeoutsAllowed", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_timeoutsAllowed", value);
    trap_Cvar_VariableStringBuffer("g_timeoutBank", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_timeoutBank", value);
    trap_Cvar_VariableStringBuffer("g_timeoutLength", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_timeoutLength", value);
    trap_Cvar_VariableStringBuffer("g_timeoutRecovery", value, UI_CVAR_BUFFER_SIZE);
    trap_Cvar_Set("ui_timeoutRecovery", value);
}

/* ------------------------------------------------------------------ */
/*  0x5864b G_FreeEntities                                            */
/* ------------------------------------------------------------------ */

void G_FreeEntities(void)
{
    int i;
    gentity_t *ent;
    gentity_t *world;

    for (i = 0, ent = g_entities; i < level.num_entities; i++, ent++) {
        if (ent->linked != 0) {
            G_FreeEntity(ent);
        }
    }

    world = &g_entities[ENTITYNUM_WORLD];
    if (world->linked != 0) {
        G_FreeEntity(world);
    }
}

/* ------------------------------------------------------------------ */
/*  0x586cf  G_InitGame                                               */
/* ------------------------------------------------------------------ */

/*
 * Game initialisation.  Called from vmMain GAME_INIT.
 *
 * param_1 = level.time (ms)
 * param_2 = random seed
 * param_3 = restart flag (0 = fresh start, nonzero = map restart)
 * param_4 = cvar restart gate; original registers cvars when restart is zero
 *           or this gate is zero.
 */
void G_InitGame(int levelTimeIn, int randomSeed, int restart,
                int cvarRestartGate)
{
    char serverinfo[SERVERINFO_BUFFER_SIZE];
    char configstr[MAX_STRING_CHARS];
    int i;

    Swap_Init();
    G_Printf("------- Game Initialization -------\n");
    G_Printf("gamename: %s\n", GAME_LOG_DISPLAY_NAME);
    G_Printf("gamedate: %s\n", GAME_LOG_DISPLAY_DATE);

    srand((uint32_t)randomSeed);
    Rand_Init(trap_Milliseconds());

    Scr_ParseGameTypeList();

    /* Decompiler confirms cvar registration runs when restart == 0 or arg3 == 0. */
    if (restart == 0 || cvarRestartGate == 0) {
        G_RegisterCvars();
    }
    G_ProcessIPBans();
    G_SetPlayerSize();

    /* Clear all game state */
    memset(&level, 0, sizeof(level));
    level.cachedTagMatrixObject = MAX_GENTITIES - 1;
    memset(&bg, 0, sizeof(bg_t));
    memset(&bgs, 0, sizeof(bgs));

    /* level.spawning = 1 during init */
    level.spawning = 1;

    /* level.time = levelTimeIn, level.startTime = levelTimeIn */
    level.time = levelTimeIn;
    level.startTime = levelTimeIn;

    /* Cache g_timeoutBank.integer into level */
    level.timeoutCache1 = g_timeoutBank.integer;
    level.timeoutCache2 = g_timeoutBank.integer;

    bgs.soundAliasCallback = trap_Com_SoundAliasString;
    bgs.soundEventCallback = G_AnimScriptSound;

    /* Open log file if configured */
    if (g_log.string[0] != '\0') {
        if (g_logSync.integer != 0) {
            trap_FS_FOpenFile(g_log.string, &level.logFile, FS_APPEND_SYNC);
        } else {
            trap_FS_FOpenFile(g_log.string, &level.logFile, FS_APPEND);
        }
        if (level.logFile == 0) {
            G_Printf("WARNING: Couldn't open logfile: %s\n", g_log.string);
        } else {
            trap_GetServerinfo(serverinfo, sizeof(serverinfo));
            G_LogPrintf("------------------------------------------------------------\n");
            G_LogPrintf("InitGame: %s\n", serverinfo);
        }
    } else {
        G_Printf("Not logging to disk.\n");
    }

    BG_SetupWeaponInfo();
    G_ParseScrVehicleInfo();
    GScr_LoadScripts();
    GScr_LoadConsts();

    /* Clear winner field in the game-state configstring. */
    trap_GetConfigstring(CS_GAMESTATE, configstr,
                         MAX_STRING_CHARS);
    Info_SetValueForKey(configstr, "winner",
                        INITIAL_WINNER_CONFIGSTRING_VALUE);
    trap_SetConfigstring(CS_GAMESTATE, configstr);

    /* Clear entity and client arrays */
    memset(g_entities, 0, sizeof(g_entities));
    level.gentities = (gentity_t *)g_entities;   /* level.gentities = g_entities */

    level.maxclients = g_maxclients.integer;      /* level.maxclients */

    memset(g_clients, 0, sizeof(g_clients));
    level.clients = (gclient_t *)g_clients;       /* level.clients = g_clients */

    /* Wire each entity's client pointer to the corresponding gclient slot */
    for (i = 0; i < level.maxclients; i++) {
        g_entities[i].client = &level.clients[i];
    }

    /* level.num_entities = MAX_CLIENTS + 8 reserved player clone slots. */
    level.num_entities = INITIAL_RESERVED_ENTITY_COUNT;
    level.freeListHead = NULL;
    level.freeListTail = NULL;

    trap_LocateGameData(level.gentities, level.num_entities,
                        sizeof(level.gentities[0]), &level.clients[0].ps,
                        sizeof(level.clients[0]));

    G_ParseHitLocDmgTable();

    if (restart == 0) {
        ClearRegisteredItems();
    }

    G_InitVehiclePaths();
    G_InitScrVehicles();
    G_InitTurrets();
    G_SpawnEntitiesFromString();
    G_SetupVehiclePaths();
    G_SetupScrVehicles();
    G_FindTeams();
    G_SetUICvars();
    SaveRegisteredItems();

    G_setfog("0");
    trap_Cvar_Set("cg_atmos", CG_ATMOS_DEFAULT);

    G_InitObjectives();
    G_Printf("-----------------------------------\n");

    /* Initialise script system */
    Scr_InitSystem(1, level.time);
    Scr_SetLoading(1);
    Scr_AllocGameVariable();
    Scr_LoadGameType();
    Scr_LoadLevel();
    Scr_StartupGameType();

    /* level.spawning = 0, init complete */
    level.spawning = 0;
}

/* ------------------------------------------------------------------ */
/*  0x58b6d  G_ShutdownGame                                           */
/* ------------------------------------------------------------------ */

/*
 * Shuts down the game module, freeing all entities, vehicles, scripts, and
 * closing log files.  If restart is nonzero, performs a restart instead of
 * full shutdown.
 */
void G_ShutdownGame(int restart)
{
    level_locals_t *lvl = &level;

    if (restart != 0) {
        G_Printf("==== RestartGame ====\n");
    } else {
        G_Printf("==== ShutdownGame ====\n");
    }

    if (lvl->logFile != 0) {
        if (restart != 0) {
            G_LogPrintf("RestartGame:\n");
        } else {
            G_LogPrintf("ShutdownGame:\n");
        }
        G_LogPrintf("------------------------------------------------------------\n");
        trap_FS_FCloseFile(lvl->logFile);
    }

    G_FreeEntities();
    HudElem_DestroyAll();
    G_FreeScrVehicles();
    G_FreeVehiclePaths();

    if (Scr_IsSystemActive(1) != 0) {
        if (lvl->scriptExitParam == 0) {
            trap_FreeClientScriptPers();
        }
        Scr_SetString(&level.cachedTagName, 0);
        Scr_FreeGameVariable(lvl->scriptExitParam == 0);
        Scr_ShutdownSystem(1);
    }

    GScr_FreeScripts();
    Scr_FreeScripts(1);
    trap_FreeWeaponInfoMemory(0);
}
#pragma optimize("", on)

void Com_Error(errorParm_t code, const char *format, ...)
{
    char buffer[MAX_STRING_CHARS];
    va_list args;

    (void)code;

    va_start(args, format);
    /* The seed bounded this diagnostic; the reference restores the original
     * vsprintf operation into its fixed local buffer. */
    vsprintf(buffer, format, args);
    va_end(args);

    G_Error("%s", buffer);
}

void Com_Printf(const char *format, ...)
{
    char buffer[MAX_STRING_CHARS];
    va_list args;

    va_start(args, format);
    /* The seed bounded this diagnostic; the reference restores the original
     * vsprintf operation into its fixed local buffer. */
    vsprintf(buffer, format, args);
    va_end(args);

    G_Printf("%s", buffer);
}

void Com_DPrintf(const char *format, ...)
{
    char buffer[MAX_STRING_CHARS];
    va_list args;

    if (g_developer.integer == 0) {
        return;
    }

    va_start(args, format);
    /* The seed bounded this diagnostic; the reference restores the original
     * vsprintf operation into its fixed local buffer. */
    vsprintf(buffer, format, args);
    va_end(args);

    G_Printf("%s", buffer);
}

/* 0x58da4 SendScoreboardMessageToAllIntermissionClients */
void SendScoreboardMessageToAllIntermissionClients(void)
{
    level_locals_t *lvl = &level;
    int clientNum;

    if (lvl->scoreboardDirty == 0) {
        return;
    }

    for (clientNum = 0; clientNum < lvl->maxclients; clientNum++) {
        gclient_t *client = &level.clients[clientNum];

        if (client->connectedState == CON_CONNECTED &&
            client->ps.pmType == PM_TYPE_INTERMISSION) {
            DeathmatchScoreboardMessage(&g_entities[clientNum]);
        }
    }

    lvl->scoreboardDirty = 0;
}

/* 0x58e44 SortRanks */
static int SortRanks(const void *lhs, const void *rhs)
{
    int leftClientNum = *(const int *)lhs;
    int rightClientNum = *(const int *)rhs;
    const gclient_t *left = &level.clients[leftClientNum];
    const gclient_t *right = &level.clients[rightClientNum];

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (left->connectedState == CON_CONNECTING) {
        return 1;
    }
    if (right->connectedState == CON_CONNECTING) {
        return -1;
    }
    if (left->sessionTeam == TEAM_SPECTATOR &&
        right->sessionTeam == TEAM_SPECTATOR) {
        if (left < right) {
            return -1;
        }
        if (right < left) {
            return 1;
        }
        return 0;
    }
    if (left->sessionTeam == TEAM_SPECTATOR) {
        return 1;
    }
    if (right->sessionTeam == TEAM_SPECTATOR) {
        return -1;
    }
    if (left->score > right->score) {
        return -1;
    }
    if (left->score < right->score) {
        return 1;
    }
    if (left->deaths < right->deaths) {
        return -1;
    }
    if (left->deaths > right->deaths) {
        return 1;
    }
    return 0;
}

/* 0x58faf CalculateRanks */
void CalculateRanks(void)
{
    level_locals_t *lvl = &level;
    int clientNum;

    lvl->sortedClientCount = 0;
    lvl->numVotingClients = 0;

    for (clientNum = 0; clientNum < lvl->maxclients; clientNum++) {
        if (level.clients[clientNum].connectedState != CON_DISCONNECTED) {
            lvl->sortedClients[lvl->sortedClientCount] = clientNum;
            lvl->sortedClientCount++;

            if (level.clients[clientNum].sessionTeam != TEAM_SPECTATOR &&
                level.clients[clientNum].connectedState == CON_CONNECTED) {
                lvl->numVotingClients++;
            }
        }
    }

    qsort(lvl->sortedClients, (size_t)lvl->sortedClientCount,
                sizeof(lvl->sortedClients[0]), SortRanks);
    lvl->scoreboardDirty = 1;
}

/* 0x590e1 ExitLevel */
void ExitLevel(void)
{
    level_locals_t *lvl = &level;
    int clientNum;

    trap_SendConsoleCommand(2, "map_rotate\n");
    lvl->teamScoreAxis = 0;
    lvl->teamScoreAllies = 0;

    for (clientNum = 0; clientNum < g_maxclients.integer; clientNum++) {
        if (level.clients[clientNum].connectedState == CON_CONNECTED) {
            level.clients[clientNum].score = 0;
        }
    }

    for (clientNum = 0; clientNum < g_maxclients.integer; clientNum++) {
        if (level.clients[clientNum].connectedState == CON_CONNECTED) {
            level.clients[clientNum].connectedState = CON_CONNECTING;
        }
    }

    G_LogPrintf("ExitLevel: executed\n");
}
#pragma optimize("p", on)

/* ------------------------------------------------------------------ */
/*  0x591e3  G_LogPrintf                                              */
/* ------------------------------------------------------------------ */

void G_LogPrintf(const char *format, ...)
{
    char message[MAX_STRING_CHARS];
    char line[MAX_STRING_CHARS];
    va_list args;
    int seconds, minutes, tens;
    level_locals_t *lvl = &level;

    if (lvl->logFile == 0) {
        return;
    }

    va_start(args, format);
    vsprintf(message, format, args);
    va_end(args);

    seconds = lvl->time / 1000;
    minutes = seconds / 60;
    seconds -= minutes * 60;
    tens = seconds / 10;
    seconds -= tens * 10;
    Com_sprintf(line, MAX_STRING_CHARS, "%3i:%i%i %s",
                minutes, tens, seconds, message);
    trap_FS_Write(line, (int)strlen(line), lvl->logFile);
}
#pragma optimize("", on)

/* 0x59347 CheckVote */
void CheckVote(void)
{
    level_locals_t *lvl = &level;
    int now;
    int passThreshold;

    if (lvl->voteExecuteTime != 0) {
        now = trap_Milliseconds();
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        if (lvl->voteExecuteTime < now) {
            lvl->voteExecuteTime = 0;
            trap_SendConsoleCommand(2, va("%s\n", lvl->voteString));
        }
    }

    if (lvl->voteTime == 0) {
        return;
    }

    now = trap_Milliseconds();
    /* Stock 0x593d3..0x593e1 tests the sign of the wrapping dword
     * subtraction, rather than directly comparing the two signed times. */
    /* Quake 3 order, the expired vote first: its literal precedes "passed"
     * (retail .rdata 0x20076d80/0x20076d94); the blocks keep their layout. */
    if ((int)((unsigned int)now - (unsigned int)lvl->voteTime) >= 0) {
        trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS, 0,
                               "e \"GAME_VOTEFAILED\"");
    } else {
        passThreshold = lvl->numVotingClients / 2 + 1;
        if (lvl->voteYes >= passThreshold) {
            trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS, 0,
                                   "e \"GAME_VOTEPASSED\"");
            lvl->voteExecuteTime = trap_Milliseconds() + VOTE_EXECUTE_DELAY_MS;
        } else if (lvl->voteNo > lvl->numVotingClients - passThreshold) {
            trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS, 0,
                                   "e \"GAME_VOTEFAILED\"");
        } else {
            return;
        }
    }

    lvl->voteTime = 0;
    trap_SetConfigstring(CS_VOTE_TIME, "");
}

/* 0x594d4 CheckMatchTimeout */
void CheckMatchTimeout(void)
{
    /* Linux 0x594d4 shape: both clock reads sit in the comparisons; no `now` local. */
    if (level.matchTimeoutRecoveryEndTime != 0) {
        if (level.matchTimeoutRecoveryEndTime < trap_Milliseconds()) {
            level.matchTimeoutRecoveryEndTime = 0;
            trap_SetConfigstring(CS_TIMEOUT_TIME, "");
            trap_Cvar_Set("timescale", "1");
            return;
        }
    }

    if (level.matchTimeoutDuration == 0) {
        return;
    }

    if (level.matchTimeoutStartTime + level.matchTimeoutDuration <= trap_Milliseconds()) {
        Com_sprintf(level.timeoutMessage, sizeof(level.timeoutMessage),
                    "PATCH_1_5_TIMEOUT_ENDING\x15");
        if (level.matchTimeoutTeam == TEAM_ALLIES) {
            level.timeoutCache1 -= level.matchTimeoutDuration;
        } else {
            level.timeoutCache2 -= level.matchTimeoutDuration;
        }

        level.matchTimeoutDuration = 0;
        level.matchTimeoutRecoveryEndTime = trap_Milliseconds() + g_timeoutRecovery.integer;
        trap_SetConfigstring(CS_TIMEOUT_TIME,
                             va("%i", g_timeoutRecovery.integer));
        trap_SetConfigstring(CS_TIMEOUT_STRING,
                             level.timeoutMessage);
        trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS, 0,
                               "e \"PATCH_1_5_TIMEOUT_EXPIRED\"");
    }
}

/* 0x596a4 G_UpdateObjectiveToClients */
void G_UpdateObjectiveToClients(void)
{
    int clientNum, objectiveIndex, team;
    gentity_t *ent;
    playerState_t *ps;
    objective_t *objective;

    for (clientNum = 0; clientNum < level.maxclients; clientNum++) {
        ent = &level.gentities[clientNum];
        if (ent->linked == 0) {
            continue;
        }

        ps = &ent->client->ps;
        team = ent->client->sessionTeam;
        for (objectiveIndex = 0; objectiveIndex < PLAYERSTATE_OBJECTIVE_COUNT; objectiveIndex++) {
            objective = &level.objectives[objectiveIndex];
            if (objective->state == OBJECTIVE_STATE_EMPTY ||
                (objective->teamNum != TEAM_FREE && objective->teamNum != team)) {
                ps->objectives[objectiveIndex].state = OBJECTIVE_STATE_EMPTY;
            } else {
                ps->objectives[objectiveIndex] = *objective;
            }
        }
    }
}

/* 0x597e4 G_UpdateHudElemsToClients */
void G_UpdateHudElemsToClients(void)
{
    level_locals_t *lvl = &level;
    int clientNum;

    for (clientNum = 0; clientNum < lvl->maxclients; clientNum++) {
        gentity_t *ent = &lvl->gentities[clientNum];

        if (ent->linked != 0) {
            HudElem_UpdateClient(ent->client, ent->s.number, 3);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x59862  G_RunThink                                               */
/* ------------------------------------------------------------------ */

/*
 * Execute an entity's think function if its nextthink time has arrived.
 *
 * Called by G_RunFrameForEntity for entities that have a think function
 * and whose nextthink time has passed. Also called directly by G_RunMover
 * and G_GeneralLink for linked entities.
 */
void G_RunThink(gentity_t *ent)
{
    if (ent->nextthink > 0 && ent->nextthink <= level.time) {
        ent->nextthink = 0;
        if (ent->think == NULL) {
            G_Error("NULL ent->think");
        }
        ent->think(ent);
    }
}

/* 0x598d9 DebugDumpAnims */
void DebugDumpAnims(void)
{
    if (g_dumpAnims.integer >= 0 &&
        g_dumpAnims.integer < (int)MAX_GENTITIES) {
        trap_DObjDisplayAnim(&level.gentities[g_dumpAnims.integer]);
    }
}

/* 0x5992c G_XAnimUpdateEnt */
void G_XAnimUpdateEnt(gentity_t *ent)
{
    while (ent->linked != 0 &&
           (ent->flags & GENTITY_FLAG_SKIP_XANIM_UPDATE) == 0 &&
           G_DObjUpdateServerTime(ent, 1) != 0) {
        Scr_RunCurrentThreads();
    }
}

/* 0x59983 G_XAnimUpdate */
void G_XAnimUpdate(void)
{
    level_locals_t *lvl = &level;
    gentity_t *ent;
    int entityNum;

    for (entityNum = 0, ent = g_entities; entityNum < lvl->num_entities; entityNum++, ent++) {
        if (ent->linked != 0) {
            /* 0x599c7: bare fild of frameTime, no float32 rounding of the int. */
            trap_DObjInitServerTime(ent, lvl->frameTime * 0.001f);
        }
    }

    for (entityNum = 0, ent = g_entities; entityNum < lvl->num_entities; entityNum++, ent++) {
        G_XAnimUpdateEnt(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x59a35  G_RunFrameForEntity (FUN_00069a35)                       */
/* ------------------------------------------------------------------ */

/*
 * Per-entity dispatch function called by G_RunFrame for each linked entity.
 *
 * This is the heart of the per-frame entity simulation. It:
 *  1. Checks the per-entity frame counter to prevent double-processing
 *  2. Syncs the FL_NOCLIENT flag for non-client entities
 *  3. Handles entity timeout (300ms threshold) — frees or unlinks
 *  4. Syncs the SVF_CAPSULE flag
 *  5. Dispatches by entity type to type-specific runners:
 *     - Type 4 (missile): G_RunMissile
 *     - Type 3 (item): G_RunItem or G_GeneralLink + G_RunThink
 *     - Type 5/8 (mover): G_RunMover
 *     - Client entities: G_RunClient
 *     - Other: G_RunThink
 *
 * RECOVERED(UO-GAME-UNK-0145): The original source-level name for this
 * function is not known. The vmMain per-frame command calls G_RunFrame,
 * which reaches this per-entity dispatcher during the frame loop.
 */
void G_RunFrameForEntity(gentity_t *ent)
{
    /* Prevent double-processing within the same frame */
    if (ent->lastFrameNum == level.framenum) {
        return;
    }
    ent->lastFrameNum = level.framenum;

    /* Sync FL_NOCLIENT flag for non-client entities */
    if (ent->client == NULL) {
        if (ent->flags & FL_NOCLIENT) {
            ent->s.eFlags = ent->s.eFlags | EF_NODRAW;
        } else {
            ent->s.eFlags = ent->s.eFlags & ~EF_NODRAW;
        }
    }

    /* Entity timeout check. */
    if (level.time - ent->lastThinkTime > ENTITY_TIMEOUT_MS) {
        if (ent->skipTypeDispatch != 0) {
            /* Entity has custom think — free it on timeout */
            G_FreeEntity(ent);
            return;
        }
        if (ent->unlinkOnTimeout != 0) {
            /* No-respawn item pickup: clear the one-shot unlink flag. */
            ent->unlinkOnTimeout = 0;
            trap_UnlinkEntity(ent);
        }
    }

    /* Sync SVF_CAPSULE flag from entity flags */
    if (ent->s.eFlags & EF_CAPSULE) {
        ent->svFlags = ent->svFlags | SVF_CAPSULE;
    } else {
        ent->svFlags = ent->svFlags & ~SVF_CAPSULE;
    }

    /* Type-based dispatch (skipped if skipTypeDispatch is set). */
    if (ent->skipTypeDispatch) {
        return;
    }
    if (ent->s.eType == ET_MISSILE) {
        G_RunMissile(ent);
        return;
    }
    if (ent->s.eType == ET_ITEM) {
        if (ent->linkInfo) {
            G_GeneralLink(ent);
            G_RunThink(ent);
        } else {
            G_RunItem(ent);
        }
        return;
    }
    if (ent->linkedByte16d) {
        G_RunItem(ent);
        return;
    }
    if (ent->s.eType == ET_MOVER || ent->s.eType == ET_SCRIPTMOVER) {
        G_RunMover(ent);
        return;
    }
    if (ent->client) {
        G_RunClient(ent);
        return;
    }
    G_RunThink(ent);
}

/* ------------------------------------------------------------------ */
/*  0x59c21  G_RunFrame                                               */
/* ------------------------------------------------------------------ */

/*
 * Server per-frame update.  Called from vmMain GAME_RUN_FRAME.
 *
 * param_1 = current level.time in milliseconds.
 *
 * This is the spine of the server simulation loop:
 *  1. Update timing globals
 *  2. Process entity notify-watch list (script entity-change triggers)
 *  3. Run pending script threads
 *  4. Update animations, check cvar-driven bounds/viewheight changes
 *  5. Run entity think functions
 *  6. Update objectives, hudelems, vehicles to clients
 *  7. Run client end-frame
 *  8. Check teams, votes, match timeout, scoreboard
 */
void G_RunFrame(int levelTimeIn)
{
    int i;
    gentity_t *ent;
    gentity_t *ent2;
    int hadMatch;
    uint8_t notifyPassMarker;
    level_trigger_notify_watch_entry_t *watch;
    int entNum1;
    char notified[MAX_GENTITIES];

    /* ---- Timing ---- */
    level.framenum++;                         /* level.framenum++ */
    level.previousTime = level.time;          /* level.previousTime = old time */
    level.time = levelTimeIn;                 /* level.time = now */
    level.frameTime = level.time - level.previousTime; /* frame delta (msec), level.frameTime */
    bg.time = level.time;
    bg.levelFrameTime = level.time;
    bg.frameTime = level.frameTime;

    G_UpdateCvars();

    /* ---- Entity notify-watch loop ---- */
    memset(notified, 0, sizeof(notified));
    hadMatch = 0;
    notifyPassMarker = 0;

    do {
        hadMatch = 0;
        notifyPassMarker++;
        for (i = 0; i < level.notifyWatchCount; i++) {
            watch = &level.triggerNotifyWatch[i];
            entNum1 = watch->entNum1;
            ent = &g_entities[entNum1];

            if (ent->validationToken == watch->token1) {
                ent2 = &g_entities[watch->entNum2];
                if (ent2->validationToken == watch->token2) {
                    /* Tokens still match — check if already notified this pass */
                    if ((uint8_t)notified[entNum1] == notifyPassMarker) {
                        hadMatch = 1;
                        continue;
                    }
                    notified[entNum1] = (char)notifyPassMarker;
                    Scr_AddEntity(ent2);
                    Scr_Notify(ent, scr_const_trigger, 1);
                }
            }
            /* Remove entry by swapping with last */
            level.notifyWatchCount--;
            i--;
            *watch = level.triggerNotifyWatch[level.notifyWatchCount];
        }

        Scr_RunCurrentThreads();
    } while (hadMatch);

    level.notifyWatchCount = 0;

    /* ---- Animation update ---- */
    G_XAnimUpdate();
    Scr_SetTime(level.time);

    /* ---- Check bounds cvar changes ---- */
    if (level.cachedBoundsWidth != g_bounds_width.value ||
        level.cachedBoundsHeightStanding != g_bounds_height_standing.value) {
        level.cachedBoundsWidth = g_bounds_width.value;
        level.cachedBoundsHeightStanding = g_bounds_height_standing.value;
        G_SetPlayerSize();

        ent = (gentity_t *)g_entities;
        for (i = 0; i < FRAME_MAX_CLIENTS; i++, ent++) {
            if (ent->linked != 0) {
                /* Copy new bounds to entity */
                ent->mins[0] = playerMins[0];
                ent->mins[1] = playerMins[1];
                ent->mins[2] = playerMins[2];
                ent->maxs[0] = playerMaxs[0];
                ent->maxs[1] = playerMaxs[1];
                ent->maxs[2] = playerMaxs[2];

                /* Copy to client playerMins/playerMaxs/viewheights */
                ent->client->ps.playerMins[0] = ent->mins[0];
                ent->client->ps.playerMins[1] = ent->mins[1];
                ent->client->ps.playerMins[2] = ent->mins[2];
                ent->client->ps.playerMaxs[0] = ent->maxs[0];
                ent->client->ps.playerMaxs[1] = ent->maxs[1];
                ent->client->ps.playerMaxs[2] = ent->maxs[2];
                trap_LinkEntity(ent);
            }
        }
    }

    /* ---- Check viewheight cvar changes ---- */
    if (level.cachedViewheightStanding != bg_viewheight_standing.value ||
        level.cachedViewheightCrouched != bg_viewheight_crouched.value ||
        level.cachedViewheightProne != bg_viewheight_prone.value) {
        level.cachedViewheightStanding = bg_viewheight_standing.value;
        level.cachedViewheightCrouched = bg_viewheight_crouched.value;
        level.cachedViewheightProne = bg_viewheight_prone.value;

        ent = g_entities;
        for (i = 0; i < FRAME_MAX_CLIENTS; i++, ent++) {
            if (ent->linked != 0) {
                ent->client->ps.proneViewHeight = bg_viewheight_prone.integer;
                ent->client->ps.crouchViewHeight = bg_viewheight_crouched.integer;
                ent->client->ps.standViewHeight = bg_viewheight_standing.integer;
            }
        }
    }

    /* ---- Entity think loop ---- */
    ent = g_entities;
    for (i = 0; i < level.num_entities; i++, ent++) {
        if (ent->linked != 0) {
            if (ent->linkInfo != NULL) {
                G_RunFrameForEntity(ent->linkInfo->parent);
            }
            G_RunFrameForEntity(ent);
        }
    }

    /* ---- Post-entity updates ---- */
    G_UpdateObjectiveToClients();
    G_UpdateHudElemsToClients();
    G_VehicleClientThink();

    /* ---- Client end-frame loop ---- */
    ent = g_entities;
    for (i = 0; i < level.maxclients; i++, ent++) {
        if (ent->linked != 0) {
            ClientEndFrame(ent);
        }
    }

    /* ---- End-of-frame checks ---- */
    CheckTeamStatus();
    CheckVote();
    CheckMatchTimeout();
    SendScoreboardMessageToAllIntermissionClients();

    /* Debug entity listing */
    if (g_listEntity.integer != 0) {
        for (i = 0; i < (int)MAX_GENTITIES; i++) {
            G_Printf("%4i: %s\n", i,
                     SL_ConvertToString(g_entities[i].scriptClassname));
        }
        trap_Cvar_Set("g_listEntity", "0");
    }

    /* Save registered items if dirty */
    if (level.registeredItemsDirty != 0) {
        SaveRegisteredItems();
    }

    DebugDumpAnims();
}
