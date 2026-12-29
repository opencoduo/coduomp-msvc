#ifndef GAME_GLOBALS_H
#define GAME_GLOBALS_H

#include <stdint.h>
#include "recovered_game.h"
#include "bg_state.h"
#include "level_locals.h"

/*
 * Global variable declarations.
 * These are defined in the binary and accessed throughout the codebase.
 */

/* Level state */
extern level_locals_t level;
extern bgs_t bgs;
extern gentity_t g_entities[MAX_GENTITIES];
extern gclient_t g_clients[MAX_CLIENTS];

/* Background timing state */
extern bg_t bg;

/* Player bounds */
extern vec3_t playerMins;
extern vec3_t playerMaxs;

typedef struct game_cvar_table_s {
    vmCvar_t *vmCvar;
    const char *cvarName;
    const char *defaultString;
    int32_t cvarFlags;
    int32_t modificationCount;
    qboolean trackChange;
} game_cvar_table_t;

GAME_STATIC_ASSERT(game_cvar_table_size,
                   sizeof(game_cvar_table_t) == 0x18);
GAME_STATIC_ASSERT(game_cvar_table_flags_offset,
                   offsetof(game_cvar_table_t, cvarFlags) == 0x0c);
GAME_STATIC_ASSERT(game_cvar_table_modification_count_offset,
                   offsetof(game_cvar_table_t, modificationCount) == 0x10);
GAME_STATIC_ASSERT(game_cvar_table_track_change_offset,
                   offsetof(game_cvar_table_t, trackChange) == 0x14);

/* Game cvars */
extern vmCvar_t g_cheats;
extern vmCvar_t g_night;
extern vmCvar_t g_obituary;
extern vmCvar_t g_gametype;
extern vmCvar_t g_maxclients;
extern vmCvar_t g_synchronousClients;
extern vmCvar_t g_intermissionDelay;
extern vmCvar_t g_log;
extern vmCvar_t g_logSync;
extern vmCvar_t g_password;
extern vmCvar_t g_banIPs;
extern vmCvar_t g_filterBan;
extern vmCvar_t g_dedicated;
extern vmCvar_t g_speed;
extern vmCvar_t g_gravity;
extern vmCvar_t g_knockback;
extern vmCvar_t g_weaponRespawn;
extern vmCvar_t g_weaponAmmoPools;
extern vmCvar_t g_maxDroppedWeapons;
extern vmCvar_t g_inactivity;
extern vmCvar_t g_inactivityspectator;
extern vmCvar_t g_debugMove;
extern vmCvar_t g_debugProneCheck;
extern vmCvar_t g_debugProneCheckDepthCheck;
/* NOT_FROM_ORIGINAL_SOURCE: gated spectator/archive diagnostics. */
extern vmCvar_t g_debugArchiveCheck;
/* NOT_FROM_ORIGINAL_SOURCE: gated corpse clone snapshot diagnostics. */
extern vmCvar_t g_debugCorpseCheck;
/* NOT_FROM_ORIGINAL_SOURCE: gated water movement diagnostics. */
extern vmCvar_t g_debugWaterCheck;
extern vmCvar_t g_debugDamage;
extern vmCvar_t g_debugAlloc;
extern vmCvar_t g_debugBullets;
extern vmCvar_t g_motd;
extern vmCvar_t g_tracerChance;
extern vmCvar_t g_tracerChanceLMG;
extern vmCvar_t g_vehicleDrawPath;
extern vmCvar_t g_vehicleDebug;
extern vmCvar_t g_vehicleTexScrollScale;
extern vmCvar_t g_vehicleForceBulletDamage;
extern vmCvar_t g_vehicleForceGrenadeDamage;
extern vmCvar_t g_vehicleEnableCollisionDamage;
extern vmCvar_t g_vehicleTrafficStressTest;
extern vmCvar_t g_vehicleHorns;
extern vmCvar_t g_vehicleBurnTime;
extern vmCvar_t g_allowVote;
extern vmCvar_t g_allowVoteMapRestart;
extern vmCvar_t g_allowVoteMapRotate;
extern vmCvar_t g_allowVoteTypeMap;
extern vmCvar_t g_allowVoteMap;
extern vmCvar_t g_allowVoteGameType;
extern vmCvar_t g_allowVoteKick;
extern vmCvar_t g_allowVoteClientKick;
extern vmCvar_t g_allowVoteTempBanUser;
extern vmCvar_t g_allowVoteTempBanClient;
extern vmCvar_t g_allowVoteDrawFriend;
extern vmCvar_t g_allowVoteKillCam;
extern vmCvar_t g_allowVoteFriendlyFire;
extern vmCvar_t g_listEntity;
extern vmCvar_t ui_allowVote;
extern vmCvar_t ui_allowVoteMapRestart;
extern vmCvar_t ui_allowVoteMapRotate;
extern vmCvar_t ui_allowVoteTypeMap;
extern vmCvar_t ui_allowVoteMap;
extern vmCvar_t ui_allowVoteGameType;
extern vmCvar_t ui_allowVoteKick;
extern vmCvar_t ui_allowVoteClientKick;
extern vmCvar_t ui_allowVoteTempBanUser;
extern vmCvar_t ui_allowVoteTempBanClient;
extern vmCvar_t ui_allowVoteDrawFriend;
extern vmCvar_t ui_allowVoteKillCam;
extern vmCvar_t ui_allowVoteFriendlyFire;
extern vmCvar_t scr_drawfriend;
extern vmCvar_t scr_friendlyfire;
extern vmCvar_t scr_killcam;
extern vmCvar_t ui_drawfriend;
extern vmCvar_t ui_friendlyfire;
extern vmCvar_t ui_killcam;
extern vmCvar_t g_complaintlimit;
extern vmCvar_t g_voiceChatsAllowed;
extern vmCvar_t g_deadChat;
extern vmCvar_t g_developer;
extern vmCvar_t g_ScoresBanner_Allies;
extern vmCvar_t g_ScoresBanner_Axis;
/* Declared before g_ScoresBanner_None. Their adjacent COMMON slots follow this
 * header order (the later declaration takes the lower slot): retail's slots (g_ScoresBanner_None 0x201f0660,
 * g_debugShowHit 0x201f0780, read through gameCvarTable). Definition order in
 * g_main.c does not change them. */
extern vmCvar_t g_debugShowHit;
extern vmCvar_t g_ScoresBanner_None;
extern vmCvar_t g_ScoresBanner_Spectators;
extern vmCvar_t g_TeamName_Allies;
extern vmCvar_t g_TeamName_Axis;
extern vmCvar_t g_TeamColor_Allies;
extern vmCvar_t g_TeamColor_Axis;
extern vmCvar_t g_smoothClients;
extern vmCvar_t pmove_fixed;
extern vmCvar_t pmove_msec;
extern vmCvar_t g_scriptMainMenu;
extern vmCvar_t bg_viewheight_standing;
extern vmCvar_t bg_viewheight_crouched;
extern vmCvar_t bg_viewheight_prone;
extern vmCvar_t bg_ladder_yawcap;
extern vmCvar_t bg_prone_yawcap;
extern vmCvar_t bg_lmg_yawcap;
extern vmCvar_t bg_debugWeaponAnim;
extern vmCvar_t bg_debugWeaponMessages;
extern vmCvar_t bg_debugWeaponState;
extern vmCvar_t bg_bobAmplitudeStanding;
extern vmCvar_t bg_bobAmplitudeDucked;
extern vmCvar_t bg_bobAmplitudeProne;
extern vmCvar_t bg_bobMax;
extern vmCvar_t g_bounds_width;
extern vmCvar_t g_bounds_height_standing;
extern vmCvar_t g_NoScriptSpam;
extern vmCvar_t g_debugLocDamage;
extern vmCvar_t bg_debugAnim;
extern vmCvar_t g_useGear;
extern vmCvar_t g_languagewarnings;
extern vmCvar_t g_languagewarningsaserrors;
extern vmCvar_t g_dumpAnims;
extern vmCvar_t g_autoscreenshot;
extern vmCvar_t g_autodemo;
extern vmCvar_t g_timeoutsAllowed;
extern vmCvar_t g_timeoutBank;
extern vmCvar_t g_timeoutLength;
extern vmCvar_t g_timeoutRecovery;
extern vmCvar_t ui_timeoutsAllowed;
extern vmCvar_t ui_timeoutBank;
extern vmCvar_t ui_timeoutLength;
extern vmCvar_t ui_timeoutRecovery;
extern game_cvar_table_t gameCvarTable[];
extern int gameCvarTableCount;
extern uint8_t bulletPriorityMap[];
extern uint8_t riflePriorityMap[];
extern const char *modNames[];
extern const char *hintStrings[];
extern const char *eventnames[EV_MAX_EVENTS];
extern const char **pEventNamesList;
extern game_hudElem_t g_hudelems[];
extern float g_fHitLocDamageMult[];

/* Animation globals */
extern vmCvar_t bg_swingSpeed;
extern gitem_t bg_itemlist[BG_ITEMLIST_SLOT_COUNT];

/* Event system */

/* Animation data pointers */
extern bg_static_animation_table_t *bgAnimStaticTable; /* DAT_000b9008 */

/* Fields inside the `level` global use the typed level_locals_t object. */

/* Script constants. Original symbol `scr_const` is 320 bytes. */
#define SCR_CONST_COUNT 160u
typedef struct scr_const_s {
    uint16_t active;
    uint16_t air_strike;
    uint16_t allies;
    uint16_t animdone;
    uint16_t axis;
    uint16_t bodyque;
    uint16_t combat;
    uint16_t connected;
    uint16_t connecting;
    uint16_t count;
    uint16_t current;
    uint16_t crouch;
    uint16_t crowbar;
    uint16_t damage;
    uint16_t death;
    uint16_t disconnected;
    uint16_t dlight;
    uint16_t done;
    uint16_t empty;
    uint16_t enemy;
    uint16_t enemyhidden;
    uint16_t enemyvisible;
    uint16_t entity;
    uint16_t failed;
    uint16_t flamebarrel;
    uint16_t fraction;
    uint16_t func_door;
    uint16_t func_door_rotating;
    uint16_t func_rotating;
    uint16_t func_tramcar;
    uint16_t goal;
    uint16_t grenade_projectile;
    uint16_t info_notnull;
    uint16_t invisible;
    uint16_t key1;
    uint16_t key2;
    uint16_t killanimscript;
    uint16_t left;
    uint16_t misc_flak;
    uint16_t misc_mg42;
    uint16_t misc_turret;
    uint16_t misc_tagemitter;
    uint16_t mortar;
    uint16_t movedone;
    uint16_t noclass;
    uint16_t noenemy;
    uint16_t noncombat;
    uint16_t normal;
    uint16_t pistol;
    uint16_t plane_waypoint;
    uint16_t player;
    uint16_t position;
    uint16_t primary;
    uint16_t primaryb;
    uint16_t prone;
    uint16_t reached_end_node;
    uint16_t reached_wait_node;
    uint16_t reached_wait_node_threshold;
    uint16_t right;
    uint16_t rocket_projectile;
    uint16_t rotatedone;
    uint16_t sound_blend;
    uint16_t script_brushmodel;
    uint16_t script_model;
    uint16_t script_origin;
    uint16_t script_vehicle;
    uint16_t script_vehicle_corpse;
    uint16_t script_vehicle_node;
    uint16_t front_left;
    uint16_t front_right;
    uint16_t back_left;
    uint16_t back_right;
    uint16_t middle_left;
    uint16_t middle_right;
    uint16_t scriptcamera;
    uint16_t spawned;
    uint16_t spectator;
    uint16_t sprint;
    uint16_t stand;
    uint16_t surfacetype;
    uint16_t tag_engine1;
    uint16_t tag_engine2;
    uint16_t target_location;
    uint16_t target_script_trigger;
    uint16_t tempEntity;
    uint16_t muzzleEntity;
    uint16_t smokegrenade;
    uint16_t touch;
    uint16_t trigger;
    uint16_t trigger_use;
    uint16_t trigger_damage;
    uint16_t trigger_mount;
    uint16_t trigger_friendlyfire;
    uint16_t truck_cam;
    uint16_t turret_fire;
    uint16_t turret_alt_fire;
    uint16_t turret_gunner_fire;
    uint16_t turret_on_target;
    uint16_t turret_on_vistarget;
    uint16_t overheating;
    uint16_t worldspawn;
    uint16_t xmodel_airborne;
    uint16_t xmodel_wehrmacht;
    uint16_t begin;
    uint16_t dynamite;
    uint16_t explosive_indicator;
    uint16_t flamechunk;
    uint16_t follow;
    uint16_t free;
    uint16_t freed;
    uint16_t func_leaky;
    uint16_t info_player_checkpoint;
    uint16_t initialize;
    uint16_t intermission;
    uint16_t item_stamina_brandy;
    uint16_t menuresponse;
    uint16_t misc_gunner_gun;
    uint16_t misc_gunner_ring;
    uint16_t mp_info_player_deathmatch;
    uint16_t mp_info_player_intermission;
    uint16_t mp_team_alliedplayer_respawn;
    uint16_t mp_team_alliedplayer_start;
    uint16_t mp_team_axisplayer_respawn;
    uint16_t mp_team_axisplayer_start;
    uint16_t nail;
    uint16_t not_;
    uint16_t playing;
    uint16_t prox_mine;
    uint16_t reset;
    uint16_t script_mover;
    uint16_t script_multiplayer;
    uint16_t spear;
    uint16_t tag_hand;
    uint16_t tag_rider;
    uint16_t tag_ring;
    uint16_t team_CTF_blueflag;
    uint16_t team_CTF_redflag;
    uint16_t team_WOLF_checkpoint;
    uint16_t team_WOLF_objective;
    uint16_t trigger_aidoor;
    uint16_t trigger_flagonly;
    uint16_t trigger_multiple;
    uint16_t trigger_objective_info;
    uint16_t waiting_for_players;
    uint16_t no_bounce_missile;
    uint16_t zombiespit;
    uint16_t none;
    uint16_t dead;
    uint16_t auto_change;
    uint16_t manual_change;
    uint16_t freelook;
    uint16_t activated;
    uint16_t deactivated;
    uint16_t vehicle_collision;
    uint16_t vehicle_activated;
    uint16_t vehicle_deactivated;
    uint16_t vsay;
    uint16_t artillery_impact;
    uint16_t squad_alpha;
    uint16_t squad_bravo;
} scr_const_t;

GAME_STATIC_ASSERT(scr_const_size, sizeof(scr_const_t) == 320);
GAME_STATIC_ASSERT(scr_const_noclass_offset, offsetof(scr_const_t, noclass) == 88);
GAME_STATIC_ASSERT(scr_const_tempEntity_offset, offsetof(scr_const_t, tempEntity) == 168);
GAME_STATIC_ASSERT(scr_const_deactivated_offset, offsetof(scr_const_t, deactivated) == 304);
extern scr_const_t scr_const;
#define scr_const_allies (scr_const.allies)  /* DAT_00449e64 */
#define scr_const_axis (scr_const.axis)  /* DAT_00449e68 */
#define scr_const_current (scr_const.current)  /* DAT_00449e74 */
#define scr_const_crouch (scr_const.crouch)  /* DAT_00449e76 */
#define scr_const_damage (scr_const.damage)  /* DAT_00449e7a */
#define scr_const_death (scr_const.death)  /* DAT_00449e7c */
#define scr_const_empty (scr_const.empty)  /* DAT_00449e84 */
#define scr_const_entity (scr_const.entity)  /* DAT_00449e8c */
#define scr_const_flamebarrel (scr_const.flamebarrel)  /* DAT_00449e90 */
#define scr_const_fraction (scr_const.fraction)  /* DAT_00449e92 */
#define scr_const_func_door (scr_const.func_door)  /* DAT_00449e94 */
#define scr_const_func_door_rotating (scr_const.func_door_rotating)  /* DAT_00449e96 */
#define scr_const_func_rotating (scr_const.func_rotating)  /* DAT_00449e98 */
#define scr_const_func_tramcar (scr_const.func_tramcar)  /* DAT_00449e9a */
#define scr_const_grenade_projectile (scr_const.grenade_projectile)  /* DAT_00449e9e */
#define scr_const_invisible (scr_const.invisible)  /* DAT_00449ea2 */
#define scr_const_misc_flak (scr_const.misc_flak)  /* DAT_00449eac */
#define scr_const_misc_mg42 (scr_const.misc_mg42)  /* DAT_00449eae */
#define scr_const_misc_turret (scr_const.misc_turret)  /* DAT_00449eb0 */
#define scr_const_movedone (scr_const.movedone)  /* DAT_00449eb6 */
#define scr_const_noclass (scr_const.noclass)  /* DAT_00449eb8 */
#define scr_const_normal (scr_const.normal)  /* DAT_00449ebe */
#define scr_const_player (scr_const.player)  /* DAT_00449ec4 */
#define scr_const_position (scr_const.position)  /* DAT_00449ec6 */
#define scr_const_prone (scr_const.prone)  /* DAT_00449ecc */
#define scr_const_reached_end_node (scr_const.reached_end_node)  /* DAT_00449ece */
#define scr_const_reached_wait_node (scr_const.reached_wait_node)  /* DAT_00449ed0 */
#define scr_const_reached_wait_node_threshold (scr_const.reached_wait_node_threshold)  /* DAT_00449ed2 */
#define scr_const_rocket_projectile (scr_const.rocket_projectile)  /* DAT_00449ed6 */
#define scr_const_rotatedone (scr_const.rotatedone)  /* DAT_00449ed8 */
#define scr_const_sound_blend (scr_const.sound_blend)  /* DAT_00449eda */
#define scr_const_script_brushmodel (scr_const.script_brushmodel)  /* DAT_00449edc */
#define scr_const_script_model (scr_const.script_model)  /* DAT_00449ede */
#define scr_const_script_origin (scr_const.script_origin)  /* DAT_00449ee0 */
#define scr_const_script_vehicle (scr_const.script_vehicle)  /* DAT_00449ee2 */
#define scr_const_script_vehicle_corpse (scr_const.script_vehicle_corpse)  /* DAT_00449ee4 */
#define scr_const_script_vehicle_node (scr_const.script_vehicle_node)  /* DAT_00449ee6 */
#define scr_const_front_left (scr_const.front_left)  /* DAT_00449ee8 */
#define scr_const_front_right (scr_const.front_right)  /* DAT_00449eea */
#define scr_const_back_left (scr_const.back_left)  /* DAT_00449eec */
#define scr_const_back_right (scr_const.back_right)  /* DAT_00449eee */
#define scr_const_middle_left (scr_const.middle_left)  /* DAT_00449ef0 */
#define scr_const_middle_right (scr_const.middle_right)  /* DAT_00449ef2 */
#define scr_const_spectator (scr_const.spectator)  /* DAT_00449ef8 */
#define scr_const_stand (scr_const.stand)  /* DAT_00449efc */
#define scr_const_surfacetype (scr_const.surfacetype)  /* DAT_00449efe */
#define scr_const_target_location (scr_const.target_location)  /* DAT_00449f04 */
#define scr_const_tempEntity (scr_const.tempEntity)  /* DAT_00449f08 */
#define scr_const_touch (scr_const.touch)  /* DAT_00449f0e */
#define scr_const_trigger (scr_const.trigger)  /* DAT_00449f10 */
#define scr_const_trigger_use (scr_const.trigger_use)  /* DAT_00449f12 */
#define scr_const_trigger_damage (scr_const.trigger_damage)  /* DAT_00449f14 */
#define scr_const_trigger_mount (scr_const.trigger_mount)  /* DAT_00449f16 */
#define scr_const_trigger_friendlyfire (scr_const.trigger_friendlyfire)  /* DAT_00449f18 */
#define scr_const_turret_on_target (scr_const.turret_on_target)  /* DAT_00449f22 */
#define scr_const_overheating (scr_const.overheating)  /* DAT_00449f26 */
#define scr_const_begin (scr_const.begin)  /* DAT_00449f2e */
#define scr_const_intermission (scr_const.intermission)  /* DAT_00449f42 */
#define scr_const_menuresponse (scr_const.menuresponse)  /* DAT_00449f46 */
#define scr_const_playing (scr_const.playing)  /* DAT_00449f5c */
#define scr_const_team_WOLF_checkpoint (scr_const.team_WOLF_checkpoint)  /* DAT_00449f72 */
#define scr_const_trigger_objective_info (scr_const.trigger_objective_info)  /* DAT_00449f7c */
#define scr_const_no_bounce_missile (scr_const.no_bounce_missile)  /* DAT_00449f80 */
#define scr_const_none (scr_const.none)  /* DAT_00449f84 */
#define scr_const_dead (scr_const.dead)  /* DAT_00449f86 */
#define scr_const_auto_change (scr_const.auto_change)  /* DAT_00449f88 */
#define scr_const_manual_change (scr_const.manual_change)  /* DAT_00449f8a */
#define scr_const_freelook (scr_const.freelook)  /* DAT_00449f8c */
#define scr_const_activated (scr_const.activated)  /* DAT_00449f8e */
#define scr_const_deactivated (scr_const.deactivated)  /* DAT_00449f90 */
#define scr_const_vehicle_collision (scr_const.vehicle_collision)  /* DAT_00449f92 */
#define scr_const_vehicle_activated (scr_const.vehicle_activated)  /* DAT_00449f94 */
#define scr_const_vehicle_deactivated (scr_const.vehicle_deactivated)  /* DAT_00449f96 */
#define scr_const_vsay (scr_const.vsay)  /* DAT_00449f98 */
#define scr_const_artillery_impact (scr_const.artillery_impact)  /* DAT_00449f9a */
#define scr_const_squad_alpha (scr_const.squad_alpha)  /* DAT_00449f9c */
#define scr_const_squad_bravo (scr_const.squad_bravo)  /* DAT_00449f9e */

/* IP filter record; the filter table is g_svcmds.c unit storage. */
#define MAX_IP_FILTERS 1024
typedef struct ipFilter_s {
    uint32_t mask;
    uint32_t compare;
} ipFilter_t;

#endif /* GAME_GLOBALS_H */
