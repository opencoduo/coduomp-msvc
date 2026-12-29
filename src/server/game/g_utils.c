/*
 * Retail game g_utils translation unit (0x200515f0..0x20053800): functions in
 * retail address order.
 */
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "recovered_game.h"
#include "game_globals.h"
#include "level_locals.h"
#include "scr_vm.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "entity_dispatch_private.h"
#include "qcommon/info.h"
#include "reference_crt.h"
#include "g_public.h"
#include "math/q_math.h"

/* ---- declarations of the former dobj_link.c ---- */
/* External/helper names are recovered or descriptive labels. */
void Com_Printf(const char *format, ...);
void G_Error(const char *format, ...);
void G_Printf(const char *format, ...);

int G_ModelIndex(const char *modelName);
uint16_t G_GetGameId(gentity_t *ent);

void G_SafeDObjFree(gentity_t *ent);
void G_UpdateTags(gentity_t *ent, qboolean updateBoneIndex);
void G_UpdateClientInfo(gentity_t *ent);
void G_UpdateVehicleTags(gentity_t *ent);
void G_UpdateTagInfoOfChildren(gentity_t *parent,
                                      qboolean updateBoneIndex);
void G_CalcTagAxis(gentity_t *ent, int useLinkedAngles);

void G_SetOrigin(gentity_t *ent, const float *origin);
void G_SetAngle(gentity_t *ent, const float *angles);
void G_GeneralLink(gentity_t *ent);

#define LINKTO_DEFAULT_TAG ""
#define TRIGGER_MULTIPLE_CLASSNAME "trigger_multiple"
#define DOBJ_ATTACH_SLOT_COUNT 6
#define DOBJ_MODEL_COUNT_MAX 8
#define PICK_TARGET_MAX_ENTITIES 32
#define VTOS_RING_COUNT 8
#define VTOS_BUFFER_SIZE 32
#define VTOSF_BUFFER_SIZE 64

enum {
    FIXED_LINK_FULL_ANGLES,
    FIXED_LINK_YAW_ONLY,
    FIXED_LINK_KEEP_ANGLES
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

/* ---- declarations of the former fire_weapon.c ---- */
#pragma intrinsic(tan)

#define MAX_BULLET_RECURSION 12
#define WEAPON_RANDOM_SCALE 0.000030517578125f
#define WEAPON_DEBUG_BOUNDS_LEVEL -2
#define WEAPON_PROJECTILE_SPREAD_DISTANCE 16.0f
#define BULLET_TRACE_DISTANCE 10000.0f
#define WEAPON_SPREAD_PI 3.1415927f        /* Win32 binary32 0x40490fdb */
#define WEAPON_SPREAD_INV_DEGREES 0.0055555557f /* Win32 binary32 0x3bb60b61 */
#define WEAPON_MELEE_RANGE 64.0f
#define DAMAGE_FLAG_RICOCHET 0x20
#define MUZZLE_ADS_FORWARD_DISTANCE 19.0f
#define MUZZLE_MIN_VIEW_HEIGHT 8.0f
#define MUZZLE_VEHICLE_VIEW_HEIGHT 28.0f
#define MUZZLE_BOB_CYCLE_MASK 255
#define MUZZLE_BOB_CYCLE_DIVISOR 255.0f
#define MUZZLE_BOB_PHASE_TWO_PI 6.2831855f
#define MUZZLE_LADDER_JUMP_SPEED_DELAY 500


/* Functions used before their definition in retail order. */
void G_UpdateTagInfoOfChildren(gentity_t *parent, qboolean updateBoneIndex);
void G_SafeDObjFree(gentity_t *ent);
void G_EntUnlink(gentity_t *ent);
void G_CalcTagAxis(gentity_t *ent, int useLinkedAngles);
void G_SetAngle(gentity_t *ent, const float *angles);
void G_SetOrigin(gentity_t *ent, const float *origin);
void G_DObjCalcBone(gentity_t *ent, int boneIndex);
void G_FreeEntity(gentity_t *ent);


/* Retail .bss 0x200cb7d8. A unit's .bss is ordered by a hash of the
 * symbol names: CoD's later cached_models spelling
 * precedes the vtos/vtosf ring statics as retail does. */
static XModel *cached_models[CS_MODELS_COUNT];

vec3_t movedirUpAngles = {0.0f, -1.0f, 0.0f};

vec3_t movedirUp = {0.0f, 0.0f, 1.0f};

vec3_t movedirDownAngles = {0.0f, -2.0f, 0.0f};

vec3_t movedirDown = {0.0f, 0.0f, -1.0f};

/* 0x7799c G_FindConfigstringIndex */
int G_FindConfigstringIndex(const char *name, int start, int max,
                            qboolean create, const char *fieldname)
{
    int index;

    if (name == NULL || name[0] == '\0') {
        return 0;
    }

    for (index = 1; index < max; index++) {
        const char *configstring = trap_GetConfigstringConst(start + index);

        if (configstring[0] == '\0') {
            break;
        }

        if (stricmp(configstring, name) == 0) {
            return index;
        }
    }

    if (!create) {
        if (fieldname != NULL) {
            Scr_Error(va("%s \"%s\" not precached", fieldname, name));
        }
        return 0;
    }

    if (index == max) {
        G_Error("G_FindConfigstringIndex: overflow");
    }

    trap_SetConfigstring(start + index, name);
    return index;
}

/* ------------------------------------------------------------------ */
/* 0x77a8c G_LocalizedStringIndex */
int G_LocalizedStringIndex(const char *value)
{
    if (value[0] == '\0') {
        return 0;
    }

    return G_FindConfigstringIndex(
        value,
        CS_LOCALIZED_STRINGS,
        CS_LOCALIZED_STRINGS_COUNT,
        level.spawning,
        "localized string");
}

/* 0x77aed G_ShaderIndex */
int G_ShaderIndex(const char *name)
{
    return G_FindConfigstringIndex(
        name,
        CS_SHADERS,
        CS_SHADERS_COUNT,
        level.spawning,
        "shader");
}

/* 0x77b37 G_ModelIndex */
int G_ModelIndex(const char *modelName)
{
    int index;

    if (modelName[0] == '\0') {
        return 0;
    }

    for (index = 1; index < CS_MODELS_COUNT; index++) {
        const char *configstring =
            trap_GetConfigstringConst(CS_MODELS + index);

        if (configstring[0] == '\0') {
            break;
        }

        if (stricmp(configstring, modelName) == 0) {
            return index;
        }
    }

    if (level.spawning == 0) {
        Scr_Error(va("model '%s' not precached", modelName));
    }

    if (index == CS_MODELS_COUNT) {
        G_Error("G_ModelIndex: overflow");
    }

    cached_models[index] = trap_XModelGet(modelName);
    trap_SetConfigstring(CS_MODELS + index, modelName);
    return index;
}

/* 0x77c2e G_GetModel: exact original identity supplied by the UO Mac symbol. */
static XModel *G_GetModel(int modelIndex)
{
    return cached_models[modelIndex];
}

/* 0x77c4a G_ModelName */
const char *G_ModelName(int modelIndex)
{
    return trap_GetConfigstringConst(CS_MODELS + modelIndex);
}

/* 0x77c72 G_TagIndex */
int G_TagIndex(const char *tagName)
{
    return G_FindConfigstringIndex(
        tagName,
        CS_TAGS,
        CS_TAGS_COUNT,
        qtrue,
        NULL);
}

/* 0x77cb5 G_EffectIndex */
int G_EffectIndex(const char *name)
{
    return G_FindConfigstringIndex(
        name,
        CS_EFFECTS,
        CS_EFFECTS_COUNT,
        level.spawning,
        "effect");
}

/* 0x77cff G_ShellShockIndex */
int G_ShellShockIndex(const char *name)
{
    return G_FindConfigstringIndex(
        name,
        CS_SHELLSHOCKS,
        CS_SHELLSHOCKS_COUNT,
        qtrue,
        NULL);
}

/* 0x77d42 G_SoundAliasIndex */
uint8_t G_SoundAliasIndex(const char *name)
{
    return (uint8_t)G_FindConfigstringIndex(
        name,
        CS_SOUNDS,
        CS_SOUNDS_COUNT,
        qtrue,
        NULL);
}

/* 0x77d88 G_GetGameId */
uint16_t G_GetGameId(gentity_t *ent)
{
    return Scr_GetEntityId(ent->s.number, 0);
}

/* 0x77db8 G_UpdateTags */
void G_UpdateTags(gentity_t *ent, qboolean updateBoneIndex)
{
    if (ent->vehicle != NULL) {
        G_UpdateVehicleTags(ent);
    }

    G_UpdateTagInfoOfChildren(ent, updateBoneIndex);
}

/* 0x77df9 G_DObjUpdate */
void G_DObjUpdate(gentity_t *ent)
{
    DObjModel models[DOBJ_MODEL_COUNT_MAX];
    uint16_t gameId;
    int modelCount, modelIndex;

    if (ent->client != 0) {
        G_UpdateClientInfo(ent);
        return;
    }

    G_SafeDObjFree(ent);

    modelIndex = ent->modelIndex;
    if (modelIndex == 0) {
        G_UpdateTags(ent, 0);
        return;
    }

    gameId = G_GetGameId(ent);

    models[0].model = G_GetModel(modelIndex);
    models[0].tagName = 0;
    models[0].modelIndex = -modelIndex;
    models[0].ignoreCollision = 0;
    modelCount = 1;

    if (ent->s.eType == ET_GENERAL || ent->s.eType == ET_SCRIPTMOVER ||
        ent->s.eType == ET_TURRET || ent->s.eType == ET_VEHICLE ||
        ent->s.eType == ET_VEHICLE_CORPSE || ent->s.eType == ET_VEHICLE_COLLMAP) {
        ent->s.dobjModelIndex = modelIndex;
    }

    {
        int slot = 0;
        for (; slot < DOBJ_ATTACH_SLOT_COUNT; slot++) {
            modelIndex = ent->attachModelIndex[slot];

            if (modelIndex == 0) {
                continue;
            }

            models[modelCount].model = G_GetModel(modelIndex);
            models[modelCount].tagName = SL_ConvertToString(ent->attachTagIndex[slot]);
            models[modelCount].modelIndex = -modelIndex;
            models[modelCount].ignoreCollision = (ent->attachIgnoreCollision & (1 << slot)) != 0;
            modelCount++;
        }
    }

    trap_DObjCreate(models, (uint16_t)modelCount, 0, ent->s.number, gameId);
    G_UpdateTags(ent, 1);
}

/* 0x78075 G_SetModel */
void G_SetModel(gentity_t *ent, const char *modelName)
{
    if (modelName[0] == '\0') {
        ent->modelIndex = 0;
        return;
    }

    ent->modelIndex = G_ModelIndex(modelName);
}

/* 0x780bc G_EntAttach */
qboolean G_EntAttach(gentity_t *ent, const char *modelName,
                     const char *tagName, qboolean ignoreCollision)
{
    int slot;

    for (slot = 0; slot < DOBJ_ATTACH_SLOT_COUNT; slot++) {
        if (ent->attachModelIndex[slot] == 0) {
            ent->attachModelIndex[slot] = G_ModelIndex(modelName);
            ent->attachTagIndex[slot] = SL_GetLowercaseString(tagName, 0);

            if (ignoreCollision) {
                ent->attachIgnoreCollision |= (uint8_t)(1u << slot);
            }

            G_DObjUpdate(ent);
            return 1;
        }
    }

    return 0;
}

/* 0x7818a G_EntDetach */
qboolean G_EntDetach(gentity_t *ent, const char *modelName, const char *tagName)
{
    uint16_t tagStringId = SL_FindLowercaseString(tagName);
    int slot;

    if (tagStringId == 0) {
        return 0;
    }

    for (slot = 0; slot < DOBJ_ATTACH_SLOT_COUNT; slot++) {
        if (ent->attachTagIndex[slot] != tagStringId ||
            stricmp(G_ModelName(ent->attachModelIndex[slot]), modelName)) {
            continue;
        }

        ent->attachModelIndex[slot] = 0;
        Scr_SetString(&ent->attachTagIndex[slot], 0);

        for (; slot < DOBJ_ATTACH_SLOT_COUNT - 1; slot++) {
            ent->attachModelIndex[slot] = ent->attachModelIndex[slot + 1];
            ent->attachTagIndex[slot] = ent->attachTagIndex[slot + 1];

            if (ent->attachIgnoreCollision & (1 << (slot + 1))) {
                ent->attachIgnoreCollision |= 1 << slot;
            } else {
                ent->attachIgnoreCollision &= ~(1 << slot);
            }
        }

        ent->attachModelIndex[slot] = 0;
        ent->attachTagIndex[slot] = 0;
        ent->attachIgnoreCollision &= ~(1 << slot);
        G_DObjUpdate(ent);
        return 1;
    }

    return 0;
}

/* 0x78358 G_EntDetachAll */
void G_EntDetachAll(gentity_t *ent)
{
    {
        int slot = 0;
        for (; slot < DOBJ_ATTACH_SLOT_COUNT; slot++) {
            ent->attachModelIndex[slot] = 0;
            Scr_SetString(&ent->attachTagIndex[slot], 0);
        }
    }

    ent->attachIgnoreCollision = 0;
    G_DObjUpdate(ent);
}

/* 0x783c7 G_EntLinkToInternal: exact original identity supplied by the UO Mac symbol. */
static qboolean G_EntLinkToInternal(gentity_t *child, gentity_t *parent,
                                    const char *tagName)
{
    int parentTagIndex;
    gentity_t *ancestor;
    entityLinkInfo_t *linkInfo;

    G_EntUnlink(child);

    if (tagName[0]) {
        if (!trap_DObjExists(parent)) {
            return qfalse;
        }

        parentTagIndex = trap_DObjGetBoneIndex(parent, tagName);
        if (parentTagIndex < 0) {
            return qfalse;
        }
    } else {
        parentTagIndex = -1;
    }

    for (ancestor = parent; ; ancestor = ancestor->linkInfo->parent) {
        if (ancestor == child) {
            return qfalse;
        }
        if (!ancestor->linkInfo) {
            break;
        }
    }

    linkInfo = (entityLinkInfo_t *)MT_Alloc(sizeof(*linkInfo), 0x10);
    linkInfo->parent = parent;
    linkInfo->tagStringId =
        tagName[0] ? SL_GetLowercaseString(tagName, 0) : 0;
    linkInfo->nextChild = parent->firstChild;
    linkInfo->parentTagIndex = parentTagIndex;
    memset(&linkInfo->relAxis, 0, sizeof(linkInfo->relAxis));
    parent->firstChild = child;
    child->linkInfo = linkInfo;
    memset(&linkInfo->parentRelAxis, 0, sizeof(linkInfo->parentRelAxis));

    return qtrue;
}

/* 0x78540 G_EntLinkTo */
qboolean G_EntLinkTo(gentity_t *child, gentity_t *parent, const char *tagName)
{
    if (!G_EntLinkToInternal(child, parent, tagName)) {
        return qfalse;
    }

    G_CalcTagAxis(child, 0);
    return qtrue;
}

/* 0x7859b G_EntLinkToWithOffset */
qboolean G_EntLinkToWithOffset(gentity_t *child, gentity_t *parent,
                               const char *tagName,
                               const float *originOffset,
                               const float *anglesOffset)
{
    entityLinkInfo_t *linkInfo;

    if (!G_EntLinkToInternal(child, parent, tagName)) {
        return qfalse;
    }

    linkInfo = child->linkInfo;
    AnglesToAxis(anglesOffset, linkInfo->relAxis.axis);
    linkInfo->relAxis.origin[0] = originOffset[0];
    linkInfo->relAxis.origin[1] = originOffset[1];
    linkInfo->relAxis.origin[2] = originOffset[2];

    return qtrue;
}

/* 0x7862b G_EntUnlink */
void G_EntUnlink(gentity_t *ent)
{
    entityLinkInfo_t *linkInfo = ent->linkInfo;
    gentity_t *previousChild;
    gentity_t *child;

    if (linkInfo == NULL) {
        return;
    }

    G_SetOrigin(ent, ent->currentOrigin);
    G_SetAngle(ent, ent->currentAngles);

    previousChild = NULL;
    for (child = linkInfo->parent->firstChild; child != ent;
         child = child->linkInfo->nextChild) {
        previousChild = child;
    }

    if (previousChild != NULL) {
        previousChild->linkInfo->nextChild = linkInfo->nextChild;
    } else {
        linkInfo->parent->firstChild = linkInfo->nextChild;
    }

    ent->linkInfo = NULL;
    Scr_SetString(&linkInfo->tagStringId, 0);
    MT_Free(linkInfo, sizeof(*linkInfo));
}

/* 0x78723 G_EntIsLinkedTo */
qboolean G_EntIsLinkedTo(gentity_t *child, gentity_t *parent)
{
    if (child->linkInfo != NULL && child->linkInfo->parent == parent) {
        return qtrue;
    }

    return qfalse;
}

/* 0x78758 G_UpdateTagInfo */
void G_UpdateTagInfo(gentity_t *ent, qboolean updateBoneIndex)
{
    entityLinkInfo_t *linkInfo = ent->linkInfo;

    if (linkInfo->tagStringId != 0) {
        if (updateBoneIndex) {
            linkInfo->parentTagIndex =
                trap_DObjGetBoneIndex(linkInfo->parent,
                                      SL_ConvertToString(linkInfo->tagStringId));
            if (linkInfo->parentTagIndex >= 0) {
                return;
            }
        }

        G_EntUnlink(ent);
    } else {
        linkInfo->parentTagIndex = -1;
    }
}

/* 0x787d6 G_UpdateTagInfoOfChildren */
void G_UpdateTagInfoOfChildren(gentity_t *parent, qboolean updateBoneIndex)
{
    gentity_t *child = parent->firstChild;

    while (child != NULL) {
        gentity_t *nextChild = child->linkInfo->nextChild;

        G_UpdateTagInfo(child, updateBoneIndex);
        child = nextChild;
    }
}

/* 0x7882b G_CalcTagParentAxis */
void G_CalcTagParentAxis(gentity_t *child, matrix43_t *outAxis)
{
    entityLinkInfo_t *linkInfo = child->linkInfo;
    gentity_t *parent = linkInfo->parent;

    if (linkInfo->parentTagIndex >= 0) {
    float *matrixArray;

        matrix43_t parentAxis;

        AnglesToAxis(parent->currentAngles, parentAxis.axis);
        parentAxis.origin[0] = parent->currentOrigin[0];
        parentAxis.origin[1] = parent->currentOrigin[1];
        parentAxis.origin[2] = parent->currentOrigin[2];

        G_DObjCalcBone(parent, linkInfo->parentTagIndex);
        matrixArray = trap_DObjGetMatrixArray(parent);

        DObjSkelMatrixMultiply43(
            (const DObjSkelMat *)(const void *)&matrixArray[
                linkInfo->parentTagIndex * 16],
            &parentAxis, outAxis);
    } else {
        AnglesToAxis(parent->currentAngles, outAxis->axis);
        outAxis->origin[0] = parent->currentOrigin[0];
        outAxis->origin[1] = parent->currentOrigin[1];
        outAxis->origin[2] = parent->currentOrigin[2];
    }
}

/* 0x78930 G_CalcTagParentRelAxis */
void G_CalcTagParentRelAxis(gentity_t *child, matrix43_t *outAxis)
{
    matrix43_t parentAxis;
    entityLinkInfo_t *linkInfo = child->linkInfo;

    G_CalcTagParentAxis(child, &parentAxis);
    MatrixMultiply43(&linkInfo->parentRelAxis, &parentAxis, outAxis);
}

/* 0x78982 G_CalcTagAxis */
void G_CalcTagAxis(gentity_t *ent, int useLinkedAngles)
{
    matrix43_t inverseParentAxis;
    matrix43_t parentAxis;
    matrix43_t localAxis;
    entityLinkInfo_t *linkInfo;

    G_CalcTagParentAxis(ent, &parentAxis);
    AnglesToAxis(ent->currentAngles, localAxis.axis);
    linkInfo = ent->linkInfo;

    if (useLinkedAngles) {
        /* C99 cannot add element qualification through the axis_t array
         * typedef implicitly; MatrixTranspose retains a read-only input. */
        MatrixTranspose((const vec_t (*)[3])parentAxis.axis,
                        inverseParentAxis.axis);
        MatrixMultiply(localAxis.axis,
                       inverseParentAxis.axis,
                       linkInfo->relAxis.axis);
    } else {
        MatrixInverseOrthogonal43(&parentAxis, &inverseParentAxis);
        localAxis.origin[0] = ent->currentOrigin[0];
        localAxis.origin[1] = ent->currentOrigin[1];
        localAxis.origin[2] = ent->currentOrigin[2];
        MatrixMultiply43(&localAxis, &inverseParentAxis,
                         &linkInfo->relAxis);
    }
}

/* 0x78a69 G_SetFixedLink */
void G_SetFixedLink(gentity_t *ent, int mode)
{
    matrix43_t parentAxis;
    matrix43_t linkedAxis;
    entityLinkInfo_t *linkInfo;

    G_CalcTagParentAxis(ent, &parentAxis);
    linkInfo = ent->linkInfo;

    switch (mode) {
    case FIXED_LINK_FULL_ANGLES:
        MatrixMultiply43(&linkInfo->relAxis, &parentAxis, &linkedAxis);
        ent->currentOrigin[0] = linkedAxis.origin[0];
        ent->currentOrigin[1] = linkedAxis.origin[1];
        ent->currentOrigin[2] = linkedAxis.origin[2];
        /* C99 multidimensional-array qualifier bridge; the input axis is
         * not modified by AxisToAngles. */
        AxisToAngles((const vec_t (*)[3])linkedAxis.axis,
                     ent->currentAngles);
        break;
    case FIXED_LINK_YAW_ONLY:
        MatrixMultiply43(&linkInfo->relAxis, &parentAxis, &linkedAxis);
        ent->currentOrigin[0] = linkedAxis.origin[0];
        ent->currentOrigin[1] = linkedAxis.origin[1];
        ent->currentOrigin[2] = linkedAxis.origin[2];
        ent->currentAngles[1] = vectoyaw(linkedAxis.axis[0]);
        break;
    case FIXED_LINK_KEEP_ANGLES:
        MatrixTransformVector43(linkInfo->relAxis.origin,
                                &parentAxis, linkedAxis.origin);
        ent->currentOrigin[0] = linkedAxis.origin[0];
        ent->currentOrigin[1] = linkedAxis.origin[1];
        ent->currentOrigin[2] = linkedAxis.origin[2];
        break;
    }
}

/* ------------------------------------------------------------------ */
/*  0x78bc8  G_GeneralLink                                            */
/* ------------------------------------------------------------------ */

/*
 * Apply full matrix link transform to a linked entity.
 *
 * Called by G_RunFrameForEntity for linked entities (those with linkInfo)
 * and by Think_GeneralLink (the periodic link maintenance think function).
 *
 * Uses G_SetFixedLink mode 0 (full matrix link) to compute the entity's
 * world position from its parent's transform and the stored relative
 * transform in linkInfo.
 */
void G_GeneralLink(gentity_t *ent)
{
    G_SetFixedLink(ent, 0);
    G_SetOrigin(ent, ent->currentOrigin);
    G_SetAngle(ent, ent->currentAngles);
    ent->s.pos.trType = TR_INTERPOLATE;
    ent->s.apos.trType = TR_INTERPOLATE;
    trap_LinkEntity(ent);
}

/* 0x78c40 Think_GeneralLink */
void Think_GeneralLink(gentity_t *ent)
{
    ent->nextthink = level.time + 50;

    if (ent->linkInfo != NULL) {
        G_GeneralLink(ent);
    }
}

/* 0x78c87 G_SafeDObjFree */
void G_SafeDObjFree(gentity_t *ent)
{
    trap_SafeDObjFree(ent->s.number, qfalse);
}

/* 0x78cb4 G_DObjUpdateServerTime */
int G_DObjUpdateServerTime(gentity_t *ent, int notify)
{
    /* 0x78cd3: stock fild keeps frameTime exact in the 80-bit register
     * through the multiply, then rounds once for the float argument;
     * casting frameTime to float before the multiply would add an
     * intermediate rounding under -std=c99. */
    return trap_DObjUpdateServerTime(
        ent,
        level.frameTime * 0.001f,
        notify);
}

/* 0x78cf6 G_DObjSetLocalTagInternal */
static void G_DObjSetLocalTagInternal(gentity_t *ent, const float *origin,
                                      const float *angles, int boneIndex)
{
    float yawQuat[4];
    float pitchQuat[4];
    float rollQuat[4];
    float pitchYawQuat[4];
    DObjAnimMat *rotTrans = &trap_DObjGetRotTransArray(ent)[boneIndex];

    YawToQuaternion(angles[1], yawQuat);
    PitchToQuaternion(angles[0], pitchQuat);
    RollToQuaternion(angles[2], rollQuat);
    QuatMultiply(pitchQuat, yawQuat, pitchYawQuat);
    QuatMultiply(rollQuat, pitchYawQuat, rotTrans->quat);
    rotTrans->accumulatedWeight = 0.0f;
    rotTrans->translation[0] = origin[0];
    rotTrans->translation[1] = origin[1];
    rotTrans->translation[2] = origin[2];
}

/* 0x78dcc G_DObjSetLocalBoneIndex */
qboolean G_DObjSetLocalBoneIndex(gentity_t *ent, uint32_t *partBits,
                                 int boneIndex, const float *origin,
                                 const float *angles)
{
    if (!trap_DObjSetRotTransIndex(ent, partBits, boneIndex)) {
        return qfalse;
    }

    G_DObjSetLocalTagInternal(ent, origin, angles, boneIndex);
    return qtrue;
}

/* 0x78e34 G_DObjSetLocalTag */
qboolean G_DObjSetLocalTag(gentity_t *ent, uint32_t *partBits,
                           const char *tagName, const float *origin,
                           const float *angles)
{
    int boneIndex = trap_DObjGetBoneIndex(ent, tagName);

    if (boneIndex < 0) {
        return qfalse;
    }
    if (!trap_DObjSetRotTransIndex(ent, partBits, boneIndex)) {
        return qfalse;
    }

    G_DObjSetLocalTagInternal(ent, origin, angles, boneIndex);
    return qtrue;
}

/* 0x78ec0 G_DObjSetControlTagAngles */
qboolean G_DObjSetControlTagAngles(gentity_t *ent, uint32_t *partBits,
                                   const char *tagName, const float *angles)
{
    int boneIndex = trap_DObjGetBoneIndex(ent, tagName);

    if (boneIndex < 0) {
        return qfalse;
    }
    if (!trap_DObjSetControlRotTransIndex(ent, partBits, boneIndex)) {
        return qfalse;
    }

    G_DObjSetLocalTagInternal(ent, vec3_origin, angles, boneIndex);
    return qtrue;
}

/* 0x78f4f G_DObjCalcPose */
void G_DObjCalcPose(gentity_t *ent)
{
    uint32_t partBits[4];

    memset(partBits, 0xff, sizeof(partBits));
    if (!trap_DObjCreateSkelForBones(ent, partBits)) {
        trap_DObjCalcAnim(ent, partBits);
        if (ent->controller != NULL) {
            ent->controller(ent, partBits);
        }
        trap_DObjCalcSkel(ent, partBits);
    }
}

/* 0x78fe2 G_DObjCalcBone */
void G_DObjCalcBone(gentity_t *ent, int boneIndex)
{
    uint32_t partBits[4];

    if (!trap_DObjCreateSkelForBone(ent, boneIndex)) {
        trap_DObjGetHierarchyBits(ent, boneIndex, partBits);
        trap_DObjCalcAnim(ent, partBits);
        if (ent->controller != NULL) {
            ent->controller(ent, partBits);
        }
        trap_DObjCalcSkel(ent, partBits);
    }
}

/* 0x79073 G_DObjGetLocalBoneIndexMatrix */
/* Retail 0x528f0 (raw-equal); Mac game_mp names it G_DObjGetLocalBoneIndexMatrix. */
DObjSkelMat *G_DObjGetLocalBoneIndexMatrix(gentity_t *ent, int boneIndex)
{
    DObjSkelMat *matrices;

    G_DObjCalcBone(ent, boneIndex);
    matrices = (DObjSkelMat *)trap_DObjGetMatrixArray(ent);
    return &matrices[boneIndex];
}

/* 0x790b4 G_DObjGetWorldBoneIndexMatrix */
void G_DObjGetWorldBoneIndexMatrix(gentity_t *ent, int boneIndex,
                                   DObjSkelMat *outMatrix)
{
    matrix43_t entityAxis;
    const DObjSkelMat *localMatrix =
        G_DObjGetLocalBoneIndexMatrix(ent, boneIndex);

    AnglesToAxis(ent->currentAngles, entityAxis.axis);
    entityAxis.origin[0] = ent->currentOrigin[0];
    entityAxis.origin[1] = ent->currentOrigin[1];
    entityAxis.origin[2] = ent->currentOrigin[2];
    /* Windows identity: uo_game_mp_x86.dll composes here through the padded
     * body at 0x20017b80 (its only two callers are this function pair) —
     * bone-first, matching the Linux module.  See DObjSkel2MatrixMultiply43. */
    DObjSkel2MatrixMultiply43(localMatrix, &entityAxis, outMatrix);
}

/* 0x79135 G_DObjGetLocalTagMatrix */
DObjSkelMat *G_DObjGetLocalTagMatrix(gentity_t *ent, const char *tagName)
{
    int boneIndex = trap_DObjGetBoneIndex(ent, tagName);

    if (boneIndex < 0) {
        return NULL;
    }

    G_DObjCalcBone(ent, boneIndex);
    return (DObjSkelMat *)trap_DObjGetMatrixArray(ent) + boneIndex;
}

/* 0x791a0 G_DObjGetWorldTagMatrix */
qboolean G_DObjGetWorldTagMatrix(gentity_t *ent, const char *tagName,
                                 DObjSkelMat *outMatrix)
{
    matrix43_t entityAxis;
    const DObjSkelMat *localMatrix = G_DObjGetLocalTagMatrix(ent, tagName);

    if (localMatrix == NULL) {
        return qfalse;
    }

    AnglesToAxis(ent->currentAngles, entityAxis.axis);
    entityAxis.origin[0] = ent->currentOrigin[0];
    entityAxis.origin[1] = ent->currentOrigin[1];
    entityAxis.origin[2] = ent->currentOrigin[2];
    /* Windows identity: uo_game_mp_x86.dll composes here through the padded
     * body at 0x20017b80 (its only two callers are this function pair) —
     * bone-first, matching the Linux module.  See DObjSkel2MatrixMultiply43. */
    DObjSkel2MatrixMultiply43(localMatrix, &entityAxis, outMatrix);
    return qtrue;
}

/* 0x7923a G_Find */
gentity_t *G_Find(gentity_t *from, size_t fieldOffset, uint16_t match)
{
    if (from == NULL) {
        from = g_entities;
    } else {
        from++;
    }

    for (; from < g_entities + level.num_entities; from++) {
    uint16_t value;

        if (!from->linked) {
            continue;
        }
        value = *(uint16_t *)(void *)&((uint8_t *)from)[fieldOffset];

        if (value != 0 && value == match) {
            return from;
        }
    }

    return NULL;
}

/* 0x792db G_FindStr */
gentity_t *G_FindStr(gentity_t *from, size_t fieldOffset, const char *match)
{
    if (from == NULL) {
        from = g_entities;
    } else {
        from++;
    }

    for (; from < g_entities + level.num_entities; from++) {
    const char *value;

        if (!from->linked) {
            continue;
        }
        value =
            *(const char **)(void *)&((uint8_t *)from)[fieldOffset];

        if (value != NULL && Q_stricmp(value, match) == 0) {
            return from;
        }
    }

    return NULL;
}

/* 0x7937f G_PickTarget */
gentity_t *G_PickTarget(uint16_t targetname)
{
    gentity_t *choices[PICK_TARGET_MAX_ENTITIES];
    gentity_t *ent = NULL;
    int count = 0;

    if (targetname == 0) {
        return NULL;
    }

    while ((ent = G_Find(ent, offsetof(gentity_t, targetname), targetname)) != NULL) {
        choices[count++] = ent;
        if (count == PICK_TARGET_MAX_ENTITIES) {
            break;
        }
    }

    if (count == 0) {
        G_Printf("G_PickTarget: target %s not found\n",
                 SL_ConvertToString(targetname));
        return NULL;
    }

    return choices[rand() % count];
}

/* 0x79467 vtos */
const char *vtos(const float *value)
{
    /* Quake 3's function-local ring (retail .bss 0x200cbbdc, 0x200cbbe0). */
    static int index;
    static char str[VTOS_RING_COUNT][VTOS_BUFFER_SIZE];
    char *buffer = str[index];

    index = (index + 1) & (VTOS_RING_COUNT - 1);
    Com_sprintf(buffer, VTOS_BUFFER_SIZE, "(%i %i %i)",
                (int)value[0], (int)value[1], (int)value[2]);
    return buffer;
}

/* 0x79507 vtosf */
const char *vtosf(const float *value)
{
    /* vtos's ring shape (retail .bss 0x200cbbd8, 0x200cbce0). */
    static int index;
    static char str[VTOS_RING_COUNT][VTOSF_BUFFER_SIZE];
    char *buffer = str[index];

    index = (index + 1) & (VTOS_RING_COUNT - 1);
    Com_sprintf(buffer, VTOSF_BUFFER_SIZE, "(%f %f %f)",
                (double)value[0],
                (double)value[1],
                (double)value[2]);
    return buffer;
}

/* 0x79586 G_SetMovedir */
void G_SetMovedir(float *angles, float *movedir)
{
    if (angles[0] == movedirUpAngles[0] && angles[1] == movedirUpAngles[1] &&
        angles[2] == movedirUpAngles[2]) {
        movedir[0] = movedirUp[0];
        movedir[1] = movedirUp[1];
        movedir[2] = movedirUp[2];
    } else if (angles[0] == movedirDownAngles[0] && angles[1] == movedirDownAngles[1] &&
               angles[2] == movedirDownAngles[2]) {
        movedir[0] = movedirDown[0];
        movedir[1] = movedirDown[1];
        movedir[2] = movedirDown[2];
    } else {
        AngleVectors(angles, movedir, NULL, NULL);
    }

    angles[0] = angles[1] = angles[2] = 0.0f;
}

/* ------------------------------------------------------------------ */
/*  0x796ce  G_InitGentity                                            */
/* ------------------------------------------------------------------ */

/*
 * Initialize a newly allocated entity to default state.
 *
 * Sets the entity number, clears classname, sets passEntityNum to
 * ENTITYNUM_NONE, and initializes other default values.
 *
 * RECOVERED(UO-GAME-UNK-0169): Entity number is calculated from pointer
 * arithmetic against g_entities base. The classname is set to an empty
 * string.
 */
void G_InitGentity(gentity_t *ent)
{
    int entityIndex;

    ent->linked = 1;

    /* Set classname to empty string */
    Scr_SetString(&ent->scriptClassname, scr_const_noclass);

    /* Calculate entity index from pointer */
    entityIndex = (int)(ent - g_entities);

    /* Set entity number */
    ent->s.number = entityIndex;

    ent->passEntityNum = ENTITYNUM_NONE;

    /* Clear lastThinkTime */
    ent->lastThinkTime = 0;

    /* Clear skipTypeDispatch */
    ent->skipTypeDispatch = 0;

    ent->parentEntityNum = ENTITYNUM_NONE;
}

gentity_t *G_Spawn(void)
{
    gentity_t *ent = level.freeListHead;

    /* Try to allocate from free list */
    if (ent == NULL) {
        /* Free list is empty, extend entity array */
        if (level.num_entities == MAX_SPAWNED_ENTITIES) {
            /* Entity limit reached - dump all entities for debugging */
            int i;
            for (i = 0; i < level.num_entities; i++) {
                gentity_t *e = &g_entities[i];
                const char *classname;

                if (e->scriptClassname != 0) {
                    classname = SL_ConvertToString(e->scriptClassname);
                } else {
                    classname = "";
                }

                G_Printf("%4i: '%s', origin: %f %f %f\n",
                        i, classname,
                        e->currentOrigin[0],
                        e->currentOrigin[1],
                        e->currentOrigin[2]);
            }
            G_Error("G_Spawn: no free entities");
        }

        /* Allocate next entity from array */
        ent = &level.gentities[level.num_entities];
        level.num_entities++;

        /* Notify engine of new entity count */
        trap_LocateGameData(level.gentities, level.num_entities,
                            sizeof(level.gentities[0]), &level.clients[0].ps,
                            sizeof(level.clients[0]));
    } else {
        /* Take entity from free list */
        /* Update free list head */
        level.freeListHead = level.freeListHead->nextFree;
        if (level.freeListHead == NULL) {
            level.freeListTail = NULL;
        }

        /* Clear nextFree pointer */
        ent->nextFree = NULL;
    }

    /* Initialize the entity */
    G_InitGentity(ent);

    return ent;
}

/* ------------------------------------------------------------------ */
/*  0x79937  G_SpawnPlayerClone                                       */
/* ------------------------------------------------------------------ */

/*
 * Allocate one of the eight reserved player clone entities.
 *
 * Clone slots occupy entity indexes 64..71. The cursor is advanced modulo 8.
 * If the selected clone is currently in use, it is freed before being
 * reinitialized. The preserved state flag bit is toggled to force clients to
 * observe a fresh clone state on slot reuse.
 */
gentity_t *G_SpawnPlayerClone(void)
{
    gentity_t *clone = &level.gentities[PLAYER_CLONE_ENTITYNUM_BASE + level.playerCloneCursor];
    uint32_t flags;

    level.playerCloneCursor = (level.playerCloneCursor + 1) % PLAYER_CLONE_COUNT;
    flags = (clone->s.eFlags & PLAYER_CLONE_TOGGLE_S_FLAG) ^ PLAYER_CLONE_TOGGLE_S_FLAG;

    if (clone->linked != 0) {
        G_FreeEntity(clone);
    }

    G_InitGentity(clone);
    clone->s.eFlags = flags;

    return clone;
}

/* ------------------------------------------------------------------ */
/*  0x79a06  G_FreeEntityRefs                                         */
/* ------------------------------------------------------------------ */

/*
 * Clear references to an entity that is being freed.
 *
 * The cleanup covers active entity references, ownership/pass-entity links,
 * ground links, client look-at targets, vehicle-owned references, and the
 * dropped item slot table.
 */
void G_FreeEntityRefs(gentity_t *ent)
{
    int entNum = ent->s.number;

    {
        int i = 0;
        for (; i < level.num_entities; i++) {
            gentity_t *check = &g_entities[i];

            if (check->linked == 0) {
                continue;
            }

            if (check->entityRef == ent) {
                check->entityRef = NULL;
            }

            if (check->passEntityNum == entNum) {
                check->passEntityNum = ENTITYNUM_NONE;
                if (check->s.eType == ET_TURRET) {
                    check->activeState = 0;
                }
            }

            if (check->s.groundEntityNum == entNum) {
                check->s.groundEntityNum = ENTITYNUM_NONE;
            }
        }
    }

    {
        int i = 0;
        for (; i < MAX_CLIENTS; i++) {
            gentity_t *player = &g_entities[i];

            if (player->linked != 0 &&
                player->client->lookAtEntity == ent) {
                player->client->lookAtEntity = NULL;
            }
        }
    }

    G_FreeVehicleRefs(ent);

    {
        int i = 0;
        for (; i < DROPPED_WEAPON_SLOT_COUNT; i++) {
            if (level.droppedWeaponSlots[i] == ent) {
                level.droppedWeaponSlots[i] = NULL;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x79b77  G_FreeEntity                                             */
/* ------------------------------------------------------------------ */

/*
 * Free a game entity, returning it to the free list if eligible.
 *
 * Unlinks the entity from its parent and children, unlinks from the world,
 * frees its DObj, entity refs, turret/vehicle subsystems, and script data.
 * The entity struct is zeroed except for the generation counter (validationToken)
 * which is incremented to invalidate stale references.
 *
 * Entities beyond the reserved MAX_CLIENTS+8 slots are
 * added to the free list for reuse by G_Spawn.
 */
void G_FreeEntity(gentity_t *ent)
{
    int generation;

    /* Unlink from parent and all children */
    G_EntUnlink(ent);
    while (ent->firstChild != NULL) {
        G_EntUnlink(ent->firstChild);
    }

    /* Unlink from world and free engine resources */
    trap_UnlinkEntity(ent);
    trap_SafeDObjFree(ent->s.number, 1);
    G_FreeEntityRefs(ent);

    /* Free subsystem-specific data */
    if (ent->turretState != NULL) {
        G_FreeTurret(ent);
    }
    if (ent->vehicle != NULL) {
        G_FreeVehicle(ent);
    }
    Scr_FreeEntity(ent);

    /* Preserve generation counter, zero the rest */
    generation = ent->validationToken;
    memset(ent, 0, sizeof(*ent));

    /* Add to free list if beyond reserved slots */
    {
        int entityIndex = (int)(ent - level.gentities);
        if (entityIndex >= ENTITY_FIRST_DYNAMIC_INDEX) {
            if (level.freeListTail != NULL) {
                level.freeListTail->nextFree = ent;
            } else {
                level.freeListHead = ent;
            }
            level.freeListTail = ent;
            ent->nextFree = NULL;
        }
    }

    /* Increment generation to invalidate stale references */
    ent->validationToken = generation + 1;
}

/* ------------------------------------------------------------------ */
/*  0x79cba  G_TempEntity                                             */
/* ------------------------------------------------------------------ */

/*
 * Create a temporary entity for visual effects.
 *
 * Allocates a new entity, sets its type to ET_EVENTS + event, sets
 * classname to "tempEntity", and initializes timing fields. The entity
 * will be automatically freed after its lifetime expires.
 *
 * RECOVERED(UO-GAME-UNK-0170): Temporary entities use event types offset
 * by the event entity-type base. The classname is set to "tempEntity".
 * Origin coordinates are truncated to integers.
 */
gentity_t *G_TempEntity(const float *origin, int event)
{
    gentity_t *ent;
    vec3_t roundedOrigin;

    /* Allocate new entity */
    ent = G_Spawn();

    /* Set entity type to event type */
    ent->s.eType = event + ET_EVENTS;

    /* Set classname to "tempEntity" */
    Scr_SetString(&ent->scriptClassname, scr_const_tempEntity);

    /* Set timing fields to current time */
    ent->lastThinkTime = level.time;
    ent->eventTime2 = level.time;

    /* Set skipTypeDispatch flag */
    ent->skipTypeDispatch = 1;

    /* Truncate origin coordinates to integers, matching stock x87 fistp conversion. */
    roundedOrigin[0] = origin[0];
    roundedOrigin[1] = origin[1];
    roundedOrigin[2] = origin[2];
    roundedOrigin[0] = (float)(int)roundedOrigin[0];
    roundedOrigin[1] = (float)(int)roundedOrigin[1];
    roundedOrigin[2] = (float)(int)roundedOrigin[2];

    /* Set entity origin */
    G_SetOrigin(ent, roundedOrigin);

    /* Link entity to world */
    trap_LinkEntity(ent);

    return ent;
}

/* ------------------------------------------------------------------ */
/*  0x79dd9  G_KillBox                                                */
/* ------------------------------------------------------------------ */

void G_KillBox(gentity_t *ent)
{
    int entityNums[KILLBOX_MAX_ENTITIES];
    vec3_t mins;
    vec3_t maxs;
    int count;

    mins[0] = ent->client->ps.psOrigin[0] + ent->mins[0];
    mins[1] = ent->client->ps.psOrigin[1] + ent->mins[1];
    mins[2] = ent->client->ps.psOrigin[2] + ent->mins[2];
    maxs[0] = ent->client->ps.psOrigin[0] + ent->maxs[0];
    maxs[1] = ent->client->ps.psOrigin[1] + ent->maxs[1];
    maxs[2] = ent->client->ps.psOrigin[2] + ent->maxs[2];

    count = trap_EntitiesInBox(mins, maxs, entityNums, KILLBOX_MAX_ENTITIES,
                               CONTENTS_BODY);
    {
        int i = 0;
        for (; i < count; i++) {
            gentity_t *hit = &g_entities[entityNums[i]];

            if (hit->client != NULL && hit->linkedState != 0) {
                G_Damage(hit, ent, ent, NULL, NULL, KILLBOX_DAMAGE,
                         DAMAGE_NO_PROTECTION, MOD_TELEFRAG, HITLOC_NONE);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x79f7a  G_AddPredictableEvent                                    */
/* ------------------------------------------------------------------ */

void G_AddPredictableEvent(gentity_t *ent, int event, int eventParm)
{
    if (ent->client != NULL) {
        BG_AddPredictableEventToPlayerstate(event, eventParm, &ent->client->ps);
    }
}

/* ------------------------------------------------------------------ */
/*  0x79fbf  G_AddEvent                                               */
/* ------------------------------------------------------------------ */

void G_AddEvent(gentity_t *ent, int event, int eventParm)
{
    if (ent->client != NULL) {
        ent->client->ps.events[ent->client->ps.eventIndex & EVENT_RING_MASK] = event;
        ent->client->ps.eventParms[ent->client->ps.eventIndex & EVENT_RING_MASK] = eventParm;
        ent->client->ps.eventIndex++;
    } else {
        ent->s.events[ent->s.eventCount & EVENT_RING_MASK] = event;
        ent->s.eventParms[ent->s.eventCount & EVENT_RING_MASK] = eventParm;
        ent->s.eventCount++;
    }

    ent->lastThinkTime = level.time;
    ent->eventTime2 = level.time;
}

/* ------------------------------------------------------------------ */
/*  0x7a09d  G_PlaySoundAliasAtPoint                                  */
/* ------------------------------------------------------------------ */

gentity_t *G_PlaySoundAliasAtPoint(const float *origin, uint8_t soundAlias)
{
    gentity_t *ent;

    if (soundAlias != 0) {
        ent = G_TempEntity(origin, EV_SOUND_ALIAS);
        ent->s.tempEffectId = soundAlias;
        return ent;
    } else {
        return NULL;
    }
}

/* ------------------------------------------------------------------ */
/*  0x7a0f6  G_PlaySoundAlias                                         */
/* ------------------------------------------------------------------ */

/*
 * Play a sound alias on an entity by adding a sound event.
 *
 * RECOVERED(UO-GAME-UNK-0176): Sound alias is added as event EV_SOUND_ALIAS (0xb1).
 */
void G_PlaySoundAlias(gentity_t *ent, uint8_t soundAlias)
{
    if (soundAlias != 0) {
        G_AddEvent(ent, EV_SOUND_ALIAS, soundAlias);
    }
}

/* ------------------------------------------------------------------ */
/*  0x7a135  G_AnimScriptSound                                        */
/* ------------------------------------------------------------------ */

void G_AnimScriptSound(int entityNum, const char *soundAliasName)
{
    gentity_t *ent = &g_entities[entityNum];

    G_PlaySoundAlias(ent, G_SoundAliasIndex(soundAliasName));
}

/* ------------------------------------------------------------------ */
/*  0x7a17a  G_SetOrigin                                              */
/* ------------------------------------------------------------------ */

/*
 * Set entity origin and reset position trajectory.
 *
 * Updates both the trajectory base (pos.trBase) and current position
 * (currentOrigin). Zeros out the trajectory type, time, and delta
 * to make the entity stationary at the new position.
 */
void G_SetOrigin(gentity_t *ent, const float *origin)
{
    /* Keep lane order and reread the input after resetting the trajectory; it may alias the entity. */
    /* Set trajectory base */
    ent->s.pos.trBase[0] = origin[0];
    ent->s.pos.trBase[1] = origin[1];
    ent->s.pos.trBase[2] = origin[2];

    /* Reset trajectory to stationary */
    ent->s.pos.trType = TR_STATIONARY;
    ent->s.pos.trTime = 0;
    ent->s.pos.trDuration = 0;
    ent->s.pos.trDelta[2] = 0.0f;
    ent->s.pos.trDelta[1] = 0.0f;
    ent->s.pos.trDelta[0] = 0.0f;

    /* Update current position */
    ent->currentOrigin[0] = origin[0];
    ent->currentOrigin[1] = origin[1];
    ent->currentOrigin[2] = origin[2];
}

/* ------------------------------------------------------------------ */
/*  0x7a21b  G_SetAngle                                               */
/* ------------------------------------------------------------------ */

/*
 * Set entity angles and reset angle trajectory.
 *
 * Updates both the angle trajectory base (apos.trBase) and current
 * angles (currentAngles). Zeros out the trajectory type, time, and
 * delta to make the entity stationary at the new angles.
 */
void G_SetAngle(gentity_t *ent, const float *angles)
{
    /* Keep lane order and reread the input after resetting the trajectory; it may alias the entity. */
    /* Set angle trajectory base */
    ent->s.apos.trBase[0] = angles[0];
    ent->s.apos.trBase[1] = angles[1];
    ent->s.apos.trBase[2] = angles[2];

    /* Reset angle trajectory to stationary */
    ent->s.apos.trType = TR_STATIONARY;
    ent->s.apos.trTime = 0;
    ent->s.apos.trDuration = 0;
    ent->s.apos.trDelta[2] = 0.0f;
    ent->s.apos.trDelta[1] = 0.0f;
    ent->s.apos.trDelta[0] = 0.0f;

    /* Update current angles */
    ent->currentAngles[0] = angles[0];
    ent->currentAngles[1] = angles[1];
    ent->currentAngles[2] = angles[2];
}

/* ------------------------------------------------------------------ */
/*  0x7a2bc infront                                                   */
/* ------------------------------------------------------------------ */

qboolean infront(gentity_t *self, gentity_t *other)
{
    vec3_t forward;
    vec3_t dir;
    float dot;

    AngleVectors(self->currentAngles, forward, NULL, NULL);
    dir[0] = other->currentOrigin[0] - self->currentOrigin[0];
    dir[1] = other->currentOrigin[1] - self->currentOrigin[1];
    dir[2] = other->currentOrigin[2] - self->currentOrigin[2];
    VectorNormalize(dir);

    dot = forward[0] * dir[0] + forward[1] * dir[1] + forward[2] * dir[2];
    return dot > 0.0;
}

/* ------------------------------------------------------------------ */
/*  0x7a387 DebugLine                                                 */
/* ------------------------------------------------------------------ */

int DebugLine(void)
{
    return 0;
}

/*  0x7a391 G_SetConstString                                          */
/* ------------------------------------------------------------------ */

void G_SetConstString(uint16_t *slot, const char *value)
{
    Scr_SetString(slot, 0);
    *slot = SL_GetString(value, 0);
}

/* ------------------------------------------------------------------ */
/*  0x7a3d7 G_BackupSpawnVars                                         */
/* ------------------------------------------------------------------ */

void G_BackupSpawnVars(gentity_t *ent)
{
    level_locals_t *lvl = &level;
    char *spawnText = lvl->spawnText;
    spawn_var_pair_t *spawnVarPairs = lvl->spawnVarPairs;

    ent->savedSpawnText = (char *)trap_Hunk_AllocAlignInternal((size_t)lvl->spawnTextLength, 1);
    ent->savedSpawnTextLength = lvl->spawnTextLength;
    memcpy(ent->savedSpawnText, spawnText, (size_t)lvl->spawnTextLength);

    ent->savedSpawnVarPairs =
        (spawn_var_pair_t *)trap_Hunk_AllocAlignInternal((size_t)lvl->spawnVarCount * sizeof(spawn_var_pair_t), 1);
    ent->savedSpawnVarCount = lvl->spawnVarCount;

    {
        int pairIndex = 0;
        for (; pairIndex < lvl->spawnVarCount; pairIndex++) {
            {
                int slot = 0;
                for (; slot < SPAWN_VAR_COMPONENT_COUNT; slot++) {
                    ent->savedSpawnVarPairs[pairIndex][slot] =
                        &ent->savedSpawnText[spawnVarPairs[pairIndex][slot] - spawnText];
                }
            }
        }
    }
}
