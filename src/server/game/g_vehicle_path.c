/*
 * Retail game g_vehicle_path translation unit (0x20053800..0x200556a0): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "recovered_game.h"
#include "g_public.h"
#include "game_globals.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "qcommon/info.h"
#include "reference_crt.h"
#include "scr_vm.h"
#include "level_locals.h"
#include "vehicle_physics.h"

/* ---- declarations of the former vehicle.c ---- */
#pragma intrinsic(sin, cos, sqrt, pow)

/* Private descriptors used only by the vehicle parser and turret state. */
typedef enum vehicle_parse_field_type_e {
    VEH_SCRIPT_FIELD_STRING = 1,
    VEH_SCRIPT_FIELD_FLOAT = 4,
    VEH_SCRIPT_FIELD_INT = 5,
    VEH_PARSE_FIELD_TYPE_VEHICLE = 8
} vehicle_parse_field_type_t;

typedef struct vehicle_node_spawn_field_s {
    const char *name;
    size_t offset;
    int32_t type;
} vehicle_node_spawn_field_t;

/* ------------------------------------------------------------------ */
/*  Constants                                                          */
/* ------------------------------------------------------------------ */

/* Vehicle collision parameters */
#define VEH_COLLISION_SPEED_THRESHOLD  200.0f
#define VEH_COLLISION_MAX_SPEED        400.0f
#define VEH_COLLISION_KNOCKBACK_BASE   150.0f
#define VEH_COLLISION_KNOCKBACK_MULT   1.3f
#define VEH_COLLISION_VERTICAL_BASE    200.0f
#define VEH_COLLISION_VERTICAL_SCALE   100.0f
#define VEH_COLLISION_SOUND_Z_SCALE    1500.0f
#define VEH_COLLISION_DAMAGE_COOLDOWN  500
#define VEH_PARSE_ERROR_UNKNOWN_TYPE      COM_ERROR_MARKER "Unknown vehicle type [s]\n"
#define VEH_PARSE_ERROR_BAD_FIELD_TYPE COM_ERROR_MARKER "Bad vehicle field type %i\n"
#define VEH_SCRIPT_ENTITY_ERROR_TYPE   "entity %i is not a script_vehicle\n"
#define VEH_SCRIPT_ENTITY_ERROR_STATE  "entity %i doesn't have a script_vehicle\n"
#define VEH_SCRIPT_ENTITY_ERROR_RANGE  "i is not a valid entity number\n"
#define VEH_SCRIPT_ENTITY_ERROR_TAG      COM_ERROR_MARKER "Script vehicle [%s] needs [%s]\n"
#define VEH_SCRIPT_ENTITY_ERROR_NOT_PRECACHED "vehicle '%s' not precached"
#define VEH_PHYSICS_CLIENT_COUNT       64
#define VEH_PHYSICS_NEARBY_RADIUS_SQ   1048576.0f
#define VEH_GROUND_SIDE_CLAMP_SPEED    20.0f
#define VEH_GROUND_FRICTION_SCALE      0.05f
#define VEH_GROUND_STEER_MIN_FORWARD   100.0f
#define VEH_GROUND_STEER_MIN_SIDE      1.0f
#define VEH_GROUND_STEER_MAX_STEP      5.0f
#define VEH_APPROACH_FRAME_SECONDS     0.05f
#define VEH_APPROACH_EPSILON           0.001f /* original float32 0x3a83126f */
#define VEH_ENTITY_SVFLAGS             4u
#define VEH_ENTITY_CONTENTS            0x2080
#define VEH_ENTITY_SPAWNFLAG_TRIGGER   1u
#define VEH_ENTITY_SPAWNFLAG_CONTENTS  0x200000u
#define VEH_ENTITY_CLIPMASK            0x201
#define VEH_ENTITY_FLAG_LINKED         0x20000u
#define VEH_ENTITY_THINK_INTERVAL_MS   50
#define VEH_ENTITY_DEFAULT_ANIM_VALUE  127
#define VEH_COLLMAP_SCRIPT_CONTENTS    0xa00000u
#define VEH_COLLMAP_BASE_CONTENTS      0x800000u
#define VEH_SCRIPTED_INPUT_CLAMP       30.0f
#define VEH_INPUT_SCALE_MAX            1.0f
#define VEH_THROTTLE_SCALE_MULTIPLIER  2.0f
#define VEH_DEFAULT_SPEED_SCALE        0.8f
#define VEH_REVERSE_SPEED_SCALE        0.5f
#define VEH_IDLE_BRAKE_STEP            10.0f
#define VEH_4WHEEL_LATERAL_SCALE       0.75f
#define VEH_4WHEEL_LATERAL_DIVISOR     80.0f
#define VEH_4WHEEL_LATERAL_SPEED       400.0f
#define VEH_4WHEEL_STEER_ANGLE         60.0f
#define VEH_4WHEEL_STEER_CENTER        10.0f
#define VEH_4WHEEL_STEER_DAMP_RANGE    60.0f
#define VEH_4WHEEL_MIN_SPEED           10.0f
#define VEH_4WHEEL_RATE_STEP_SCALE     4.0f
#define VEH_ROLL_ACCEL_SCALE           4.0f
#define VEH_ROLL_ACCEL_MAX_STEP        3.0f
#define VEH_ROLL_ACCEL_CLAMP           16.0f
#define VEH_ROLL_ACCEL_SNAP            0.5f
#define VEH_STEERING_ROLL_SPEED        40.0f
#define VEH_DRIVER_BUTTON_STRAFE       (1u << 5)
#define VEH_ACCEL_CLAMP(value, low, high) ((value) < (low) ? (low) : ((value) > (high) ? (high) : (value)))
#define VEH_ACCEL_MIN(value, limit) ((value) < (limit) ? (value) : (limit))
#define VEH_ACCEL_MAX(value, limit) ((value) > (limit) ? (value) : (limit))
#define VEH_ACCEL_LENGTH(vector) ((float)sqrt((vector)[0] * (vector)[0] + (vector)[1] * (vector)[1] + (vector)[2] * (vector)[2]))
#define VEH_UNSTICK_VECTOR_COUNT       26
#define VEH_GROUND_PROBE_STEP          0.25f
#define VEH_GROUND_PROBE_FALLBACK      0.25f
#define VEH_GROUND_TRACE_DOWN_STEP     1.0f
#define VEH_GROUND_NORMAL_MIN_Z        0.7f
#define VEH_GROUND_MAX_IMPACT_DOT      10.0f
#define VEH_SLIDE_OVERCLIP             1.01f
#define VEH_STEP_TOUCH_COUNT           4
#define VEH_SUSPENSION_WHEEL_COUNT_4WHEEL 4
#define VEH_SUSPENSION_WHEEL_COUNT_TANK   6
#define VEH_SUSPENSION_TRACE_UP        100.0f
#define VEH_SUSPENSION_TRACE_DOWN      256.0f
#define VEH_SUSPENSION_TRACE_MASK      0x211
#define VEH_SUSPENSION_TRACE_MASK_ALT  0x10211
#define VEH_SUSPENSION_ANGLE_RATE      6.0f
#define VEH_SUSPENSION_ANGLE_CLAMP     60.0f
#define VEH_SUSPENSION_ANGULAR_SCALE   20.0f
#define VEH_COLLISION_MODE_PATH        1u
#define VEH_COLLISION_MODE_ALT_TRACE   2u
#define VEH_TURRET_STATE_INACTIVE      0
#define VEH_TURRET_STATE_WINDDOWN      1
#define VEH_TURRET_STATE_ACTIVE        2
#define VEH_CLIENT_FIRE_BUTTON         1u
#define VEH_CLIENT_ALT_FIRE_BUTTON     (1u << 5)
#define VEH_CLIENT_GUNNER_OVERHEAT_FLAG 0x00800000u
#define VEH_FIRE_TIME_THINK_STEP_MS    50
#define VEH_ALT_TRACE_TARGET_DISTANCE  10240.0f
#define VEH_ALT_TRACE_CONTENTS_CLEAR   0x02000000u
#define VEH_ALT_TRACE_LOCATIONAL_MASK  0x2091
#define VEH_TEXTURE_SCROLL_SPEED_SCALE 176.0f
#define VEH_TURRET_STALL_DELTA         2.0f
#define VEH_TURRET_NOTIFY_EPSILON      1.0f
#define VEH_MOTION_ANIM_FRAME_SECONDS  0.05f
#define VEH_MOTION_ANIM_PHASE_STEP     36.0f
#define VEH_MOTION_ANIM_CENTER         127.0f
#define VEH_MOTION_ANIM_DEGREES        30.0f
#define VEH_MOTION_ANIM_SCALE          (127.0f / 30.0f)
#define VEH_MOTION_ANIM_PI             3.14159265358979323846f
#define VEH_MOTION_ANIM_MAX            255.0f
#define VEH_MOTION_ANIM_CLAMP(value) \
    (((value) > 0.0f ? (value) : 0.0f) < VEH_MOTION_ANIM_MAX ? ((value) > 0.0f ? (value) : 0.0f) : VEH_MOTION_ANIM_MAX)
#define VEH_PI                         3.1415927f /* original float32 0x40490fdb */
#define VEH_PATH_DEBUG_SEGMENT_DOT     0.9999f /* original float32 0x3f7ff972 */
#define VEH_PATH_DEBUG_MAX_ITERS       50000
#define VEH_PATH_DEBUG_BOX_HALF_SIZE   4.0f
#define VEH_PATH_ANGLE_HALF_CIRCLE     180.0f
#define VEH_PATH_ANGLE_FULL_CIRCLE     360.0f
#define VEH_MAX_PATH_NODES             3000
#define VEH_PATH_NODE_MAX_COUNT_ERROR      COM_ERROR_MARKER "Hit max vehicle path node count [%d]\n"
#define VEH_PATH_NODE_NO_NAME_ERROR      COM_ERROR_MARKER "Vehicle path node( %f, %f, %f ) found with no name\n"
#define VEH_PATH_NODE_NEGATIVE_SPEED_ERROR      COM_ERROR_MARKER "Vehicle path node at( %f, %f, %f ) has negative speed\n"
#define VEH_NOT_VEHICLE_NODE_ERROR     "Not a vehicle node"
#define VEH_NODE_KEY_NOT_STRING_ERROR  "key is not internally a string"
#define VEH_NODE_MULTIPLE_MATCH_ERROR  "GetVehicleNode used with more than one node"
#define VEH_PASSENGER_SLOT_COUNT       7
#define VEH_PASSENGER_SLOT_DRIVER      1
#define VEH_PASSENGER_SLOT_GUNNER      2
#define VEH_PASSENGER_EXTRA_SLOT_FIRST 3
#define VEH_PASSENGER_SLOT_LAST        (VEH_PASSENGER_SLOT_COUNT - 1)
#define VEH_PASSENGER_SLOT_WRAP        VEH_PASSENGER_SLOT_COUNT
#define VEH_PATH_ANGLE_SMOOTH_PITCH    6.0f
#define VEH_PATH_ANGLE_SMOOTH_YAW      4.0f
#define VEH_PATH_NODE_NONE            (-1)
#define VEH_PATH_INVALID_POSITION_ERROR      COM_ERROR_MARKER "VEH_AttachBoneIndexForPosition: unknown position\n"
#define VEH_VEHICLE_FILE_MAGIC        "VEHICLEFILE"
#define VEH_VEHICLE_FILE_FOLDER       "vehicles"
#define VEH_VEHICLE_FILE_EXTENSION    ""
#define VEH_VEHICLE_FILE_LIST_SIZE    4096
#define VEH_VEHICLE_FILE_BUFFER_SIZE  8192
#define VEH_VEHICLE_PARSE_CUSTOM_MAX  9
#define VEH_VEHICLE_MAX_FILES_ERROR      COM_ERROR_MARKER "Max vehicle files allowed is %i, found %i.\n"
#define VEH_VEHICLE_LOAD_ERROR COM_ERROR_MARKER "Could not load vehicle file [%s]\n"
#define VEH_VEHICLE_MAGIC_ERROR COM_ERROR_MARKER "File [%s] is not a vehicle file\n"
#define VEH_VEHICLE_SIZE_ERROR COM_ERROR_MARKER "Vehicle file [%s] is to big\n"
#define VEH_VEHICLE_VALID_ERROR COM_ERROR_MARKER "Vehicle file [%s] is not valid\n"
#define VEH_VEHICLE_PATH_FORMAT       "%s/%s"
#define VEH_VEHICLE_INLINE_STRING_SIZE 64
#define VEH_VEHICLE_HIT_PERSON_SOUND  "vehicle_hit_person"
#define VEH_VEHICLE_MAX_COUNT_ERROR COM_ERROR_MARKER "Hit max vehicle count [%d]\n"
#define VEH_VEHICLE_INFO_LOOKUP_ERROR      COM_ERROR_MARKER "Can't find info for script vehicle [%s]\n"
#define VEH_LINK_ALREADY_USING_ERROR      COM_ERROR_MARKER "VEH_LinkPlayer: Player is already using a vehicle\n"
#define VEH_LINK_ALREADY_OWNER_ERROR      COM_ERROR_MARKER "VEH_LinkPlayer: Player already has an owner\n"
#define VEH_LINK_NOT_OWNER_COMMAND    "e \"GMI_GAME_VEHICLE_NOT_OWNER\""
#define VEH_LINK_FULL_ERROR      COM_ERROR_MARKER "VEH_LinkPlayer: Vehicle is full, should not be usable\n"
#define VEH_LINK_ATTACH_BONE_ERROR      COM_ERROR_MARKER "VEH_LinkPlayer: Attach bone not found in vehicle (%s)\n"
#define VEH_LINK_DRIVER_BONE_ERROR      COM_ERROR_MARKER "VEH_LinkPlayer: Trying to use vehicle without a bone [tag_player]\n"
#define VEH_LINK_GUNNER_BONE_ERROR      COM_ERROR_MARKER "VEH_LinkPlayer: Trying to use vehicle without a bone [tag_secondary_gun]\n"
#define VEH_LINK_BODY_BONE_ERROR      COM_ERROR_MARKER "VEH_LinkPlayer: Trying to use vehicle without a bone [tag_body]\n"
#define VEH_LINK_CANNOT_LINK_ERROR      COM_ERROR_MARKER "VEH_LinkPlayer: Cannot link to vehicle bone [%s]\n"
#define VEH_UNLINK_NOT_USING_ERROR      COM_ERROR_MARKER "VEH_UnlinkPlayer: Player is not using a vehicle\n"
#define VEH_UNLINK_NO_OWNER_WARNING      COM_ERROR_MARKER "VEH_UnlinkPlayer: Player doesn't have an owner\n"
#define VEH_UNLINK_EXIT_DELAY_COMMAND "e \"GMI_GAME_VEHICLE_EXIT_DELAY\""
#define VEH_UNLINK_BLOCKED_COMMAND    "e \"GMI_GAME_VEHICLE_UNLINK_BLOCKED\""
#define VEH_CLIENT_COMMAND_RUN        "v cl_run 1"
#define VEH_CLIENT_COMMAND_STANCE     "v cl_stance 0"
#define VEH_CLIENT_STANCE_FLAG_GUNNER 0x00800000u
#define VEH_VEHICLE_S_FLAG_DRIVER     0x00100000u
#define VEH_LINK_RETRY_DELAY_MS       250
#define VEH_LINK_TANK_RETRY_DELAY_MS  1500
#define VEH_EXIT_DELAY_MS             1500
#define VEH_EXIT_ROLL_DELAY_MS        3000
#define VEH_EXIT_ANIM_GRACE_MS        750
#define VEH_PLAYER_REENTER_DELAY_MS   2000
#define VEH_EXIT_VERTICAL_BOOST       200.0f
#define VEH_USABLE_SCRIPT_CONTENTS    0x00200000u
#define VEH_USABLE_MAX_SPEED          100.0f
#define VEH_INFO_SPEED_SCALE          17.6f
#define VEH_INFO_HALF_SCALE           0.5f
#define VEH_INFO_SOUND_ALIAS_COUNT    7
#define VEH_PLAYER_BLEND_TAG_FAIL_WARNING "WARNING: aborting player positioning on turret since '%s' does not exist\n"
#define VEH_PLAYER_BLEND_ANIM_CHILD_ERROR      COM_ERROR_MARKER "Player anim '%s' has no children"
#define VEH_PLAYER_BLEND_LEAN_YAW_LIMIT 45.0f
#define VEH_PLAYER_BLEND_RATE_SCALE      10.0f
#define VEH_PLAYER_BLEND_LEAN_PASSENGER_SLOT 3
#define VEH_OWNER_ICON_SVFLAG_LINKED     0x00000800u
#define VEH_OWNER_ICON_DELAY_MS          100
#define VEH_OWNER_ICON_TIME_SCALE        1000.0f
#define VEH_SUSPENSION_MS_PER_SECOND     1000.0f
#define VEH_COLLISION_DAMAGE_INPUT_BIAS  0.5f
#define VEH_SOUND_THINK_INTERVAL_MS    50
#define VEH_RUN_SOUND_MIN_ANGULAR_SPEED 0.1 /* double: fabs compare loads QWORD 0.1 @0x876fa */
#define VEH_TAG_FLASH_COUNT            4
#define VEH_WHEEL_TAG_COUNT            6
#define VEH_PASSENGER_TAG_COUNT        4
#define VEH_POPOUT_DISABLED_ERROR      COM_ERROR_MARKER "G_VehiclePopOut: Popout disabled\n"
#define VEH_POPOUT_BONE_ERROR      COM_ERROR_MARKER "G_VehiclePopOut: Trying to use vehicle without a bone [%s]\n"
#define VEH_POPOUT_LINK_ERROR      COM_ERROR_MARKER "G_VehiclePopOut: Cannot link to vehicle bone [%s]\n"
#define VEH_TAG_POPOUT                 "tag_popout"
#define VEH_TAG_PLAYER                 "tag_player"
#define VEH_NONPVS_TANK_ENTITY_NONE    ENTITYNUM_NONE
#define VEH_NONPVS_TANK_ENCODE_MIN     -1022
#define VEH_NONPVS_TANK_ENCODE_MAX     1024
#define VEH_NONPVS_TANK_ORIGIN_LIMIT_POS 1024.0f
#define VEH_NONPVS_TANK_ORIGIN_LIMIT_NEG -1022.0f
#define VEH_NONPVS_TANK_YAW_SCALE      0.7111111283302307f /* float32 0x3f360b61 */
#define VEH_NONPVS_TANK_ROUND_BIAS     0.5f
#define VEH_NONPVS_TANK_COORD_BIAS     255u
#define VEH_NONPVS_TANK_COORD_MASK     0x1ffu
#define VEH_NONPVS_TANK_INDEX_MASK     0x3fu
#define VEH_DAMAGE_SCALE_PERCENT       0.01f
#define VEH_DAMAGE_SCALE_RADIUS_BLEND  0.7f
#define VEH_DAMAGE_SCALE_GRENADE_HEIGHT 10.0f
#define VEH_DAMAGE_SCALE_GRENADE_RADIUS_MULT 0.8f
#define VEH_DAMAGE_SCALE_ANGLE_RADIANS 0.34906587f /* 20 degrees; Win32 passes the binary32 angle widened to double. */
#define VEH_PUSH_AWAY_STEP             4.0f
#define VEH_PUSH_AWAY_PLAYER_RADIUS    32.0f
#define VEH_BOUNDS_EXPANSION_SCALE     1.2f
#define VEH_BOUNDS_MINS_PAD_XY        -50.0f
#define VEH_BOUNDS_MINS_PAD_Z           0.0f
#define VEH_BOUNDS_MAXS_PAD_XY         50.0f
#define VEH_BOUNDS_MAXS_PAD_Z          20.0f
#define VEH_CHECK_PUSH_MAX_CLIENTS     64
#define VEH_CYCLE_SLOT_RETRY_MS        250
#define VEH_CYCLE_SLOT_COMMAND_REPEAT_MS 500
#define VEH_CYCLE_SLOT_RELINK_DELAY_MS 1500
#define VEH_CLIENT_COMMAND_DELAY_IGNORE "e \"GMI_GAME_VEHICLE_DELAY_IGNORE\""
#define VEH_DIE_PASSENGER_DAMAGE_BOOST  10
#define VEH_DIE_PASSENGER_DAMAGE        5
#define VEH_DIE_PASSENGER_Z_RAISE       32.0f
#define VEH_COLLMAP_ENTITY_TYPE         14
#define VEH_PATH_ALREADY_USED_ERROR     "Vehicle is invalid on path after it's been used"
#define VEH_PATH_NOT_ATTACHED_ERROR     "Can't start path on a vehicle that hasn't been attached"
#define VEH_WAIT_SPEED_NEGATIVE_ERROR   "Cannot have a negative wait speed on a vehicle"
#define VEH_SET_SPEED_NEGATIVE_ERROR    "Cannot set negative speed on vehicle"
#define VEH_SET_ACCELERATION_NEGATIVE_ERROR "Cannot set negative acceleration on vehicle"
#define VEH_JOLT_SPEED_FRACTION_ERROR   "Speed fraction must be between [0,1]"
#define VEH_JOLT_DECELERATION_NEGATIVE_ERROR "Deceleration can't be negative"
#define VEH_WAIT_SPEED_SCALE            17.6f
#define VEH_COLLISION_MODE_USED         2u
#define VEH_PATH_ACTIVE_MODE            1u
#define VEH_FREE_ENTITY_TYPE            13
#define VEH_WHEEL_SURFACE_DEFAULT       "none"
#define VEH_WHEEL_SURFACE_NO_WHEELS_ERROR "Vehicle type [%s] has no wheels\n"
#define VEH_WHEEL_SURFACE_VALID_NAMES_ERROR      "Valid wheel names are: [front_left, front_right, back_left, back_right, middle_left, middle_right]\n"
#define VEH_WHEEL_SURFACE_NO_MIDDLE_ERROR "Vehicle has no middle wheels\n"
#define VEH_ALREADY_IN_USE_ERROR       "Vehicle is already in use"
#define VEH_TURRET_HEALTH_ERROR       "Vehicle must have health to control the turret"
#define VEH_TURRET_NO_WEAPON_ERROR    "No weapon specified for [%s]\n"
#define VEH_TURRET_WEAPON_TYPE_ERROR  "Vehicles only support bullet and projectile weapons\n"
#define VEH_TURRET_NO_BARREL_ERROR    "No tag_barrel for [%s]\n"
#define VEH_GUNNER_NO_BARREL_ERROR    "No tag_secondary_gun for [%s]\n"
#define VEH_TURRET_NO_FLASH_WARNING   "WARNING: No %s for [%s]\n"
#define VEH_PLAYER_VEHICLE_NO_TAG_ERROR      COM_ERROR_MARKER "Player vehicle has no %s\n"
#define VEH_PLAYER_VEHICLE_NO_BARREL_ERROR      COM_ERROR_MARKER "Player vehicle has no tag_barrel\n"
#define VEH_PLAYER_CONTROLLED_VEHICLE_ERROR "Must be called on a player controlled vehicle"
#define VEH_TURRET_AIM_PITCH_CLAMP    5.0f
#define VEH_TURRET_AIM_YAW_CLAMP      2.0f
#define VEH_RANDOM_CARDINALITY        32768.0f
#define VEH_TURRET_SCRIPTED_INPUT_SCALE 0.75f
#define VEH_EVENT_MISS_FLAG           0x80u
#define VEH_WEAPON_SOUND_TIME_MS      200
#define VEH_CLIENT_SESSION_STATE_SPECTATOR 3
#define VEH_DISMOUNT_TRACE_MASK_CLEAR 0x02000000u
#define VEH_DISMOUNT_TRACE_MASK_GROUND 0x00810011u
#define VEH_DISMOUNT_TRACE_MASK_DETACH 0x02810011u
#define VEH_DISMOUNT_LOS_Z_RAISE      30.0f
#define VEH_DISMOUNT_BASE_Z_RAISE     4.0f
#define VEH_DISMOUNT_SEARCH_MIN      -80.0f
#define VEH_DISMOUNT_SEARCH_MAX       80.0f
#define VEH_DISMOUNT_SEARCH_STEP      20.0f
#define VEH_DISMOUNT_Z_RETRY_STEP     32.0f
#define VEH_DISMOUNT_FALLBACK_STEP    4.0f
#define VEH_DISMOUNT_FALLBACK_RETRIES 8
#define VEH_DISMOUNT_DYNAMIC_RETRIES  4
#define VEH_DISMOUNT_GROUND_DROP      256.0f
#define VEH_DISMOUNT_MIN_DIR_LENGTH   0.00001f /* original float32 0x3727c5ac */
#define VEH_DISMOUNT_SIDE_PAD         60.0f
#define VEH_DISMOUNT_FORWARD_PAD      100.0f
#define VEH_DISMOUNT_FALLBACK_Z_PAD   48.0f
#define VEH_SOLID_SWEEP_COUNT         6
#define VEH_SOLID_TRACE_MINS_XY      -24.0f
#define VEH_SOLID_TRACE_MIN_Z        -1.0f
#define VEH_SOLID_TRACE_MAX_XY        24.0f
#define VEH_SOLID_TRACE_MAX_Z         10.0f
#define VEH_SOLID_STANDOFF            24.0f
#define VEH_SOLID_INITIAL_PAD         48.0f
#define VEH_SOLID_INITIAL_Z_PAD       16.0f
#define VEH_SOLID_MAX_SLIDE_BUMPS     4
#define VEH_SOLID_GROUND_MIN_Z        0.7f
#define VEH_SOLID_MIN_FALL_SPEED     -20.0f
#define VEH_SOLID_SCRIPT_PUSH_TIME_MS 150
#define VEH_SOLID_SCRIPT_PUSH_SPEED   700.0f
#define VEH_SOLID_MIN_SCRIPT_SCALE    0.2
#define VEH_SOLID_MAX_SCRIPT_SCALE    0.6
#define VEH_SOLID_MAX_OTHER_SCALE     0.5
#define VEH_SOLID_INPUT_SPEED_BASE    400.0
#define VEH_SOLID_INPUT_SPEED_AXIS    300.0
#define VEH_SOLID_SPEED_SCALE_DENOM   0.75f
#define VEH_SOLID_IMPULSE_BASE        100.0f
#define VEH_SOLID_IMPULSE_MIN_SPEED   0.5f
#define VEH_SOLID_DEFLECT_MIN_SPEED   10.0f
#define VEH_SOLID_BOUNCE_MIN_SPEED    120.0f
#define VEH_SOLID_BOUNCE_MAX_SPEED    160.0f
#define VEH_SOLID_BOUNCE_MIN_PUSH     40.0f
#define VEH_SOLID_BOUNCE_SCALE        0.85f
#define VEH_SOLID_BOUNCE_SPEED        150.0f
#define VEH_SOLID_SECOND_PASS_SPEED_DIVISOR 4.0f
#define VEH_SOLID_NOTIFY_RECENT_MS    200
#define VEH_SOLID_NOTIFY_COOLDOWN_MS  1000
#define VEH_SOLID_STUCK_DAMAGE_DELAY_MS 7000
#define VEH_SOLID_STUCK_DAMAGE_GRACE_MS 99999
#define VEH_SOLID_STUCK_DAMAGE        999999
#define VEH_COLLISION_CACHE_DISTANCE_RESET 99999.0f
#define VEH_SOLID_SOUND_Z_SCALE       2500.0f
#define VEH_SOLID_TRACE_CONTENTS      0x00800000u
#define VEH_SOLID_BODY_CONTENTS       CONTENTS_BODY
#define VEH_SOLID_INITIAL_CONTENTS    0x02800000u
#define VEH_SOLID_IGNORED_BODY_MASK   CONTENTS_BODY
#define VEH_STRESS_FORWARD_TIME_SCALE 0.00023423999664373696f /* float32 0x39759e52 */
#define VEH_STRESS_RIGHT_TIME_SCALE   0.002367320004850626f  /* float32 0x3b1b250a */
#define VEH_STRESS_INPUT_SCALE        127.0f
#define VEH_SPEED_BLEND_RATE          4.0f


#define VEHICLE_PARSE_FIELD(key, member, fieldType)      { key, (int32_t)offsetof(vehicleInfo_t, member), fieldType }
void G_VehFreePathPos(vehicle_path_position_t *pathPosition);
void G_VehSetUpPathPos(vehicle_path_position_t *pathPosition,
                       int16_t nodeIndex);
void G_VehSetSwitchNode(vehicle_path_position_t *pathPosition,
                        int16_t fromNodeIndex, int16_t toNodeIndex);
qboolean VEH_FindValidDismountSpot(gentity_t *vehicleEnt,
                                          const float *origin,
                                          const float *mins,
                                          const float *maxs,
                                          float *outOrigin,
                                          int passEntityNum);

void VEH_Strcpy(char *dest, const char *src);
void G_SpawnVehicle(gentity_t *ent, const char *vehicleName, int skipCollmap);
void VEH_SetPosition(gentity_t *ent, const vec3_t origin, const vec3_t angles, const vec3_t velocity);
void VP_InitNode(vehicle_path_node_t *node, int16_t scriptObjectId);
qboolean VEH_ParseSpecificField(void *vehicleInfoBase, const char *value,
                                int fieldType);
gentity_t *VEH_GetEntity(int entNum);
void VEH_SetupCollmap(gentity_t *ent);
int VEH_FindNextPassengerSlot(const vehicle_state_t *vehicleState,
                              int currentSlot, qboolean reverse);
int VEH_GetPassengerTagBoneIndex(const vehicle_state_t *vehicleState,
                                 uint32_t passengerSlot);
int16_t VEH_FindVehicleInfoIndex(const char *name);
void VEH_InitEntity(gentity_t *ent, vehicle_state_t *vehicleState,
                    int16_t vehicleInfoIndex);
void VEH_InitVehicle(gentity_t *ent, vehicle_state_t *vehicleState,
                   int16_t vehicleInfoIndex);
void Scr_Vehicle_Init(gentity_t *ent);
void Scr_Vehicle_Think(gentity_t *ent);
void Scr_Vehicle_Touch(gentity_t *self, gentity_t *other, int traceMode);
void Scr_Vehicle_Use(gentity_t *self, gentity_t *other,
                     gentity_t *activator);
int G_GetTankIndex(int entNum);
void VEH_UpdateScriptedInput(gentity_t *ent, const vec3_t inputVector,
                             float scale, float speedScale,
                             float acceleration);
void VEH_GroundPlant(gentity_t *ent, qboolean livePhysicsPass);
void VEH_Backup(gentity_t *ent);
void VEH_UpdatePath(gentity_t *ent);
void VEH_UpdateAim(gentity_t *ent);
void VEH_UpdateGunnerAim(gentity_t *ent);
void VEH_UpdateBody(gentity_t *ent);
void VEH_CalcAccel(gentity_t *ent, const int8_t input[3],
                                 vec3_t linearAccel,
                                 vec3_t angularAccel);
void VEH_UpdateClient(gentity_t *ent);
qboolean VEH_PhysicsNotRequired(gentity_t *ent, qboolean checkNearbyClients);
qboolean VEH_VerifyPosition(gentity_t *ent, int passNumber);
void VEH_GroundTrace(gentity_t *ent);
void VEH_GroundFriction(gentity_t *ent);
void VEH_GroundMove(gentity_t *ent);
void VEH_AirMove(gentity_t *ent);
void VEH_UpdateWeapon(gentity_t *ent);
void VEH_UpdateGunnerWeapon(gentity_t *ent);
void VEH_UpdateSteering(gentity_t *ent);
void VEH_UpdateShaderTime(gentity_t *ent);
void CMD_VEH_AttachPath(uint32_t scriptObject);
void CMD_VEH_StartPath(uint32_t scriptObject);
void CMD_VEH_SetSwitchNode(uint32_t scriptObject);
void CMD_VEH_SetWaitNode(uint32_t scriptObject);
void CMD_VEH_SetWaitSpeed(uint32_t scriptObject);
void CMD_VEH_SetSpeed(uint32_t scriptObject);
void CMD_VEH_ResumeSpeed(uint32_t scriptObject);
void CMD_VEH_JoltBody(uint32_t scriptObject);
void CMD_VEH_FreeVehicle(uint32_t scriptObject);
void CMD_VEH_GetWheelSurface(uint32_t scriptObject);
void CMD_VEH_GetSpeedMPH(uint32_t scriptObject);
void CMD_VEH_GetVehicleOwner(uint32_t scriptObject);
void CMD_VEH_StartEngineSound(uint32_t scriptObject);
void CMD_VEH_StopEngineSound(uint32_t scriptObject);
void CMD_VEH_MakeVehicleUsable(uint32_t scriptObject);
void CMD_VEH_MakeVehicleUnusable(uint32_t scriptObject);
void CMD_VEH_AddVehicleToCompass(uint32_t scriptObject);
void CMD_VEH_RemoveVehicleFromCompass(uint32_t scriptObject);
void CMD_VEH_SetTurretTargetVec(uint32_t scriptObject);
void CMD_VEH_SetTurretTargetEnt(uint32_t scriptObject);
void CMD_VEH_ClearTurretTarget(uint32_t scriptObject);
void CMD_VEH_FireTurret(uint32_t scriptObject);
void CMD_VEH_FireAltTurret(uint32_t scriptObject);
void G_VEH_FireGunner(uint32_t scriptObject, qboolean ignoreReady);
void CMD_VEH_FireGunner(uint32_t scriptObject);
void CMD_VEH_IsTurretReady(uint32_t scriptObject);
void CMD_VEH_GetFireTime(uint32_t scriptObject);
void CMD_VEH_GetAltHeat(uint32_t scriptObject);
void CMD_VEH_GetGunnerHeat(uint32_t scriptObject);
void CMD_VEH_GetAltOverheating(uint32_t scriptObject);
void CMD_VEH_GetGunnerOverheating(uint32_t scriptObject);
void CMD_VEH_GetDismountSpot(uint32_t scriptObject);

GAME_STATIC_ASSERT(vehicle_path_node_size,
                 sizeof(vehicle_path_node_t) == 0x40u);
GAME_STATIC_ASSERT(vehicle_path_node_origin_offset,
                 offsetof(vehicle_path_node_t, origin) == 0x14);
GAME_STATIC_ASSERT(vehicle_path_node_angles_offset,
                 offsetof(vehicle_path_node_t, angles) == 0x2c);
GAME_STATIC_ASSERT(vehicle_path_node_use_node_angles_offset,
                 offsetof(vehicle_path_node_t, useNodeAngles) == 0x08);
GAME_STATIC_ASSERT(vehicle_path_node_speed_offset,
                 offsetof(vehicle_path_node_t, speed) == 0x0c);
GAME_STATIC_ASSERT(vehicle_path_node_look_ahead_offset,
                 offsetof(vehicle_path_node_t, lookAhead) == 0x10);
GAME_STATIC_ASSERT(vehicle_path_node_next_offset,
                 offsetof(vehicle_path_node_t, nextNodeIndex) == 0x3c);
GAME_STATIC_ASSERT(vehicle_path_node_previous_offset,
                 offsetof(vehicle_path_node_t, previousNodeIndex) == 0x3e);
GAME_STATIC_ASSERT(vehicle_path_position_current_angles_offset,
                 offsetof(vehicle_path_position_t, currentAngles) == 0x20);
GAME_STATIC_ASSERT(vehicle_path_position_look_ahead_origin_offset,
                 offsetof(vehicle_path_position_t, lookAheadOrigin) == 0x2c);
GAME_STATIC_ASSERT(vehicle_path_position_target_node_offset,
                 offsetof(vehicle_path_position_t, targetNode) == 0x38);
GAME_STATIC_ASSERT(vehicle_path_position_cached_node_offset,
                 offsetof(vehicle_path_position_t, cachedNode) == 0x78);
GAME_STATIC_ASSERT(vehicle_path_position_size,
                 sizeof(vehicle_path_position_t) == 0xb8);


/* Functions used before their definition in retail order. */
int G_VehUpdatePathPos(vehicle_path_position_t *position, int16_t lastNodeIndex);
void G_VehSetUpPathPos(vehicle_path_position_t *position, int16_t nodeIndex);


/* Retail unit-local .bss 0x200cbee0/0x200cbee8, spelled to reproduce
 * retail's name-hashed .bss order. */
static int16_t s_numVehicleNodes;

static vehicle_path_node_t s_vehicleNodes[VEH_MAX_PATH_NODES];


static qboolean vehDebugPathSegmentNeedsInit = qtrue; /* DAT_000c3388 */

vec3_t vehPathDefaultAngles = {VEH_PI, VEH_PI, VEH_PI};

static vehicle_node_spawn_field_t vehicleNodeSpawnFields[] = {
    {"targetname", offsetof(vehicle_path_node_t, targetname), 5},
    {"target", offsetof(vehicle_path_node_t, target), 5},
    {"origin", offsetof(vehicle_path_node_t, origin), 6},
    {"angles", offsetof(vehicle_path_node_t, angles), 6},
    {"speed", offsetof(vehicle_path_node_t, speed), 3},
    {"lookahead", offsetof(vehicle_path_node_t, lookAhead), 3},
    {0, 0, 0}
};

/* ------------------------------------------------------------------ */
/*  0x95b90  VP_DebugPathSegment                                      */
/* ------------------------------------------------------------------ */

void VP_DebugPathSegment(const vec3_t start, const vec3_t end,
                         qboolean flushSegment)
{
    /* Retail .bss 0x2010ed50..0x2010ed73, after every unit's explicit-zero
     * objects and in reverse declaration order (Dir, End, Start): the period
     * C++ front end places a unit's uninitialized function-local statics
     * there (probe), so this unit is /TP. */
    static vec3_t vehDebugPathSegmentStart; /* DAT_00146624 */
    static vec3_t vehDebugPathSegmentEnd;   /* DAT_00146630 */
    static vec3_t vehDebugPathSegmentDir;   /* DAT_0014663c */
    vec3_t direction = {
        end[0] - start[0],
        end[1] - start[1],
        end[2] - start[2]
    };

    VectorNormalize(direction);

    if (vehDebugPathSegmentNeedsInit) {
        vehDebugPathSegmentStart[0] = start[0];
        vehDebugPathSegmentStart[1] = start[1];
        vehDebugPathSegmentStart[2] = start[2];
        vehDebugPathSegmentEnd[0] = end[0];
        vehDebugPathSegmentEnd[1] = end[1];
        vehDebugPathSegmentEnd[2] = end[2];
        vehDebugPathSegmentDir[0] = direction[0];
        vehDebugPathSegmentDir[1] = direction[1];
        vehDebugPathSegmentDir[2] = direction[2];
        vehDebugPathSegmentNeedsInit = qfalse;
        return;
    }

    /* Windows 0x53891..0x538bd retains the products and (Z + Y) + X sum in
     * x87 through the comparison. The period compiler produces that graph
     * from this float expression; unordered values otherwise coalesce. */
    if (!(direction[0] * vehDebugPathSegmentDir[0] +
              direction[1] * vehDebugPathSegmentDir[1] +
              direction[2] * vehDebugPathSegmentDir[2] <
          VEH_PATH_DEBUG_SEGMENT_DOT) &&
        !flushSegment) {
        vehDebugPathSegmentEnd[0] = end[0];
        vehDebugPathSegmentEnd[1] = end[1];
        vehDebugPathSegmentEnd[2] = end[2];
        return;
    }

    {
        const vec4_t color = {1.0f, 0.0f, 0.0f, 1.0f};
        G_DebugLine(vehDebugPathSegmentStart, vehDebugPathSegmentEnd, color, 1, 0);
        vehDebugPathSegmentStart[0] = start[0];
        vehDebugPathSegmentStart[1] = start[1];
        vehDebugPathSegmentStart[2] = start[2];
        vehDebugPathSegmentEnd[0] = end[0];
        vehDebugPathSegmentEnd[1] = end[1];
        vehDebugPathSegmentEnd[2] = end[2];
        vehDebugPathSegmentDir[0] = direction[0];
        vehDebugPathSegmentDir[1] = direction[1];
        vehDebugPathSegmentDir[2] = direction[2];
    }
}

/* ------------------------------------------------------------------ */
/*  0x95d7e  VP_ParseDynamicVehicleNodeField                          */
/* ------------------------------------------------------------------ */

void VP_ParseDynamicVehicleNodeField(const char *key, const char *value,
                                     const vehicle_path_node_t *node)
{
    int fieldType;
    uint16_t fieldName = Scr_FindField(key, &fieldType);

    if (fieldName == 0) {
        return;
    }

    switch (fieldType) {
    case VEH_SCRIPT_FIELD_FLOAT:
        Scr_AddFloat((float)atof(value));
        break;
    case VEH_SCRIPT_FIELD_STRING:
        Scr_AddString(value);
        break;
    case VEH_SCRIPT_FIELD_INT:
        Scr_AddInt(atoi(value));
        break;
    default:
        return;
    }

    Scr_SetDynamicEntityField(node->scriptObjectId,
                              SCRIPT_OBJECT_VEHICLE_NODE, fieldName);
}

/* ------------------------------------------------------------------ */
/*  0x95e32  VP_ParseVehicleNodeField                                 */
/* ------------------------------------------------------------------ */

void VP_ParseVehicleNodeField(const char *key, const char *value,
                              vehicle_path_node_t *node)
{
    const vehicle_node_spawn_field_t *field;

    for (field = vehicleNodeSpawnFields; field->name != 0; field++) {
        if (Q_stricmp(field->name, key) == 0) {
            switch (field->type) {
            case 5:
                Scr_SetString((uint16_t *)((uint8_t *)node + field->offset), 0);
                *(uint16_t *)((uint8_t *)node + field->offset) = G_NewString(value);
                break;
            case 6: {
                vec3_t vector;

                sscanf(value, "%f %f %f", &vector[0], &vector[1], &vector[2]);
                ((float *)((uint8_t *)node + field->offset))[0] = vector[0];
                ((float *)((uint8_t *)node + field->offset))[1] = vector[1];
                ((float *)((uint8_t *)node + field->offset))[2] = vector[2];
                break;
            }
            case 0:
                *(int32_t *)((uint8_t *)node + field->offset) = atoi(value);
                break;
            case 1:
                *(int16_t *)((uint8_t *)node + field->offset) = (int16_t)atoi(value);
                break;
            case 2:
                *((uint8_t *)node + field->offset) = (uint8_t)atoi(value);
                break;
            case 3:
                *(float *)((uint8_t *)node + field->offset) = (float)atof(value);
                break;
            case 9: {
                vec3_t vector;

                sscanf(value, "%f %f %f", &vector[0], &vector[1], &vector[2]);
                *(float *)((uint8_t *)node + field->offset) = AngleNormalize360Accurate(vector[1]);
                break;
            }
            default:
                break;
            }
            return;
        }
    }

    VP_ParseDynamicVehicleNodeField(key, value, node);
}

/* ------------------------------------------------------------------ */
/*  0x96028  VP_ParseVehicleNodeSpawnVars                             */
/* ------------------------------------------------------------------ */

void VP_ParseVehicleNodeSpawnVars(vehicle_path_node_t *node)
{
    {
        int index = 0;
        for (; index < level.spawnVarCount; index++) {
            VP_ParseVehicleNodeField(level.spawnVarPairs[index][SPAWN_VAR_KEY], level.spawnVarPairs[index][SPAWN_VAR_VALUE], node);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x96094  VP_InitNode                                              */
/* ------------------------------------------------------------------ */

void VP_InitNode(vehicle_path_node_t *node, int16_t scriptObjectId)
{
    Scr_SetString(&node->targetname, 0);
    Scr_SetString(&node->target, 0);
    node->scriptObjectId = scriptObjectId;
    node->useNodeAngles = qfalse;
    node->speed = -1.0f;
    node->lookAhead = -1.0f;
    node->origin[0] = node->origin[1] = node->origin[2] = 0.0f;
    node->direction[0] = node->direction[1] = node->direction[2] = 0.0f;
    node->angles[0] = vehPathDefaultAngles[0];
    node->angles[1] = vehPathDefaultAngles[1];
    node->angles[2] = vehPathDefaultAngles[2];
    node->segmentLength = 0.0f;
    node->nextNodeIndex = -1;
    node->previousNodeIndex = -1;
}

/* ------------------------------------------------------------------ */
/*  0x96178  VP_CopyNode                                              */
/* ------------------------------------------------------------------ */

void VP_CopyNode(const vehicle_path_node_t *source, vehicle_path_node_t *dest)
{
    Scr_SetString(&dest->targetname, source->targetname);
    Scr_SetString(&dest->target, source->target);
    dest->scriptObjectId = source->scriptObjectId;
    dest->useNodeAngles = source->useNodeAngles;
    dest->speed = source->speed;
    dest->lookAhead = source->lookAhead;
    dest->origin[0] = source->origin[0];
    dest->origin[1] = source->origin[1];
    dest->origin[2] = source->origin[2];
    dest->direction[0] = source->direction[0];
    dest->direction[1] = source->direction[1];
    dest->direction[2] = source->direction[2];
    dest->angles[0] = source->angles[0];
    dest->angles[1] = source->angles[1];
    dest->angles[2] = source->angles[2];
    dest->segmentLength = source->segmentLength;
    dest->nextNodeIndex = source->nextNodeIndex;
    dest->previousNodeIndex = source->previousNodeIndex;
}

/* ------------------------------------------------------------------ */
/*  0x96284  VP_GetNodeIndex                                          */
/* ------------------------------------------------------------------ */

int16_t VP_GetNodeIndex(uint16_t targetname, const vec3_t origin)
{
    if (targetname == 0) {
        return -1;
    }

    {
        int16_t index = 0;
        for (; index < s_numVehicleNodes; index++) {
            const vehicle_path_node_t *node = &s_vehicleNodes[index];

            if (node->targetname != targetname) {
                continue;
            }

            if (origin == 0) {
                return index;
            }

            if (node->origin[0] == origin[0] &&
                node->origin[1] == origin[1] &&
                node->origin[2] == origin[2]) {
                return index;
            }
        }
    }

    return -1;
}

/* ------------------------------------------------------------------ */
/*  0x9636c  VP_GetNodeSpeed                                          */
/* ------------------------------------------------------------------ */

float VP_GetNodeSpeed(int16_t nodeIndex)
{
    const vehicle_path_node_t *neighbor;
    int16_t count;
    float nextDistance;
    float previousDistance;
    float nextSpeed;
    float previousSpeed;

    const vehicle_path_node_t *node = &s_vehicleNodes[nodeIndex];

    if (node->speed >= 0.0f) {
        return node->speed;
    }

    nextDistance = 0.0f;
    previousDistance = 0.0f;
    nextSpeed = -1.0f;
    previousSpeed = -1.0f;

    if (node->previousNodeIndex >= 0) {
        count = 0;
        neighbor = &s_vehicleNodes[node->previousNodeIndex];
        for (; count < s_numVehicleNodes;) {
            count++;
            previousDistance += neighbor->segmentLength;
            if (neighbor->speed >= 0.0f) {
                previousSpeed = neighbor->speed;
                break;
            }
            if (neighbor->previousNodeIndex < 0 ||
                neighbor->previousNodeIndex == nodeIndex) {
                break;
            }
            neighbor = &s_vehicleNodes[neighbor->previousNodeIndex];
        }
    }

    neighbor = &s_vehicleNodes[nodeIndex];
    {
        count = 0;
        for (; count < s_numVehicleNodes;) {
            count++;
            if (neighbor->speed >= 0.0f) {
                nextSpeed = neighbor->speed;
                break;
            }
            if (neighbor->nextNodeIndex < 0 ||
                neighbor->nextNodeIndex == nodeIndex) {
                break;
            }
            nextDistance += neighbor->segmentLength;
            neighbor = &s_vehicleNodes[neighbor->nextNodeIndex];
        }
    }

    if (previousSpeed < 0.0f && nextSpeed < 0.0f) {
        return 0.0f;
    }
    if (previousSpeed < 0.0f) {
        return nextSpeed;
    }
    if (nextSpeed < 0.0f) {
        return previousSpeed;
    }
    /* Windows 0x53d68..0x53ebd retains both distance totals and their sum.
     * The ratio's numerator reloads a binary32 copy of the previous total. */
    {
        const float distanceSum = previousDistance + nextDistance;

        if (distanceSum <= 0.0f) {
            return 0.0f;
        }
        /* The quotient, difference and interpolation remain live in x87
         * until the caller's binary32 result store. */
        previousDistance /= distanceSum;
        return (nextSpeed - previousSpeed) * previousDistance + previousSpeed;
    }
}

/* ------------------------------------------------------------------ */
/*  0x965b8  VP_GetNodeLookAhead                                      */
/* ------------------------------------------------------------------ */

float VP_GetNodeLookAhead(int16_t nodeIndex)
{
    const vehicle_path_node_t *neighbor;
    int16_t count;
    float nextDistance;
    float previousDistance;
    float nextLookAhead;
    float previousLookAhead;

    const vehicle_path_node_t *node = &s_vehicleNodes[nodeIndex];

    if (node->lookAhead >= 0.0f) {
        return node->lookAhead;
    }

    nextDistance = 0.0f;
    previousDistance = 0.0f;
    nextLookAhead = -1.0f;
    previousLookAhead = -1.0f;

    if (node->previousNodeIndex >= 0) {
        count = 0;
        neighbor = &s_vehicleNodes[node->previousNodeIndex];
        for (; count < s_numVehicleNodes;) {
            count++;
            previousDistance += neighbor->segmentLength;
            if (neighbor->lookAhead > 0.0f) {
                previousLookAhead = neighbor->lookAhead;
                break;
            }
            if (neighbor->previousNodeIndex < 0 ||
                neighbor->previousNodeIndex == nodeIndex) {
                break;
            }
            neighbor = &s_vehicleNodes[neighbor->previousNodeIndex];
        }
    }

    neighbor = &s_vehicleNodes[nodeIndex];
    {
        count = 0;
        for (; count < s_numVehicleNodes;) {
            count++;
            if (neighbor->lookAhead > 0.0f) {
                nextLookAhead = neighbor->lookAhead;
                break;
            }
            if (neighbor->nextNodeIndex < 0 ||
                neighbor->nextNodeIndex == nodeIndex) {
                break;
            }
            nextDistance += neighbor->segmentLength;
            neighbor = &s_vehicleNodes[neighbor->nextNodeIndex];
        }
    }

    if (previousLookAhead < 0.0f && nextLookAhead < 0.0f) {
        return 0.0f;
    }
    if (previousLookAhead < 0.0f) {
        return nextLookAhead;
    }
    if (nextLookAhead < 0.0f) {
        return previousLookAhead;
    }
    /* Windows 0x53ef8..0x5404d retains both distance totals and their sum.
     * The ratio's numerator reloads a binary32 copy of the previous total. */
    {
        const float distanceSum = previousDistance + nextDistance;

        if (distanceSum <= 0.0f) {
            return 0.0f;
        }
        /* The quotient, difference and interpolation remain live in x87
         * until the caller's binary32 result store. */
        previousDistance /= distanceSum;
        return (nextLookAhead - previousLookAhead) * previousDistance +
               previousLookAhead;
    }
}
#pragma optimize("p", on)

void VP_GetNodeAngles(int16_t nodeIndex, vec3_t outAngles)
{
    const vehicle_path_node_t *neighbor;
    int16_t count;
    float previousDistance;
    float nextDistance;

    const vehicle_path_node_t *node = &s_vehicleNodes[nodeIndex];

    if (!(node->angles[0] == vehPathDefaultAngles[0] && node->angles[1] == vehPathDefaultAngles[1] && node->angles[2] == vehPathDefaultAngles[2])) {
        outAngles[0] = node->angles[0];
        outAngles[1] = node->angles[1];
        outAngles[2] = node->angles[2];
        return;
    }



    previousDistance = nextDistance = 0.0f;
    {
        vec3_t previousAngles = { vehPathDefaultAngles[0], vehPathDefaultAngles[1], vehPathDefaultAngles[2] };
        vec3_t nextAngles = { vehPathDefaultAngles[0], vehPathDefaultAngles[1], vehPathDefaultAngles[2] };

        if (node->previousNodeIndex >= 0) {
            count = 0;
            neighbor = &s_vehicleNodes[node->previousNodeIndex];
            {
                for (; count < s_numVehicleNodes; neighbor = &s_vehicleNodes[neighbor->previousNodeIndex]) {
                    count++;
                    previousDistance += neighbor->segmentLength;
                    if (!(neighbor->angles[0] == vehPathDefaultAngles[0] && neighbor->angles[1] == vehPathDefaultAngles[1] && neighbor->angles[2] == vehPathDefaultAngles[2])) {
                        previousAngles[0] = neighbor->angles[0];
                        previousAngles[1] = neighbor->angles[1];
                        previousAngles[2] = neighbor->angles[2];
                        break;
                    }
                    if (neighbor->previousNodeIndex < 0 || neighbor->previousNodeIndex == nodeIndex) {
                        break;
                    }
                }
            }
        }

        count = 0;
        neighbor = &s_vehicleNodes[nodeIndex];
        {
            for (; count < s_numVehicleNodes; neighbor = &s_vehicleNodes[neighbor->nextNodeIndex]) {
                count++;
                if (!(neighbor->angles[0] == vehPathDefaultAngles[0] && neighbor->angles[1] == vehPathDefaultAngles[1] && neighbor->angles[2] == vehPathDefaultAngles[2])) {
                    nextAngles[0] = neighbor->angles[0];
                    nextAngles[1] = neighbor->angles[1];
                    nextAngles[2] = neighbor->angles[2];
                    break;
                }
                if (neighbor->nextNodeIndex < 0 || neighbor->nextNodeIndex == nodeIndex) {
                    break;
                }

                nextDistance += neighbor->segmentLength;
            }
        }

        if ((previousAngles[0] == vehPathDefaultAngles[0] && previousAngles[1] == vehPathDefaultAngles[1] && previousAngles[2] == vehPathDefaultAngles[2]) &&
            (nextAngles[0] == vehPathDefaultAngles[0] && nextAngles[1] == vehPathDefaultAngles[1] && nextAngles[2] == vehPathDefaultAngles[2])) {
            outAngles[0] = outAngles[1] = outAngles[2] = 0.0f;
            return;
        }

        if ((previousAngles[0] == vehPathDefaultAngles[0] && previousAngles[1] == vehPathDefaultAngles[1] && previousAngles[2] == vehPathDefaultAngles[2])) {
            outAngles[0] = nextAngles[0];
            outAngles[1] = nextAngles[1];
            outAngles[2] = nextAngles[2];
            return;
        }

        if ((nextAngles[0] == vehPathDefaultAngles[0] && nextAngles[1] == vehPathDefaultAngles[1] && nextAngles[2] == vehPathDefaultAngles[2])) {
            outAngles[0] = previousAngles[0];
            outAngles[1] = previousAngles[1];
            outAngles[2] = previousAngles[2];
            return;
        }

        /* Windows 0x54113..0x54350 stores the walked distances, their sum and
         * the shared interpolation fraction to binary32. */
        {
            const float distanceSum = previousDistance + nextDistance;

            if (distanceSum <= 0.0f) {
                outAngles[0] = outAngles[1] = outAngles[2] = 0.0f;
                return;
            }

            /* The shared interpolation fraction rounds to binary32 before all three lanes. */
            {
                const float fraction = previousDistance / distanceSum;
                outAngles[0] = LerpAngle(previousAngles[0], nextAngles[0], fraction);
                outAngles[1] = LerpAngle(previousAngles[1], nextAngles[1], fraction);
                outAngles[2] = LerpAngle(previousAngles[2], nextAngles[2], fraction);
            }
        }
    }
}
#pragma optimize("", on)

/* ------------------------------------------------------------------ */
/*  0x96cc2 / 0x96d3e / 0x96dbc  path cursor scalar leaves           */
/* ------------------------------------------------------------------ */

float VP_GetPathPositionSpeed(const vehicle_path_position_t *position)
{
    const vehicle_path_node_t *node = &s_vehicleNodes[position->nodeIndex];

    if (node->nextNodeIndex < 0) {
        return node->speed;
    }

    return node->speed +
           (s_vehicleNodes[node->nextNodeIndex].speed - node->speed) *
           position->fraction;
}

float VP_GetPathPositionLookAhead(const vehicle_path_position_t *position)
{
    const vehicle_path_node_t *node = &s_vehicleNodes[position->nodeIndex];

    if (node->nextNodeIndex < 0) {
        return node->lookAhead;
    }

    return node->lookAhead +
           (s_vehicleNodes[node->nextNodeIndex].lookAhead - node->lookAhead) *
           position->fraction;
}

float VP_GetPathPositionCurveFraction(const vehicle_path_position_t *position)
{
    const vehicle_path_node_t *nextNode;

    const vehicle_path_node_t *node = &s_vehicleNodes[position->nodeIndex];

    if (node->nextNodeIndex < 0) {
        return node->useNodeAngles != 0 ? 1.0f : 0.0f;
    }

    nextNode = &s_vehicleNodes[node->nextNodeIndex];
    if (node->useNodeAngles != 0 &&
        nextNode->useNodeAngles != 0) {
        return 1.0f;
    }
    if (node->useNodeAngles == 0 &&
        nextNode->useNodeAngles != 0) {
        return position->fraction;
    }
    if (node->useNodeAngles != 0 &&
        nextNode->useNodeAngles == 0) {
        return 1.0f - position->fraction;
    }

    return 0.0f;
}
#pragma optimize("p", on)

void VP_GetPathPositionAngles(const vehicle_path_position_t *position,
                              vec3_t outAngles)
{
    const vehicle_path_node_t *nextNode;
    vec3_t startAngles;
    vec3_t endAngles;

    const vehicle_path_node_t *node = &s_vehicleNodes[position->nodeIndex];

    if (node->nextNodeIndex < 0) {
        if (node->useNodeAngles != 0) {
            outAngles[0] = node->angles[0];
            outAngles[1] = node->angles[1];
            outAngles[2] = node->angles[2];
        }
        return;
    }

    nextNode =
        &s_vehicleNodes[node->nextNodeIndex];
    if (node->useNodeAngles == 0 && nextNode->useNodeAngles == 0) {
        return;
    }



    if (node->useNodeAngles != 0 && nextNode->useNodeAngles != 0) {
        startAngles[0] = node->angles[0];
        startAngles[1] = node->angles[1];
        startAngles[2] = node->angles[2];
        endAngles[0] = nextNode->angles[0];
        endAngles[1] = nextNode->angles[1];
        endAngles[2] = nextNode->angles[2];
    } else if (node->useNodeAngles == 0 && nextNode->useNodeAngles != 0) {
        startAngles[0] = outAngles[0];
        startAngles[1] = outAngles[1];
        startAngles[2] = outAngles[2];
        endAngles[0] = nextNode->angles[0];
        endAngles[1] = nextNode->angles[1];
        endAngles[2] = nextNode->angles[2];
    } else {
        startAngles[0] = node->angles[0];
        startAngles[1] = node->angles[1];
        startAngles[2] = node->angles[2];
        endAngles[0] = outAngles[0];
        endAngles[1] = outAngles[1];
        endAngles[2] = outAngles[2];
    }

    {
        int axis = 0;
        for (; axis < 3; axis++) {
            float from = startAngles[axis];
            float target = endAngles[axis];
            if (target - from > VEH_PATH_ANGLE_HALF_CIRCLE) {
                target -= VEH_PATH_ANGLE_FULL_CIRCLE;
            }
            if (target - from < -VEH_PATH_ANGLE_HALF_CIRCLE) {
                target += VEH_PATH_ANGLE_FULL_CIRCLE;
            }
            outAngles[axis] = (target - from) * position->fraction + from;
            {
                float normalized = AngleNormalize360(outAngles[axis]);
                if (normalized > VEH_PATH_ANGLE_HALF_CIRCLE) {
                    normalized -= VEH_PATH_ANGLE_FULL_CIRCLE;
                }
                outAngles[axis] = normalized;
            }
        }
    }
}
#pragma optimize("", on)

/* ------------------------------------------------------------------ */
/*  0x9707e  VP_CalcPathPosition                                      */
/* ------------------------------------------------------------------ */

void VP_CalcPathPosition(const vehicle_path_position_t *position,
                         vec3_t outOrigin)
{
    const vehicle_path_node_t *node = &s_vehicleNodes[position->nodeIndex];
    /* Windows 0x5475e..0x54776 retains both products and their sum in x87;
     * neither product has an intermediate binary32 store. */
    /* The same live distance survives the segment walk and all three
     * direction products, until each final origin store. */
    float distance = position->fraction * node->segmentLength + position->lookAhead * position->speed;

    {
        int16_t count = 0;
        for (; count < s_numVehicleNodes;) {
            count++;
            if (node->nextNodeIndex < 0 || node->segmentLength == 0.0f) {
                distance = 0.0f;
                break;
            }

            if (distance < node->segmentLength) {
                break;
            }

            distance -= node->segmentLength;
            node = &s_vehicleNodes[node->nextNodeIndex];
        }
    }

    /* origin[i] + direction[i]*distance: mul then add, 80-bit, one store */
    outOrigin[0] = node->origin[0] + node->direction[0] * distance;
    outOrigin[1] = node->origin[1] + node->direction[1] * distance;
    outOrigin[2] = node->origin[2] + node->direction[2] * distance;
}

/* ------------------------------------------------------------------ */
/*  0x97194  VP_ProjectPathPosition                                   */
/* ------------------------------------------------------------------ */

qboolean VP_ProjectPathPosition(vehicle_path_position_t *position,
                                const vec3_t projectDirection,
                                int16_t stopNodeIndex)
{
    int16_t nodeIndex = position->nodeIndex;
    const vehicle_path_node_t *node = &s_vehicleNodes[nodeIndex];
    float fraction = position->fraction;
    qboolean passedStopNode = qfalse;

    {
        int16_t count = 0;
        for (; count < s_numVehicleNodes;) {
            const vehicle_path_node_t *nextNode;
            vec3_t enterDelta;
            vec3_t exitDelta;
            float enterDistance;
            float exitDistance;

            count++;
            node = &s_vehicleNodes[nodeIndex];
            if (nodeIndex == stopNodeIndex) {
                passedStopNode = qtrue;
            }

            if (node->nextNodeIndex < 0 || node->segmentLength == 0.0f) {
                fraction = 0.0f;
                break;
            }

            nextNode = &s_vehicleNodes[node->nextNodeIndex];
            /* Windows 0x5485f..0x548b2 keeps these source-level float deltas
             * live in x87. The period compiler folds each dot in Z/Y/X order
             * before the completed projection stores to binary32. */
            enterDelta[0] = position->origin[0] - node->origin[0];
            enterDelta[1] = position->origin[1] - node->origin[1];
            enterDelta[2] = position->origin[2] - node->origin[2];
            /* No delta or product stores intervene before the two additions;
             * only enterDistance and exitDistance round to binary32. */
            enterDistance = enterDelta[0] * projectDirection[0] +
                            enterDelta[1] * projectDirection[1] +
                            enterDelta[2] * projectDirection[2];
            exitDelta[0] = nextNode->origin[0] - position->origin[0];
            exitDelta[1] = nextNode->origin[1] - position->origin[1];
            exitDelta[2] = nextNode->origin[2] - position->origin[2];
            exitDistance = exitDelta[0] * projectDirection[0] +
                           exitDelta[1] * projectDirection[1] +
                           exitDelta[2] * projectDirection[2];

            if (enterDistance == 0.0f && exitDistance == 0.0f) {
                fraction = 0.0f;
                break;
            }

            /* 0x9733f..0x9735f advances only when either projection is
             * ordered-negative.  Unordered values therefore take this fraction
             * path too; spelling this as >= would reject them. */
            if (!(enterDistance < 0.0f) && !(exitDistance < 0.0f)) {
                /* The sum and quotient remain live in x87. Inlined speed and
                 * look-ahead interpolation reuse the quotient after its store. */
                fraction = enterDistance / (enterDistance + exitDistance);
                break;
            }

            nodeIndex = node->nextNodeIndex;
        }
    }

    position->nodeIndex = nodeIndex;
    position->reachedEnd = node->nextNodeIndex < 0 ? 1 : 0;
    position->fraction = fraction;
    position->speed = VP_GetPathPositionSpeed(position);
    position->lookAhead = VP_GetPathPositionLookAhead(position);
    position->curveFraction = VP_GetPathPositionCurveFraction(position);
    return passedStopNode;
}

/* ------------------------------------------------------------------ */
/*  0x973e0 / 0x9743e  path cursor target-node refresh leaves         */
/* ------------------------------------------------------------------ */

void VP_UpdatePathPositionTargetNode(vehicle_path_position_t *position)
{
    const int16_t nodeIndex =
        VP_GetNodeIndex(position->targetNode.targetname, NULL);

    if (nodeIndex >= 0) {
        VP_CopyNode(&position->targetNode, &s_vehicleNodes[nodeIndex]);
    }
}

void VP_UpdatePathPositionCachedNode(vehicle_path_position_t *position)
{
    const int16_t nodeIndex =
        VP_GetNodeIndex(position->targetNode.targetname, NULL);

    if (nodeIndex >= 0) {
        VP_CopyNode(&position->cachedNode, &s_vehicleNodes[nodeIndex]);
    }
}

/* ------------------------------------------------------------------ */
/*  0x9749c  VP_DrawVehiclePathPosition                               */
/* ------------------------------------------------------------------ */

static void VP_DrawVehiclePathPosition(vehicle_path_position_t *position)
{
    vehicle_path_position_t previous;
    vehicle_path_position_t current;
    int done = 0;
    int16_t lastNodeIndex = -1;
    int iterations = 0;

    memcpy(&previous, position, sizeof(previous));
    memcpy(&current, position, sizeof(current));
    vehDebugPathSegmentNeedsInit = qtrue;

    while (!done) {
        iterations++;
        if (iterations > VEH_PATH_DEBUG_MAX_ITERS) {
            Com_Printf("WARNING: Invalid vehicle path.  Possible infinite loop\n");
            break;
        }

        {
            const int16_t nodeIndex = position->nodeIndex;
            if (previous.nodeIndex != nodeIndex) {
                lastNodeIndex = nodeIndex;
            }

            memcpy(&previous, &current, sizeof(previous));
            {
                const int reachedLastNode = G_VehUpdatePathPos(&current, lastNodeIndex);
                if (current.reachedEnd != 0 || reachedLastNode != 0) {
                    done = 1;
                }

                VP_DebugPathSegment(previous.origin, current.origin, done);
            }
        }
    }

    {
        const vec4_t currentColor = { 0.0f, 1.0f, 0.0f, 1.0f };
        const vec4_t linkColor = { 0.0f, 0.0f, 1.0f, 1.0f };
        iterations = 0;
        {
            const vehicle_path_node_t *node = &s_vehicleNodes[position->nodeIndex];
            for (;;) {
                vec3_t mins;
                vec3_t maxs;

                if (iterations >= s_numVehicleNodes) {
                    return;
                }
                iterations++;

                maxs[0] = node->origin[0] + VEH_PATH_DEBUG_BOX_HALF_SIZE;
                maxs[1] = node->origin[1] + VEH_PATH_DEBUG_BOX_HALF_SIZE;
                maxs[2] = node->origin[2] + VEH_PATH_DEBUG_BOX_HALF_SIZE;
                mins[0] = node->origin[0] - VEH_PATH_DEBUG_BOX_HALF_SIZE;
                mins[1] = node->origin[1] - VEH_PATH_DEBUG_BOX_HALF_SIZE;
                mins[2] = node->origin[2] - VEH_PATH_DEBUG_BOX_HALF_SIZE;

                if (node == &s_vehicleNodes[position->nodeIndex]) {
                    G_DebugBox(maxs, mins, currentColor, 1, 0);
                } else {
                    G_DebugBox(maxs, mins, linkColor, 1, 0);
                }

                if (node->nextNodeIndex < 0) {
                    return;
                }
                if (node->nextNodeIndex == position->nodeIndex) {
                    return;
                }
                node = &s_vehicleNodes[node->nextNodeIndex];
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x977ca  G_InitVehiclePaths                                       */
/* ------------------------------------------------------------------ */

void G_InitVehiclePaths(void)
{
    s_numVehicleNodes = 0;
}

/* ------------------------------------------------------------------ */
/*  0x977e6 / 0x9787c  G_FreeVehiclePaths                             */
/* ------------------------------------------------------------------ */

void G_FreeVehiclePaths(void)
{
    {
        int16_t index = 0;
        for (; index < s_numVehicleNodes; index++) {
            vehicle_path_node_t *node = &s_vehicleNodes[index];

            Scr_FreeEntityNum(node->scriptObjectId,
                              SCRIPT_OBJECT_VEHICLE_NODE);
            Scr_SetString(&node->targetname, 0);
            Scr_SetString(&node->target, 0);
        }
    }

    s_numVehicleNodes = 0;
}

void G_FreeVehiclePathsScriptInfo(void)
{
    {
        int16_t index = 0;
        for (; index < s_numVehicleNodes; index++) {
            Scr_FreeEntityNum(s_vehicleNodes[index].scriptObjectId,
                              SCRIPT_OBJECT_VEHICLE_NODE);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x978e0  G_SetupVehiclePaths                                      */
/* ------------------------------------------------------------------ */

void G_SetupVehiclePaths(void)
{
    int16_t index;

    for (index = 0; index < s_numVehicleNodes; index++) {
        vehicle_path_node_t *node = &s_vehicleNodes[index];

        if (node->target != 0) {
            node->nextNodeIndex = (int16_t)VP_GetNodeIndex(node->target, NULL);
        }

        {
            int16_t otherIndex = 0;
            for (; otherIndex < s_numVehicleNodes;
                 otherIndex++) {
                const vehicle_path_node_t *otherNode = &s_vehicleNodes[otherIndex];

                if (index != otherIndex && node->targetname == otherNode->target) {
                    node->previousNodeIndex = otherIndex;
                    break;
                }
            }
        }

        if (node->nextNodeIndex == index) {
            node->nextNodeIndex = -1;
        }
        if (node->previousNodeIndex == index) {
            node->previousNodeIndex = -1;
        }
    }

    for (index = 0; index < s_numVehicleNodes; index++) {
        vehicle_path_node_t *node = &s_vehicleNodes[index];

        if (node->nextNodeIndex >= 0) {
            node->direction[0] = s_vehicleNodes[node->nextNodeIndex].origin[0] - node->origin[0];
            node->direction[1] = s_vehicleNodes[node->nextNodeIndex].origin[1] - node->origin[1];
            node->direction[2] = s_vehicleNodes[node->nextNodeIndex].origin[2] - node->origin[2];
            node->segmentLength = VectorNormalize(node->direction);

            if (node->useNodeAngles == 0) {
                vectoangles(node->direction, node->angles);
            }
        }
    }

    for (index = 0; index < s_numVehicleNodes; index++) {
        vehicle_path_node_t *node = &s_vehicleNodes[index];

        node->speed = VP_GetNodeSpeed(index);
        node->lookAhead = VP_GetNodeLookAhead(index);
        if (node->speed < 0.0f) {
            Com_Error(ERR_DROP, VEH_PATH_NODE_NEGATIVE_SPEED_ERROR,
                      node->origin[0], node->origin[1], node->origin[2]);
        }

        if (node->useNodeAngles != 0) {
            VP_GetNodeAngles(index, node->angles);
        }

        /* Each normalization is inlined, with its local float store before
         * the half-circle comparison and the final node-angle store. */
        {
            float normalized = AngleNormalize360(node->angles[0]);
            if (normalized > VEH_PATH_ANGLE_HALF_CIRCLE) {
                normalized -= VEH_PATH_ANGLE_FULL_CIRCLE;
            }
            node->angles[0] = normalized;
        }
        {
            float normalized = AngleNormalize360(node->angles[1]);
            if (normalized > VEH_PATH_ANGLE_HALF_CIRCLE) {
                normalized -= VEH_PATH_ANGLE_FULL_CIRCLE;
            }
            node->angles[1] = normalized;
        }
        {
            float normalized = AngleNormalize360(node->angles[2]);
            if (normalized > VEH_PATH_ANGLE_HALF_CIRCLE) {
                normalized -= VEH_PATH_ANGLE_FULL_CIRCLE;
            }
            node->angles[2] = normalized;
        }

        if (node->speed <= 0.0f || node->lookAhead <= 0.0f) {
            node->nextNodeIndex = -1;
        }
        if (node->nextNodeIndex < 0) {
            if (node->speed <= 0.0f) {
                node->speed = 1.0f;
            }
            if (node->lookAhead <= 0.0f) {
                node->lookAhead = 1.0f;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x97c3c  G_DrawVehiclePaths                                       */
/* ------------------------------------------------------------------ */

void G_DrawVehiclePaths(void)
{
    const char *pathName = g_vehicleDrawPath.string;

    if (pathName[0] == '\0' || pathName[0] == '0') {
        return;
    }

    {
        int16_t index = 0;
        for (; index < s_numVehicleNodes; index++) {
            vehicle_path_position_t position;

            const char *nodeName = SL_ConvertToString(s_vehicleNodes[index].targetname);
            if (strcmp(nodeName, pathName) != 0) {
                continue;
            }

            /* The initializer replaces these four string ids; the remaining
             * path fields are initialized by G_VehSetUpPathPos. */
            position.targetNode.targetname = 0;
            position.targetNode.target = 0;
            position.cachedNode.targetname = 0;
            position.cachedNode.target = 0;
            G_VehSetUpPathPos(&position, index);
            VP_DrawVehiclePathPosition(&position);
            return;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x97d40 / 0x97e08  path position lifecycle                        */
/* ------------------------------------------------------------------ */

void G_VehInitPathPos(vehicle_path_position_t *position)
{
    position->nodeIndex = -1;
    position->reachedEnd = 0;
    position->fraction = 0.0f;
    position->speed = 0.0f;
    position->lookAhead = 0.0f;
    position->curveFraction = 0.0f;
    position->origin[0] = position->origin[1] = position->origin[2] = 0.0f;
    position->currentAngles[0] = position->currentAngles[1] = position->currentAngles[2] = 0.0f;
    position->lookAheadOrigin[0] = position->lookAheadOrigin[1] = position->lookAheadOrigin[2] = 0.0f;
    VP_InitNode(&position->targetNode, -1);
    VP_InitNode(&position->cachedNode, -1);
}

void G_VehFreePathPos(vehicle_path_position_t *position)
{
    Scr_SetString(&position->targetNode.targetname, 0);
    Scr_SetString(&position->targetNode.target, 0);
    Scr_SetString(&position->cachedNode.targetname, 0);
    Scr_SetString(&position->cachedNode.target, 0);
}

/* ------------------------------------------------------------------ */
/*  0x97e78 / 0x97fa4 / 0x98154  path position update                 */
/* ------------------------------------------------------------------ */

void G_VehSetUpPathPos(vehicle_path_position_t *position, int16_t nodeIndex)
{
    const vehicle_path_node_t *node = &s_vehicleNodes[nodeIndex];

    position->nodeIndex = nodeIndex;
    position->reachedEnd = 0;
    position->fraction = 0.0f;
    position->speed = node->speed;
    position->lookAhead = node->lookAhead;
    position->curveFraction = node->useNodeAngles != 0 ? 1.0f : 0.0f;
    position->origin[0] = node->origin[0];
    position->origin[1] = node->origin[1];
    position->origin[2] = node->origin[2];
    position->currentAngles[0] = node->angles[0];
    position->currentAngles[1] = node->angles[1];
    position->currentAngles[2] = node->angles[2];
    position->lookAheadOrigin[0] = node->origin[0];
    position->lookAheadOrigin[1] = node->origin[1];
    position->lookAheadOrigin[2] = node->origin[2];
    VP_InitNode(&position->targetNode, -1);
    VP_InitNode(&position->cachedNode, -1);
}

int G_VehUpdatePathPos(vehicle_path_position_t *position, int16_t lastNodeIndex)
{
    qboolean reachedLastNode = qfalse;

    if (position->reachedEnd != 0) {
        return qfalse;
    }

    VP_UpdatePathPositionTargetNode(position);
    VP_CalcPathPosition(position, position->lookAheadOrigin);

    {
        vec3_t pathDelta;

        pathDelta[0] = position->lookAheadOrigin[0] - position->origin[0];
        pathDelta[1] = position->lookAheadOrigin[1] - position->origin[1];
        pathDelta[2] = position->lookAheadOrigin[2] - position->origin[2];

        if (VectorNormalize(pathDelta) > 0.0f) {
            vectoangles(pathDelta, position->currentAngles);
            position->currentAngles[0] =
                AngleNormalize180(position->currentAngles[0]);
            position->currentAngles[1] =
                AngleNormalize180(position->currentAngles[1]);
            position->currentAngles[2] =
                AngleNormalize180(position->currentAngles[2]);

            {
                const float frameStep = position->speed * VEH_PHYSICS_FRAME_SECONDS;
                position->origin[0] += frameStep * pathDelta[0];
                position->origin[1] += frameStep * pathDelta[1];
                position->origin[2] += frameStep * pathDelta[2];

                reachedLastNode =
                    VP_ProjectPathPosition(position, pathDelta, lastNodeIndex);
                VP_GetPathPositionAngles(position, position->currentAngles);
            }
        } else {
            position->reachedEnd = 1;
        }
    }

    VP_UpdatePathPositionCachedNode(position);
    return reachedLastNode;
}

void G_VehSetSwitchNode(vehicle_path_position_t *position,
                        int16_t fromNodeIndex, int16_t toNodeIndex)
{
    VP_InitNode(&position->targetNode, -1);
    VP_InitNode(&position->cachedNode, -1);

    if (fromNodeIndex >= 0 && toNodeIndex >= 0) {
        const vehicle_path_node_t *fromNode = &s_vehicleNodes[fromNodeIndex];
        const vehicle_path_node_t *toNode = &s_vehicleNodes[toNodeIndex];

        VP_CopyNode(fromNode, &position->targetNode);
        VP_CopyNode(fromNode, &position->cachedNode);
        position->targetNode.nextNodeIndex = toNodeIndex;
        position->targetNode.direction[0] =
            toNode->origin[0] - fromNode->origin[0];
        position->targetNode.direction[1] =
            toNode->origin[1] - fromNode->origin[1];
        position->targetNode.direction[2] =
            toNode->origin[2] - fromNode->origin[2];
        position->targetNode.segmentLength =
            VectorNormalize(position->targetNode.direction);
    }
}

/* ------------------------------------------------------------------ */
/*  0x98272  SP_info_vehicle_node                                     */
/* ------------------------------------------------------------------ */

void SP_info_vehicle_node(qboolean useNodeAngles)
{
    vehicle_path_node_t *node;

    if (s_numVehicleNodes >= VEH_MAX_PATH_NODES) {
        Com_Error(ERR_DROP, VEH_PATH_NODE_MAX_COUNT_ERROR, VEH_MAX_PATH_NODES);
    }

    node = &s_vehicleNodes[s_numVehicleNodes];
    VP_InitNode(node, s_numVehicleNodes);
    s_numVehicleNodes++;

    VP_ParseVehicleNodeSpawnVars(node);
    node->useNodeAngles = useNodeAngles;

    if (node->targetname == 0) {
        Com_Error(ERR_DROP, VEH_PATH_NODE_NO_NAME_ERROR, node->origin[0],
                  node->origin[1], node->origin[2]);
    }

    if (node->speed >= 0.0f) {
        node->speed *= VEH_INFO_SPEED_SCALE;
    }
}

/* ------------------------------------------------------------------ */
/*  0x9836c  GScr_GetVehicleNodeIndex                                 */
/* ------------------------------------------------------------------ */

int16_t GScr_GetVehicleNodeIndex(uint32_t paramIndex)
{
    int classnum;
    uint32_t objectNum = Scr_GetEntityNum(paramIndex, &classnum);

    if (classnum == SCRIPT_OBJECT_VEHICLE_NODE &&
        objectNum < (uint32_t)s_numVehicleNodes) {
        return (int16_t)objectNum;
    }

    Scr_ParamError(paramIndex, VEH_NOT_VEHICLE_NODE_ERROR);
    return -1;
}

/* ------------------------------------------------------------------ */
/*  0x983d4  GScr_AddFieldsForVehicleNode                             */
/* ------------------------------------------------------------------ */

void GScr_AddFieldsForVehicleNode(void)
{
    const uint16_t classnum =
        g_scr_data.classMap[SCRIPT_OBJECT_VEHICLE_NODE].classnum;

    {
        const vehicle_node_spawn_field_t *field = vehicleNodeSpawnFields;
        for (; field->name != 0; field++) {
            switch (field->type) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 5:
            case 6:
            case 7:
            case 9:
                Scr_AddClassField(classnum, field->name, field - vehicleNodeSpawnFields);
                break;
            default:
                break;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x9846c  GScr_GetVehicleNodeField                                 */
/* ------------------------------------------------------------------ */

void GScr_GetVehicleNodeField(int entityNum, int fieldIndex)
{
    const vehicle_node_spawn_field_t *field = &vehicleNodeSpawnFields[fieldIndex];

    Scr_GetGenericField(&s_vehicleNodes[entityNum], field->type,
                        field->offset);
}

/* ------------------------------------------------------------------ */
/*  0x984d2  GScr_GetVehicleNode                                      */
/* ------------------------------------------------------------------ */

void GScr_GetVehicleNode(void)
{
    const vehicle_node_spawn_field_t *field;
    vehicle_path_node_t *match;

    uint16_t value = Scr_GetConstString(0);
    const char *fieldName = Scr_GetString(1);
    int fieldIndex = (int)Scr_GetOffset(
        g_scr_data.classMap[SCRIPT_OBJECT_VEHICLE_NODE].classnum,
        fieldName);

    if (fieldIndex < 0) {
        return;
    }

    field = &vehicleNodeSpawnFields[fieldIndex];
    if (field->type != 5) {
        Scr_ParamError(1, VEH_NODE_KEY_NOT_STRING_ERROR);
    }

    match = NULL;
    {
        int16_t index = 0;
        for (; index < s_numVehicleNodes; index++) {
            vehicle_path_node_t *node = &s_vehicleNodes[index];
            uint16_t fieldValue =
                *(uint16_t *)(void *)&((uint8_t *)(void *)node)
                    [field->offset];

            if (fieldValue == 0 || fieldValue != value) {
                continue;
            }

            if (match != NULL) {
                Scr_Error(VEH_NODE_MULTIPLE_MATCH_ERROR);
            }
            match = node;
        }
    }

    if (match != NULL) {
        Scr_AddEntityNum(match->scriptObjectId,
                         SCRIPT_OBJECT_VEHICLE_NODE);
    }
}

/* ------------------------------------------------------------------ */
/*  0x9860a  GScr_GetVehicleNodeArray                                 */
/* ------------------------------------------------------------------ */

void GScr_GetVehicleNodeArray(void)
{
    const vehicle_node_spawn_field_t *field;

    uint16_t value = Scr_GetConstString(0);
    const char *fieldName = Scr_GetString(1);
    int fieldIndex = (int)Scr_GetOffset(
        g_scr_data.classMap[SCRIPT_OBJECT_VEHICLE_NODE].classnum,
        fieldName);

    if (fieldIndex < 0) {
        return;
    }

    field = &vehicleNodeSpawnFields[fieldIndex];
    if (field->type != 5) {
        Scr_ParamError(1, VEH_NODE_KEY_NOT_STRING_ERROR);
    }

    Scr_MakeArray();
    {
        int16_t index = 0;
        for (; index < s_numVehicleNodes; index++) {
            vehicle_path_node_t *node = &s_vehicleNodes[index];
            uint16_t fieldValue =
                *(uint16_t *)(void *)&((uint8_t *)(void *)node)
                    [field->offset];

            if (fieldValue != 0 && fieldValue == value) {
                Scr_AddEntityNum(node->scriptObjectId,
                                 SCRIPT_OBJECT_VEHICLE_NODE);
                Scr_AddArray();
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x98726  GScr_GetAllVehicleNodes                                  */
/* ------------------------------------------------------------------ */

void GScr_GetAllVehicleNodes(void)
{
    Scr_MakeArray();
    {
        int16_t index = 0;
        for (; index < s_numVehicleNodes; index++) {
            Scr_AddEntityNum(s_vehicleNodes[index].scriptObjectId,
                             SCRIPT_OBJECT_VEHICLE_NODE);
            Scr_AddArray();
        }
    }
}

#ifdef __cplusplus
}
#endif
