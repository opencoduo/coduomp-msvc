/*
 * Retail game g_scr_vehicle translation unit (0x2003f020..0x2004d420): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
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
#include "math/vector_macros.h"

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

/* ---- declarations of the former vehicle_slide_move.c ---- */
#define VEH_SLIDE_GRAVITY_STEP         40.0f
#define VEH_SLIDE_MAX_BUMPS            4
#define VEH_SLIDE_MAX_CLIP_PLANES      5
#define VEH_SLIDE_CLIP_EPSILON         0.1f
#define VEH_SLIDE_RECOLLIDE_DOT        0.99f

/* ------------------------------------------------------------------ */
/*  0x8036e  VEH_SlideMove                                            */
/* ------------------------------------------------------------------ */


#define DotProduct(a, b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])
#define VectorClear(v) ((v)[0] = (v)[1] = (v)[2] = 0.0f)
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, out) ((out)[0] = (v)[0] * (s), (out)[1] = (v)[1] * (s), (out)[2] = (v)[2] * (s))
#define VectorMA(v, s, direction, out) ((out)[0] = (v)[0] + (s) * (direction)[0], (out)[1] = (v)[1] + (s) * (direction)[1], (out)[2] = (v)[2] + (s) * (direction)[2])


/* Functions used before their definition in retail order. */
void Scr_Vehicle_Controller(gentity_t *ent, uint32_t *partBits);
void Scr_Vehicle_Pain(gentity_t *ent, gentity_t *attacker, int damage, const float *point, int mod, const float *dir, int hitLocation);
void Scr_Vehicle_Die(gentity_t *ent, gentity_t *inflictor, gentity_t *attacker, int damage, int mod, int weapon, const float *dir, int hitLocation);
void Scr_Vehicle_Init(gentity_t *ent);
void Scr_Vehicle_Use(gentity_t *self, gentity_t *other, gentity_t *activator);
void Scr_Vehicle_Touch(gentity_t *self, gentity_t *other, int traceMode);
qboolean VEH_UnlinkPlayer(gentity_t *player, int keepVehicle);
void Scr_Vehicle_Think(gentity_t *ent);
void G_VEH_FireGunner(uint32_t scriptObject, qboolean ignoreReady);


/* Vehicle info table */
static vehicleInfo_t g_vehicleInfoTable[VEH_MAX_SCR_VEHICLES];

static int16_t g_vehicleInfoCount;

static vehicle_state_t vehClientPhysicsRecords[VEH_PHYSICS_CLIENT_COUNT];






static int vehClientThinkRecursing = 0;

static const char *vehicleTypeNames[VEHICLE_TYPE_COUNT] = {
    "** unknown **",
    "4 wheel",
    "tank",
    "plane",
    "boat",
    "artillery"
};

const char *vehicleWheelTagNames[VEH_WHEEL_TAG_COUNT] = {
    "tag_wheel_front_left",
    "tag_wheel_front_right",
    "tag_wheel_back_left",
    "tag_wheel_back_right",
    "tag_wheel_middle_left",
    "tag_wheel_middle_right"
};

const char *vehiclePrimaryFlashTagNames[VEH_TAG_FLASH_COUNT] = {
    "tag_flash",
    "tag_flash_11",
    "tag_flash_2",
    "tag_flash_22"
};

const char *vehicleAltFireTagNames[VEH_TAG_FLASH_COUNT] = {
    "tag_altfire",
    "tag_altfire_11",
    "tag_altfire_2",
    "tag_altfire_22"
};

const char *vehicleSecondaryFlashTagNames[VEH_TAG_FLASH_COUNT] = {
    "tag_secondary_flash",
    "tag_secondary_flash_11",
    "tag_secondary_flash_2",
    "tag_secondary_flash_22"
};

/* Retail .rdata keeps the method table, s_numVehicleFields, kVehSafetyBuffer,
 * vehCheckSolidOffsets and vehUnstickOffsets in this definition order
 * (0x2006fcb8..0x2006ff37) and the table's names after the parse-field names
 * (0x2007bdf8..), so the table is defined here, before vehicleParseFields. */
/* Forward declarations for the table below. */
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
void CMD_VEH_MakeVehicleUsable(uint32_t scriptObject);
void CMD_VEH_MakeVehicleUnusable(uint32_t scriptObject);
void CMD_VEH_AddVehicleToCompass(uint32_t scriptObject);
void CMD_VEH_RemoveVehicleFromCompass(uint32_t scriptObject);
void CMD_VEH_StartEngineSound(uint32_t scriptObject);
void CMD_VEH_StopEngineSound(uint32_t scriptObject);
void CMD_VEH_SetTurretTargetVec(uint32_t scriptObject);
void CMD_VEH_SetTurretTargetEnt(uint32_t scriptObject);
void CMD_VEH_ClearTurretTarget(uint32_t scriptObject);
void CMD_VEH_FireTurret(uint32_t scriptObject);
void CMD_VEH_FireAltTurret(uint32_t scriptObject);
void CMD_VEH_FireGunner(uint32_t scriptObject);
void CMD_VEH_IsTurretReady(uint32_t scriptObject);
void CMD_VEH_GetFireTime(uint32_t scriptObject);
void CMD_VEH_GetAltHeat(uint32_t scriptObject);
void CMD_VEH_GetAltOverheating(uint32_t scriptObject);
void CMD_VEH_GetGunnerOverheating(uint32_t scriptObject);
void CMD_VEH_GetGunnerHeat(uint32_t scriptObject);
void CMD_VEH_GetDismountSpot(uint32_t scriptObject);

static const script_method_t scriptVehicleMethods[] = {
    { "attachpath", CMD_VEH_AttachPath },
    { "startpath", CMD_VEH_StartPath },
    { "setswitchnode", CMD_VEH_SetSwitchNode },
    { "setwaitnode", CMD_VEH_SetWaitNode },
    { "setwaitspeed", CMD_VEH_SetWaitSpeed },
    { "setspeed", CMD_VEH_SetSpeed },
    { "resumespeed", CMD_VEH_ResumeSpeed },
    { "joltbody", CMD_VEH_JoltBody },
    { "freevehicle", CMD_VEH_FreeVehicle },
    { "getwheelsurface", CMD_VEH_GetWheelSurface },
    { "getspeedmph", CMD_VEH_GetSpeedMPH },
    { "getvehicleowner", CMD_VEH_GetVehicleOwner },
    { "startenginesound", CMD_VEH_StartEngineSound },
    { "stopenginesound", CMD_VEH_StopEngineSound },
    { "makevehicleusable", CMD_VEH_MakeVehicleUsable },
    { "makevehicleunusable", CMD_VEH_MakeVehicleUnusable },
    { "addvehicletocompass", CMD_VEH_AddVehicleToCompass },
    { "removevehiclefromcompass", CMD_VEH_RemoveVehicleFromCompass },
    { "setturrettargetvec", CMD_VEH_SetTurretTargetVec },
    { "setturrettargetent", CMD_VEH_SetTurretTargetEnt },
    { "clearturrettarget", CMD_VEH_ClearTurretTarget },
    { "fireturret", CMD_VEH_FireTurret },
    { "firealtturret", CMD_VEH_FireAltTurret },
    { "firegunner", CMD_VEH_FireGunner },
    { "isturretready", CMD_VEH_IsTurretReady },
    { "get_fire_time", CMD_VEH_GetFireTime },
    { "getaltheat", CMD_VEH_GetAltHeat },
    { "getgunnerheat", CMD_VEH_GetGunnerHeat },
    { "getaltoverheating", CMD_VEH_GetAltOverheating },
    { "getgunneroverheating", CMD_VEH_GetGunnerOverheating },
    { "getdismountspot", CMD_VEH_GetDismountSpot }
};

const uint16_t s_numVehicleFields = 58;

const float kVehSafetyBuffer = 25.0f;

const float vehCheckSolidOffsets[VEH_SOLID_SWEEP_COUNT][3] = {
    {1.2f, -1.0f, 0.0f},
    {1.3f, 0.0f, 0.0f},
    {1.2f, 1.0f, 0.0f},
    {-1.25f, 1.0f, 0.0f},
    {-1.35f, 0.0f, 0.0f},
    {-1.25f, -1.0f, 0.0f}
};

const float vehUnstickOffsets[VEH_UNSTICK_VECTOR_COUNT * 3] = {
    0.0f, 0.0f, 1.0f,
    -1.0f, 0.0f, 1.0f,
    0.0f, -1.0f, 1.0f,
    1.0f, 0.0f, 1.0f,
    0.0f, 1.0f, 1.0f,
    -1.0f, 0.0f, 0.0f,
    0.0f, -1.0f, 0.0f,
    1.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, -1.0f,
    -1.0f, 0.0f, -1.0f,
    0.0f, -1.0f, -1.0f,
    1.0f, 0.0f, -1.0f,
    0.0f, 1.0f, -1.0f,
    -1.0f, -1.0f, 1.0f,
    1.0f, -1.0f, 1.0f,
    1.0f, 1.0f, 1.0f,
    -1.0f, 1.0f, 1.0f,
    -1.0f, -1.0f, 0.0f,
    1.0f, -1.0f, 0.0f,
    1.0f, 1.0f, 0.0f,
    -1.0f, 1.0f, 0.0f,
    -1.0f, -1.0f, -1.0f,
    1.0f, -1.0f, -1.0f,
    1.0f, 1.0f, -1.0f,
    -1.0f, 1.0f, -1.0f
};

parseField_t vehicleParseFields[] = {
        VEHICLE_PARSE_FIELD("type", type, VEH_PARSE_FIELD_TYPE_VEHICLE),
        VEHICLE_PARSE_FIELD("steerWheels", steerWheels, PARSE_FIELD_BOOL),
        VEHICLE_PARSE_FIELD("texureScroll", textureScroll, PARSE_FIELD_BOOL),
        VEHICLE_PARSE_FIELD("quadBarrel", primaryDualFlash, PARSE_FIELD_BOOL),
        VEHICLE_PARSE_FIELD("bulletDamage", bulletDamageEnabled, PARSE_FIELD_BOOL),
        VEHICLE_PARSE_FIELD("grenadeDamage", grenadeDamageEnabled, PARSE_FIELD_BOOL),
        VEHICLE_PARSE_FIELD("projectileDamage", explosiveDamageEnabled, PARSE_FIELD_BOOL),
        VEHICLE_PARSE_FIELD("texureScrollScale", textureScrollScale, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("maxSpeed", maxSpeed, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("accel", acceleration, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("rotRate", steeringLimit, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("rotAccel", steeringRate, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("collisionDamage", collisionDamageScale, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("collisionSpeed", pathSpeed, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("suspensionTravel", suspensionTravel, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("maxBodyPitch", forwardInputScale, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("maxBodyRoll", verticalInputScale, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("hasGunner", gunnerSeatEnabled, PARSE_FIELD_BOOL),
        VEHICLE_PARSE_FIELD("numPassengers", extraPassengerCount, PARSE_FIELD_INT),
        VEHICLE_PARSE_FIELD("turretWeapon", turretWeapon, PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("turretAltWeapon", turretAltWeapon, PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("turretHorizSpanLeft", primaryYawLimitPos, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretHorizSpanRight", primaryYawLimitNeg, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretVertSpanUp", primaryPitchLimitNeg, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretVertSpanDown", primaryPitchLimitPos, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretRotRate", primaryTurnRate, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretGunnerWeapon", turretGunnerWeapon, PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("turretGunnerHorizSpanLeft", gunnerYawLimitPos, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretGunnerHorizSpanRight", gunnerYawLimitNeg, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretGunnerVertSpanUp", gunnerPitchLimitNeg, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretGunnerVertSpanDown", gunnerPitchLimitPos, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("turretGunnerRotRate", gunnerTurnRate, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("lowIdleSnd", soundNames[0], PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("highIdleSnd", soundNames[1], PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("lowEngineSnd", soundNames[2], PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("highEngineSnd", soundNames[3], PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("turretSpinSnd", soundNames[4], PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("turretStopSnd", soundNames[5], PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("impactSnd", soundNames[6], PARSE_FIELD_STRING_ALLOC),
        VEHICLE_PARSE_FIELD("engineSndSpeed", pathSpeedDenom, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("dmgScaleFront", damageScaleFront, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("dmgScaleSide", damageScaleSide, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("dmgScaleBehind", damageScaleRear, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("dmgScaleUnder", damageScaleTop, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("dmgScaleBullet", damageScaleBullet, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("minsX", collisionBoundsSource[0], PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("minsY", collisionBoundsSource[1], PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("minsZ", collisionBoundsSource[2], PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("maxsX", collisionBoundsSource[3], PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("maxsY", collisionBoundsSource[4], PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("maxsZ", collisionBoundsSource[5], PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("accelFwdRollDegrees", rollInputScale, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("accelSideRollDegrees", steeringRollScale, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("accelSpringTension", rollLimit, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("stepsize", stepSize, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("collisionFrontDist", dismountForwardOffset, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("collisionBackDist", dismountBackOffset, PARSE_FIELD_FLOAT),
        VEHICLE_PARSE_FIELD("useHintString", hintString, PARSE_FIELD_STRING_ALLOC),
};

typedef char vehicle_parse_field_count_check[
    (sizeof(vehicleParseFields) / sizeof(vehicleParseFields[0]) ==
     58)
        ? 1
        : -1];

/* Retail unit-local .bss 0x200aa41c..0x200c97c9. A unit's .bss is
 * ordered by a hash of the symbol names; the
 * spellings vehGroundTrace, s_backupPathPos and backupState reproduce
 * retail's order (the original names are unknown). */
static struct vehicle_ground_trace_s vehGroundTrace;

static vehicle_path_position_t s_backupPathPos; /* DAT_00103620 */

static vehicle_physics_state_t backupState;  /* DAT_001036d8 */

/* ------------------------------------------------------------------ */
/*  0x7bfa8  VEH_Strcpy                                           */
/* ------------------------------------------------------------------ */

void VEH_Strcpy(char *dest, const char *src)
{
    strcpy(dest, src);
}

/* ------------------------------------------------------------------ */
/*  0x7bfd2  VEH_DebugLine                                            */
/* ------------------------------------------------------------------ */

void VEH_DebugLine(const float *start, const float *end, float red, float green, float blue)
{
    const vec4_t color = { red, green, blue, 1.0f };

    G_DebugLine(start, end, color, 1, 0);
}

/* ------------------------------------------------------------------ */
/*  0x7c02c  VEH_DebugBox                                             */
/* ------------------------------------------------------------------ */

void VEH_DebugBox(const float *origin, float size, float red, float green, float blue)
{
    const vec4_t color = { red, green, blue, 1.0f };
    vec3_t maxs;
    vec3_t mins;

    maxs[0] = origin[0] + size * 0.5f;
    maxs[1] = origin[1] + size * 0.5f;
    maxs[2] = origin[2] + size * 0.5f;

    mins[0] = origin[0] - size * 0.5f;
    mins[1] = origin[1] - size * 0.5f;
    mins[2] = origin[2] - size * 0.5f;

    G_DebugBox(maxs, mins, color, 1, 0);
}

/* ------------------------------------------------------------------ */
/*  0x7c110  VEH_DebugCircleVertical                                  */
/* ------------------------------------------------------------------ */

void VEH_DebugCircleVertical(const float *origin, float radius, float height,
                             float red, float green, float blue)
{
    const vec4_t color = { red, green, blue, 1.0f };
    vec3_t top;

    top[0] = origin[0];
    top[1] = origin[1];
    top[2] = origin[2] + height;

    G_DebugCircle(origin, radius, color, 1, 1, 0);
    G_DebugCircle(top, radius, color, 1, 1, 0);
}

/* ------------------------------------------------------------------ */
/*  0x7c1ca  VEH_ParseSpecificField                                   */
/* ------------------------------------------------------------------ */

qboolean VEH_ParseSpecificField(void *vehicleInfoBase, const char *value,
                                int fieldType)
{
    vehicleInfo_t *vehicleInfo = (vehicleInfo_t *)vehicleInfoBase;
    vehicle_type_t type;

    /* A switch, the vehicle case first: its literal precedes the field-type
     * error in retail .rdata (0x2007b9f8/0x2007ba14); the default block is
     * still emitted first. */
    switch (fieldType) {
    case VEH_PARSE_FIELD_TYPE_VEHICLE:
        for (type = VEHICLE_TYPE_UNKNOWN;
             type < VEHICLE_TYPE_COUNT;
             type = (vehicle_type_t)(type + 1)) {
            if (stricmp(value, vehicleTypeNames[type]) == 0) {
                vehicleInfo->type = (int16_t)type;
                break;
            }
        }

        if (type == VEHICLE_TYPE_COUNT) {
            Com_Error(ERR_DROP, VEH_PARSE_ERROR_UNKNOWN_TYPE, value);
        }
        return 1;
    default:
        Com_Error(ERR_DROP, VEH_PARSE_ERROR_BAD_FIELD_TYPE, fieldType);
        return 0;
    }
}

/* ------------------------------------------------------------------ */
/*  0x7c280  VEH_GetEntity                                     */
/* ------------------------------------------------------------------ */

gentity_t *VEH_GetEntity(int entNum)
{
    gentity_t *ent = NULL;

    if (entNum < (int)MAX_GENTITIES) {
        ent = &g_entities[entNum];
        if (ent->scriptClassname != scr_const_script_vehicle) {
            Scr_Error(va(VEH_SCRIPT_ENTITY_ERROR_TYPE, entNum));
        }

        if (ent->vehicle == NULL) {
            Scr_Error(va(VEH_SCRIPT_ENTITY_ERROR_STATE, entNum));
        }
    } else {
        Scr_Error(va(VEH_SCRIPT_ENTITY_ERROR_RANGE, entNum));
    }

    return ent;
}

/* ------------------------------------------------------------------ */
/*  0x7c33f  VEH_FindVehicleInfoIndex                                 */
/* ------------------------------------------------------------------ */

int16_t VEH_FindVehicleInfoIndex(const char *name)
{
    if (name == NULL || name[0] == '\0') {
        return -1;
    }

    {
        int16_t index = 0;
        for (; index < g_vehicleInfoCount; index++) {
            if (stricmp(name, g_vehicleInfoTable[index].name) == 0) {
                return index;
            }
        }
    }

    return -1;
}

/* ------------------------------------------------------------------ */
/*  0x7c3ce  VEH_FindVehicleNodeByTargetname                          */
/* ------------------------------------------------------------------ */

gentity_t *VEH_FindVehicleNodeByTargetname(const char *targetname)
{
    {
        int entityNum = 0;
        for (; entityNum < level.num_entities; entityNum++) {
            gentity_t *ent = &g_entities[entityNum];

            if (ent->linked == 0) {
                continue;
            }

            if (ent->scriptClassname != scr_const_script_vehicle_node) {
                continue;
            }

            if (stricmp(SL_ConvertToString(ent->targetname), targetname) == 0) {
                return ent;
            }
        }
    }

    return NULL;
}

/* ------------------------------------------------------------------ */
/*  0x7c488  VEH_GetWheelOrigin                                    */
/* ------------------------------------------------------------------ */

void VEH_GetWheelOrigin(gentity_t *ent, int wheelIndex, vec3_t origin)
{
    const DObjSkelMat *tagMatrix = G_DObjGetLocalTagMatrix(ent, vehicleWheelTagNames[wheelIndex]);

    if (tagMatrix == NULL) {
        Com_Error(ERR_DROP, VEH_SCRIPT_ENTITY_ERROR_TAG,
                  SL_ConvertToString(ent->targetname), vehicleWheelTagNames[wheelIndex]);
    }

    origin[0] = tagMatrix->origin[0];
    origin[1] = tagMatrix->origin[1];
    origin[2] = tagMatrix->origin[2];
}

/* ------------------------------------------------------------------ */
/*  0x7c525  VEH_LerpValue                                   */
/* ------------------------------------------------------------------ */

float VEH_LerpValue(float target, float current, float speed)
{
    const float delta = target - current;
    float step;

    if (delta > 0.0f) {
        step = speed * VEH_APPROACH_FRAME_SECONDS;
    } else {
        step = -speed * VEH_APPROACH_FRAME_SECONDS;
    }

    if (fabs((double)delta) > VEH_APPROACH_EPSILON) {
        if (fabs((double)delta) < fabs((double)step)) {
            return target;
        }
        return current + step;
    }

    return target;
}

/* ------------------------------------------------------------------ */
/*  0x7c5c5  VEH_TrackValue                                  */
/* ------------------------------------------------------------------ */

float VEH_TrackValue(float target, float current, float speed)
{
    const float delta = target - current;
    const float step = speed * delta * VEH_APPROACH_FRAME_SECONDS;

    if (fabs((double)delta) > VEH_APPROACH_EPSILON) {
        if (fabs((double)delta) < fabs((double)step)) {
            return target;
        }
        return current + step;
    }

    return target;
}

/* ------------------------------------------------------------------ */
/*  0x7c63c  VEH_LerpAngle                                   */
/* ------------------------------------------------------------------ */

float VEH_LerpAngle(float target, float current, float speed)
{
    while (target - current > 180.0f) {
        target -= 360.0f;
    }

    while (target - current < -180.0f) {
        target += 360.0f;
    }

    return AngleNormalize180(VEH_LerpValue(target, current, speed));
}

/* ------------------------------------------------------------------ */
/*  0x7c6cf  VEH_TrackAngle                                  */
/* ------------------------------------------------------------------ */

float VEH_TrackAngle(float target, float current, float speed)
{
    while (target - current > 180.0f) {
        target -= 360.0f;
    }

    while (target - current < -180.0f) {
        target += 360.0f;
    }

    return AngleNormalize180(VEH_TrackValue(target, current, speed));
}

/* ------------------------------------------------------------------ */
/*  0x7c762  VEH_SetPosition                                       */
/* ------------------------------------------------------------------ */

void VEH_SetPosition(gentity_t *ent, const vec3_t origin,
                        const vec3_t angles, const vec3_t velocity)
{
    (void)velocity;

    if (ent->currentOrigin[0] != origin[0] || ent->currentOrigin[1] != origin[1] || ent->currentOrigin[2] != origin[2] ||
        ent->s.pos.trBase[0] != origin[0] || ent->s.pos.trBase[1] != origin[1] || ent->s.pos.trBase[2] != origin[2] ||
        ent->currentAngles[0] != angles[0] || ent->currentAngles[1] != angles[1] || ent->currentAngles[2] != angles[2] ||
        ent->s.apos.trBase[0] != angles[0] || ent->s.apos.trBase[1] != angles[1] || ent->s.apos.trBase[2] != angles[2]) {
        G_SetOrigin(ent, origin);
        G_SetAngle(ent, angles);
        ent->s.pos.trType = TR_INTERPOLATE;
        ent->s.apos.trType = TR_INTERPOLATE;
        if (ent->linkedState != 0) {
            trap_LinkEntity(ent);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x7c935  VEH_InitEntity                                           */
/* ------------------------------------------------------------------ */

void VEH_InitEntity(gentity_t *ent, vehicle_state_t *vehicleState,
                    int16_t vehicleInfoIndex)
{
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleInfoIndex];

    ent->think = Scr_Vehicle_Init;
    ent->pain = Scr_Vehicle_Pain;
    ent->die = Scr_Vehicle_Die;
    ent->touch = Scr_Vehicle_Touch;
    ent->use = Scr_Vehicle_Use;
    ent->controller = Scr_Vehicle_Controller;

    ent->svFlags = VEH_ENTITY_SVFLAGS;
    ent->scriptContents = VEH_ENTITY_CONTENTS;
    if ((ent->spawnflags & VEH_ENTITY_SPAWNFLAG_TRIGGER) != 0) {
        ent->scriptContents |= VEH_ENTITY_SPAWNFLAG_CONTENTS;
    }

    ent->s.eType = ET_VEHICLE;
    ent->s.eFlags = 0;
    ent->s.pos.trType = TR_INTERPOLATE;
    ent->s.apos.trType = TR_INTERPOLATE;
    ent->s.time = 0;
    ent->s.time2 = 0;
    ent->s.turretOverheatState = 0;
    ent->s.clientSound = 0;

    if (vehicleInfo->turretWeapon != NULL && vehicleInfo->turretWeapon[0] != '\0') {
        ent->s.weapon =
            BG_GetWeaponIndexForName(vehicleInfo->turretWeapon) & 0xff;
    }

    ent->s.clientInfoLeanFraction = 0.0f;
    ent->s.vehicleType = vehicleInfo->type;
    ent->s.origin2[2] = 0.0f;
    ent->s.origin2[0] = 0.0f;
    ent->s.vehicleBodyPitchPacked = VEH_ENTITY_DEFAULT_ANIM_VALUE;
    ent->s.vehicleBodyRollPacked = VEH_ENTITY_DEFAULT_ANIM_VALUE;
    ent->s.vehicleSecondaryBaseYaw = 0.0f;
    ent->s.vehicleTurret.gunnerPitch = 0.0f;
    ent->s.vehicleTurret.primaryYaw = 0.0f;
    ent->s.vehicleTurret.primaryPitch = 0.0f;

    ent->vehicle = vehicleState;
    ent->nextthink = level.time + VEH_ENTITY_THINK_INTERVAL_MS;
    ent->takeDamage = 1;
    ent->maxSpeed = 0;
    ent->activeState = 0;
    ent->clipmask = VEH_ENTITY_CLIPMASK;
    ent->flags |= VEH_ENTITY_FLAG_LINKED;

    G_DObjUpdate(ent);
    trap_DObjGetBounds(ent, ent->mins, ent->maxs);
    trap_LinkEntity(ent);

    if (level.spawning == 0 && !IsItemRegistered(ent->s.weapon)) {
        Scr_Error(va(VEH_SCRIPT_ENTITY_ERROR_NOT_PRECACHED, vehicleInfo->name));
    }
    if (level.spawning == 0 && vehicleInfo->turretAltWeapon != NULL &&
        !IsItemRegistered(BG_GetWeaponIndexForName(vehicleInfo->turretAltWeapon) & 0xff)) {
        Scr_Error(va(VEH_SCRIPT_ENTITY_ERROR_NOT_PRECACHED, vehicleInfo->name));
    }
    if (level.spawning == 0 && vehicleInfo->turretGunnerWeapon != NULL &&
        !IsItemRegistered(BG_GetWeaponIndexForName(vehicleInfo->turretGunnerWeapon) & 0xff)) {
        Scr_Error(va(VEH_SCRIPT_ENTITY_ERROR_NOT_PRECACHED, vehicleInfo->name));
    }

    RegisterItem(ent->s.weapon, qtrue);
    if (vehicleInfo->turretAltWeapon != NULL && vehicleInfo->turretAltWeapon[0] != '\0') {
        RegisterItem(BG_GetWeaponIndexForName(vehicleInfo->turretAltWeapon) &
                         0xff,
                     qtrue);
    }
    if (vehicleInfo->turretGunnerWeapon != NULL && vehicleInfo->turretGunnerWeapon[0] != '\0') {
        RegisterItem(BG_GetWeaponIndexForName(
                         vehicleInfo->turretGunnerWeapon) &
                         0xff,
                     qtrue);
    }
}

/* ------------------------------------------------------------------ */
/*  0x7cd00  VEH_InitPhysics                                          */
/* ------------------------------------------------------------------ */

void VEH_InitPhysics(gentity_t *ent)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;

    physics->origin[0] = ent->currentOrigin[0];
    physics->origin[1] = ent->currentOrigin[1];
    physics->origin[2] = ent->currentOrigin[2];
    physics->previousOrigin[0] = ent->currentOrigin[0];
    physics->previousOrigin[1] = ent->currentOrigin[1];
    physics->previousOrigin[2] = ent->currentOrigin[2];
    physics->viewClampTargetAngles[0] = ent->currentAngles[0];
    physics->viewClampTargetAngles[1] = ent->currentAngles[1];
    physics->viewClampTargetAngles[2] = ent->currentAngles[2];
    physics->previousAngles[0] = ent->currentAngles[0];
    physics->previousAngles[1] = ent->currentAngles[1];
    physics->previousAngles[2] = ent->currentAngles[2];

    physics->velocity[0] = physics->velocity[1] = physics->velocity[2] = 0.0f;
    physics->angularVelocity[0] = physics->angularVelocity[1] = physics->angularVelocity[2] = 0.0f;
    physics->acceleration[0] = physics->acceleration[1] = physics->acceleration[2] = 0.0f;
    physics->angularAcceleration[0] = physics->angularAcceleration[1] = physics->angularAcceleration[2] = 0.0f;
    physics->externalVelocity[0] = physics->externalVelocity[1] = physics->externalVelocity[2] = 0.0f;

    {
        int index = 0;
        for (; index < 6; index++) {
            physics->wheelVerticalVelocity[index] = 0.0f;
            physics->wheelGroundZ[index] = 0.0f;
            physics->wheelMaterial[index] = 0;
        }
    }

    vehicleState->previousPhysicsState = *physics;
}

/* ------------------------------------------------------------------ */
/*  0x7cebf  VEH_InitVehicle                                            */
/* ------------------------------------------------------------------ */

void VEH_InitVehicle(gentity_t *ent, vehicle_state_t *vehicleState,
                   int16_t vehicleInfoIndex)
{
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleInfoIndex];
    gentity_t *soundBlend;
    const weaponInfo_t *weaponInfo;
    const char *soundName;
    int weaponIndex;

    ent->s.vehicleEntityNum = ENTITYNUM_NONE;
    G_VehInitPathPos(&vehicleState->pathPosition);
    VEH_InitPhysics(ent);

    vehicleState->entityNum = ent->s.number;
    vehicleState->typeIndex = vehicleInfoIndex;
    vehicleState->pathNodeIndex = -1;
    vehicleState->waitNodeSpeedThreshold = -1.0f;
    vehicleState->primaryFireTime = 0;
    vehicleState->primaryFlashSelector = 0;
    vehicleState->primaryTurretState = VEH_TURRET_STATE_INACTIVE;
    vehicleState->compassVisible = qfalse;

    vehicleState->turretMuzzleBackDistance = 0.0f;
    vehicleState->turretMuzzleBackActive = qfalse;
    vehicleState->pathSpeedMode = VEH_PATH_SPEED_MODE_NONE;
    vehicleState->pathTargetSpeed = 0.0f;
    vehicleState->pathAcceleration = 0.0f;
    vehicleState->pathCursorFraction = 0.0f;
    vehicleState->turretTargetActive = qfalse;

    vehicleState->gunnerEntityNum = ENTITYNUM_NONE;
    vehicleState->motionControl[0] = 0.0f;
    vehicleState->motionControl[1] = 0.0f;
    vehicleState->motionControl[2] = 0.0f;
    vehicleState->motionControl[3] = 0.0f;
    vehicleState->motionControl[4] = 0.0f;
    vehicleState->motionControl[5] = 0.0f;

    vehicleState->localAccel.components.forward = 0.0f;
    vehicleState->localAccel.components.vertical = 0.0f;
    vehicleState->throttleScale = 0.0f;
    vehicleState->throttleScalePrevious = 0.0f;
    vehicleState->brakeScale = 0.0f;
    vehicleState->scriptedMaxSpeed = 0.0f;
    vehicleState->scriptedAcceleration = 0.0f;
    vehicleState->suspensionEnabled = 1;

    vehicleState->soundBlendEntityNums[0] = ENTITYNUM_NONE;
    vehicleState->soundBlendEntityNums[1] = ENTITYNUM_NONE;
    vehicleState->soundBlendEntityNums[2] = ENTITYNUM_NONE;
    vehicleState->soundBlendEntityNums[3] = ENTITYNUM_NONE;
    vehicleState->idleSoundBlendRepeatDelay = 0.0f;
    vehicleState->runSoundBlendRepeatDelay = 0.0f;
    vehicleState->primaryAimSightTraceResult = 0; /* +0x37c..+0x37f, size 0x04; VEH_UpdateAim uses it as trap_SightTrace output in the dormant turret_on_vistarget path. */
    vehicleState->collisionSweepFraction = 1.0f;
    vehicleState->cachedCollisionEntityNum = ENTITYNUM_NONE;
    vehicleState->cachedCollisionDistance = VEH_COLLISION_CACHE_DISTANCE_RESET;

    G_GetHintStringIndex(&vehicleState->hintStringIndex, vehicleInfo->hintString);

    {
        int index = 0;
        for (; index < 7; index++) {
            vehicleState->passengerEntityNums[index] = ENTITYNUM_NONE;
        }
    }

    if (vehicleInfo->idleBlendSound0 != 0 && vehicleInfo->idleBlendSound1 != 0) {
        soundBlend = G_SpawnSoundBlend();
        vehicleState->soundBlendEntityNums[0] = soundBlend->s.number;
        soundBlend->s.vehicleEntityNum = ent->s.number;
        trap_LinkEntity(soundBlend);
    }

    if (vehicleInfo->runBlendSound0 != 0 && vehicleInfo->runBlendSound1 != 0) {
        soundBlend = G_SpawnSoundBlend();
        vehicleState->soundBlendEntityNums[1] = soundBlend->s.number;
        soundBlend->s.vehicleEntityNum = ent->s.number;
        trap_LinkEntity(soundBlend);
    }

    if (vehicleInfo->turretAltWeapon != NULL) {
        soundBlend = G_SpawnSoundBlend();
        vehicleState->soundBlendEntityNums[2] = soundBlend->s.number;
        soundBlend->s.vehicleEntityNum = ent->s.number;
        trap_LinkEntity(soundBlend);
    }
    if (vehicleInfo->turretGunnerWeapon != NULL) {
        soundBlend = G_SpawnSoundBlend();
        vehicleState->soundBlendEntityNums[3] = soundBlend->s.number;
        soundBlend->s.vehicleEntityNum = ent->s.number;
        trap_LinkEntity(soundBlend);
    }

    if (vehicleInfo->turretAltWeapon != NULL && vehicleInfo->turretAltWeapon[0] != '\0') {
        weaponIndex = BG_GetWeaponIndexForName(vehicleInfo->turretAltWeapon) & 0xff;
        weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(weaponIndex);

        soundName = weaponInfo->loopFireSound;
        if (soundName != NULL && soundName[0] != '\0') {
            vehicleState->altWeaponFireSound = (uint8_t)G_SoundAliasIndex(soundName);
        }

        soundName = weaponInfo->stopFireSound;
        if (soundName != NULL && soundName[0] != '\0') {
            vehicleState->altWeaponStopSound = (uint8_t)G_SoundAliasIndex(soundName);
        }
    }

    if (vehicleInfo->turretGunnerWeapon != NULL && vehicleInfo->turretGunnerWeapon[0] != '\0') {
        weaponIndex =
            BG_GetWeaponIndexForName(vehicleInfo->turretGunnerWeapon) & 0xff;
        weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(weaponIndex);

        soundName = weaponInfo->loopFireSound;
        if (soundName != NULL && soundName[0] != '\0') {
            vehicleState->gunnerWeaponFireSound = (uint8_t)G_SoundAliasIndex(soundName);
        }

        soundName = weaponInfo->stopFireSound;
        if (soundName != NULL && soundName[0] != '\0') {
            vehicleState->gunnerWeaponStopSound = (uint8_t)G_SoundAliasIndex(soundName);
        }
    }

    VEH_SetPosition(ent, ent->currentOrigin, ent->currentAngles, vec3_origin);
}

/* ------------------------------------------------------------------ */
/*  0x7d3e2  VEH_SetupCollmap                                         */
/* ------------------------------------------------------------------ */

void VEH_SetupCollmap(gentity_t *ent)
{
    const char *modelName = G_ModelName(ent->modelIndex);
    gentity_t *collmapNode = VEH_FindVehicleNodeByTargetname(modelName);

    if (collmapNode == NULL) {
        return;
    }

    if (collmapNode->s.itemIndex == 0) {
        Com_Printf("WARNING: Cannot use empty vehicle collmap for [%s]\n",
                   G_ModelName(ent->modelIndex));
        return;
    }

    ent->s.itemIndex = collmapNode->s.itemIndex;
    trap_SetBrushModel(ent);
    ent->scriptContents = VEH_COLLMAP_BASE_CONTENTS;
    ent->scriptContents |= VEH_USABLE_SCRIPT_CONTENTS;
}

/* ------------------------------------------------------------------ */
/*  0x7d492  VEH_UpdateScriptedInput                                  */
/* ------------------------------------------------------------------ */

void VEH_UpdateScriptedInput(gentity_t *ent, const vec3_t inputVector,
                             float inputScale, float maxSpeedScale,
                             float acceleration)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    axis_t axis;

    vehicleState->lastInputTime = level.time;
    if (inputScale < 0.0f) {
        inputScale = 0.0f;
    } else if (inputScale > VEH_INPUT_SCALE_MAX) {
        inputScale = VEH_INPUT_SCALE_MAX;
    }
    AnglesToAxis(vehicleState->viewClampTargetAngles, axis);

    /* The inline projection keeps all three products live until the field
     * store. This expression emits the original Z/Y/X accumulation. */
    vehicleState->localAccel.components.forward = (axis[0][1] * inputVector[1] + axis[0][2] * inputVector[2]) + axis[0][0] * inputVector[0];
    /* The second projection uses axis row 1. Windows 0x4009c..0x400c0
     * negates the live dot before its binary32 field store. */
    vehicleState->localAccel.components.vertical = -((axis[1][1] * inputVector[1] + axis[1][2] * inputVector[2]) + axis[1][0] * inputVector[0]);

    vehicleState->throttleScalePrevious = vehicleState->throttleScale = inputScale * VEH_THROTTLE_SCALE_MULTIPLIER;
    vehicleState->brakeScale = 0.0f;

    VectorNormalize2D(vehicleState->localAccel.vector);
    /* Input scaling: the two-multiply chain stays on the x87 stack until the
     * final float store. Windows 0x400e7..0x401a7 then compares the stored
     * magnitude with a double limit and selects an integer sign. */
    /* Read the scale before the forward-input factor and normalized component. */
    vehicleState->localAccel.components.forward = *(const volatile float *)&inputScale * vehicleInfo->forwardInputScale * vehicleState->localAccel.components.forward;
    if (fabs((double)vehicleState->localAccel.components.forward) > (double)VEH_SCRIPTED_INPUT_CLAMP) {
        vehicleState->localAccel.components.forward = (vehicleState->localAccel.components.forward > 0.0f ? 1 : -1) * VEH_SCRIPTED_INPUT_CLAMP;
    }
    vehicleState->localAccel.components.vertical = vehicleInfo->verticalInputScale * vehicleState->localAccel.components.vertical * inputScale;
    if (fabs((double)vehicleState->localAccel.components.vertical) > (double)VEH_SCRIPTED_INPUT_CLAMP) {
        vehicleState->localAccel.components.vertical = (vehicleState->localAccel.components.vertical > 0.0f ? 1 : -1) * VEH_SCRIPTED_INPUT_CLAMP;
    }

    /* 0x7d6e5: fld DWORD [ent+0x1f0] - the slot's float BITS are loaded
     * (the current-speed payload), not an integer conversion. */
    vehicleState->scriptedMaxSpeed = ent->maxSpeed * maxSpeedScale;
    vehicleState->scriptedAcceleration = acceleration;
}

/* ------------------------------------------------------------------ */
/*  0x7d709  VEH_CalcAccel                                             */
/* ------------------------------------------------------------------ */

void VEH_CalcAccel(gentity_t *ent, const int8_t input[3],
                                 vec3_t linearAccel,
                                 vec3_t angularAccel)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    gentity_t *driver = &g_entities[ent->passEntityNum];
    float maxSpeed;
    float accelLimit;
    float rollTarget, rollAccelTarget, rollAccelBlend;
    /* The wheelbase and steering paths reuse these three vector workspaces. */
    vec3_t desiredLocalVelocity;
    vec3_t desiredAngularVelocity;
    vec3_t predictedVelocity;
    vec3_t predictedLocalVelocity;
    axis_t axis;

    /* 0x7d776..0x7d7c4: stock enters the scripted arm only through an
     * ordered-above x87 branch.  A NaN throttle therefore takes the default
     * arm rather than satisfying the logical complement of <=. */
    if (vehicleState->throttleScale > 0.0 &&
        vehicleState->scriptedInputEndTime > level.time) {
        maxSpeed = vehicleState->scriptedMaxSpeed;
        accelLimit = vehicleState->scriptedAcceleration;
    } else {
        maxSpeed = vehicleInfo->maxSpeed * VEH_DEFAULT_SPEED_SCALE;
        if (ent->doorAltSpeed != 0.0f) {
            maxSpeed *= ent->doorAltSpeed;
        }
        accelLimit = vehicleInfo->acceleration;
    }

    if (input[0] > 0) {
        desiredLocalVelocity[0] = physics->angularVelocity[0] + accelLimit * VEH_PHYSICS_FRAME_SECONDS;
    } else if (input[0] < 0) {
        desiredLocalVelocity[0] =
            physics->angularVelocity[0] -
            accelLimit * VEH_PHYSICS_FRAME_SECONDS;
        if (desiredLocalVelocity[0] < -maxSpeed * VEH_REVERSE_SPEED_SCALE) {
            desiredLocalVelocity[0] = -maxSpeed * VEH_REVERSE_SPEED_SCALE;
        }
    } else if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL &&
               physics->angularVelocity[0] != 0.0f) {
        if (physics->angularVelocity[0] > 0.0f) {
            desiredLocalVelocity[0] = VEH_ACCEL_MAX(physics->angularVelocity[0] - VEH_IDLE_BRAKE_STEP, 0.0f);
        } else {
            desiredLocalVelocity[0] = VEH_ACCEL_MIN(physics->angularVelocity[0] + VEH_IDLE_BRAKE_STEP, 0.0f);
        }
    } else {
        desiredLocalVelocity[0] = 0.0f;
    }

    if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL) {
        if (fabs((double)physics->angularVelocity[0]) < (double)VEH_4WHEEL_LATERAL_SPEED) {
            /* Windows 0x40395..0x403bf: double fabs/scale constants, then one float store. */
            desiredLocalVelocity[1] =
                (1.0 - fabs((double)physics->angularVelocity[0]) / (double)VEH_4WHEEL_LATERAL_SPEED) *
                fabs((double)desiredLocalVelocity[0]) * physics->acceleration[1] *
                (double)VEH_4WHEEL_LATERAL_SCALE / (double)VEH_4WHEEL_LATERAL_DIVISOR;
        } else {
            desiredLocalVelocity[1] = 0.0f;
        }
    } else {
        desiredLocalVelocity[1] = 0.0f;
    }

    desiredLocalVelocity[2] = physics->angularVelocity[2];

    if (vehicleState->viewClampTargetAngles[0] < 0.0f) {
        maxSpeed *= 1.0f - vehicleState->viewClampTargetAngles[0] / -90.0f;
    } else {
        maxSpeed *= vehicleState->viewClampTargetAngles[0] / 90.0f + 1.0f;
    }

    if (maxSpeed != 0.0f) {
        if (VEH_ACCEL_LENGTH(desiredLocalVelocity) != 0.0f && VEH_ACCEL_LENGTH(desiredLocalVelocity) > maxSpeed) {
            VectorNormalize(desiredLocalVelocity);
            desiredLocalVelocity[0] *= maxSpeed;
            desiredLocalVelocity[1] *= maxSpeed;
            desiredLocalVelocity[2] *= maxSpeed;
        }
    }

    {
        int axis = 0;
        for (; axis < 3; axis++) {
            linearAccel[axis] =
                (desiredLocalVelocity[axis] - physics->angularVelocity[axis]) /
                VEH_PHYSICS_FRAME_SECONDS;
        }
    }

    if (VEH_ACCEL_LENGTH(linearAccel) > accelLimit) {
        VectorNormalize(linearAccel);
        linearAccel[0] *= accelLimit;
        linearAccel[1] *= accelLimit;
        linearAccel[2] *= accelLimit;
    }

    if (vehicleState->wheelBaseLength == 0.0f) {
        VEH_GetWheelOrigin(ent, 0, desiredLocalVelocity);
        VEH_GetWheelOrigin(ent, 2, predictedLocalVelocity);
        predictedVelocity[0] = predictedLocalVelocity[0] - desiredLocalVelocity[0];
        predictedVelocity[1] = predictedLocalVelocity[1] - desiredLocalVelocity[1];
        predictedVelocity[2] = predictedLocalVelocity[2] - desiredLocalVelocity[2];
        vehicleState->wheelBaseLength = VEH_ACCEL_LENGTH(predictedVelocity);
    }

    switch (vehicleInfo->type) {
    default: {
        if (input[2] > 0) {
            desiredAngularVelocity[1] = AngleSubtract(g_entities[ent->passEntityNum].client->ps.viewAngles[1],
                                          physics->previousAngles[1]) / VEH_PHYSICS_FRAME_SECONDS;
            desiredAngularVelocity[1] = VEH_ACCEL_CLAMP(desiredAngularVelocity[1], -vehicleInfo->steeringLimit, vehicleInfo->steeringLimit);
            angularAccel[1] = (desiredAngularVelocity[1] - physics->acceleration[1]) / VEH_PHYSICS_FRAME_SECONDS;
        } else {
            if (input[1] < 0) {
                desiredAngularVelocity[1] = physics->acceleration[1] +
                                vehicleInfo->steeringRate *
                                VEH_PHYSICS_FRAME_SECONDS;
            } else if (input[1] > 0) {
                desiredAngularVelocity[1] = physics->acceleration[1] -
                                vehicleInfo->steeringRate *
                                VEH_PHYSICS_FRAME_SECONDS;
            } else {
                desiredAngularVelocity[1] = 0.0f;
            }

            desiredAngularVelocity[1] = VEH_ACCEL_CLAMP(desiredAngularVelocity[1], -vehicleInfo->steeringLimit, vehicleInfo->steeringLimit);
            angularAccel[1] =
                (desiredAngularVelocity[1] - physics->acceleration[1]) /
                VEH_PHYSICS_FRAME_SECONDS;
            angularAccel[1] = VEH_ACCEL_CLAMP(angularAccel[1], -vehicleInfo->steeringRate, vehicleInfo->steeringRate);
        }
        break;
    }
    case VEHICLE_TYPE_4_WHEEL: {
        float turnRate;
        float targetSteerAngle;
        float steeringScale;
        float yawRateScale;

        /* Windows 0x4073a..0x40841: repeated max/clamp expressions; the
         * compiler shares the velocity length and rounds the selected leaves. */
        turnRate = VEH_ACCEL_CLAMP(VEH_ACCEL_MAX(1.0f - VEH_ACCEL_LENGTH(physics->velocity) / vehicleInfo->maxSpeed, 0.0f) * 0.9f + 0.1f, 0.0f, 1.0f);

        if (input[1] < 0) {
            /* Windows 0x4084f..0x40928: the selected float clamp value is multiplied by -60. */
            targetSteerAngle = -VEH_4WHEEL_STEER_ANGLE * VEH_ACCEL_CLAMP(VEH_ACCEL_MAX(1.0f - VEH_ACCEL_LENGTH(physics->velocity) / vehicleInfo->maxSpeed, 0.0f) * 0.95f + 0.05f, 0.0f, 1.0f);
        } else if (input[1] > 0) {
            /* Windows 0x40933..0x40a09: positive-steer mirror of the clamp. */
            targetSteerAngle = VEH_4WHEEL_STEER_ANGLE * VEH_ACCEL_CLAMP(VEH_ACCEL_MAX(1.0f - VEH_ACCEL_LENGTH(physics->velocity) / vehicleInfo->maxSpeed, 0.0f) * 0.95f + 0.05f, 0.0f, 1.0f);
        } else {
            targetSteerAngle = 0.0f;
        }

        if (driver->client != NULL && input[2] > 0) {
            turnRate = 2.0f;
            if (input[1] < 0) {
                targetSteerAngle = -VEH_4WHEEL_STEER_ANGLE;
            } else if (input[1] > 0) {
                targetSteerAngle = VEH_4WHEEL_STEER_ANGLE;
            }

            targetSteerAngle =
                AngleSubtract(driver->client->ps.viewAngles[1] - targetSteerAngle,
                              physics->previousAngles[1]);
            targetSteerAngle = VEH_ACCEL_CLAMP(targetSteerAngle, -VEH_4WHEEL_STEER_ANGLE, VEH_4WHEEL_STEER_ANGLE);

            if (input[0] >= 0) {
                targetSteerAngle = -targetSteerAngle;
            } else {
                /* Windows 0x40b55..0x40bbe: double fabs and min selection,
                 * followed by one float acceleration store. */
                const double steerDelta =
                    fabs((double)(physics->steerAngle -
                                  targetSteerAngle));
                if (steerDelta > VEH_4WHEEL_STEER_CENTER) {
                    linearAccel[0] *= 1.0 - VEH_ACCEL_MIN((steerDelta - (double)VEH_4WHEEL_STEER_CENTER) / (double)VEH_4WHEEL_STEER_DAMP_RANGE, 1.0);
                }
            }
        } else if (driver->client != NULL && (driver->client->currentButtons & VEH_DRIVER_BUTTON_STRAFE) != 0) {
            turnRate = 2.0f;
            if (input[1] < 0) {
                targetSteerAngle = -VEH_4WHEEL_STEER_ANGLE;
            } else if (input[1] > 0) {
                targetSteerAngle = VEH_4WHEEL_STEER_ANGLE;
            } else {
                targetSteerAngle = 0.0f;
            }
        }

        if ((targetSteerAngle < 0.0f && physics->steerAngle > 0.0f) ||
            (targetSteerAngle > 0.0f && physics->steerAngle < 0.0f)) {
            turnRate += turnRate;
        }

        if (targetSteerAngle > physics->steerAngle) {
            physics->steerAngle += turnRate * VEH_4WHEEL_RATE_STEP_SCALE;
            if (physics->steerAngle > targetSteerAngle) {
                physics->steerAngle = targetSteerAngle;
            }
        } else if (targetSteerAngle < physics->steerAngle) {
            physics->steerAngle -= turnRate * VEH_4WHEEL_RATE_STEP_SCALE;
            if (physics->steerAngle < targetSteerAngle) {
                physics->steerAngle = targetSteerAngle;
            }
        }

        AngleVectors(physics->viewClampTargetAngles, axis[0], predictedLocalVelocity, axis[2]);
        axis[1][0] = 0.0f - predictedLocalVelocity[0];
        axis[1][1] = 0.0f - predictedLocalVelocity[1];
        axis[1][2] = 0.0f - predictedLocalVelocity[2];
        MatrixTransformVector(linearAccel,
                              (const vec_t (*)[3])axis,
                              desiredLocalVelocity);

        predictedVelocity[0] =
            physics->velocity[0] +
            desiredLocalVelocity[0] * VEH_PHYSICS_FRAME_SECONDS;
        predictedVelocity[1] =
            physics->velocity[1] +
            desiredLocalVelocity[1] * VEH_PHYSICS_FRAME_SECONDS;
        predictedVelocity[2] =
            physics->velocity[2] +
            desiredLocalVelocity[2] * VEH_PHYSICS_FRAME_SECONDS;

        if (VEH_ACCEL_LENGTH(predictedVelocity) < VEH_4WHEEL_MIN_SPEED) {
            predictedVelocity[0] = predictedVelocity[1] = predictedVelocity[2] = 0.0f;
        }

        {
            int row = 0;
            for (; row < 3; row++) {
                predictedLocalVelocity[row] =
                    axis[row][0] * predictedVelocity[0] +
                    axis[row][1] * predictedVelocity[1] +
                    axis[row][2] * predictedVelocity[2];
            }
        }

        /* Windows 0x40dad..0x40e26: double 0.7/0.3 constants and a double
         * max selection; the final product is assigned to a float. */
        steeringScale = fabs((double)predictedLocalVelocity[0]) / vehicleState->wheelBaseLength *
                        (VEH_ACCEL_MAX(1.0 - VEH_ACCEL_LENGTH(physics->velocity) / vehicleInfo->maxSpeed, 0.0) * 0.7 + 0.3);
        steeringScale = VEH_ACCEL_CLAMP(steeringScale, 0.0f, 3.0f);

        if (predictedLocalVelocity[0] > 0.0f) {
            desiredAngularVelocity[1] = -physics->steerAngle * steeringScale;
        } else if (predictedLocalVelocity[0] < 0.0f) {
            desiredAngularVelocity[1] = physics->steerAngle * steeringScale;
        } else {
            desiredAngularVelocity[1] = 0.0f;
        }
        /* Windows 0x40ea2..0x40ee7: the shared limit product is binary32. */
        desiredAngularVelocity[1] = VEH_ACCEL_CLAMP(desiredAngularVelocity[1], -vehicleInfo->steeringLimit * steeringScale, vehicleInfo->steeringLimit * steeringScale);

        if (physics->wheelMaterial[0] == 0 &&
            physics->wheelMaterial[1] == 0 &&
            physics->wheelMaterial[2] == 0 &&
            physics->wheelMaterial[3] == 0) {
            yawRateScale = 0.0f;
        } else if (VEH_ACCEL_LENGTH(predictedVelocity) != 0.0f) {
            yawRateScale = VEH_ACCEL_MIN(fabs((double)(predictedLocalVelocity[0] / VEH_ACCEL_LENGTH(physics->velocity))) * 2.0, 2.0);
        } else {
            yawRateScale = 2.0f;
        }

        if (fabs((double)(desiredAngularVelocity[1] - physics->acceleration[1])) <
            (double)VEH_4WHEEL_STEER_CENTER) {
            yawRateScale = 1.0f;
        }

        angularAccel[1] =
            ((desiredAngularVelocity[1] - physics->acceleration[1]) * yawRateScale) /
            VEH_PHYSICS_FRAME_SECONDS;
        /* Windows 0x40fe0..0x41023: shared binary32 rate limit. */
        angularAccel[1] = VEH_ACCEL_CLAMP(angularAccel[1], -vehicleInfo->steeringRate * yawRateScale, vehicleInfo->steeringRate * yawRateScale);
        break;
    }
    }

    desiredAngularVelocity[0] = 0.0f;
    angularAccel[0] =
        (desiredAngularVelocity[0] - physics->acceleration[0]) / VEH_PHYSICS_FRAME_SECONDS;
    angularAccel[0] = VEH_ACCEL_CLAMP(angularAccel[0], -vehicleInfo->steeringRate, vehicleInfo->steeringRate);
    desiredAngularVelocity[2] = 0.0f;
    angularAccel[2] =
        (desiredAngularVelocity[2] - physics->acceleration[2]) / VEH_PHYSICS_FRAME_SECONDS;
    angularAccel[2] = VEH_ACCEL_CLAMP(angularAccel[2], -vehicleInfo->steeringRate, vehicleInfo->steeringRate);

    if (input[0] < 0) {
        /* Windows 0x410d6..0x41128: double min selection, then /100, *scale, /2. */
        rollTarget = vehicleInfo->rollInputScale * (VEH_ACCEL_MIN(fabs((double)input[0]), 100.0) / 100.0) / 2.0;
    } else if (input[0] > 0) {
        /* Windows 0x41130..0x41182: positive-input mirror divides by -2. */
        rollTarget = vehicleInfo->rollInputScale * (VEH_ACCEL_MIN(fabs((double)input[0]), 100.0) / 100.0) / -2.0;
    } else {
        rollTarget = 0.0f;
    }

    if (linearAccel[0] < -VEH_4WHEEL_STEER_CENTER) {
        /* Windows 0x411a0..0x411f4: add the same positive roll contribution. */
        rollTarget += vehicleInfo->rollInputScale * (VEH_ACCEL_MIN(fabs((double)input[0]), 100.0) / 100.0) / 2.0;
    } else if (linearAccel[0] > VEH_4WHEEL_STEER_CENTER) {
        /* Windows 0x41205..0x4125b: subtract the positive roll contribution. */
        rollTarget -= vehicleInfo->rollInputScale * (VEH_ACCEL_MIN(fabs((double)input[0]), 100.0) / 100.0) / 2.0;
    }

    rollAccelTarget = (rollTarget - physics->externalVelocity[0]) * VEH_ROLL_ACCEL_SCALE;
    /* Windows 0x41273..0x41292: the live quotient and double exponent feed
     * _CIpow; 0.2f is promoted to double before the float result assignment. */
    rollAccelBlend = 0.2f + pow(fabs((double)(physics->externalVelocity[0] / vehicleInfo->rollLimit)), 2.0);
    rollAccelBlend = VEH_ACCEL_CLAMP(rollAccelBlend, 0.0f, 1.0f);
    /* 0x7f571..0x7f59f: blend*target is stored to a float slot before
     * the second term is accumulated. */
    desiredAngularVelocity[0] = rollAccelBlend * rollAccelTarget;
    desiredAngularVelocity[0] =
        (rollAccelTarget +
         physics->angularAcceleration[0]) *
        (1.0f - rollAccelBlend) + desiredAngularVelocity[0];

    if (fabs((double)desiredAngularVelocity[0]) < (double)VEH_ROLL_ACCEL_SNAP &&
        physics->externalVelocity[0] < VEH_ROLL_ACCEL_SNAP) {
        desiredAngularVelocity[0] = 0.0f;
    }

    physics->angularAcceleration[0] += VEH_ACCEL_CLAMP(desiredAngularVelocity[0] - physics->angularAcceleration[0], -VEH_ROLL_ACCEL_MAX_STEP, VEH_ROLL_ACCEL_MAX_STEP);
    physics->angularAcceleration[0] = VEH_ACCEL_CLAMP(physics->angularAcceleration[0], -VEH_ROLL_ACCEL_CLAMP, VEH_ROLL_ACCEL_CLAMP);
    physics->externalVelocity[0] += physics->angularAcceleration[0] * VEH_PHYSICS_FRAME_SECONDS;

    if (physics->acceleration[1] > 0.0f) {
        rollTarget = VEH_ACCEL_MIN(physics->acceleration[1] / VEH_STEERING_ROLL_SPEED, 1.0f) * vehicleInfo->steeringRollScale;
    } else if (physics->acceleration[1] < 0.0f) {
        rollTarget = VEH_ACCEL_MIN(physics->acceleration[1] / -VEH_STEERING_ROLL_SPEED, 1.0f) * -vehicleInfo->steeringRollScale;
    } else {
        rollTarget = 0.0f;
    }

    if (input[0] < 0) {
        rollTarget = -rollTarget;
    } else if (input[0] == 0) {
        rollTarget = 0.0f;
    }

    desiredAngularVelocity[2] =
        (rollTarget -
         physics->externalVelocity[2]) *
        VEH_ROLL_ACCEL_SCALE;

    /* Windows 0x414c7..0x41551: clamp the delta and add it to the old
     * rate before advancing the roll angle. */
    physics->angularAcceleration[2] += VEH_ACCEL_CLAMP(desiredAngularVelocity[2] - physics->angularAcceleration[2], -vehicleInfo->steeringLimit * VEH_PHYSICS_FRAME_SECONDS, vehicleInfo->steeringLimit * VEH_PHYSICS_FRAME_SECONDS);
    physics->externalVelocity[2] += physics->angularAcceleration[2] * VEH_PHYSICS_FRAME_SECONDS;
}

/* ------------------------------------------------------------------ */
/*  0x7f932  VEH_ClipVelocity                                         */
/* ------------------------------------------------------------------ */

void VEH_ClipVelocity(const vec3_t in, const vec3_t normal, vec3_t out)
{
    float backoff;

    /* 0x7f945..0x7f998 reaches the ground-plane shortcut only after two
     * ordered-above-or-equal branches.  Writing the other arm as `< || <`
     * incorrectly selects the shortcut when either comparison is unordered. */
    if (!(normal[2] >= VEH_GROUND_NORMAL_MIN_Z &&
          in[0] * in[0] + in[1] * in[1] >= in[2] * in[2])) {
        backoff = in[0] * normal[0] + in[1] * normal[1] + in[2] * normal[2];
        if (backoff < 0.0f) {
            backoff *= VEH_SLIDE_OVERCLIP;
        } else {
            backoff /= VEH_SLIDE_OVERCLIP;
        }

        {
            int axis = 0;
            for (; axis < 3; axis++) {
                /* 0x7fa70..0x7fa99: the product is stored to a float slot
                 * before the subtract (two roundings per component). */
                const float scaledNormal = normal[axis] * backoff;
                out[axis] = in[axis] - scaledNormal;
            }
        }
        return;
    }

    /* 0x7f9c2: machine stores out[2] BEFORE out[0]/out[1].  Callers pass
     * the same array as in and out, so this order is load-bearing: out[2]
     * must be computed from the still-unclobbered in[0]/in[1]. */
    out[2] = -in[0] * normal[0] - in[1] * normal[1];
    out[0] = in[0] * normal[2];
    out[1] = in[1] * normal[2];
}

/* ------------------------------------------------------------------ */
/*  0x7faaa  VEH_CorrectAllSolid                                       */
/* ------------------------------------------------------------------ */

qboolean VEH_CorrectAllSolid(gentity_t *ent, trace_t *trace)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    const float *maxs = vehicleInfo->collisionMaxs;
    const float *mins = vehicleInfo->collisionMins;
    vec3_t probe;

    {
        unsigned int offsetIndex = 0;
        for (; offsetIndex < VEH_UNSTICK_VECTOR_COUNT;
             offsetIndex++) {
            probe[0] = physics->origin[0] + vehUnstickOffsets[offsetIndex * 3 + 0];
            probe[1] = physics->origin[1] + vehUnstickOffsets[offsetIndex * 3 + 1];
            probe[2] = physics->origin[2] + vehUnstickOffsets[offsetIndex * 3 + 2];

            trap_Trace(trace, probe, mins, maxs, probe, ent->s.number, ent->clipmask);
            if (trace->startsolid == 0) {
                physics->origin[0] = probe[0];
                physics->origin[1] = probe[1];
                physics->origin[2] = probe[2];

                probe[0] = physics->origin[0];
                probe[1] = physics->origin[1];
                probe[2] = physics->origin[2] - VEH_GROUND_TRACE_DOWN_STEP;

                trap_Trace(trace, physics->origin, mins, maxs, probe, ent->s.number, ent->clipmask);
                vehGroundTrace.trace = *trace;

                physics->origin[0] = trace->endpos[0];
                physics->origin[1] = trace->endpos[1];
                physics->origin[2] = trace->endpos[2];
                return qtrue;
            }
        }
    }

    return qfalse;
}

/* ------------------------------------------------------------------ */
/*  0x7fc99  VEH_GroundTrace                                          */
/* ------------------------------------------------------------------ */

void VEH_GroundTrace(gentity_t *ent)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    trace_t trace;
    vec3_t start;
    vec3_t end;

    start[0] = vehicleState->origin[0];
    start[1] = vehicleState->origin[1];
    start[2] = vehicleState->origin[2] + VEH_GROUND_PROBE_STEP;

    if (vehicleState->passengerEntityNums[1] == ENTITYNUM_NONE) {
        end[0] = vehicleState->origin[0];
        end[1] = vehicleState->origin[1];
        end[2] = vehicleState->origin[2] - vehicleInfo->suspensionTravel;
    } else {
        end[0] = vehicleState->origin[0];
        end[1] = vehicleState->origin[1];
        end[2] = vehicleState->origin[2] - VEH_GROUND_PROBE_FALLBACK;
    }

    trap_Trace(&trace, start, vehicleInfo->collisionMins,
               vehicleInfo->collisionMaxs, end, ent->s.number, ent->clipmask);
    vehGroundTrace.trace = trace;

    vehGroundTrace.hit = qfalse;
    vehGroundTrace.walkable = qfalse;

    /* 0x7fdca: machine reads trace+0x2e (allsolid), not +0x2f (startsolid). */
    if (trace.allsolid && !VEH_CorrectAllSolid(ent, &trace)) {
        return;
    }
    if (trace.fraction == 1.0f) {
        return;
    }

    /* 0x7fe02..0x7fe42 performs the dot rejection only after an
     * ordered velocity-z > 0 branch.  Unordered velocity or dot values
     * therefore remain acceptable. */
    if (vehicleState->velocity[2] > 0.0f &&
        vehicleState->velocity[0] * trace.normal[0] +
            vehicleState->velocity[1] * trace.normal[1] +
            vehicleState->velocity[2] * trace.normal[2] > VEH_GROUND_MAX_IMPACT_DOT) {
        return;
    }

    /* 0x7fe44..0x7fe62 rejects walkability only through ordered
     * normal-z < 0.7; unordered normals take the walkable arm. */
    if (trace.normal[2] < VEH_GROUND_NORMAL_MIN_Z) {
        vehGroundTrace.hit = qtrue;
        return;
    }
    vehGroundTrace.hit = qtrue;
    vehGroundTrace.walkable = qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x7fe81  VEH_GroundFriction                                       */
/* ------------------------------------------------------------------ */

void VEH_GroundFriction(gentity_t *ent)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    axis_t axis;
    vec3_t localVelocity;
    vec3_t normalizedVelocity;
    float sideSpeed;

    AnglesToAxis(physics->viewClampTargetAngles, axis);
    {
        int axisIndex = 0;
        for (; axisIndex < 3; axisIndex++) {
            localVelocity[axisIndex] = axis[axisIndex][0] * physics->velocity[0] +
                                       axis[axisIndex][1] * physics->velocity[1] +
                                       axis[axisIndex][2] * physics->velocity[2];
        }
    }

    sideSpeed = VEH_ACCEL_MIN(fabs((double)localVelocity[1]), (double)VEH_GROUND_SIDE_CLAMP_SPEED);

    VectorNormalize2(physics->velocity, normalizedVelocity);
    physics->velocity[0] = physics->velocity[0] + (-sideSpeed * VEH_GROUND_FRICTION_SCALE) * normalizedVelocity[0];
    physics->velocity[1] = physics->velocity[1] + (-sideSpeed * VEH_GROUND_FRICTION_SCALE) * normalizedVelocity[1];
    physics->velocity[2] = physics->velocity[2] + (-sideSpeed * VEH_GROUND_FRICTION_SCALE) * normalizedVelocity[2];

    {
        int axisIndex = 0;
        for (; axisIndex < 3; axisIndex++) {
            localVelocity[axisIndex] = axis[axisIndex][0] * physics->velocity[0] +
                                       axis[axisIndex][1] * physics->velocity[1] +
                                       axis[axisIndex][2] * physics->velocity[2];
        }
    }

    if (vehicleInfo->type == VEHICLE_TYPE_TANK &&
        fabs((double)localVelocity[1]) > (double)VEH_GROUND_SIDE_CLAMP_SPEED &&
        fabs((double)localVelocity[0]) < fabs((double)localVelocity[1])) {
        physics->velocity[0] = physics->velocity[1] = physics->velocity[2] = 0.0f;

        physics->velocity[0] += axis[0][0] * localVelocity[0];
        physics->velocity[1] += axis[0][1] * localVelocity[0];
        physics->velocity[2] += axis[0][2] * localVelocity[0];
        if (localVelocity[1] > 0.0f) {
            physics->velocity[0] += axis[1][0] * VEH_GROUND_SIDE_CLAMP_SPEED;
            physics->velocity[1] += axis[1][1] * VEH_GROUND_SIDE_CLAMP_SPEED;
            physics->velocity[2] += axis[1][2] * VEH_GROUND_SIDE_CLAMP_SPEED;
        } else {
            physics->velocity[0] -= axis[1][0] * VEH_GROUND_SIDE_CLAMP_SPEED;
            physics->velocity[1] -= axis[1][1] * VEH_GROUND_SIDE_CLAMP_SPEED;
            physics->velocity[2] -= axis[1][2] * VEH_GROUND_SIDE_CLAMP_SPEED;
        }
        physics->velocity[0] += axis[2][0] * localVelocity[2];
        physics->velocity[1] += axis[2][1] * localVelocity[2];
        physics->velocity[2] += axis[2][2] * localVelocity[2];
    }

    if (localVelocity[0] > VEH_GROUND_STEER_MIN_FORWARD &&
        localVelocity[1] > VEH_GROUND_STEER_MIN_SIDE) {
        /* Linux 0x80266 stores the sum as double for sqrt; Windows 0x41bde
         * passes the live x87 sum to _CIsqrt and narrows its result to float. */
        const float speed = VEH_ACCEL_LENGTH(physics->velocity);
        vec3_t correction;
        float correctionLength;

        /* 0x80271..0x802ad: the products are stored to float slots first and
         * the velocity is subtracted in place (two roundings per component). */
        correction[0] = axis[0][0] * speed;
        correction[1] = axis[0][1] * speed;
        correction[2] = axis[0][2] * speed;
        correction[0] -= physics->velocity[0];
        correction[1] -= physics->velocity[1];
        correction[2] -= physics->velocity[2];

        correctionLength = VectorNormalize(correction);
        if (correctionLength > VEH_GROUND_STEER_MAX_STEP) {
            correctionLength = VEH_GROUND_STEER_MAX_STEP;
        }

        physics->velocity[0] += correction[0] * correctionLength;
        physics->velocity[1] += correction[1] * correctionLength;
        physics->velocity[2] += correction[2] * correctionLength;

        VectorNormalize(physics->velocity);
        physics->velocity[0] *= speed;
        physics->velocity[1] *= speed;
        physics->velocity[2] *= speed;
    }
}
#pragma optimize("p", on)

qboolean VEH_SlideMove(gentity_t *ent, qboolean gravity, int *touchEnts, int maxTouchEnts)
{
    vehicle_state_t *vehicle = ent->vehicle;
    vehicle_physics_state_t *physics = &vehicle->physicsState;
    const vehicleInfo_t *info = &g_vehicleInfoTable[vehicle->typeIndex];
    trace_t trace;
    vec3_t planes[VEH_SLIDE_MAX_CLIP_PLANES];
    vec3_t clipVelocity;
    vec3_t endVelocity;
    vec3_t endClipVelocity;
    vec3_t end;
    vec3_t dir;
    float time_left;
    float d;
    int bumpcount, numplanes, i, j, k, touchCount;

    VectorClear(endVelocity);
    time_left = VEH_PHYSICS_FRAME_SECONDS;
    if (gravity) {
        VectorCopy(physics->velocity, endVelocity);
        endVelocity[2] -= VEH_SLIDE_GRAVITY_STEP;
        physics->velocity[2] = (physics->velocity[2] + endVelocity[2]) * 0.5f;
        if (vehGroundTrace.hit) {
            VEH_ClipVelocity(physics->velocity, vehGroundTrace.trace.normal, physics->velocity);
        }
    }

    if (vehGroundTrace.hit) {
        numplanes = 1;
        VectorCopy(vehGroundTrace.trace.normal, planes[0]);
    } else {
        numplanes = 0;
    }
    VectorNormalize2(physics->velocity, planes[numplanes]);
    numplanes++;

    touchCount = 0;
    for (i = 0; i < maxTouchEnts; i++) {
        touchEnts[i] = ENTITYNUM_NONE;
    }

    for (bumpcount = 0; bumpcount < VEH_SLIDE_MAX_BUMPS; bumpcount++) {
        VectorMA(physics->origin, time_left, physics->velocity, end);
        trap_Trace(&trace, physics->origin, info->collisionMins, info->collisionMaxs, end, ent->s.number, ent->clipmask);
        if (trace.startsolid) {
            physics->velocity[2] = 0.0f;
            return qtrue;
        }
        if (trace.fraction > 0.0f) {
            VectorCopy(trace.endpos, physics->origin);
        }
        if (trace.fraction == 1.0f) {
            break;
        }
        if (touchEnts && trace.entityNum != ENTITYNUM_WORLD && touchCount < maxTouchEnts) {
            touchEnts[touchCount++] = trace.entityNum;
        }
        time_left -= time_left * trace.fraction;

        if (numplanes >= VEH_SLIDE_MAX_CLIP_PLANES) {
            VectorClear(physics->velocity);
            return qtrue;
        }

        for (i = 0; i < numplanes; i++) {
            if (DotProduct(trace.normal, planes[i]) > VEH_SLIDE_RECOLLIDE_DOT) {
                VectorAdd(physics->velocity, trace.normal, physics->velocity);
                break;
            }
        }
        if (i < numplanes) {
            continue;
        }
        VectorCopy(trace.normal, planes[numplanes]);
        numplanes++;

        for (i = 0; i < numplanes; i++) {
            if (physics->velocity[0] * planes[i][0] + physics->velocity[1] * planes[i][1] + physics->velocity[2] * planes[i][2] >= VEH_SLIDE_CLIP_EPSILON) {
                continue;
            }
            VEH_ClipVelocity(physics->velocity, planes[i], clipVelocity);
            VEH_ClipVelocity(endVelocity, planes[i], endClipVelocity);
            for (j = 0; j < numplanes; j++) {
                if (j == i) {
                    continue;
                }
                if (DotProduct(clipVelocity, planes[j]) >= VEH_SLIDE_CLIP_EPSILON) {
                    continue;
                }
                VEH_ClipVelocity(clipVelocity, planes[j], clipVelocity);
                VEH_ClipVelocity(endClipVelocity, planes[j], endClipVelocity);
                if (DotProduct(clipVelocity, planes[i]) >= 0.0f) {
                    continue;
                }

                CrossProduct(planes[i], planes[j], dir);
                VectorNormalize(dir);
                d = DotProduct(dir, physics->velocity);
                VectorScale(dir, d, clipVelocity);

                CrossProduct(planes[i], planes[j], dir);
                VectorNormalize(dir);
                d = DotProduct(dir, endVelocity);
                VectorScale(dir, d, endClipVelocity);

                for (k = 0; k < numplanes; k++) {
                    if (k == i || k == j) {
                        continue;
                    }
                    if (!(DotProduct(clipVelocity, planes[k]) >= VEH_SLIDE_CLIP_EPSILON)) {
                        VectorClear(physics->velocity);
                        return qtrue;
                    }
                }
            }

            clipVelocity[2] = 0.0f;
            endClipVelocity[2] = 0.0f;
            /* The two result copies call _VectorCopy (inlined); with the macro
             * MSVC reverses the Y-lane operand loads of both inlined Cross
             * products (0x200420cd, 0x2004214c). */
            _VectorCopy(clipVelocity, physics->velocity);
            _VectorCopy(endClipVelocity, endVelocity);
            break;
        }
    }

    if (gravity) {
        VectorCopy(endVelocity, physics->velocity);
    }
    return bumpcount != 0;
}
#pragma optimize("", on)

/* ------------------------------------------------------------------ */
/*  0x80d93  VEH_StepSlideMove                                        */
/* ------------------------------------------------------------------ */

void VEH_StepSlideMove(gentity_t *ent, qboolean gravity)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    vec3_t oldOrigin;
    vec3_t oldVelocity;
    int touchEnts[VEH_STEP_TOUCH_COUNT];
    trace_t trace;
    vec3_t down;
    vec3_t up;

    oldOrigin[0] = physics->origin[0];
    oldOrigin[1] = physics->origin[1];
    oldOrigin[2] = physics->origin[2];
    oldVelocity[0] = physics->velocity[0];
    oldVelocity[1] = physics->velocity[1];
    oldVelocity[2] = physics->velocity[2];

    if (!VEH_SlideMove(ent, gravity, touchEnts, VEH_STEP_TOUCH_COUNT)) {
        return;
    }

    down[0] = oldOrigin[0];
    down[1] = oldOrigin[1];
    down[2] = oldOrigin[2];
    down[2] -= vehicleInfo->stepSize;
    trap_Trace(&trace, oldOrigin, vehicleInfo->collisionMins,
               vehicleInfo->collisionMaxs, down, ent->s.number, ent->clipmask);

    if (physics->velocity[2] > 0.0f &&
        (trace.fraction == 1.0f || trace.normal[2] < VEH_GROUND_NORMAL_MIN_Z)) {
        return;
    }

    {
        int index = 0;
        for (; index < VEH_STEP_TOUCH_COUNT; index++) {
            if (touchEnts[index] == ENTITYNUM_NONE) {
                break;
            }

            if (g_entities[touchEnts[index]].s.eType == ET_VEHICLE) {
                return;
            }

            if (g_entities[touchEnts[index]].scriptClassname == scr_const_script_model) {
                Scr_AddEntity(ent);
                Scr_Notify(&g_entities[touchEnts[index]], scr_const_trigger, 1);
            }
        }
    }

    up[0] = oldOrigin[0];
    up[1] = oldOrigin[1];
    up[2] = oldOrigin[2];
    up[2] += vehicleInfo->stepSize;
    trap_Trace(&trace, oldOrigin, vehicleInfo->collisionMins,
               vehicleInfo->collisionMaxs, up, ent->s.number, ent->clipmask);

    if (trace.startsolid != 0) {
        return;
    }

    physics->origin[0] = trace.endpos[0];
    physics->origin[1] = trace.endpos[1];
    physics->origin[2] = trace.endpos[2];
    physics->velocity[0] = oldVelocity[0];
    physics->velocity[1] = oldVelocity[1];
    physics->velocity[2] = oldVelocity[2];

    VEH_SlideMove(ent, gravity, NULL, 0);

    down[0] = physics->origin[0];
    down[1] = physics->origin[1];
    /* 0x810b7: the 80-bit chain groups (oldOrigin - endpos) first, then
     * adds the current origin. */
    down[2] = (oldOrigin[2] - trace.endpos[2]) + physics->origin[2];
    trap_Trace(&trace, physics->origin, vehicleInfo->collisionMins,
               vehicleInfo->collisionMaxs, down, ent->s.number, ent->clipmask);

    if (trace.startsolid == 0) {
        physics->origin[0] = trace.endpos[0];
        physics->origin[1] = trace.endpos[1];
        physics->origin[2] = trace.endpos[2];
    }

    if (trace.fraction < 1.0f) {
        VEH_ClipVelocity(physics->velocity, trace.normal,
                         physics->velocity);
    }
}

/* ------------------------------------------------------------------ */
/*  0x81175  VEH_GroundMove                                           */
/* ------------------------------------------------------------------ */

void VEH_GroundMove(gentity_t *ent)
{
    vehicle_physics_state_t *physics = &ent->vehicle->physicsState;
    vec3_t originalVelocity;
    const float speed = VEH_ACCEL_LENGTH(physics->velocity);

    originalVelocity[0] = physics->velocity[0];
    originalVelocity[1] = physics->velocity[1];
    originalVelocity[2] = physics->velocity[2];

    VEH_ClipVelocity(physics->velocity, vehGroundTrace.trace.normal, physics->velocity);

    if (physics->velocity[0] * originalVelocity[0] +
        physics->velocity[1] * originalVelocity[1] +
        physics->velocity[2] * originalVelocity[2] > 0.0f) {
        VectorNormalize(physics->velocity);
        physics->velocity[0] *= speed;
        physics->velocity[1] *= speed;
        physics->velocity[2] *= speed;
    }

    if (physics->velocity[0] != 0.0f || physics->velocity[1] != 0.0f) {
        VEH_StepSlideMove(ent, qfalse);
    }
}

/* ------------------------------------------------------------------ */
/*  0x812c4  VEH_AirMove                                              */
/* ------------------------------------------------------------------ */

void VEH_AirMove(gentity_t *ent)
{
    vehicle_physics_state_t *physics = &ent->vehicle->physicsState;

    if (vehGroundTrace.hit) {
        VEH_ClipVelocity(physics->velocity, vehGroundTrace.trace.normal, physics->velocity);
    }

    VEH_StepSlideMove(ent, qtrue);
}

/* ------------------------------------------------------------------ */
/*  0x81331  VEH_GroundPlant                                     */
/* ------------------------------------------------------------------ */

void VEH_GroundPlant(gentity_t *ent, qboolean livePhysicsPass)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    trace_t trace;
    float wheelPoints[VEH_SUSPENSION_WHEEL_COUNT_TANK][3];
    vec3_t traceStart;
    vec3_t traceEnd;
    vec3_t wheelPoint;
    vec3_t localWheel;
    matrix43_t axis;
    vec3_t targetAngles;
    vec3_t sideAxis;
    vec3_t lengthAxis;
    vec3_t pairSumA;
    vec3_t pairSumB;
    /* Windows keeps the normal and distance in four consecutive float slots. */
    vec4_t groundPlane;
    float wheelDistance;
    int wheelIndex;
    const int wheelCount =
        vehicleInfo->type == VEHICLE_TYPE_4_WHEEL ?
        VEH_SUSPENSION_WHEEL_COUNT_4WHEEL :
        VEH_SUSPENSION_WHEEL_COUNT_TANK;

    /*
     * Stock callers pass false during setup/path attachment and true during
     * live vehicle physics.  The Linux body does not read this argument.
     */
    (void)livePhysicsPass;

    /*
     * Numbering anchors with no code. c2 numbers scalarised elements at
     * their first appearance; reading the four wheel x elements and storing a
     * dead zero to groundPlane[0] here (CrossProduct below overwrites it)
     * numbers groundPlane[0] early but after every wheel x element (their
     * pair sums keep their order, 0x20042ab3), which gives retail's remainder
     * dot order x, z, y (0x20042da5) without moving the unrolled copies or the
     * products that load groundPlane[0] first (0x20042c0e,
     * 0x20043126..0x20043172).
     */
    (void)wheelPoints[1][0];
    (void)wheelPoints[3][0];
    (void)wheelPoints[0][0];
    (void)wheelPoints[2][0];
    groundPlane[0] = 0.0f;

    axis.origin[0] = physics->origin[0];
    axis.origin[1] = physics->origin[1];
    axis.origin[2] = physics->previousOrigin[2];
    AnglesToAxis(physics->viewClampTargetAngles, axis.axis);

    for (wheelIndex = 0; wheelIndex < wheelCount; wheelIndex++) {
        VEH_GetWheelOrigin(ent, wheelIndex, localWheel);
        /* The input and matrix elements are read through pointer locals
         * (per-element address temporaries); c2's rank sort then gives
         * retail's lane sums (y + x) + z, (x + y) + z, (x + z) + y
         * (0x20042792..0x20042800). the parenthesised y product is an
         * op269 rank node, so it stays first in lane 0 now that axis[0][0] is
         * numbered later (forwardAxis below); no code of its own. */
        {
            const float *in = localWheel;
            const matrix43_t *m = &axis;

            wheelPoint[0] = ((in[1] * m->axis[1][0]) + m->axis[0][0] * localWheel[0]) + in[2] * m->axis[2][0] + m->origin[0];
            wheelPoint[1] = (m->axis[0][1] * localWheel[0] + in[1] * m->axis[1][1]) + m->axis[2][1] * in[2] + m->origin[1];
            wheelPoint[2] = (m->axis[0][2] * localWheel[0] + m->axis[2][2] * in[2]) + in[1] * m->axis[1][2] + m->origin[2];
        }

        if (g_vehicleDebug.integer != 0) {
            VEH_DebugBox(wheelPoint, 4.0f, 1.0f, 0.0f, 0.0f);
        }

        traceStart[0] = wheelPoint[0];
        traceStart[1] = wheelPoint[1];
        traceStart[2] = wheelPoint[2];
        traceEnd[0] = wheelPoint[0];
        traceEnd[1] = wheelPoint[1];
        traceEnd[2] = wheelPoint[2];
        traceStart[2] += VEH_SUSPENSION_TRACE_UP;
        traceEnd[2] -= VEH_SUSPENSION_TRACE_DOWN;

        if (g_vehicleDebug.integer != 0) {
            VEH_DebugLine(traceStart, traceEnd, 0.0f, 0.0f, 1.0f);
        }

        if (ent->activeState ==
            VEH_COLLISION_MODE_ALT_TRACE) {
            trap_Trace(&trace, traceStart, NULL, NULL, traceEnd, ent->s.number,
                       VEH_SUSPENSION_TRACE_MASK_ALT);
        } else {
            trap_Trace(&trace, traceStart, NULL, NULL, traceEnd, ent->s.number,
                       VEH_SUSPENSION_TRACE_MASK);
        }

        if (trace.fraction < 1.0f) {
            wheelPoint[0] = trace.endpos[0];
            wheelPoint[1] = trace.endpos[1];
            wheelPoint[2] = trace.endpos[2];
            physics->wheelMaterial[wheelIndex] = (trace.surfaceFlags & (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >> SURFACE_TYPE_SHIFT;
        } else {
            wheelPoint[0] = traceEnd[0];
            wheelPoint[1] = traceEnd[1];
            wheelPoint[2] = traceEnd[2];
            physics->wheelMaterial[wheelIndex] = 0;
        }

        physics->wheelGroundZ[wheelIndex] = wheelPoint[2];
        physics->wheelVerticalVelocity[wheelIndex] = 0.0f;
        wheelPoints[wheelIndex][0] = wheelPoint[0];
        wheelPoints[wheelIndex][1] = wheelPoint[1];
        wheelPoints[wheelIndex][2] = physics->wheelGroundZ[wheelIndex];

        if (g_vehicleDebug.integer != 0) {
            VEH_DebugBox(wheelPoints[wheelIndex], 4.0f, 0.0f, 1.0f, 0.0f);
        }
    }

    /* 0x8171d..0x8181f: each pair sum is stored to a float slot, scaled in
     * place, and only then subtracted; keep the intermediate roundings. */
    pairSumA[0] = wheelPoints[1][0] + wheelPoints[3][0];
    pairSumA[1] = wheelPoints[1][1] + wheelPoints[3][1];
    pairSumA[2] = wheelPoints[1][2] + wheelPoints[3][2];
    pairSumB[0] = wheelPoints[0][0] + wheelPoints[2][0];
    pairSumB[1] = wheelPoints[0][1] + wheelPoints[2][1];
    pairSumB[2] = wheelPoints[0][2] + wheelPoints[2][2];
    pairSumA[0] *= 0.5f;
    pairSumA[1] *= 0.5f;
    pairSumA[2] *= 0.5f;
    pairSumB[0] *= 0.5f;
    pairSumB[1] *= 0.5f;
    pairSumB[2] *= 0.5f;
    sideAxis[0] = pairSumA[0] - pairSumB[0];
    sideAxis[1] = pairSumA[1] - pairSumB[1];
    sideAxis[2] = pairSumA[2] - pairSumB[2];
    VectorNormalize(sideAxis);

    /* 0x81835..0x81937: same spill structure as sideAxis above. */
    pairSumA[0] = wheelPoints[0][0] + wheelPoints[1][0];
    pairSumA[1] = wheelPoints[0][1] + wheelPoints[1][1];
    pairSumA[2] = wheelPoints[0][2] + wheelPoints[1][2];
    pairSumB[0] = wheelPoints[2][0] + wheelPoints[3][0];
    pairSumB[1] = wheelPoints[2][1] + wheelPoints[3][1];
    pairSumB[2] = wheelPoints[2][2] + wheelPoints[3][2];
    pairSumA[0] *= 0.5f;
    pairSumA[1] *= 0.5f;
    pairSumA[2] *= 0.5f;
    pairSumB[0] *= 0.5f;
    pairSumB[1] *= 0.5f;
    pairSumB[2] *= 0.5f;
    lengthAxis[0] = pairSumA[0] - pairSumB[0];
    lengthAxis[1] = pairSumA[1] - pairSumB[1];
    lengthAxis[2] = pairSumA[2] - pairSumB[2];
    VectorNormalize(lengthAxis);

    CrossProduct(sideAxis, lengthAxis, groundPlane);
    groundPlane[3] = wheelPoints[0][0] * groundPlane[0] +
                     wheelPoints[0][1] * groundPlane[1] +
                     wheelPoints[0][2] * groundPlane[2];

    for (wheelIndex = 1; wheelIndex < wheelCount; wheelIndex++) {
        /* Windows 0x42c7c..0x42ca7 stores the dot and its distance difference
         * as binary32; the update reuses that dot. Linux 0x819ba..0x81ab7
         * keeps the dot live through subtraction and recomputes it on update. */
        wheelDistance = (wheelPoints[wheelIndex][0] * groundPlane[0] +
                         wheelPoints[wheelIndex][1] * groundPlane[1] +
                         wheelPoints[wheelIndex][2] * groundPlane[2]) - groundPlane[3];

        if (wheelDistance > vehicleInfo->suspensionTravel) {
            groundPlane[3] = (wheelPoints[wheelIndex][0] * groundPlane[0] +
                              wheelPoints[wheelIndex][1] * groundPlane[1] +
                              wheelPoints[wheelIndex][2] * groundPlane[2]) - vehicleInfo->suspensionTravel;
        }
    }

    /* Both corrected axes belong to the matrix consumed by AxisToAngles. */
    /* Forward is passed through a pointer local, so c2 first meets the
     * scalar axis[0] elements in the second CrossProduct's stores (0, 1, 2) and
     * the inlined VectorNormalize(axis[0]) sums (c0^2 + c2^2) + c1^2 as retail
     * (0x20042e81..0x20042e9b). the pointer is formed one element in
     * and passed back as `forwardAxis - 1` (the same address), which numbers
     * axis[0][0] above the inlined VectorNormalize factor: lane 0 loads
     * axis[0][0] first as retail (0x20042ecf). */
    {
        const float *forwardAxis = axis.axis[0] + 1;

        CrossProduct(groundPlane, forwardAxis - 1, axis.axis[1]);
    }
    VectorNormalize(axis.axis[1]);
    CrossProduct(axis.axis[1], groundPlane, axis.axis[0]);
    VectorNormalize(axis.axis[0]);
    AxisToAngles((const vec_t (*)[3])axis.axis, targetAngles);

    physics->viewClampTargetAngles[0] =
        VEH_TrackAngle(targetAngles[0],
                                physics->previousAngles[0],
                                VEH_SUSPENSION_ANGLE_RATE);
    physics->viewClampTargetAngles[2] =
        VEH_TrackAngle(targetAngles[2],
                                physics->previousAngles[2],
                                VEH_SUSPENSION_ANGLE_RATE);

    physics->viewClampTargetAngles[0] =
        VEH_ACCEL_CLAMP(physics->viewClampTargetAngles[0], -VEH_SUSPENSION_ANGLE_CLAMP, VEH_SUSPENSION_ANGLE_CLAMP);
    physics->viewClampTargetAngles[2] =
        VEH_ACCEL_CLAMP(physics->viewClampTargetAngles[2], -VEH_SUSPENSION_ANGLE_CLAMP, VEH_SUSPENSION_ANGLE_CLAMP);

    if (ent->activeState !=
        VEH_COLLISION_MODE_ALT_TRACE) {
        physics->origin[2] =
            -((physics->origin[0] * groundPlane[0] +
               physics->origin[1] * groundPlane[1]) -
              groundPlane[3]) / groundPlane[2];
    }

    AnglesSubtract(physics->viewClampTargetAngles,
                   physics->previousAngles,
                   physics->acceleration);
    physics->acceleration[0] *= VEH_SUSPENSION_ANGULAR_SCALE;
    physics->acceleration[1] *= VEH_SUSPENSION_ANGULAR_SCALE;
    physics->acceleration[2] *= VEH_SUSPENSION_ANGULAR_SCALE;

    if (g_vehicleDebug.integer != 0) {
        float projected[VEH_SUSPENSION_WHEEL_COUNT_4WHEEL][3];

        for (wheelIndex = 0;
             wheelIndex < VEH_SUSPENSION_WHEEL_COUNT_4WHEEL;
             wheelIndex++) {
            projected[wheelIndex][0] = wheelPoints[wheelIndex][0];
            projected[wheelIndex][1] = wheelPoints[wheelIndex][1];
            /* The parenthesised y product is an op269 rank node (no code);
             * it moves the edge-2 colour stores before the first push as
             * retail (0x20043197..0x200431a3). the difference is written
             * without parentheses around the leading sum (same association)
             * and its conversion wrapper sits on the operand of the negation:
             * the scheduler node between fadd and fsub moves to between fsub
             * and fdiv, so the projected[2][0] load issues before the
             * projected[0] fdiv (0x200430b4) while the record count of the
             * window, and with it the colour-store cut, stays the same. */
            projected[wheelIndex][2] =
                -((float)(projected[wheelIndex][0] * groundPlane[0] +
                          (projected[wheelIndex][1] * groundPlane[1]) -
                          groundPlane[3])) / groundPlane[2];
        }

        VEH_DebugLine(projected[0], projected[1], 1.0f, 1.0f, 0.0f);
        VEH_DebugLine(projected[1], projected[3], 1.0f, 1.0f, 0.0f);
        VEH_DebugLine(projected[3], projected[2], 1.0f, 1.0f, 0.0f);
        VEH_DebugLine(projected[2], projected[0], 1.0f, 1.0f, 0.0f);
    }
}

/* ------------------------------------------------------------------ */
/*  0x81f2e  VEH_Backup                                 */
/* ------------------------------------------------------------------ */

void VEH_Backup(gentity_t *ent)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    vehicleState->previousOrigin[0] = ent->currentOrigin[0];
    vehicleState->previousOrigin[1] = ent->currentOrigin[1];
    vehicleState->previousOrigin[2] = ent->currentOrigin[2];
    vehicleState->previousAngles[0] = ent->currentAngles[0];
    vehicleState->previousAngles[1] = ent->currentAngles[1];
    vehicleState->previousAngles[2] = ent->currentAngles[2];

    memcpy(&s_backupPathPos, &vehicleState->pathPosition, sizeof(s_backupPathPos));
    memcpy(&backupState, &vehicleState->physicsState, sizeof(backupState));
}

/* ------------------------------------------------------------------ */
/*  0x81ffd  VEH_PlayerDamage                                         */
/* ------------------------------------------------------------------ */

/*
 * Apply damage to a player from a vehicle collision.
 *
 * Determines the appropriate means of death (MOD) based on vehicle type,
 * resolves the attacker (vehicle driver or vehicle itself), and calls
 * G_Damage to apply the damage.
 *
 * RECOVERED(UO-GAME-UNK-0167): Vehicle info table at DAT_000f3ec0 contains
 * vehicle type data with stride 0x3dc. The type at offset +0x40 determines
 * whether to use MOD_CRUSH_TANK or MOD_CRUSH_JEEP.
 */
void VEH_PlayerDamage(gentity_t *player, gentity_t *vehicle, int damage)
{
    const vehicle_state_t *vehicleState = vehicle->vehicle;
    const vehicleInfo_t *vehicleInfo = NULL;

    /* Get vehicle info from vehicle entity */
    if (vehicleState != NULL) {
        vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    }

    if (vehicleInfo != NULL) {
        /* Determine MOD based on vehicle type. */
        /* Resolve attacker: vehicle driver or vehicle itself. */
        /* Apply damage to player. */
        G_Damage(player, vehicle,
                 vehicle->passEntityNum != ENTITYNUM_NONE ? &g_entities[vehicle->passEntityNum] : vehicle,
                 vec3_origin, player->currentOrigin, damage, 0,
                 vehicleInfo->type == VEHICLE_TYPE_4_WHEEL ? MOD_CRUSH_JEEP : MOD_CRUSH_TANK, 0);
    } else {
        /* Stock fallback uses MOD_SUICIDE when vehicle info is unavailable. */
        G_Damage(player, vehicle, vehicle, vec3_origin, player->currentOrigin,
                 damage, 0, MOD_SUICIDE, 0);
    }
}

/* ------------------------------------------------------------------ */
/*  0x8213f  VEH_PlayerCollision                                      */
/* ------------------------------------------------------------------ */

/*
 * Handle collision between a vehicle and a player.
 *
 * Calculates knockback velocity based on vehicle speed and direction,
 * applies it to the player, and potentially calls VEH_PlayerDamage
 * if enough time has passed since the last collision damage.
 *
 * RECOVERED(UO-GAME-UNK-0168): Vehicle velocity is read from vehicle->vehicle
 * at offsets +0xe8 to +0xf0 (3 floats). Player collision cooldown is stored
 * in client->lastCollisionDamageTime.
 */
void VEH_PlayerCollision(gentity_t *vehicle, gentity_t *player)
{
    const vehicle_state_t *vehicleState = vehicle->vehicle;
    const vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    gclient_t *client = player->client;
    vec3_t knockback;
    float impactSpeedFactor;
    float damageImpulse;
    gentity_t *collisionVehicle;

    if ((client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        return;
    }

    /* Get vehicle velocity, calculate its speed, and return if nearly stationary. */
    if (VEH_ACCEL_LENGTH(physics->velocity) < 0.01f) {
        return;
    }

    /* Calculate direction from vehicle to player */
    knockback[0] = client->ps.psOrigin[0] - physics->origin[0];
    knockback[1] = client->ps.psOrigin[1] - physics->origin[1];
    knockback[2] = client->ps.psOrigin[2] - physics->origin[2];

    /* Normalize direction */
    VectorNormalize(knockback);
    knockback[0] *= VEH_ACCEL_LENGTH(physics->velocity);
    knockback[1] *= VEH_ACCEL_LENGTH(physics->velocity);
    knockback[2] *= VEH_ACCEL_LENGTH(physics->velocity);

    /* Calculate speed factor (0.0 to 1.0) */
    impactSpeedFactor = VEH_ACCEL_MIN(VEH_ACCEL_LENGTH(knockback), VEH_COLLISION_MAX_SPEED) / VEH_COLLISION_MAX_SPEED;

    /* Calculate damage impulse based on whether vehicle is moving toward player */
    if (knockback[0] * physics->velocity[0] +
            knockback[1] * physics->velocity[1] +
            knockback[2] * physics->velocity[2] >
        0.01f) {
        damageImpulse = impactSpeedFactor * VEH_COLLISION_KNOCKBACK_BASE;
    } else {
        damageImpulse = 0.0f;
    }

    /* Clamp knockback magnitude if speed is low */
    if (VEH_ACCEL_LENGTH(knockback) < VEH_COLLISION_SPEED_THRESHOLD) {
        VectorNormalize(knockback);
        knockback[0] *= VEH_COLLISION_SPEED_THRESHOLD;
        knockback[1] *= VEH_COLLISION_SPEED_THRESHOLD;
        knockback[2] *= VEH_COLLISION_SPEED_THRESHOLD;
    }

    /* Apply 1.3x multiplier to knockback */
    knockback[0] *= VEH_COLLISION_KNOCKBACK_MULT;
    knockback[1] *= VEH_COLLISION_KNOCKBACK_MULT;
    knockback[2] *= VEH_COLLISION_KNOCKBACK_MULT;

    /* Add knockback to player velocity */
    client->ps.velocity[0] += knockback[0];
    client->ps.velocity[1] += knockback[1];
    client->ps.velocity[2] += knockback[2];

    /* Cap total player velocity magnitude */
    if (VEH_ACCEL_LENGTH(client->ps.velocity) > VEH_ACCEL_LENGTH(knockback) * VEH_COLLISION_KNOCKBACK_MULT) {
        VectorNormalize(client->ps.velocity);
        client->ps.velocity[0] = (VEH_ACCEL_LENGTH(knockback) * VEH_COLLISION_KNOCKBACK_MULT) * client->ps.velocity[0];
        client->ps.velocity[1] = (VEH_ACCEL_LENGTH(knockback) * VEH_COLLISION_KNOCKBACK_MULT) * client->ps.velocity[1];
        client->ps.velocity[2] = (VEH_ACCEL_LENGTH(knockback) * VEH_COLLISION_KNOCKBACK_MULT) * client->ps.velocity[2];
    }

    /* Set vertical boost based on applied knockback speed */
    client->ps.velocity[2] =
        VEH_COLLISION_VERTICAL_BASE +
        VEH_COLLISION_VERTICAL_SCALE * pow((double)(VEH_ACCEL_MIN(VEH_ACCEL_LENGTH(knockback), VEH_COLLISION_MAX_SPEED) / VEH_COLLISION_MAX_SPEED), 2.0);

    collisionVehicle = vehicle;
    if (vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] !=
        ENTITYNUM_NONE) {
        collisionVehicle =
            &g_entities[vehicleState->passengerEntityNums
                             [VEH_PASSENGER_SLOT_DRIVER]];
    }
    if (collisionVehicle->client == NULL) {
        collisionVehicle = vehicle;
    }

    /* Check if enough time has passed for collision damage */
    if (client->lastCollisionDamageTime <
        level.time - VEH_COLLISION_DAMAGE_COOLDOWN) {
        vec3_t soundOrigin;

        VectorNormalize(knockback);

        /* Apply damage */
        VEH_PlayerDamage(player, vehicle,
                         (int)damageImpulse);

        /* The original Linux body at VEH_PlayerCollision+0x52d tests bit 1
         * (PMF_PRONE), not the crouch bit, before playing hitPersonSound with
         * a speed-scaled vertical offset and looped-FX server flag. */
        if ((player->client->ps.playerStateFlags & PMF_PRONE) == 0) {
            gentity_t *soundEnt;
            vec3_t soundOffset;

            /* Linux 0x82703..0x82757 stores the offset vector to float slots.
             * Windows 0x43678..0x436aa folds the zero components and retains
             * the double offset expression through the origin addition. */
            soundOffset[0] = 0.0f;
            soundOffset[1] = 0.0f;
            soundOffset[2] = 0.0f;
            soundOffset[2] +=
                (1.0 - impactSpeedFactor) * VEH_COLLISION_SOUND_Z_SCALE;
            soundOrigin[0] = player->currentOrigin[0] + soundOffset[0];
            soundOrigin[1] = player->currentOrigin[1] + soundOffset[1];
            soundOrigin[2] = player->currentOrigin[2] + soundOffset[2];

            soundEnt =
                G_PlaySoundAliasAtPoint(soundOrigin,
                                        vehicleInfo->hitPersonSound);
            soundEnt->svFlags |= SVF_LOOPED_FX;
        }

        /* Update collision damage timestamp */
        client->lastCollisionDamageTime = level.time;
    }
}

/* ------------------------------------------------------------------ */
/*  0x827ab  VEH_VerifyPosition                                        */
/* ------------------------------------------------------------------ */

qboolean VEH_VerifyPosition(gentity_t *ent, int passNumber)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    qboolean positionClear = qtrue;
    int axisIndex, sweep, bestSweep, bump;
    vec3_t traceMins = {
        VEH_SOLID_TRACE_MINS_XY,
        VEH_SOLID_TRACE_MINS_XY,
        VEH_SOLID_TRACE_MIN_Z
    };
    vec3_t traceMaxs = {
        VEH_SOLID_TRACE_MAX_XY,
        VEH_SOLID_TRACE_MAX_XY,
        VEH_SOLID_TRACE_MAX_Z
    };
    axis_t axis;
    vec3_t offset, sweepDelta, start, end;
    vec3_t initialMins;
    vec3_t initialMaxs;
    trace_t trace;
    float bestSweepFraction;
    float closestSweepFraction = 1.0f;
    float sweepFraction;
    trace_t bestTrace;
    float collisionInputScale = 0.0f;
    float impactFromNormal = 0.0f;
    uint32_t ignoredContents;
    qboolean reducedByVehicleImpulse = qfalse;
    qboolean movingAwayFromCachedEnt = qfalse;
    gentity_t *hitEnt = NULL;
    vehicle_state_t *hitState = NULL;
    const vehicleInfo_t *hitInfo = NULL;
    float spinScale, xyExtent;
    vec3_t velocityDelta;
    float bounceSpeed;

    if (ent->contents == 0) {
        return qtrue;
    }

    if (vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] ==
            ENTITYNUM_NONE &&
        vehicleState->viewClampTargetAngles[0] ==
            vehicleState->previousPhysicsState.viewClampTargetAngles[0] &&
        vehicleState->viewClampTargetAngles[1] ==
            vehicleState->previousPhysicsState.viewClampTargetAngles[1] &&
        vehicleState->viewClampTargetAngles[2] ==
            vehicleState->previousPhysicsState.viewClampTargetAngles[2] &&
        vehicleState->origin[0] ==
            vehicleState->previousPhysicsState.origin[0] &&
        vehicleState->origin[1] ==
            vehicleState->previousPhysicsState.origin[1] &&
        vehicleState->origin[2] ==
            vehicleState->previousPhysicsState.origin[2]) {
        return qtrue;
    }

    bestSweepFraction = 1.0f;
    memset(&bestTrace, 0, sizeof(bestTrace));
    bestSweep = 0;
    initialMins[0] = initialMins[1] = initialMins[2] = 0.0f;
    initialMaxs[0] = initialMaxs[1] = initialMaxs[2] = 0.0f;
    xyExtent = 0.0f;
    for (axisIndex = 0; axisIndex < 2; axisIndex++) {
        if (ent->maxs[axisIndex] > xyExtent) {
            xyExtent = ent->maxs[axisIndex];
        }
    }
    xyExtent += VEH_SOLID_INITIAL_PAD;
    for (axisIndex = 0; axisIndex < 2; axisIndex++) {
        initialMins[axisIndex] = -xyExtent;
        initialMaxs[axisIndex] = xyExtent;
    }
    initialMaxs[2] = ent->maxs[2] + VEH_SOLID_INITIAL_Z_PAD;

    start[0] = ent->currentOrigin[0];
    start[1] = ent->currentOrigin[1];
    start[2] = ent->currentOrigin[2];
    start[2] += VEH_SOLID_STANDOFF;
    end[0] = start[0];
    end[1] = start[1];
    end[2] = start[2];
    trap_Trace(&trace, start, initialMins, initialMaxs,
               end, ent->s.number,
               ent->clipmask | VEH_SOLID_INITIAL_CONTENTS);
    if (trace.fraction == 1.0f && trace.startsolid == 0) {
        return qtrue;
    }

    AnglesToAxis(vehicleState->viewClampTargetAngles, axis);

    for (sweep = 0; sweep < VEH_SOLID_SWEEP_COUNT; sweep++) {
        /* 0x82b92..0x82dd5: the original accumulates sweepDelta with one
         * float store per term -- the (stepSize + 2.0f) axis term first
         * (before the offsets), then one += per axis row -- and the
         * stepSize term is NOT grouped with offset[2]. */
        sweepDelta[0] = sweepDelta[1] = sweepDelta[2] = 0.0f;
        sweepDelta[0] += (vehicleInfo->stepSize + 2.0f) * axis[2][0];
        sweepDelta[1] += (vehicleInfo->stepSize + 2.0f) * axis[2][1];
        sweepDelta[2] += (vehicleInfo->stepSize + 2.0f) * axis[2][2];

        offset[0] = (vehicleInfo->collisionBoundsSource[3] - traceMaxs[0]) *
                    vehCheckSolidOffsets[sweep][0];
        offset[1] = (vehicleInfo->collisionBoundsSource[3] - traceMaxs[0]) *
                    vehCheckSolidOffsets[sweep][1];
        offset[2] = (vehicleInfo->collisionBoundsSource[3] - traceMaxs[0]) *
                    vehCheckSolidOffsets[sweep][2];

        if (vehCheckSolidOffsets[sweep][0] > 0.0f) {
            offset[0] = vehicleInfo->dismountForwardOffset;
        } else if (vehCheckSolidOffsets[sweep][0] < 0.0f) {
            offset[0] = -vehicleInfo->dismountBackOffset;
        }

        sweepDelta[0] += axis[0][0] * offset[0];
        sweepDelta[1] += axis[0][1] * offset[0];
        sweepDelta[2] += axis[0][2] * offset[0];
        sweepDelta[0] += axis[1][0] * offset[1];
        sweepDelta[1] += axis[1][1] * offset[1];
        sweepDelta[2] += axis[1][2] * offset[1];
        sweepDelta[0] += axis[2][0] * offset[2];
        sweepDelta[1] += axis[2][1] * offset[2];
        sweepDelta[2] += axis[2][2] * offset[2];

        start[0] = vehicleState->origin[0];
        start[1] = vehicleState->origin[1];
        start[2] = vehicleState->origin[2];
        start[2] += vehicleInfo->suspensionTravel;
        sweepFraction = 0.0f;
        bump = 0;
        ignoredContents = 0;

        while (sweepFraction < 1.0f) {
            int traceMask;

            if (bump++ >= VEH_SOLID_MAX_SLIDE_BUMPS) {
                break;
            }

            end[0] = start[0] + (1.0f - sweepFraction) * sweepDelta[0];
            end[1] = start[1] + (1.0f - sweepFraction) * sweepDelta[1];
            end[2] = start[2] + (1.0f - sweepFraction) * sweepDelta[2];
            traceMask =
                (int)((ent->clipmask | VEH_SOLID_BODY_CONTENTS) &
                      ~ignoredContents) |
                (int)VEH_SOLID_TRACE_CONTENTS;
            trap_Trace(&trace, start, traceMins, traceMaxs, end,
                       ent->s.number, traceMask);

            if (trace.fraction < 1.0f &&
                trace.entityNum < level.maxclients) {
                VEH_PlayerCollision(ent, &g_entities[trace.entityNum]);
                ignoredContents = VEH_SOLID_IGNORED_BODY_MASK;
                continue;
            }

            if (trace.fraction < 1.0f &&
                trace.entityNum != ENTITYNUM_WORLD &&
                g_entities[trace.entityNum].scriptClassname ==
                    scr_const_script_model) {
                VectorNormalize2(vehicleState->velocity, offset);
                offset[0] = -offset[0];
                offset[1] = -offset[1];
                offset[2] = -offset[2];
                VEH_UpdateScriptedInput(ent, offset, 1.0f, 0.0f,
                                         VEH_SOLID_SCRIPT_PUSH_SPEED);
                vehicleState->scriptedInputEndTime =
                    level.time + VEH_SOLID_SCRIPT_PUSH_TIME_MS;
                vehicleState->velocity[0] = vehicleState->velocity[1] = vehicleState->velocity[2] = 0.0f;
                Scr_AddEntity(ent);
                Scr_Notify(&g_entities[trace.entityNum],
                           scr_const_trigger, 1);
                return qtrue;
            }

            if (trace.entityNum == ENTITYNUM_WORLD &&
                trace.fraction < 1.0f &&
                vehicleState->velocity[2] > VEH_SOLID_MIN_FALL_SPEED &&
                trace.normal[2] >= VEH_SOLID_GROUND_MIN_Z) {
                sweepFraction += (1.0f - sweepFraction) * trace.fraction;
                start[0] = trace.endpos[0] + trace.normal[0];
                start[1] = trace.endpos[1] + trace.normal[1];
                start[2] = trace.endpos[2] + trace.normal[2];
                VEH_ClipVelocity(sweepDelta, trace.normal, sweepDelta);
                continue;
            }

            if (trace.fraction == 1.0f) {
                break;
            }

            if ((uint32_t)trace.entityNum ==
                (uint32_t)vehicleState->cachedCollisionEntityNum) {
                /* The cached-entity delta replaces the vector used by any
                 * remaining sweep bumps (Windows 0x43d68..0x43dbe). */
                sweepDelta[0] = g_entities[trace.entityNum].currentOrigin[0] - vehicleState->origin[0];
                sweepDelta[1] = g_entities[trace.entityNum].currentOrigin[1] - vehicleState->origin[1];
                sweepDelta[2] = g_entities[trace.entityNum].currentOrigin[2] - vehicleState->origin[2];

                if (sweepDelta[0] * vehicleState->velocity[0] + sweepDelta[1] * vehicleState->velocity[1] + sweepDelta[2] * vehicleState->velocity[2] <= 0.0f) {
                    movingAwayFromCachedEnt = qtrue;
                    break;
                }
            }

            if (sweepFraction < closestSweepFraction) {
                closestSweepFraction = sweepFraction;
            }
            if (sweepFraction < bestSweepFraction) {
                bestSweepFraction = sweepFraction;
                positionClear = qfalse;
                bestTrace = trace;
                bestSweep = sweep;
            }
            if (trace.fraction == 0.0f) {
                break;
            }
        }
    }

    if (positionClear) {
        vehicleState->collisionSweepFraction = closestSweepFraction;
        if (!movingAwayFromCachedEnt && vehicleState->cachedCollisionEntityNum != ENTITYNUM_NONE) {
            vehicleState->cachedCollisionEntityNum = ENTITYNUM_NONE;
            vehicleState->cachedCollisionDistance = VEH_COLLISION_CACHE_DISTANCE_RESET;
        }
        return qtrue;
    }

    trace = bestTrace;
    vehicleState->collisionSweepFraction = bestSweepFraction;
    if (trace.entityNum != ENTITYNUM_WORLD) {
        vehicleState->cachedCollisionEntityNum = trace.entityNum;
        {
            volatile float distance = VectorDistance(vehicleState->origin, g_entities[trace.entityNum].currentOrigin);
            vehicleState->cachedCollisionDistance = distance;
        }
    }

    memcpy(&vehicleState->origin, &vehicleState->previousPhysicsState,
           sizeof(vehicleState->previousPhysicsState));
    vehicleState->lastSolidTime = level.time;
    vehicleState->collisionNormal[0] = trace.normal[0];
    vehicleState->collisionNormal[1] = trace.normal[1];
    vehicleState->collisionNormal[2] = trace.normal[2];

    collisionInputScale = 0.0f;
    collisionInputScale = VEH_ACCEL_MAX(collisionInputScale, fabs((double)vehicleState->acceleration[1]) / 100.0);
    /* 0x834d6: sqrt takes the dot rounded to double, result to float.
     * Windows 0x44099..0x440cc inlines the copied-vector length helper. */
    if (VEH_ACCEL_LENGTH(vehicleState->velocity) != 0.0f) {
        /* 0x83582..0x83598: maxSpeed * 0.75 stays in the 80-bit divisor
         * chain; only the quotient is rounded. */
        impactFromNormal = VEH_ACCEL_LENGTH(vehicleState->velocity) / (vehicleInfo->maxSpeed * VEH_SOLID_SPEED_SCALE_DENOM);
        if (impactFromNormal < 0.0f) {
            impactFromNormal = 0.0f;
        } else if (impactFromNormal > 1.0f) {
            impactFromNormal = 1.0f;
        }
        VectorNormalize2(vehicleState->velocity, offset);
        /* 0x8361a..0x83697: the dot is never rounded on its own -- it
         * feeds the compare and the negate-multiply in registers in
         * Linux. Windows 0x4415e stores the negated float expression
         * before the max selection and multiplication. */
        impactFromNormal *= VEH_ACCEL_MAX(-((offset[1] * trace.normal[1] + offset[0] * trace.normal[0]) + offset[2] * trace.normal[2]), 0.0f);
        /* 0x836a9..0x836e4: min against 0.5f; the sum is compared in
         * registers and rounded only on the store in Linux. Windows
         * 0x44195 stores the sum before selecting the minimum. */
        collisionInputScale = VEH_ACCEL_MIN(collisionInputScale + impactFromNormal, 0.5f);
    }

    /* Windows 0x441cd skips only a strictly positive throttle value. */
    if (!(vehicleState->throttleScale > 0.0f)) {
        VectorNormalize2(vehicleState->velocity, offset);
        /* 0x83728..0x8375f: fabsl keeps the dot in the 80-bit chain
         * (fabs on the register, no float store before the multiply).
         * Windows 0x44256 has the same live dot with double literals. */
        VEH_UpdateScriptedInput(ent, trace.normal,
                                VEH_ACCEL_CLAMP(collisionInputScale * 4.0, VEH_SOLID_MIN_SCRIPT_SCALE, VEH_SOLID_MAX_SCRIPT_SCALE), 0.0f,
                                VEH_SOLID_INPUT_SPEED_BASE - fabs((double)(offset[0] * axis[0][0] + offset[1] * axis[0][1] + offset[2] * axis[0][2])) * VEH_SOLID_INPUT_SPEED_AXIS);
    }

    if (trace.entityNum != ENTITYNUM_NONE) {
        hitEnt = &g_entities[trace.entityNum];
        hitState = g_entities[trace.entityNum].vehicle;
        if (hitState != NULL) {
            hitInfo = &g_vehicleInfoTable[hitState->typeIndex];
        }
    }

    if (hitEnt != NULL && hitEnt->scriptClassname == scr_const_script_vehicle) {
        if (hitState->throttleScale == 0.0f) {
            offset[0] = hitEnt->currentOrigin[0] - vehicleState->origin[0];
            offset[1] = hitEnt->currentOrigin[1] - vehicleState->origin[1];
            offset[2] = hitEnt->currentOrigin[2] - vehicleState->origin[2];
            VectorNormalize(offset);
            VEH_UpdateScriptedInput(hitEnt, offset, VEH_ACCEL_CLAMP(collisionInputScale * 2.0, VEH_SOLID_MIN_SCRIPT_SCALE, VEH_SOLID_MAX_OTHER_SCALE),
                                    0.0f, VEH_SOLID_SCRIPT_PUSH_SPEED);
        }

        /* 0x839af..0x84287: inline impulse push. Windows
         * 0x443b2..0x44739 reevaluates the source speed for each lane;
         * the target direction comes from its vehicle origin. */
        if (VEH_ACCEL_LENGTH(hitState->velocity) < VEH_ACCEL_CLAMP(VEH_ACCEL_LENGTH(vehicleState->velocity) / vehicleInfo->maxSpeed, VEH_SOLID_IMPULSE_MIN_SPEED, 1.0f) *
                (hitInfo->maxSpeed / vehicleInfo->maxSpeed) * VEH_SOLID_IMPULSE_BASE) {
            sweepDelta[0] = hitState->origin[0] - vehicleState->origin[0];
            sweepDelta[1] = hitState->origin[1] - vehicleState->origin[1];
            sweepDelta[2] = hitState->origin[2] - vehicleState->origin[2];
            VectorNormalize(sweepDelta);

            hitState->velocity[0] = hitState->velocity[0] + (VEH_ACCEL_CLAMP(VEH_ACCEL_LENGTH(vehicleState->velocity) / vehicleInfo->maxSpeed, VEH_SOLID_IMPULSE_MIN_SPEED, 1.0f) *
                (hitInfo->maxSpeed / vehicleInfo->maxSpeed) * VEH_SOLID_IMPULSE_BASE) * sweepDelta[0];
            hitState->velocity[1] = hitState->velocity[1] + (VEH_ACCEL_CLAMP(VEH_ACCEL_LENGTH(vehicleState->velocity) / vehicleInfo->maxSpeed, VEH_SOLID_IMPULSE_MIN_SPEED, 1.0f) *
                (hitInfo->maxSpeed / vehicleInfo->maxSpeed) * VEH_SOLID_IMPULSE_BASE) * sweepDelta[1];
            hitState->velocity[2] = hitState->velocity[2] + (VEH_ACCEL_CLAMP(VEH_ACCEL_LENGTH(vehicleState->velocity) / vehicleInfo->maxSpeed, VEH_SOLID_IMPULSE_MIN_SPEED, 1.0f) *
                (hitInfo->maxSpeed / vehicleInfo->maxSpeed) * VEH_SOLID_IMPULSE_BASE) * sweepDelta[2];

            /* 0x8419b..0x84284: clamp to the hit vehicle's max. */
            if (VEH_ACCEL_LENGTH(hitState->velocity) > hitInfo->maxSpeed) {
                VectorNormalize(hitState->velocity);
                hitState->velocity[0] = hitState->velocity[0] * hitInfo->maxSpeed;
                hitState->velocity[1] = hitState->velocity[1] * hitInfo->maxSpeed;
                hitState->velocity[2] = hitState->velocity[2] * hitInfo->maxSpeed;
            }
        }

        sweepDelta[0] = g_entities[trace.entityNum].currentOrigin[0] - vehicleState->origin[0];
        sweepDelta[1] = g_entities[trace.entityNum].currentOrigin[1] - vehicleState->origin[1];
        sweepDelta[2] = g_entities[trace.entityNum].currentOrigin[2] - vehicleState->origin[2];
        if (sweepDelta[0] * vehicleState->velocity[0] + sweepDelta[1] * vehicleState->velocity[1] + sweepDelta[2] * vehicleState->velocity[2] >= 0.0f) {
            if (hitInfo->maxSpeed <= vehicleInfo->maxSpeed) {
                velocityDelta[0] = hitState->velocity[0] - vehicleState->velocity[0];
                velocityDelta[1] = hitState->velocity[1] - vehicleState->velocity[1];
                velocityDelta[2] = hitState->velocity[2] - vehicleState->velocity[2];
                /* 0x84483..0x848c4: per-component clamped reduction.
                 * Windows 0x447f3..0x44823 first recomputes and normalizes
                 * the vehicle-origin delta, then measures the saved
                 * velocity difference. Its clamp results are binary32. */
                sweepDelta[0] = hitState->origin[0] - vehicleState->origin[0];
                sweepDelta[1] = hitState->origin[1] - vehicleState->origin[1];
                sweepDelta[2] = hitState->origin[2] - vehicleState->origin[2];
                VectorNormalize(sweepDelta);
                if (vehicleState->velocity[0] * sweepDelta[0] + vehicleState->velocity[1] * sweepDelta[1] + vehicleState->velocity[2] * sweepDelta[2] > 0.0f) {
                    vehicleState->velocity[0] = (float)(-VEH_ACCEL_CLAMP(VEH_ACCEL_LENGTH(velocityDelta), 0.0f, vehicleInfo->maxSpeed / 2.0f)) * sweepDelta[0] + vehicleState->velocity[0];
                    vehicleState->velocity[1] = (float)(-VEH_ACCEL_CLAMP(VEH_ACCEL_LENGTH(velocityDelta), 0.0f, vehicleInfo->maxSpeed / 2.0f)) * sweepDelta[1] + vehicleState->velocity[1];
                    vehicleState->velocity[2] = (float)(-VEH_ACCEL_CLAMP(VEH_ACCEL_LENGTH(velocityDelta), 0.0f, vehicleInfo->maxSpeed / 2.0f)) * sweepDelta[2] + vehicleState->velocity[2];
                    reducedByVehicleImpulse = qtrue;
                }
            } else {
                vehicleState->velocity[0] = vehicleState->velocity[1] = vehicleState->velocity[2] = 0.0f;
            }
        }
    }

    sweepDelta[0] = vehCheckSolidOffsets[bestSweep][0];
    sweepDelta[1] = vehCheckSolidOffsets[bestSweep][1];
    sweepDelta[2] = vehCheckSolidOffsets[bestSweep][2];
    offset[0] = trace.endpos[0] - vehicleState->origin[0];
    offset[1] = trace.endpos[1] - vehicleState->origin[1];
    offset[2] = trace.endpos[2] - vehicleState->origin[2];
    /* Windows 0x44a0e..0x44a7c inlines the length and reciprocal stores. */
    VectorNormalize(offset);

    spinScale = 0.0f;
    if (_DotProduct(offset, axis[1]) > 0.1f) {
        if (_DotProduct(offset, axis[0]) < -0.1f) {
            spinScale = 1.0f;
        } else if (_DotProduct(offset, axis[0]) > 0.1f) {
            spinScale = -1.0f;
        }
    } else if (_DotProduct(offset, axis[1]) < -0.1f) {
        if (_DotProduct(offset, axis[0]) < -0.1f) {
            spinScale = -1.0f;
        } else if (_DotProduct(offset, axis[0]) > 0.1f) {
            spinScale = 1.0f;
        }
    }

    if (vehicleState->velocity[0] != 0.0f || vehicleState->velocity[1] != 0.0f || vehicleState->velocity[2] != 0.0f) {
        VectorNormalize2(vehicleState->velocity, sweepDelta);
    }
    /* 0x84b8c..0x84dc3: steeringRate/70 and the spin factor are stored
     * to double slots, the magnitude term stays in 80-bit registers
     * through the double-constant clamp compares, and the product is
     * rounded once to double, then once to float in Linux. Windows
     * 0x44c2a..0x44c7d stores the clamp as double, then multiplies the
     * steering quotient, spin sign, and clamped magnitude in that order. */
    {
        spinScale = vehicleInfo->steeringRate / 70.0f * spinScale * VEH_ACCEL_CLAMP(VEH_ACCEL_LENGTH(vehicleState->velocity) * 0.5f + fabs((double)vehicleState->acceleration[1]), 0.0, 80.0);
    }
    if (spinScale != 0.0f) {
        /* 0x84de2..0x84e2d: the corner dot, both fabs, and the doubling
         * stay on the x87 stack; one rounding at the store. */
        vehicleState->acceleration[1] =
            (1.0 - fabs(fabs((double)(sweepDelta[0] * trace.normal[0] + sweepDelta[1] * trace.normal[1] + sweepDelta[2] * trace.normal[2])) - 0.5) * 2.0) *
            spinScale;
    }

    if (!reducedByVehicleImpulse &&
        (hitEnt == NULL || hitEnt->client == NULL) &&
        (hitEnt == NULL || hitInfo == NULL ||
         hitInfo->maxSpeed < vehicleInfo->maxSpeed)) {
        sweepDelta[0] = vehicleState->velocity[0];
        sweepDelta[1] = vehicleState->velocity[1];
        sweepDelta[2] = 0.0f;
        /* 0x84ec0..0x84f51: sqrt of the double-rounded dot; the floor
         * test is !(len > 10) so an unordered compare also floors. */
        bounceSpeed = VEH_ACCEL_MAX(VEH_ACCEL_LENGTH(sweepDelta), VEH_SOLID_DEFLECT_MIN_SPEED);

        sweepDelta[0] = trace.normal[0];
        sweepDelta[1] = trace.normal[1];
        sweepDelta[2] = trace.normal[2] * 0.5f;
        if (sweepDelta[0] == 0.0f && sweepDelta[1] == 0.0f && sweepDelta[2] == 0.0f) {
            sweepDelta[0] = -offset[0];
            sweepDelta[1] = -offset[1];
            sweepDelta[2] = -offset[2];
        }

        if (sweepDelta[0] * vehicleState->velocity[0] + sweepDelta[1] * vehicleState->velocity[1] + sweepDelta[2] * vehicleState->velocity[2] < 0.0f) {
            VEH_ClipVelocity(vehicleState->velocity, sweepDelta,
                             vehicleState->velocity);
            /* 0x8508c..0x8528a: the push term is never stored -- each
             * component's chain keeps it in 80-bit registers and rounds
             * once on the velocity store in Linux. Windows
             * 0x44e2a..0x44ee7 selects a binary32 max separately per lane. */
            vehicleState->velocity[0] = VEH_ACCEL_MAX(bounceSpeed / vehicleInfo->maxSpeed * (VEH_SOLID_BOUNCE_SPEED * VEH_SOLID_BOUNCE_SCALE), VEH_SOLID_BOUNCE_MIN_PUSH) * sweepDelta[0] + vehicleState->velocity[0];
            vehicleState->velocity[1] = VEH_ACCEL_MAX(bounceSpeed / vehicleInfo->maxSpeed * (VEH_SOLID_BOUNCE_SPEED * VEH_SOLID_BOUNCE_SCALE), VEH_SOLID_BOUNCE_MIN_PUSH) * sweepDelta[1] + vehicleState->velocity[1];
            vehicleState->velocity[2] = VEH_ACCEL_MAX(bounceSpeed / vehicleInfo->maxSpeed * (VEH_SOLID_BOUNCE_SPEED * VEH_SOLID_BOUNCE_SCALE), VEH_SOLID_BOUNCE_MIN_PUSH) * sweepDelta[2] + vehicleState->velocity[2];
        } else {
            vehicleState->velocity[0] = sweepDelta[0] * VEH_ACCEL_CLAMP(bounceSpeed, VEH_SOLID_BOUNCE_MIN_SPEED, VEH_SOLID_BOUNCE_MAX_SPEED);
            vehicleState->velocity[1] = sweepDelta[1] * VEH_ACCEL_CLAMP(bounceSpeed, VEH_SOLID_BOUNCE_MIN_SPEED, VEH_SOLID_BOUNCE_MAX_SPEED);
            vehicleState->velocity[2] = sweepDelta[2] * VEH_ACCEL_CLAMP(bounceSpeed, VEH_SOLID_BOUNCE_MIN_SPEED, VEH_SOLID_BOUNCE_MAX_SPEED);
        }
    }

    vehicleState->scriptedInputEndTime =
        level.time + VEH_SOLID_SCRIPT_PUSH_TIME_MS;

    /* 0x85462..0x856a2: the maxSpeed * doorAltSpeed product is never
     * rounded to a float slot -- it stays in the 80-bit chain both in
     * the over-speed compare and in each component scale. */
    if (VEH_ACCEL_LENGTH(vehicleState->velocity) > vehicleInfo->maxSpeed * (ent->doorAltSpeed != 0.0f ? ent->doorAltSpeed : 1.0f)) {
        VectorNormalize(vehicleState->velocity);
        vehicleState->velocity[0] = vehicleInfo->maxSpeed * (ent->doorAltSpeed != 0.0f ? ent->doorAltSpeed : 1.0f) * vehicleState->velocity[0];
        vehicleState->velocity[1] = vehicleInfo->maxSpeed * (ent->doorAltSpeed != 0.0f ? ent->doorAltSpeed : 1.0f) * vehicleState->velocity[1];
        vehicleState->velocity[2] = vehicleInfo->maxSpeed * (ent->doorAltSpeed != 0.0f ? ent->doorAltSpeed : 1.0f) * vehicleState->velocity[2];
    }

    if (g_vehicleEnableCollisionDamage.integer != 0 &&
        impactFromNormal > 0.5f) {
        /* 0x856ea..0x85721: fistp consumes the 80-bit chain directly;
         * no float rounding before the int truncation. */
        const int damage =
            (int)((collisionInputScale - VEH_COLLISION_DAMAGE_INPUT_BIAS) * vehicleInfo->collisionDamageScale * 2.0f);

        G_Damage(ent, ent, ent, trace.normal, trace.endpos, damage, 0,
                 MOD_COLLISION, 2);
    }

    if (vehicleState->lastStableTime <
        level.time - VEH_SOLID_STUCK_DAMAGE_DELAY_MS) {
        G_Damage(ent, ent, ent, trace.normal, trace.endpos,
                 VEH_SOLID_STUCK_DAMAGE, 0, MOD_COLLISION, 2);
        vehicleState->lastStableTime =
            level.time + VEH_SOLID_STUCK_DAMAGE_GRACE_MS;
    }

    if (vehicleState->lastStableTime >
            level.time - VEH_SOLID_NOTIFY_RECENT_MS &&
        vehicleState->collisionNotifyTime <
            level.time - VEH_SOLID_NOTIFY_COOLDOWN_MS &&
        collisionInputScale > 0.25f &&
        VEH_ACCEL_LENGTH(trace.normal) != 0.0f) {
        _VectorMA(trace.endpos, traceMaxs[0] * -1.0f, trace.normal, end);
        Scr_AddVector(trace.normal);
        Scr_AddVector(end);
        Scr_Notify(ent, scr_const_vehicle_collision, 2);
        vehicleState->collisionNotifyTime = level.time;
    }

    if (vehicleState->lastStableTime >
            level.time - VEH_SOLID_NOTIFY_RECENT_MS &&
        vehicleState->collisionSoundTime <
            level.time - VEH_SOLID_NOTIFY_COOLDOWN_MS &&
        vehicleInfo->collisionSound != 0) {
        gentity_t *soundEnt;

        /* 0x8599d..0x85a09: the offset vector is built in its own float
         * slots (so the z term rounds once there) and then added to the
         * endpos per component. */
        offset[0] = offset[1] = offset[2] = 0.0f;
        offset[2] += (1.0 - collisionInputScale) * VEH_SOLID_SOUND_Z_SCALE;
        end[0] = trace.endpos[0] + offset[0];
        end[1] = trace.endpos[1] + offset[1];
        end[2] = trace.endpos[2] + offset[2];
        soundEnt =
            G_PlaySoundAliasAtPoint(end,
                                    vehicleInfo->collisionSound);

        soundEnt->svFlags |= SVF_LOOPED_FX;
        vehicleState->collisionSoundTime = level.time;
    }

    if (passNumber > 1) {
        offset[0] = vehicleState->origin[0] - trace.endpos[0];
        offset[1] = vehicleState->origin[1] - trace.endpos[1];
        offset[2] = vehicleState->origin[2] - trace.endpos[2];
        VectorNormalize(offset);
        vehicleState->velocity[0] =
            offset[0] * (vehicleInfo->maxSpeed /
                       VEH_SOLID_SECOND_PASS_SPEED_DIVISOR);
        vehicleState->velocity[1] =
            offset[1] * (vehicleInfo->maxSpeed /
                       VEH_SOLID_SECOND_PASS_SPEED_DIVISOR);
        vehicleState->velocity[2] =
            offset[2] * (vehicleInfo->maxSpeed /
                       VEH_SOLID_SECOND_PASS_SPEED_DIVISOR);
    }

    return qfalse;
}

/* ------------------------------------------------------------------ */
/*  0x85b32  VEH_UpdateAim                                             */
/* ------------------------------------------------------------------ */

void VEH_UpdateAim(gentity_t *ent)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    gentity_t *sightTarget = NULL;
    gentity_t *passenger;
    vec3_t sightTargetOrigin;
    vec3_t vehicleAngles;
    vec3_t passengerAngles;
    vec3_t currentAngles;
    vec3_t angleDelta;
    vec3_t desiredAngles;
    vec3_t unclampedAngles;
    axis_t passengerAxis, vehicleAxis, inverseVehicleAxis;
    DObjSkelMat boneMatrix;

    if (vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] !=
        ENTITYNUM_NONE) {
        passenger = &g_entities[
            vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER]];
    } else {
        passenger = NULL;
    }

    if (vehicleInfo->primaryTurnRate == 0.0f &&
        vehicleInfo->primaryActiveSound != 0) {
        if (g_vehicleHorns.integer != 0) {
            if (passenger != NULL &&
                (passenger->client->currentButtons & VEH_CLIENT_FIRE_BUTTON) != 0 &&
                vehicleState->altOverheating == 0) {
                vehicleState->primaryTurretState = VEH_TURRET_STATE_ACTIVE;
                vehicleState->altHeat += 0.04f;
            } else if (vehicleState->primaryTurretState == VEH_TURRET_STATE_ACTIVE) {
                vehicleState->primaryTurretState = VEH_TURRET_STATE_WINDDOWN;
            } else if (vehicleState->primaryTurretState == VEH_TURRET_STATE_WINDDOWN) {
                vehicleState->primaryTurretState = VEH_TURRET_STATE_INACTIVE;
            }
        }
        return;
    }

    if (ent->vehiclePrimaryDisabled != 0 ||
        vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] ==
            ENTITYNUM_NONE ||
        ent->health <= 0 ||
        vehicleInfo->primaryTurnRate == 0.0f) {
        if (vehicleState->primaryTurretState == VEH_TURRET_STATE_ACTIVE) {
            vehicleState->primaryTurretState = VEH_TURRET_STATE_WINDDOWN;
        } else if (vehicleState->primaryTurretState == VEH_TURRET_STATE_WINDDOWN) {
            vehicleState->primaryTurretState = VEH_TURRET_STATE_INACTIVE;
        }
        return;
    }

    if (vehicleState->primaryTurretTagIndex < 0) {
        return;
    }

    G_DObjGetWorldBoneIndexMatrix(
        ent, vehicleState->primaryTurretTagIndex, &boneMatrix);

    vehicleAngles[0] = physics->viewClampTargetAngles[0];
    vehicleAngles[1] = physics->viewClampTargetAngles[1];
    vehicleAngles[2] = physics->viewClampTargetAngles[2];
    vehicleAngles[0] += physics->externalVelocity[0];
    vehicleAngles[1] += physics->externalVelocity[1];
    vehicleAngles[2] += physics->externalVelocity[2];
    passengerAngles[1] = passenger->client->ps.viewAngles[1];
    passengerAngles[0] = passenger->client->ps.viewAngles[0];
    passengerAngles[2] = 0.0f;
    AnglesToAxis(passengerAngles, passengerAxis);
    AnglesToAxis(vehicleAngles, vehicleAxis);
    MatrixTranspose(vehicleAxis, inverseVehicleAxis);
    MatrixMultiply(passengerAxis, inverseVehicleAxis, vehicleAxis);
    AxisToAngles(vehicleAxis, passengerAngles);

    currentAngles[0] =
        ent->s.vehicleTurret.primaryPitch;
    currentAngles[1] = ent->s.vehicleTurret.primaryYaw;
    currentAngles[2] = 0.0f;
    AnglesSubtract(passengerAngles, currentAngles, angleDelta);
    angleDelta[0] = (float)fabs((double)angleDelta[0]);
    angleDelta[1] = (float)fabs((double)angleDelta[1]);

    desiredAngles[0] = VEH_LerpAngle(passengerAngles[0], currentAngles[0], vehicleInfo->primaryTurnRate);
    desiredAngles[1] = VEH_LerpAngle(passengerAngles[1], currentAngles[1], vehicleInfo->primaryTurnRate);
    desiredAngles[2] = 0.0f;
    unclampedAngles[0] = desiredAngles[0];
    unclampedAngles[1] = desiredAngles[1];
    unclampedAngles[2] = 0.0f;

    desiredAngles[0] = desiredAngles[0] < -vehicleInfo->primaryPitchLimitNeg ? -vehicleInfo->primaryPitchLimitNeg :
        desiredAngles[0] > vehicleInfo->primaryPitchLimitPos ? vehicleInfo->primaryPitchLimitPos : desiredAngles[0];
    if (ent->vehiclePrimaryYawClamp != 0.0f) {
        desiredAngles[1] = desiredAngles[1] < -ent->vehiclePrimaryYawClamp ? -ent->vehiclePrimaryYawClamp :
            desiredAngles[1] > ent->vehiclePrimaryYawClamp ? ent->vehiclePrimaryYawClamp : desiredAngles[1];
    } else {
        desiredAngles[1] = desiredAngles[1] < -vehicleInfo->primaryYawLimitNeg ? -vehicleInfo->primaryYawLimitNeg :
            desiredAngles[1] > vehicleInfo->primaryYawLimitPos ? vehicleInfo->primaryYawLimitPos : desiredAngles[1];
    }

    ent->s.vehicleTurret.primaryPitch = desiredAngles[0];
    ent->s.vehicleTurret.primaryYaw = desiredAngles[1];
    AnglesSubtract(unclampedAngles, desiredAngles, unclampedAngles);

    if ((!(angleDelta[0] < VEH_TURRET_STALL_DELTA) && unclampedAngles[0] == 0.0f) ||
        (!(angleDelta[1] < VEH_TURRET_STALL_DELTA) && unclampedAngles[1] == 0.0f)) {
        vehicleState->primaryTurretState = VEH_TURRET_STATE_ACTIVE;
    } else if (vehicleState->primaryTurretState == VEH_TURRET_STATE_ACTIVE) {
        vehicleState->primaryTurretState = VEH_TURRET_STATE_WINDDOWN;
    } else if (vehicleState->primaryTurretState == VEH_TURRET_STATE_WINDDOWN) {
        vehicleState->primaryTurretState = VEH_TURRET_STATE_INACTIVE;
    }

    if (angleDelta[0] < VEH_TURRET_NOTIFY_EPSILON &&
        angleDelta[1] < VEH_TURRET_NOTIFY_EPSILON) {
        Scr_Notify(ent, scr_const_turret_on_target, 0);
        /* Linux 0x861fb..0x86277 retains this dormant sight-target path.
         * The target stays null; its matrix use still affects MSVC local lifetimes. */
        if (sightTarget != NULL) {
            trap_SightTrace(&vehicleState->primaryAimSightTraceResult, boneMatrix.origin, NULL, NULL,
                sightTargetOrigin, ent->s.number, sightTarget->s.number, CONTENTS_SOLID);
            if (vehicleState->primaryAimSightTraceResult == 0) {
                Scr_Notify(ent, scr_const.turret_on_vistarget, 0);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x86285  VEH_UpdateGunnerAim                                       */
/* ------------------------------------------------------------------ */

void VEH_UpdateGunnerAim(gentity_t *ent)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    gentity_t *gunner;
    vec3_t vehicleAngles;
    vec3_t passengerAngles;
    vec3_t currentAngles;
    vec3_t angleDelta;
    vec3_t desiredAngles;
    vec3_t unclampedAngles;
    axis_t passengerAxis, vehicleAxis, inverseVehicleAxis;
    DObjSkelMat boneMatrix;

    if (vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_GUNNER] ==
            ENTITYNUM_NONE ||
        ent->health <= 0) {
        if (vehicleState->gunnerTurretState == VEH_TURRET_STATE_ACTIVE) {
            vehicleState->gunnerTurretState = VEH_TURRET_STATE_WINDDOWN;
        } else if (vehicleState->gunnerTurretState == VEH_TURRET_STATE_WINDDOWN) {
            vehicleState->gunnerTurretState = VEH_TURRET_STATE_INACTIVE;
        }
        return;
    }

    if (vehicleState->gunnerTurretTagIndex < 0) {
        return;
    }

    G_DObjGetWorldBoneIndexMatrix(
        ent, vehicleState->gunnerTurretTagIndex, &boneMatrix);

    vehicleAngles[0] = physics->viewClampTargetAngles[0];
    vehicleAngles[1] = physics->viewClampTargetAngles[1];
    vehicleAngles[2] = physics->viewClampTargetAngles[2];
    vehicleAngles[0] += physics->externalVelocity[0];
    vehicleAngles[1] += physics->externalVelocity[1];
    vehicleAngles[2] += physics->externalVelocity[2];
    gunner = &g_entities[vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_GUNNER]];
    passengerAngles[1] = gunner->client->ps.viewAngles[1];
    passengerAngles[0] = gunner->client->ps.viewAngles[0];
    passengerAngles[2] = 0.0f;
    AnglesToAxis(passengerAngles, passengerAxis);
    AnglesToAxis(vehicleAngles, vehicleAxis);
    MatrixTranspose(vehicleAxis, inverseVehicleAxis);
    MatrixMultiply(passengerAxis, inverseVehicleAxis, vehicleAxis);
    AxisToAngles(vehicleAxis, passengerAngles);

    currentAngles[0] = ent->s.vehicleTurret.gunnerPitch;
    currentAngles[1] = ent->s.loopedFxForward[1] + ent->s.vehicleTurret.primaryYaw;
    currentAngles[2] = 0.0f;
    AnglesSubtract(passengerAngles, currentAngles, angleDelta);
    angleDelta[0] = (float)fabs((double)angleDelta[0]);
    angleDelta[1] = (float)fabs((double)angleDelta[1]);

    desiredAngles[0] = VEH_LerpAngle(passengerAngles[0], currentAngles[0], vehicleInfo->gunnerTurnRate);
    desiredAngles[1] = VEH_LerpAngle(passengerAngles[1], currentAngles[1], vehicleInfo->gunnerTurnRate);
    desiredAngles[2] = 0.0f;
    unclampedAngles[0] = desiredAngles[0];
    unclampedAngles[1] = desiredAngles[1];
    unclampedAngles[2] = 0.0f;

    desiredAngles[0] = desiredAngles[0] < -vehicleInfo->gunnerPitchLimitNeg ? -vehicleInfo->gunnerPitchLimitNeg :
        desiredAngles[0] > vehicleInfo->gunnerPitchLimitPos ? vehicleInfo->gunnerPitchLimitPos : desiredAngles[0];
    desiredAngles[1] = desiredAngles[1] < -vehicleInfo->gunnerYawLimitNeg ? -vehicleInfo->gunnerYawLimitNeg :
        desiredAngles[1] > vehicleInfo->gunnerYawLimitPos ? vehicleInfo->gunnerYawLimitPos : desiredAngles[1];

    desiredAngles[2] = 0.0f;
    ent->s.vehicleTurret.gunnerPitch = desiredAngles[0];
    ent->s.loopedFxForward[1] = desiredAngles[1] - ent->s.vehicleTurret.primaryYaw;
    AnglesSubtract(unclampedAngles, desiredAngles, unclampedAngles);

    if ((!(angleDelta[0] < VEH_TURRET_STALL_DELTA) && unclampedAngles[0] == 0.0f) ||
        (!(angleDelta[1] < VEH_TURRET_STALL_DELTA) && unclampedAngles[1] == 0.0f)) {
        vehicleState->gunnerTurretState = VEH_TURRET_STATE_ACTIVE;
    } else if (vehicleState->gunnerTurretState == VEH_TURRET_STATE_ACTIVE) {
        vehicleState->gunnerTurretState = VEH_TURRET_STATE_WINDDOWN;
    } else if (vehicleState->gunnerTurretState == VEH_TURRET_STATE_WINDDOWN) {
        vehicleState->gunnerTurretState = VEH_TURRET_STATE_INACTIVE;
    }
}

/* ------------------------------------------------------------------ */
/*  0x86735  VEH_UpdateBody                                            */
/* ------------------------------------------------------------------ */

void VEH_UpdateBody(gentity_t *ent)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicle_physics_state_t *physics = &vehicleState->physicsState;
    vec3_t motionAngles = {0.0f, 0.0f, 0.0f};

    if (vehicleState->throttleScale > 0.0f) {
        /* Linux 0x86790..0x867c9: the throttle ratio is rounded to its own float
         * slot; CoduoLibm_Sin() takes brakeScale * pi / 180 with DOUBLE pi
         * (0x400921fb54442d18) and double 180, rounded to double at the
         * call, and the sin result is rounded to float before the
         * multiply. Windows 0x45bcc..0x45bee instead uses binary32 pi and
         * reciprocal-180 operands with FSIN; phase rounds only for its second use. */
        const float angle = vehicleState->brakeScale * VEH_MOTION_ANIM_PI;
        const float phase = (float)sin((double)(angle / 180.0f)) *
            (vehicleState->throttleScale / vehicleState->throttleScalePrevious);

        motionAngles[0] = phase * vehicleState->localAccel.components.forward;
        motionAngles[2] = phase * vehicleState->localAccel.components.vertical;

        vehicleState->throttleScale -= VEH_MOTION_ANIM_FRAME_SECONDS;
        if (vehicleState->throttleScale < 0.0f) {
            vehicleState->throttleScale = 0.0f;
        }
        vehicleState->brakeScale += VEH_MOTION_ANIM_PHASE_STEP;
    }

    motionAngles[0] += physics->externalVelocity[0];
    motionAngles[2] += physics->externalVelocity[2];

    ent->s.vehicleBodyPitchPacked = (int)floor((double)VEH_MOTION_ANIM_CLAMP(
        motionAngles[0] * VEH_MOTION_ANIM_CENTER / 30.0f + VEH_MOTION_ANIM_CENTER));
    ent->s.vehicleBodyRollPacked = (int)floor((double)VEH_MOTION_ANIM_CLAMP(
        motionAngles[2] * VEH_MOTION_ANIM_CENTER / 30.0f + VEH_MOTION_ANIM_CENTER));
}

/* ------------------------------------------------------------------ */
/*  0x86a29  VEH_UpdateSteering                            */
/* ------------------------------------------------------------------ */

void VEH_UpdateSteering(gentity_t *ent)
{
    const vehicle_state_t *vehicleState = (const vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo =
        &g_vehicleInfoTable[vehicleState->typeIndex];

    if (vehicleInfo->steerWheels == 0) {
        ent->s.clientInfoLeanFraction = 0.0f;
    } else {
        ent->s.clientInfoLeanFraction = -vehicleState->steerAngle;
    }
}

/* ------------------------------------------------------------------ */
/*  0x86aa1  VEH_UpdateShaderTime                           */
/* ------------------------------------------------------------------ */

void VEH_UpdateShaderTime(gentity_t *ent)
{
    const vehicle_state_t *vehicleState = (const vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo =
        &g_vehicleInfoTable[vehicleState->typeIndex];
    float scrollStep;

    if (vehicleInfo->textureScroll == 0) {
        ent->s.time = -1;
        return;
    }

    if (g_vehicleTexScrollScale.value > 0.0f) {
        if (vehicleState->angularVelocity[0] != 0.0f) {
            scrollStep = vehicleState->angularVelocity[0] / VEH_TEXTURE_SCROLL_SPEED_SCALE;
            scrollStep *= g_vehicleTexScrollScale.value;
        } else {
            scrollStep = vehicleState->acceleration[1] / VEH_TEXTURE_SCROLL_SPEED_SCALE;
            scrollStep *= g_vehicleTexScrollScale.value;
        }
    } else {
        if (vehicleState->angularVelocity[0] != 0.0f) {
            scrollStep = vehicleState->angularVelocity[0] / VEH_TEXTURE_SCROLL_SPEED_SCALE;
            scrollStep *= vehicleInfo->textureScrollScale;
        } else {
            scrollStep = vehicleState->acceleration[1] / VEH_TEXTURE_SCROLL_SPEED_SCALE;
            scrollStep *= vehicleInfo->textureScrollScale;
        }
    }
    /* Linux 0x86b3c..0x86c4b uses stepwise float stores before the final
     * *1000 product feeds FISTP directly. Windows RVA 0x45da0..0x45df5
     * retains the reciprocal-scaled speed, scale, frame-time and millisecond
     * products in x87 before the truncating integer conversion. */
    /* The native MSVC expression retains the live x87 product directly. */
    scrollStep *= VEH_PHYSICS_FRAME_SECONDS;
    ent->s.time += (int)(scrollStep * 1000.0f);
}

/* ------------------------------------------------------------------ */
/*  0x86c57  VEH_UpdateWeapon                                          */
/* ------------------------------------------------------------------ */

void VEH_UpdateWeapon(gentity_t *ent)
{

    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo =
        &g_vehicleInfoTable[vehicleState->typeIndex];
    gentity_t *passenger;
    gclient_t *passengerClient;
    vec3_t forward;
    vec3_t muzzle;
    vec3_t target;
    trace_t trace;
    DObjSkelMat flashMatrix, turretMatrix, cameraMatrix;

    vehicleState->turretTargetActive = qfalse;
    vehicleState->gunnerEntityNum = ENTITYNUM_NONE;
    vehicleState->motionControl[5] = 0.0f;
    vehicleState->motionControl[4] = 0.0f;
    vehicleState->motionControl[3] = 0.0f;

    if (ent->passEntityNum == ENTITYNUM_NONE ||
        vehicleInfo->turretWeapon == NULL ||
        vehicleInfo->turretWeapon[0] == '\0') {
        return;
    }

    ent->s.weapon =
        BG_GetWeaponIndexForName(vehicleInfo->turretWeapon) & 0xff;
    if (ent->s.weapon == 0 || ent->vehiclePrimaryDisabled != 0) {
        return;
    }

    passenger = &g_entities[ent->passEntityNum];
    passengerClient = passenger->client;
    ent->s.headIcon = passenger->s.headIcon;
    ent->s.headIconTeam = passenger->s.headIconTeam;

    if ((passenger->client->ps.entityStateFlags & EF_VEHICLE_POPOUT) != 0) {
        return;
    }

    if (vehicleState->primaryFireTime <= 0) {
        if ((passengerClient->command.buttons &
             VEH_CLIENT_FIRE_BUTTON) != 0) {
            Scr_Notify(ent, scr_const.turret_fire, 0);
        }
    } else {
        vehicleState->primaryFireTime -= VEH_FIRE_TIME_THINK_STEP_MS;
    }

    vehicleState->altFireTime -= VEH_FIRE_TIME_THINK_STEP_MS;
    if (vehicleState->altFireTime <= 0 &&
        (passengerClient->command.buttons &
         VEH_CLIENT_ALT_FIRE_BUTTON) != 0) {
        Scr_Notify(ent, scr_const.turret_alt_fire, 0);
    }

    vehicleState->turretTargetActive = qtrue;

    if (vehicleState->primaryFlashTagIndices[0] < 0) {
        Com_Error(ERR_DROP, VEH_PLAYER_VEHICLE_NO_TAG_ERROR,
                  vehiclePrimaryFlashTagNames[0]);
    }
    G_DObjGetWorldBoneIndexMatrix(
        ent, vehicleState->primaryFlashTagIndices[0], &flashMatrix);
    if (vehicleState->primaryTurretTagIndex < 0) {
        Com_Error(ERR_DROP, VEH_PLAYER_VEHICLE_NO_BARREL_ERROR);
    }
    G_DObjGetWorldBoneIndexMatrix(
        ent, vehicleState->primaryTurretTagIndex, &turretMatrix);

    AngleVectors(passengerClient->ps.viewAngles, forward, NULL, NULL);
    if (passengerClient->ps.adsFraction == 0.0f) {
        if (vehicleState->chasecamTagIndex < 0) {
            CalcMuzzlePoint(passenger, muzzle);
        } else {
            G_DObjGetWorldBoneIndexMatrix(
                ent, vehicleState->chasecamTagIndex, &cameraMatrix);
            muzzle[0] = cameraMatrix.origin[0];
            muzzle[1] = cameraMatrix.origin[1];
            muzzle[2] = cameraMatrix.origin[2];
        }
    } else if (vehicleState->aimDownBarrelTagIndex < 0) {
        CalcMuzzlePoint(passenger, muzzle);
    } else {
        G_DObjGetWorldBoneIndexMatrix(
            ent, vehicleState->aimDownBarrelTagIndex, &cameraMatrix);
        muzzle[0] = cameraMatrix.origin[0];
        muzzle[1] = cameraMatrix.origin[1];
        muzzle[2] = cameraMatrix.origin[2];
    }

    target[0] = muzzle[0] + forward[0] * VEH_ALT_TRACE_TARGET_DISTANCE;
    target[1] = muzzle[1] + forward[1] * VEH_ALT_TRACE_TARGET_DISTANCE;
    target[2] = muzzle[2] + forward[2] * VEH_ALT_TRACE_TARGET_DISTANCE;

    vehicleState->motionControl[0] = target[0];
    vehicleState->motionControl[1] = target[1];
    vehicleState->motionControl[2] = target[2];

    trap_Trace(&trace, turretMatrix.origin, NULL, NULL, flashMatrix.origin,
               ent->s.number,
               ent->clipmask & (int32_t)~VEH_ALT_TRACE_CONTENTS_CLEAR);
    if (trace.fraction == 1.0f) {
        trap_LocationalTrace(&trace, muzzle, target, ent->passEntityNum,
                             VEH_ALT_TRACE_LOCATIONAL_MASK,
                             bulletPriorityMap);
        if (trace.fraction < 1.0f) {
            vehicleState->motionControl[0] = trace.endpos[0];
            vehicleState->motionControl[1] = trace.endpos[1];
            vehicleState->motionControl[2] = trace.endpos[2];
        }
    } else {
        vehicleState->turretMuzzleBackActive = qtrue;
    }
}

/* ------------------------------------------------------------------ */
/*  0x871a6  VEH_UpdateGunnerWeapon                              */
/* ------------------------------------------------------------------ */

void VEH_UpdateGunnerWeapon(gentity_t *ent)
{

    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo =
        &g_vehicleInfoTable[vehicleState->typeIndex];

    vehicleState->turretTargetActive = qfalse;
    vehicleState->gunnerEntityNum = ENTITYNUM_NONE;
    vehicleState->motionControl[5] = 0.0f;
    vehicleState->motionControl[4] = 0.0f;
    vehicleState->motionControl[3] = 0.0f;

    if (vehicleState->gunnerHeat >= 1.0f &&
        vehicleState->gunnerOverheating == 0) {
        vehicleState->gunnerOverheating = 1;
        ent->s.turretOverheatState = 1;
        G_AddEvent(ent, EV_OVERHEATING, 0);
    } else if (vehicleState->gunnerOverheating != 0 &&
               vehicleState->gunnerHeat <= 0.5f) {
        vehicleState->gunnerOverheating = 0;
        ent->s.turretOverheatState = 0;
    }

    if (vehicleInfo->turretGunnerWeapon != NULL && vehicleInfo->turretGunnerWeapon[0] != '\0') {
        const weaponInfo_t *weaponInfo =
            (const weaponInfo_t *)BG_GetInfoForWeapon(
                BG_GetWeaponIndexForName(vehicleInfo->turretGunnerWeapon) &
                0xff);

        if (vehicleState->gunnerHeat > 0.0f) {
            vehicleState->gunnerHeat -= weaponInfo->turretHeatDecay;
        } else {
            vehicleState->gunnerHeat = 0.0f;
        }
    }

    if (vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_GUNNER] !=
        ENTITYNUM_NONE) {
        gentity_t *gunner = &g_entities[
            vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_GUNNER]];
        gclient_t *gunnerClient = gunner->client;

        if (vehicleState->gunnerOverheating != 0) {
            gunner->client->ps.playerStateFlags |=
                VEH_CLIENT_GUNNER_OVERHEAT_FLAG;
            Scr_Notify(ent, scr_const_overheating, 0);
        } else {
            gunner->client->ps.playerStateFlags &=
                ~VEH_CLIENT_GUNNER_OVERHEAT_FLAG;
        }

        if ((gunner->client->ps.entityStateFlags & EF_VEHICLE_POPOUT) == 0 &&
            gunner->health > 0 &&
            gunner->client->connectedState == CON_CONNECTED) {
            vehicleState->gunnerFireTime -= VEH_FIRE_TIME_THINK_STEP_MS;
            if (vehicleState->gunnerFireTime <= 0 &&
                (gunnerClient->command.buttons &
                 VEH_CLIENT_FIRE_BUTTON) != 0) {
                Scr_Notify(ent, scr_const.turret_gunner_fire, 0);
            }
        }
    }
}

static void VEH_UpdateSounds(gentity_t *ent)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    const qboolean notAlive = ent->health <= 0;
    gentity_t *soundBlend;

    ent->s.clientSound = 0;

    if (vehicleState->soundBlendEntityNums[0] != ENTITYNUM_NONE) {
        soundBlend = &g_entities[vehicleState->soundBlendEntityNums[0]];
        if (notAlive || vehicleState->suspensionEnabled == 0 ||
            vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] ==
                ENTITYNUM_NONE ||
            ent->vehiclePrimaryDisabled != 0) {
            G_SetSoundBlend(soundBlend, 0, 0, 0);
        } else {
            G_SetSoundBlend(soundBlend,
                            vehicleInfo->idleBlendSound0,
                            vehicleInfo->idleBlendSound1,
                            vehicleState->idleSoundBlendRepeatDelay);
        }
    }

    if (vehicleState->soundBlendEntityNums[1] != ENTITYNUM_NONE) {
        soundBlend = &g_entities[vehicleState->soundBlendEntityNums[1]];
        if (notAlive || vehicleState->suspensionEnabled == 0 ||
            (vehicleState->soundBlendEntityNums[0] != ENTITYNUM_NONE &&
             vehicleState->runSoundBlendRepeatDelay == 0.0f) ||
            (vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] ==
                 ENTITYNUM_NONE &&
             fabs(vehicleState->angularVelocity[0]) <
                 VEH_RUN_SOUND_MIN_ANGULAR_SPEED)) {
            G_SetSoundBlend(soundBlend, 0, 0, 0);
        } else {
            G_SetSoundBlend(soundBlend,
                            vehicleInfo->runBlendSound0,
                            vehicleInfo->runBlendSound1,
                            vehicleState->runSoundBlendRepeatDelay);
        }
    }

    if (!notAlive) {
        if (vehicleState->primaryTurretState ==
                   VEH_TURRET_STATE_ACTIVE &&
               vehicleInfo->primaryActiveSound != 0) {
            ent->s.clientSound = vehicleInfo->primaryActiveSound;
        } else if (vehicleState->primaryTurretState ==
                   VEH_TURRET_STATE_WINDDOWN &&
               vehicleInfo->primaryStopSound != 0) {
            G_PlaySoundAlias(ent, vehicleInfo->primaryStopSound);
        }
    } else if (ent->s.clientSound != 0) {
        ent->s.clientSound = 0;
    }

    if (vehicleState->soundBlendEntityNums[2] != ENTITYNUM_NONE &&
        vehicleInfo->turretAltWeapon != NULL &&
        vehicleInfo->turretAltWeapon[0] != '\0') {
        (void)BG_GetInfoForWeapon(
            BG_GetWeaponIndexForName(vehicleInfo->turretAltWeapon) & 0xff);
        soundBlend = &g_entities[vehicleState->soundBlendEntityNums[2]];
        G_SetSoundBlend(soundBlend, 0, 0, 0);
        if (!notAlive && vehicleState->altWeaponSoundTime > 0) {
            G_SetSoundBlend(soundBlend,
                            vehicleState->altWeaponFireSound,
                            vehicleState->altWeaponFireSound, 0.0f);
            vehicleState->altWeaponSoundTime -= VEH_SOUND_THINK_INTERVAL_MS;
            if (vehicleState->altWeaponSoundTime <= 0 &&
                vehicleState->altWeaponStopSound != 0) {
                G_PlaySoundAlias(ent, vehicleState->altWeaponStopSound);
            }
        }
    }

    if (vehicleState->soundBlendEntityNums[3] != ENTITYNUM_NONE &&
        vehicleInfo->turretGunnerWeapon != NULL &&
        vehicleInfo->turretGunnerWeapon[0] != '\0') {
        (void)BG_GetInfoForWeapon(
            BG_GetWeaponIndexForName(vehicleInfo->turretGunnerWeapon) & 0xff);
        soundBlend = &g_entities[vehicleState->soundBlendEntityNums[3]];
        G_SetSoundBlend(soundBlend, 0, 0, 0);
        if (!notAlive && vehicleState->gunnerWeaponSoundTime > 0) {
            G_SetSoundBlend(soundBlend,
                            vehicleState->gunnerWeaponFireSound,
                            vehicleState->gunnerWeaponFireSound, 0.0f);
            vehicleState->gunnerWeaponSoundTime -= VEH_SOUND_THINK_INTERVAL_MS;
            if (vehicleState->gunnerWeaponSoundTime <= 0 &&
                vehicleState->gunnerWeaponStopSound != 0) {
                G_PlaySoundAlias(ent,
                                 vehicleState->gunnerWeaponStopSound);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x87a13  VEH_PhysicsNotRequired                                   */
/* ------------------------------------------------------------------ */

qboolean VEH_PhysicsNotRequired(gentity_t *ent, qboolean checkNearbyClients)
{
    vehicle_state_t *clientPhysics;

    const vehicle_physics_state_t *physics = &ent->vehicle->physicsState;

    if (physics->acceleration[0] != 0.0f || physics->acceleration[1] != 0.0f || physics->acceleration[2] != 0.0f ||
        physics->velocity[0] != 0.0f || physics->velocity[1] != 0.0f || physics->velocity[2] != 0.0f ||
        physics->externalVelocity[0] != 0.0f || physics->externalVelocity[1] != 0.0f || physics->externalVelocity[2] != 0.0f ||
        physics->angularAcceleration[0] != 0.0f || physics->angularAcceleration[1] != 0.0f || physics->angularAcceleration[2] != 0.0f ||
        physics->angularVelocity[0] != 0.0f || physics->angularVelocity[1] != 0.0f || physics->angularVelocity[2] != 0.0f) {
        return qfalse;
    }

    if (!checkNearbyClients) {
        return qtrue;
    }

    clientPhysics = vehClientPhysicsRecords;
    {
        int clientNum = 0;
        for (; clientNum < VEH_PHYSICS_CLIENT_COUNT; clientNum++, clientPhysics++) {
            if (clientPhysics->entityNum != ENTITYNUM_NONE &&
                VectorDistanceSquared(clientPhysics->physicsState.origin, physics->origin) <
                    VEH_PHYSICS_NEARBY_RADIUS_SQ &&
                !VEH_PhysicsNotRequired(&g_entities[clientPhysics->entityNum], qfalse)) {
                return qfalse;
            }
        }
    }

    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x87cd3  VEH_UpdateClient                                          */
/* ------------------------------------------------------------------ */

void VEH_UpdateClient(gentity_t *ent)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    int8_t input[3] = { 0, 0, 0 };

    if (ent->health <= 0) {
        input[0] = 0;
        input[1] = 0;
        input[2] = 0;
    } else {
        if (ent->passEntityNum != ENTITYNUM_NONE) {
            gentity_t *driver = &g_entities[ent->passEntityNum];

            if (driver != NULL && driver->client != NULL &&
                driver->client->driverUnlinkRequested != 0 &&
                VEH_UnlinkPlayer(driver, qtrue)) {
                driver->client->driverUnlinkRequested = 0;
                return;
            }

            driver->client->ps.entityStateFlags |= EF_VEHICLE_ACTIVE;
            if (ent->vehiclePrimaryDisabled == 0 &&
                vehicleState->scriptedInputEndTime < level.time &&
                (driver->client->ps.entityStateFlags & EF_VEHICLE_POPOUT) == 0) {
                input[0] = (int8_t)driver->client->command.forwardmove;
                input[1] = (int8_t)driver->client->command.rightmove;
                input[2] = (int8_t)driver->client->command.upmove;

                if (input[0] != 0 && vehicleState->animLeftSource == 0) {
                    vehicleState->animLeftTime = level.time;
                }
                vehicleState->animLeftSource = input[0];
                vehicleState->animRightSource = 0;

                if (vehicleInfo->type == VEHICLE_TYPE_TANK &&
                    vehicleInfo->primaryYawLimitPos == 0.0f &&
                    vehicleInfo->primaryYawLimitNeg == 0.0f &&
                    driver->client->ps.adsFraction != 0.0f) {
                    input[2] = 127;
                }

                if (vehicleInfo->type == VEHICLE_TYPE_TANK || input[2] > 0) {
                    driver->client->ps.entityStateFlags &= ~EF_VEHICLE_ACTIVE;
                }

                if (vehicleInfo->type == VEHICLE_TYPE_TANK && input[0] < 0) {
                    input[1] = (int8_t)-input[1];
                }
            }
        } else if (vehicleState->scriptedDriverEndTime > level.time) {
            input[0] = (int8_t)vehicleState->animLeftTarget;
            input[1] = (int8_t)vehicleState->animRightTarget;
            input[2] = 0;
        } else {
            /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
            if (abs(g_vehicleTrafficStressTest.integer) > vehicleState->slotIndex) {
                const float time = (float)level.time;
                /* Linux 0x8803c..0x880d9 converts level.time without a float
                 * store and converts the scaled trigonometric results to WORD.
                 * Windows RVA 0x46a0c first stores time as float, calls the
                 * native double intrinsics, then truncates through _ftol2. */
                input[0] = (int8_t)(sin((double)(time * VEH_STRESS_FORWARD_TIME_SCALE)) * (double)VEH_STRESS_INPUT_SCALE);
                input[1] = (int8_t)(cos((double)(time * VEH_STRESS_RIGHT_TIME_SCALE)) * (double)VEH_STRESS_INPUT_SCALE);
                input[2] = 0;
            }
        }
    }

    if (input[0] != 0 || input[1] != 0 || input[2] != 0 ||
        !VEH_PhysicsNotRequired(ent, qtrue)) {
        vec3_t linearAccel;
        vec3_t angularAccel;
        matrix43_t axis;

        VEH_CalcAccel(ent, input, linearAccel, angularAccel);
        VEH_GroundTrace(ent);

        if (vehGroundTrace.walkable) {
            VectorMA(physics->acceleration, VEH_PHYSICS_FRAME_SECONDS, angularAccel, physics->acceleration);
        }

        {
            physics->viewClampTargetAngles[1] =
                AngleNormalize180(physics->previousAngles[1] + physics->acceleration[1] * VEH_PHYSICS_FRAME_SECONDS);
            physics->viewClampTargetAngles[0] = 0.0f;
            physics->viewClampTargetAngles[2] = 0.0f;

            if (vehicleInfo->type == VEHICLE_TYPE_TANK) {
                ent->s.vehicleTurret.primaryYaw -= physics->acceleration[1] * VEH_PHYSICS_FRAME_SECONDS;
            }

            AnglesToAxis(physics->viewClampTargetAngles, axis.axis);
            axis.origin[0] = axis.origin[1] = axis.origin[2] = 0.0f;

            if (vehGroundTrace.walkable) {
                vec3_t worldAccel;

                MatrixTransformVector(linearAccel,
                                      (const vec_t (*)[3])axis.axis,
                                      worldAccel);
                VectorMA(physics->velocity, VEH_PHYSICS_FRAME_SECONDS, worldAccel, physics->velocity);
                VEH_GroundFriction(ent);
            }

            if (physics->velocity[0] != 0.0f || physics->velocity[1] != 0.0f || physics->velocity[2] != 0.0f ||
                !vehGroundTrace.walkable) {
                VEH_GroundTrace(ent);
                if (vehGroundTrace.walkable) {
                    VEH_GroundMove(ent);
                } else {
                    VEH_AirMove(ent);
                }
            }

            MatrixTransposeTransformVector43(physics->velocity, &axis, physics->angularVelocity);

            if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL ||
                vehicleInfo->type == VEHICLE_TYPE_TANK) {
                VEH_GroundPlant(ent, qtrue);
            }
        }
    }

    ent->maxSpeed = fabs((double)physics->angularVelocity[0]);

    {
        /* Windows RVA 0x46d00..0x46d77 stores both quotients as double before
         * the repeated max/min tests, then stores the selected value as
         * double and float. The double-valued denominator preserves these
         * quotient stores with the period compiler. */
        const float clampedSpeedFraction = VEH_ACCEL_MIN(VEH_ACCEL_MAX(
            fabs((double)physics->angularVelocity[0]) / vehicleInfo->maxSpeed,
            fabs((double)physics->acceleration[1]) / (2.0 * vehicleInfo->steeringLimit)), 1.0);

        vehicleState->idleSoundBlendRepeatDelay =
            VEH_TrackValue(1.0f - clampedSpeedFraction,
                                    vehicleState->idleSoundBlendRepeatDelay,
                                    VEH_SPEED_BLEND_RATE);
        vehicleState->runSoundBlendRepeatDelay =
            VEH_TrackValue(clampedSpeedFraction,
                                    vehicleState->runSoundBlendRepeatDelay,
                                    VEH_SPEED_BLEND_RATE);
    }

    if (g_vehicleDebug.integer != 0) {
        VEH_DebugCircleVertical(physics->origin, vehicleInfo->collisionMaxs[0],
                                vehicleInfo->collisionMaxs[2], 1.0f, 1.0f,
                                0.0f);
    }
}

/* ------------------------------------------------------------------ */
/*  0x88561  VEH_UpdatePath                                            */
/* ------------------------------------------------------------------ */

void VEH_UpdatePath(gentity_t *ent)
{
    vehicle_state_t *vehicleState = ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    vehicle_path_position_t nextPosition;
    float previousSpeed;
    qboolean reachedWaitNode;

    nextPosition = vehicleState->pathPosition;
    reachedWaitNode = qfalse;
    previousSpeed = ent->maxSpeed;

    if (nextPosition.nodeIndex < 0) {
        return;
    }

    if (vehicleState->pathSpeedMode != VEH_PATH_SPEED_MODE_NONE) {
        float targetSpeed;

        if (vehicleState->pathSpeedMode ==
            VEH_PATH_SPEED_MODE_PATH) {
            targetSpeed = vehicleState->pathPosition.speed;
        } else {
            targetSpeed = vehicleState->pathTargetSpeed;
        }

        /* 0x88634..0x886e8: inline approach-step, NOT the VEH_LerpValue
         * (0x7c525) algorithm -- no epsilon and no fabs; the overshoot is
         * clamped back to the target after the step, and the rate*frame
         * product stays in the 80-bit chain of each step. */
        if (ent->maxSpeed < targetSpeed) {
            /* rate*frame + speed / speed - rate*frame: mul then add/sub kept
             * live in x87 until the destination float store. */
            ent->maxSpeed += vehicleState->pathAcceleration * VEH_PHYSICS_FRAME_SECONDS;
            if (ent->maxSpeed > targetSpeed) {
                ent->maxSpeed = targetSpeed;
            }
        } else {
            ent->maxSpeed -= vehicleState->pathAcceleration * VEH_PHYSICS_FRAME_SECONDS;
            if (ent->maxSpeed < targetSpeed) {
                ent->maxSpeed = targetSpeed;
            }
        }

        if (vehicleState->pathSpeedMode ==
                VEH_PATH_SPEED_MODE_PATH &&
            ent->maxSpeed == targetSpeed) {
            vehicleState->pathSpeedMode = VEH_PATH_SPEED_MODE_NONE;
        }
    } else {
        ent->maxSpeed = vehicleState->pathPosition.speed;
    }

    if (vehicleState->pathPosition.speed > 0.0f) {
        /* speed/pathPosition.speed divide then add-into, live x87 value, one store. */
        vehicleState->pathCursorFraction += ent->maxSpeed / vehicleState->pathPosition.speed;
    }

    G_VehUpdatePathPos(&nextPosition, vehicleState->pathNodeIndex);
    while (vehicleState->pathCursorFraction > 1.0f) {
        vehicleState->pathCursorFraction -= 1.0f;
        vehicleState->pathPosition = nextPosition;

        if (G_VehUpdatePathPos(&nextPosition, vehicleState->pathNodeIndex)) {
            reachedWaitNode = qtrue;
        }
    }

    if (vehicleState->pathPosition.reachedEnd != 0) {
        ent->maxSpeed = 0.0f;
    }

    physics->origin[0] = (nextPosition.origin[0] - vehicleState->pathPosition.origin[0]) * vehicleState->pathCursorFraction + vehicleState->pathPosition.origin[0];
    physics->origin[1] = (nextPosition.origin[1] - vehicleState->pathPosition.origin[1]) * vehicleState->pathCursorFraction + vehicleState->pathPosition.origin[1];
    physics->origin[2] = (nextPosition.origin[2] - vehicleState->pathPosition.origin[2]) * vehicleState->pathCursorFraction + vehicleState->pathPosition.origin[2];
    physics->viewClampTargetAngles[0] = LerpAngle(vehicleState->pathPosition.currentAngles[0], nextPosition.currentAngles[0], vehicleState->pathCursorFraction);
    physics->viewClampTargetAngles[1] = LerpAngle(vehicleState->pathPosition.currentAngles[1], nextPosition.currentAngles[1], vehicleState->pathCursorFraction);
    physics->viewClampTargetAngles[2] = LerpAngle(vehicleState->pathPosition.currentAngles[2], nextPosition.currentAngles[2], vehicleState->pathCursorFraction);

    physics->viewClampTargetAngles[0] =
        VEH_TrackAngle(physics->viewClampTargetAngles[0],
                                physics->previousAngles[0],
                                VEH_PATH_ANGLE_SMOOTH_PITCH);
    physics->viewClampTargetAngles[1] =
        VEH_TrackAngle(physics->viewClampTargetAngles[1],
                                physics->previousAngles[1],
                                VEH_PATH_ANGLE_SMOOTH_YAW);
    physics->viewClampTargetAngles[2] =
        VEH_TrackAngle(physics->viewClampTargetAngles[2],
                                physics->previousAngles[2],
                                VEH_PATH_ANGLE_SMOOTH_PITCH);

    if (g_vehicleDebug.integer != 0) {
        VEH_DebugBox(vehicleState->pathPosition.lookAheadOrigin, 8.0f, 0.0f, 1.0f, 1.0f);
    }

    /* Linux 0x889a8..0x88a0d: the deltas are stored to the velocity slots first,
     * then scaled in place; the multiplier is the exact float constant
     * 20.0f (0x41a00000), not the folded 1.0f/0.05f quotient. Windows keeps
     * each difference live through its scale before the final velocity store. */
    physics->velocity[0] = (physics->origin[0] - physics->previousOrigin[0]) * 20.0f;
    physics->velocity[1] = (physics->origin[1] - physics->previousOrigin[1]) * 20.0f;
    physics->velocity[2] = (physics->origin[2] - physics->previousOrigin[2]) * 20.0f;
    physics->angularVelocity[0] = physics->angularVelocity[1] = physics->angularVelocity[2] = 0.0f;

    physics->angularVelocity[0] = ent->maxSpeed;
    AnglesSubtract(physics->viewClampTargetAngles,
                   physics->previousAngles,
                   physics->acceleration);

    /* 0x88a5f..0x88a92: multiplier is the exact float constant 20.0f
     * (0x41a00000), not the folded 1.0f/0.05f quotient. */
    physics->acceleration[0] *= 20.0f;
    physics->acceleration[1] *= 20.0f;
    physics->acceleration[2] *= 20.0f;

    if (reachedWaitNode && vehicleState->pathNodeIndex > VEH_PATH_NODE_NONE) {
        Scr_Notify(ent, scr_const.reached_wait_node, 0);
    }
    if (vehicleState->pathPosition.reachedEnd != 0) {
        Scr_Notify(ent, scr_const.reached_end_node, 0);
    }

    {
        /* Single divide stored to a float. */
        float speedFraction = ent->maxSpeed / vehicleInfo->pathSpeedDenom;

        const float clampedSpeedFraction = speedFraction < 0.0f ? 0.0f : speedFraction > 1.0f ? 1.0f : speedFraction;
        vehicleState->runSoundBlendRepeatDelay = clampedSpeedFraction;
        vehicleState->idleSoundBlendRepeatDelay = 1.0f - clampedSpeedFraction;
    }

    if (vehicleState->waitNodeSpeedThreshold >= 0.0f) {
        if (previousSpeed <= vehicleState->waitNodeSpeedThreshold && ent->maxSpeed >= vehicleState->waitNodeSpeedThreshold) {
            Scr_Notify(ent, scr_const.reached_wait_node_threshold, 0);
        } else if (previousSpeed >= vehicleState->waitNodeSpeedThreshold && ent->maxSpeed <= vehicleState->waitNodeSpeedThreshold) {
            Scr_Notify(ent, scr_const.reached_wait_node_threshold, 0);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x88c78  VEH_FindNextPassengerSlot                                */
/* ------------------------------------------------------------------ */

int VEH_FindNextPassengerSlot(const vehicle_state_t *vehicleState,
                              int currentSlot, qboolean reverse)
{
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    const int step = reverse ? -1 : 1;
    int slot;

    for (slot = currentSlot + step; slot != currentSlot; slot += step) {
        if (slot == 0) {
            continue;
        }
        if (slot >= VEH_PASSENGER_SLOT_COUNT) {
            slot = -step;
            continue;
        }
        if (slot <= 0) {
            slot = VEH_PASSENGER_SLOT_WRAP;
            continue;
        }

        if (slot == VEH_PASSENGER_SLOT_GUNNER) {
            if (vehicleInfo->gunnerSeatEnabled == 0) {
                continue;
            }
        } else if (slot >= VEH_PASSENGER_EXTRA_SLOT_FIRST) {
            if (vehicleInfo->extraPassengerCount <= slot - VEH_PASSENGER_EXTRA_SLOT_FIRST) {
                continue;
            }
        }

        if (vehicleState->passengerEntityNums[slot] == ENTITYNUM_NONE) {
            return slot;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/*  0x88d5c  VEH_GetPassengerTagBoneIndex                             */
/* ------------------------------------------------------------------ */

int VEH_GetPassengerTagBoneIndex(const vehicle_state_t *vehicleState,
                                 uint32_t passengerSlot)
{
    switch (passengerSlot) {
    case VEH_PASSENGER_SLOT_DRIVER:
        return vehicleState->driverTagIndex;
    case VEH_PASSENGER_SLOT_GUNNER:
        return vehicleState->gunnerTagIndex;
    case VEH_PASSENGER_EXTRA_SLOT_FIRST:
    case VEH_PASSENGER_EXTRA_SLOT_FIRST + 1:
    case VEH_PASSENGER_EXTRA_SLOT_FIRST + 2:
    case VEH_PASSENGER_SLOT_LAST:
        return vehicleState
            ->passengerTagIndices[passengerSlot - VEH_PASSENGER_EXTRA_SLOT_FIRST];
    default:
        Com_Error(ERR_DROP, VEH_PATH_INVALID_POSITION_ERROR);
        return -1;
    }
}

/* ------------------------------------------------------------------ */
/*  0x88dee  VEH_FindValidDismountSpot                                */
/* ------------------------------------------------------------------ */

qboolean VEH_FindValidDismountSpot(gentity_t *vehicleEnt,
                                   const float *origin,
                                   const float *mins,
                                   const float *maxs,
                                   float *outOrigin,
                                   int passEntityNum)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)vehicleEnt->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    float forwardDistance, rightDistance;
    trace_t tr;
    int attempt;
    vec3_t traceGround;
    vec3_t savedOrigin;
    vec3_t forward;
    vec3_t right;

    if (vehicleInfo->maxSpeed > 0.0f) {
        vec3_t direction;
        float magnitude;
        float rightLimit;
        float forwardLimit;

        AngleVectors(vehicleState->viewClampTargetAngles, forward, right, NULL);

        magnitude = sqrt(vehicleState->velocity[0] * vehicleState->velocity[0] +
                 vehicleState->velocity[1] * vehicleState->velocity[1] +
                 vehicleState->velocity[2] * vehicleState->velocity[2]);
        if (magnitude > 0.0f) {
            direction[0] = -vehicleState->velocity[0];
            direction[1] = -vehicleState->velocity[1];
        } else {
            direction[0] = origin[0] - vehicleState->origin[0];
            direction[1] = origin[1] - vehicleState->origin[1];
        }
        direction[2] = 0.0f;

        magnitude = sqrt(direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2]);
        if (magnitude < VEH_DISMOUNT_MIN_DIR_LENGTH) {
            direction[0] = 1.0f;
            direction[1] = 0.0f;
        }

        /* right/forward . direction dots: 3-mul/2-add chains kept 80-bit until
         * the store -> shim. */
        rightDistance = right[0] * direction[0] + right[1] * direction[1] + right[2] * direction[2];
        forwardDistance = forward[0] * direction[0] + forward[1] * direction[1] + forward[2] * direction[2];
        rightLimit =
            vehicleInfo->collisionBoundsSource[3] + maxs[1] +
            VEH_DISMOUNT_SIDE_PAD;
        /* Win32 retains the selected longitudinal sum through the pad;
         * Linux 0x89009..0x8905a instead stores it before adding the pad. */
        /* 0x88fef..0x89034 is an ordered-greater branch, not fmaxf:
         * unordered inputs select the forward offset. */
        {
            const float longitudinalOffset =
                vehicleInfo->dismountBackOffset >
                        vehicleInfo->dismountForwardOffset
                    ? vehicleInfo->dismountBackOffset
                    : vehicleInfo->dismountForwardOffset;
            forwardLimit = longitudinalOffset + maxs[0] + VEH_DISMOUNT_FORWARD_PAD;

            if ((float)fabs((double)rightDistance) > (float)fabs((double)forwardDistance)) {
                /* The quotient remains live through both scaled components. */
                const float scale = rightLimit / fabs((double)rightDistance);

                rightDistance *= scale;
                forwardDistance *= scale;
                if (forwardDistance < 0.0f) {
                    if (-maxs[0] < forwardDistance) {
                        forwardDistance = -maxs[0];
                    }
                } else if (maxs[0] > forwardDistance) {
                    forwardDistance = maxs[0];
                }
            } else {
                const float scale = forwardLimit / fabs((double)forwardDistance);

                rightDistance *= scale;
                forwardDistance *= scale;
            }

            if (rightDistance < -rightLimit) {
                rightDistance = -rightLimit;
            } else if (rightDistance > rightLimit) {
                rightDistance = rightLimit;
            }
            if (forwardDistance < -forwardLimit) {
                forwardDistance = -forwardLimit;
            } else if (forwardDistance > forwardLimit) {
                forwardDistance = forwardLimit;
            }
            attempt = 0;
            memset(&tr, 0, sizeof(trace_t));

            for (; attempt < VEH_DISMOUNT_DYNAMIC_RETRIES; attempt++) {
                float xOffset;
                float yOffset;

                /* Win32 combines the two directional products before adding the
                 * raised origin. Linux 0x892bc..0x893b6 uses separate stores. */
                outOrigin[0] = 0.0f;
                outOrigin[1] = 0.0f;
                outOrigin[2] = VEH_DISMOUNT_BASE_Z_RAISE;
                outOrigin[0] = vehicleState->origin[0] + outOrigin[0];
                outOrigin[1] = vehicleState->origin[1] + outOrigin[1];
                outOrigin[2] = vehicleState->origin[2] + outOrigin[2];
                /* One float store per combined component. */
                outOrigin[0] += forward[0] * forwardDistance;
                outOrigin[1] += forward[1] * forwardDistance;
                outOrigin[2] += forward[2] * forwardDistance;
                outOrigin[0] += right[0] * rightDistance;
                outOrigin[1] += right[1] * rightDistance;
                outOrigin[2] += right[2] * rightDistance;

                savedOrigin[0] = outOrigin[0];
                savedOrigin[1] = outOrigin[1];
                savedOrigin[2] = outOrigin[2];

                for (xOffset = VEH_DISMOUNT_SEARCH_MIN;
                     xOffset < VEH_DISMOUNT_SEARCH_MAX;
                     xOffset += VEH_DISMOUNT_SEARCH_STEP) {
                    for (yOffset = VEH_DISMOUNT_SEARCH_MIN;
                         yOffset < VEH_DISMOUNT_SEARCH_MAX;
                         yOffset += VEH_DISMOUNT_SEARCH_STEP) {
                        {
                            int zAttempt = 0;
                            for (; zAttempt < 2; zAttempt++) {
                                trap_TraceCapsule(&tr, outOrigin, mins, maxs,
                                                  outOrigin, passEntityNum,
                                                  VEH_DISMOUNT_TRACE_MASK_CLEAR);
                                if (tr.fraction == 1.0f &&
                                    tr.startsolid == 0) {
                                    traceGround[0] = outOrigin[0];
                                    traceGround[1] = outOrigin[1];
                                    traceGround[2] = outOrigin[2] - VEH_DISMOUNT_GROUND_DROP;

                                    trap_TraceCapsule(
                                        &tr, outOrigin, mins, maxs, traceGround,
                                        ENTITYNUM_NONE,
                                        VEH_DISMOUNT_TRACE_MASK_GROUND);
                                    if (tr.startsolid == 0 &&
                                        tr.allsolid == 0 &&
                                        tr.fraction < 1.0f) {
                                        vec3_t traceFinish;
                                        vec3_t traceStart;
                                        vec3_t mins2;
                                        vec3_t maxs2;

                                        mins2[0] = level.clients[passEntityNum].ps.playerMins[0];
                                        mins2[1] = level.clients[passEntityNum].ps.playerMins[1];
                                        mins2[2] = level.clients[passEntityNum].ps.playerMins[2];
                                        maxs2[0] = level.clients[passEntityNum].ps.playerMaxs[0];
                                        maxs2[1] = level.clients[passEntityNum].ps.playerMaxs[1];
                                        maxs2[2] = level.clients[passEntityNum].ps.playerMaxs[2];
                                        maxs2[2] -= VEH_DISMOUNT_LOS_Z_RAISE;
                                        traceFinish[0] = outOrigin[0];
                                        traceFinish[1] = outOrigin[1];
                                        traceStart[0] = vehicleState->origin[0];
                                        traceStart[1] = vehicleState->origin[1];
                                        traceFinish[2] = outOrigin[2] + VEH_DISMOUNT_LOS_Z_RAISE;
                                        traceStart[2] =
                                            vehicleState->origin[2] +
                                            VEH_DISMOUNT_LOS_Z_RAISE;

                                        trap_Trace(&tr, traceStart, mins2, maxs2,
                                                   traceFinish, g_entities[passEntityNum].passEntityNum,
                                                   VEH_DISMOUNT_TRACE_MASK_GROUND);
                                        if (tr.startsolid == 0 &&
                                            (tr.fraction == 1.0f ||
                                             tr.entityNum ==
                                                 vehicleEnt->s.number)) {
                                            goto dismountSearchFinished;
                                        }
                                    }
                                }

                                outOrigin[2] += VEH_DISMOUNT_Z_RETRY_STEP;
                            }
                        }

                        outOrigin[0] = savedOrigin[0] + xOffset;
                        outOrigin[1] = savedOrigin[1] + yOffset;
                        outOrigin[2] = savedOrigin[2];
                    }
                }

                if (attempt % 2) {
                    rightDistance = -rightDistance;
                } else {
                    forwardDistance = -forwardDistance;
                }
            }

        dismountSearchFinished:
            if (attempt < VEH_DISMOUNT_DYNAMIC_RETRIES) return qtrue;
            return qfalse;
        }
    }

    if (vehicleState->detachTagIndex < 0) {
        Com_Printf("VEH_UnlinkPlayer: Warning - no [tag_detach] on vehicle\n");
        outOrigin[0] = vehicleEnt->currentOrigin[0];
        outOrigin[1] = vehicleEnt->currentOrigin[1];
        /* Win32 adds collision height to the origin before the pad; Linux
         * 0x8984b..0x8985d groups (collisionMaxs[2] + pad) + origin. */
        outOrigin[2] = vehicleEnt->currentOrigin[2];
        outOrigin[2] = outOrigin[2] + vehicleInfo->collisionMaxs[2] + VEH_DISMOUNT_FALLBACK_Z_PAD;
    } else {
        DObjSkelMat detachMatrix;

        G_DObjGetWorldBoneIndexMatrix(
            vehicleEnt, vehicleState->detachTagIndex, &detachMatrix);
        outOrigin[0] = detachMatrix.origin[0];
        outOrigin[1] = detachMatrix.origin[1];
        outOrigin[2] = detachMatrix.origin[2];
    }

    trap_TraceCapsule(&tr, outOrigin, mins, maxs, outOrigin, passEntityNum,
                      VEH_DISMOUNT_TRACE_MASK_DETACH);
    {
        attempt = 0;
        for (;
             tr.fraction < 1.0f || tr.startsolid != 0;) {
            if (++attempt >= VEH_DISMOUNT_FALLBACK_RETRIES) break;
            outOrigin[2] += VEH_DISMOUNT_FALLBACK_STEP;
            trap_TraceCapsule(&tr, outOrigin, mins, maxs, outOrigin,
                              passEntityNum, VEH_DISMOUNT_TRACE_MASK_DETACH);
        }
        if (attempt >= VEH_DISMOUNT_FALLBACK_RETRIES) return qfalse;
    }

    /* 0x898ed..0x8997e returns success when the attempt condition stopped
     * because fraction is not ordered-less-than one and startsolid is clear.
     * It does not require fraction to equal one. */
    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x8998d  VEH_LinkPlayer                                           */
/* ------------------------------------------------------------------ */

void VEH_LinkPlayer(gentity_t *vehicleEnt, gentity_t *player, int requestedSlot,
                    qboolean cycleSlotPass)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)vehicleEnt->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    gclient_t *client = player->client;
    gentity_t *vehicleOwner;
    int passengerSlot;
    int attachBoneIndex;
    DObjSkelMat attachMatrix;
    DObjSkelMat viewMatrix;
    vec3_t viewAngles;

    /*
     * Stock callers pass false from normal use and true while cycling seats.
     * The Linux body does not read this fourth argument.
     */
    (void)cycleSlotPass;

    if ((client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        Com_Error(ERR_DROP, VEH_LINK_ALREADY_USING_ERROR);
    }

    if (player->passEntityNum != ENTITYNUM_NONE) {
        Com_Error(ERR_DROP, VEH_LINK_ALREADY_OWNER_ERROR);
    }

    vehicleOwner = vehicleEnt->vehicleOwner;
    if (vehicleOwner != NULL && vehicleOwner->client != NULL &&
        vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] ==
            ENTITYNUM_NONE &&
        player != vehicleOwner) {
        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                               va(VEH_LINK_NOT_OWNER_COMMAND));
        return;
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if ((player->s.groundEntityNum == ENTITYNUM_NONE &&
         client->ps.velocity[2] < -80.0f) ||
        client->vehicleControlTime > level.time - VEH_LINK_RETRY_DELAY_MS) {
        return;
    }

    if (vehicleInfo->type == VEHICLE_TYPE_TANK &&
        client->vehicleExitState == 0) {
        client->vehicleControlTime = level.time;
    } else {
        client->vehicleControlTime = level.time + VEH_LINK_TANK_RETRY_DELAY_MS;
    }

    if (requestedSlot != 0 &&
        vehicleState->passengerEntityNums[requestedSlot] !=
            ENTITYNUM_NONE) {
        requestedSlot = 0;
    }

    passengerSlot = requestedSlot != 0 ?
        requestedSlot : VEH_FindNextPassengerSlot(vehicleState, 0, qfalse);
    if (passengerSlot == 0) {
        Com_Error(ERR_DROP, VEH_LINK_FULL_ERROR);
    }

    attachBoneIndex = VEH_GetPassengerTagBoneIndex(vehicleState,
                                                   (uint32_t)passengerSlot);
    if (attachBoneIndex < 0) {
        Com_Error(ERR_DROP, VEH_LINK_ATTACH_BONE_ERROR,
                  BG_GetVehiclePosTag(passengerSlot));
    }

    G_DObjGetWorldBoneIndexMatrix(vehicleEnt, attachBoneIndex, &attachMatrix);

    if (passengerSlot == VEH_PASSENGER_SLOT_DRIVER) {
        if (vehicleState->driverTagIndex < 0) {
            Com_Error(ERR_DROP, VEH_LINK_DRIVER_BONE_ERROR);
        }
        G_DObjGetWorldBoneIndexMatrix(vehicleEnt, vehicleState->driverTagIndex,
                                      &viewMatrix);
    } else if (passengerSlot == VEH_PASSENGER_SLOT_GUNNER) {
        if (vehicleState->gunnerTurretTagIndex < 0) {
            Com_Error(ERR_DROP, VEH_LINK_GUNNER_BONE_ERROR);
        }
        G_DObjGetWorldBoneIndexMatrix(
            vehicleEnt, vehicleState->gunnerTurretTagIndex,
            &viewMatrix);
    } else {
        if (vehicleState->bodyTagIndex < 0) {
            Com_Error(ERR_DROP, VEH_LINK_BODY_BONE_ERROR);
        }
        G_DObjGetWorldBoneIndexMatrix(vehicleEnt, vehicleState->bodyTagIndex,
                                      &viewMatrix);
    }

    Axis4ToAngles(&viewMatrix, viewAngles);
    viewAngles[2] = 0.0f;
    SetClientOrigin(player, attachMatrix.origin);
    SetClientViewAngle(player, viewAngles);

    if (!G_EntLinkToWithOffset(
            player, vehicleEnt, BG_GetVehiclePosTag(passengerSlot),
            BG_GetVehiclePosOffset((vehicle_type_t)vehicleInfo->type, requestedSlot),
            vec3_origin)) {
        Com_Error(ERR_DROP, VEH_LINK_CANNOT_LINK_ERROR,
                  BG_GetVehiclePosTag(passengerSlot));
    }

    if (vehicleState->gunnerEntityNum == player->s.number) {
        vehicleState->turretTargetActive = qfalse;
        vehicleState->gunnerEntityNum = ENTITYNUM_NONE;
    }

    vehicleState->passengerEntityNums[passengerSlot] = player->s.number;
    vehicleEnt->s.turretOverheatState = (int32_t)((uint32_t)vehicleEnt->s.turretOverheatState | (1u << passengerSlot));

    if (passengerSlot == VEH_PASSENGER_SLOT_DRIVER) {
        vehicleEnt->activeState = VEH_COLLISION_MODE_ALT_TRACE;
        vehicleEnt->s.eFlags |= VEH_VEHICLE_S_FLAG_DRIVER;
        vehicleEnt->passEntityNum = player->s.number;
        vehicleEnt->s.vehicleEntityNum = player->s.number;
    }

    player->passEntityNum = vehicleEnt->s.number;
    client->ps.entityStateFlags |=
        EF_IN_VEHICLE | EF_VEHICLE_ACTIVE;
    client->ps.entityStateFlags &= ~EF_VEHICLE_POPOUT;
    client->ps.viewLockedEntityNum = vehicleEnt->s.number;
    client->ps.playerStateFlags &= ~PMF_ADS;
    trap_SendServerCommand(client->ps.psClientNum, 1, VEH_CLIENT_COMMAND_RUN);
    trap_SendServerCommand(client->ps.psClientNum, 1, VEH_CLIENT_COMMAND_STANCE);
    client->ps.vehiclePosition = passengerSlot;
    client->ps.vehicleType = (vehicle_type_t)vehicleInfo->type;

    Scr_AddEntity(player);
    Scr_AddInt(client->ps.vehiclePosition);
    Scr_Notify(vehicleEnt, scr_const_activated, 2);
    Scr_AddEntity(vehicleEnt);
    Scr_AddInt(client->ps.vehiclePosition);
    Scr_Notify(player, scr_const_vehicle_activated, 2);

    vehicleEnt->s.entityAngles[2] = vehicleInfo->gunnerPitchLimitPos;
    vehicleEnt->s.entityAngles[1] = vehicleInfo->gunnerPitchLimitNeg;
}

/* ------------------------------------------------------------------ */
/*  0x89fb2  VEH_UnlinkPlayer                                         */
/* ------------------------------------------------------------------ */

qboolean VEH_UnlinkPlayer(gentity_t *player, int keepVehicle)
{
    gclient_t *client = player->client;
    gentity_t *vehicleEnt;
    vehicle_state_t *vehicleState;
    const vehicleInfo_t *vehicleInfo;
    vec3_t dismountOrigin;

    if ((client->ps.entityStateFlags & EF_IN_VEHICLE) == 0) {
        Com_Error(ERR_DROP, VEH_UNLINK_NOT_USING_ERROR);
    }

    if (player->passEntityNum == ENTITYNUM_NONE) {
        client->ps.entityStateFlags &= ~EF_VEHICLE_STATE_MASK;
        Com_Printf(VEH_UNLINK_NO_OWNER_WARNING);
        return qtrue;
    }

    vehicleEnt = &g_entities[player->passEntityNum];
    vehicleState = (vehicle_state_t *)vehicleEnt->vehicle;
    vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (vehicleEnt->health > 0 && keepVehicle != 0 &&
        player->client->vehicleControlTime > level.time - VEH_EXIT_DELAY_MS &&
        player->client->vehicleExitState <= 1 &&
        vehicleInfo->type == VEHICLE_TYPE_TANK) {
        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                               va(VEH_UNLINK_EXIT_DELAY_COMMAND));
        return qfalse;
    }

    if (keepVehicle != 0 &&
        !VEH_FindValidDismountSpot(vehicleEnt, client->ps.psOrigin, player->mins,
                                   player->maxs, dismountOrigin,
                                   player->s.number)) {
        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                               va(VEH_UNLINK_BLOCKED_COMMAND));
        return qfalse;
    }

    G_EntUnlink(player);
    vehicleState->passengerEntityNums[player->client->ps.vehiclePosition] = ENTITYNUM_NONE;
    vehicleEnt->s.turretOverheatState = (int32_t)((uint32_t)vehicleEnt->s.turretOverheatState & ~(1u << player->client->ps.vehiclePosition));

    if (player->client->ps.vehiclePosition == VEH_PASSENGER_SLOT_DRIVER) {
        vehicleEnt->s.eFlags &= ~VEH_VEHICLE_S_FLAG_DRIVER;
        vehicleEnt->passEntityNum = ENTITYNUM_NONE;
        vehicleEnt->s.vehicleEntityNum = ENTITYNUM_NONE;
        vehicleEnt->s.headIcon = 0;

        if (vehicleEnt->vehiclePrimaryDisabled == 0 &&
            vehicleInfo->type == VEHICLE_TYPE_TANK) {
            vehicleState->scriptedDriverEndTime =
                level.time + VEH_EXIT_ROLL_DELAY_MS;
            if (vehicleState->animLeftSource != 0 &&
                vehicleState->animLeftTime < level.time - VEH_EXIT_ANIM_GRACE_MS) {
                vehicleState->animLeftTarget = vehicleState->animLeftSource;
            } else {
                vehicleState->animLeftTarget = 0;
            }

            if (vehicleState->animRightSource != 0 &&
                vehicleState->animRightTime < level.time - VEH_EXIT_ANIM_GRACE_MS) {
                vehicleState->animRightTarget = vehicleState->animRightSource;
            } else {
                vehicleState->animRightTarget = 0;
            }
        }
    } else if (player->client->ps.vehiclePosition == VEH_PASSENGER_SLOT_GUNNER) {
        if (vehicleEnt->vehicle->soundBlendEntityNums[2] != ENTITYNUM_NONE &&
            vehicleState->altWeaponSoundTime > 0) {
            vehicleState->altWeaponSoundTime = 10;
        }
        player->client->ps.playerStateFlags &= ~VEH_CLIENT_STANCE_FLAG_GUNNER;
    }

    if (vehicleEnt->s.vehicleEntityNum == player->s.number) {
        vehicleEnt->s.vehicleEntityNum = ENTITYNUM_NONE;
    }

    player->passEntityNum = ENTITYNUM_NONE;
    client->ps.entityStateFlags &= ~EF_VEHICLE_STATE_MASK;
    client->ps.viewLockedEntityNum = ENTITYNUM_NONE;
    client->ps.vehiclePosition = 0;
    client->ps.playerStateFlags &= ~PMF_ADS;
    client->ps.adsFraction = 0.0f;
    trap_SendServerCommand(client->ps.psClientNum, 1, VEH_CLIENT_COMMAND_RUN);
    trap_SendServerCommand(client->ps.psClientNum, 1, VEH_CLIENT_COMMAND_STANCE);

    player->vehicleReenterTime = level.time + VEH_PLAYER_REENTER_DELAY_MS;
    player->lastVehicleEntityNum = vehicleEnt->s.number;

    if (keepVehicle != 0) {
        SetClientOrigin(player, dismountOrigin);
        if (vehicleState->scriptedDriverEndTime > level.time) {
            player->client->ps.velocity[2] = VEH_EXIT_VERTICAL_BOOST;
            player->client->ps.velocity[0] = 0.0f;
            player->client->ps.velocity[1] = 0.0f;
        }
    }

    Scr_AddEntity(player);
    Scr_Notify(vehicleEnt, scr_const_deactivated, 1);
    Scr_AddEntity(vehicleEnt);
    Scr_Notify(player, scr_const_vehicle_deactivated, 1);
    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x8a51f  G_ParseScrVehicleInfo                                    */
/* ------------------------------------------------------------------ */

void G_ParseScrVehicleInfo(void)
{
    char fileList[VEH_VEHICLE_FILE_LIST_SIZE];
    char vehicleText[VEH_VEHICLE_FILE_BUFFER_SIZE];
    char path[MAX_QPATH];
    const char *vehicleFiles[VEH_MAX_SCR_VEHICLES];
    const char *cursor;
    int handle;
    const char *magic = VEH_VEHICLE_FILE_MAGIC;
    int magicLength = strlen(magic);
    int fileCount;

    g_vehicleInfoCount = 0;
    fileCount = trap_FS_GetFileList(VEH_VEHICLE_FILE_FOLDER,
                                    VEH_VEHICLE_FILE_EXTENSION, fileList,
                                    VEH_VEHICLE_FILE_LIST_SIZE);
    if (fileCount > VEH_MAX_SCR_VEHICLES) {
        Com_Error(ERR_DROP, VEH_VEHICLE_MAX_FILES_ERROR, VEH_MAX_SCR_VEHICLES,
                  fileCount);
    }

    cursor = fileList;
    {
        int fileIndex = 0;
        for (; fileIndex < fileCount; fileIndex++) {
            int fileNameLength = strlen(cursor);
            vehicleFiles[fileIndex] = cursor;
            cursor += fileNameLength + 1;
        }
    }

    {
        int fileIndex = 0;
        for (; fileIndex < fileCount; fileIndex++) {
            int fileLength;

            sprintf(path, VEH_VEHICLE_PATH_FORMAT, VEH_VEHICLE_FILE_FOLDER, vehicleFiles[fileIndex]);
            fileLength = trap_FS_FOpenFile(path, &handle, FS_READ);
            if (fileLength <= 0) {
                Com_Error(ERR_DROP, VEH_VEHICLE_LOAD_ERROR, path);
                continue;
            }

            trap_FS_Read(vehicleText, magicLength, handle);
            vehicleText[magicLength] = '\0';
            if (strncmp(vehicleText, magic, magicLength) != 0) {
                Com_Error(ERR_DROP, VEH_VEHICLE_MAGIC_ERROR, path);
                continue;
            }

            fileLength -= magicLength;
            if (fileLength >= VEH_VEHICLE_FILE_BUFFER_SIZE) {
                Com_Error(ERR_DROP, VEH_VEHICLE_SIZE_ERROR, path);
                continue;
            }

            trap_FS_Read(vehicleText, fileLength, handle);
            vehicleText[fileLength] = '\0';
            trap_FS_FCloseFile(handle);

            if (Info_Validate(vehicleText) == 0) {
                Com_Error(ERR_DROP, VEH_VEHICLE_VALID_ERROR, path);
                continue;
            }

            {
                strcpy(g_vehicleInfoTable[g_vehicleInfoCount].name, vehicleFiles[fileIndex]);
                if (ParseConfigStringToStruct(
                        &g_vehicleInfoTable[g_vehicleInfoCount], vehicleParseFields,
                        s_numVehicleFields, vehicleText,
                        VEH_VEHICLE_PARSE_CUSTOM_MAX, VEH_ParseSpecificField,
                        VEH_Strcpy) != 0) {
                    g_vehicleInfoCount++;
                }
            }
        }
    }

    {
        int vehicleIndex = 0;
        for (; vehicleIndex < g_vehicleInfoCount;
             vehicleIndex++) {
            vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleIndex];

            vehicleInfo->acceleration *= VEH_INFO_SPEED_SCALE;
            vehicleInfo->pathSpeed *= VEH_INFO_SPEED_SCALE;
            vehicleInfo->maxSpeed *= VEH_INFO_SPEED_SCALE;
            vehicleInfo->pathSpeedDenom *= VEH_INFO_SPEED_SCALE;

            vehicleInfo->collisionMins[0] = vehicleInfo->collisionBoundsSource[0] * VEH_INFO_HALF_SCALE;
            vehicleInfo->collisionMins[1] = vehicleInfo->collisionBoundsSource[1] * VEH_INFO_HALF_SCALE;
            vehicleInfo->collisionMins[2] = vehicleInfo->collisionBoundsSource[2] * VEH_INFO_HALF_SCALE;
            vehicleInfo->collisionMaxs[0] = vehicleInfo->collisionBoundsSource[3] * VEH_INFO_HALF_SCALE;
            vehicleInfo->collisionMaxs[1] = vehicleInfo->collisionBoundsSource[4] * VEH_INFO_HALF_SCALE;
            vehicleInfo->collisionMaxs[2] = vehicleInfo->collisionBoundsSource[5] * VEH_INFO_HALF_SCALE;

            {
                int soundIndex = 0;
                for (; soundIndex < VEH_INFO_SOUND_ALIAS_COUNT;
                     soundIndex++) {
                    const char *soundName = vehicleInfo->soundNames[soundIndex];

                    if (soundName[0] != '\0') {
                        ((uint8_t *)(void *)&vehicleInfo->idleBlendSound0)[soundIndex] =
                            G_SoundAliasIndex(soundName);
                    } else {
                        ((uint8_t *)(void *)&vehicleInfo->idleBlendSound0)[soundIndex] = 0;
                    }
                }
            }

            vehicleInfo->hitPersonSound =
                G_SoundAliasIndex(VEH_VEHICLE_HIT_PERSON_SOUND);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8aabc  G_InitScrVehicles                                        */
/* ------------------------------------------------------------------ */

void G_InitScrVehicles(void)
{
    {
        int16_t index = 0;
        for (; index < VEH_MAX_SCR_VEHICLES; index++) {
            vehicle_state_t *vehicleState = &vehClientPhysicsRecords[index];

            G_VehInitPathPos(&vehicleState->pathPosition);
            vehicleState->entityNum = ENTITYNUM_NONE;
        }
    }

    level.vehicleStateBase = vehClientPhysicsRecords;
}

/* ------------------------------------------------------------------ */
/*  0x8ab36  G_SetupScrVehicles                                       */
/* ------------------------------------------------------------------ */

void G_SetupScrVehicles(void)
{
    {
        int16_t index = 0;
        for (; index < VEH_MAX_SCR_VEHICLES; index++) {
            vehicle_state_t *vehicleState = &vehClientPhysicsRecords[index];

            if (vehicleState->entityNum != ENTITYNUM_NONE) {
                VEH_SetupCollmap(VEH_GetEntity(vehicleState->entityNum));
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8abaf  G_FreeScrVehicles                                        */
/* ------------------------------------------------------------------ */

void G_FreeScrVehicles(void)
{
    {
        int16_t index = 0;
        for (; index < VEH_MAX_SCR_VEHICLES; index++) {
            G_VehFreePathPos(&vehClientPhysicsRecords[index].pathPosition);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8abfd  G_SpawnVehicle                                           */
/* ------------------------------------------------------------------ */

void G_SpawnVehicle(gentity_t *ent, const char *vehicleName, int skipCollmap)
{
    vehicle_state_t *vehicleState;
    int16_t vehicleSlot;
    int16_t vehicleInfoIndex;

    for (vehicleSlot = 0; vehicleSlot < VEH_MAX_SCR_VEHICLES; vehicleSlot++) {
        vehicleState = &vehClientPhysicsRecords[vehicleSlot];
        if (vehicleState->entityNum == ENTITYNUM_NONE) {
            break;
        }
    }

    if (vehicleSlot == VEH_MAX_SCR_VEHICLES) {
        Com_Error(ERR_DROP, VEH_VEHICLE_MAX_COUNT_ERROR, VEH_MAX_SCR_VEHICLES);
    }

    memset(vehicleState, 0, sizeof(*vehicleState));
    vehicleState->gunnerEntityNum = ENTITYNUM_NONE;
    vehicleState->soundBlendEntityNums[0] = ENTITYNUM_NONE;
    vehicleState->soundBlendEntityNums[1] = ENTITYNUM_NONE;
    vehicleState->soundBlendEntityNums[2] = ENTITYNUM_NONE;
    vehicleState->soundBlendEntityNums[3] = ENTITYNUM_NONE;

    vehicleInfoIndex = VEH_FindVehicleInfoIndex(vehicleName);
    if (vehicleInfoIndex < 0) {
        Com_Error(ERR_DROP, VEH_VEHICLE_INFO_LOOKUP_ERROR,
                  SL_ConvertToString(ent->targetname));
    }

    vehicleState->slotIndex = vehicleSlot;
    ent->s.vehicleSlot = vehicleSlot;
    VEH_InitEntity(ent, vehicleState, (int16_t)vehicleInfoIndex);
    VEH_InitVehicle(ent, vehicleState, (int16_t)vehicleInfoIndex);

    if (skipCollmap == 0) {
        VEH_SetupCollmap(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x8ad7d  G_FreeVehicle                                            */
/* ------------------------------------------------------------------ */

void G_FreeVehicle(gentity_t *ent)
{
    ent->health = 0;
    VEH_UpdateSounds(ent);

    if (ent->vehicle->soundBlendEntityNums[0] != ENTITYNUM_NONE) {
        G_FreeEntity(&g_entities[ent->vehicle->soundBlendEntityNums[0]]);
    }
    if (ent->vehicle->soundBlendEntityNums[1] != ENTITYNUM_NONE) {
        G_FreeEntity(&g_entities[ent->vehicle->soundBlendEntityNums[1]]);
    }
    if (ent->vehicle->soundBlendEntityNums[2] != ENTITYNUM_NONE) {
        G_FreeEntity(&g_entities[ent->vehicle->soundBlendEntityNums[2]]);
    }
    if (ent->vehicle->soundBlendEntityNums[3] != ENTITYNUM_NONE) {
        G_FreeEntity(&g_entities[ent->vehicle->soundBlendEntityNums[3]]);
    }

    ent->think = NULL;
    ent->pain = NULL;
    ent->die = NULL;
    ent->touch = NULL;
    ent->use = NULL;
    ent->controller = NULL;
    ent->nextthink = 0;
    ent->takeDamage = 0;
    ent->maxSpeed = 0;
    ent->activeState = 0;
    ent->s.eFlags = 0;
    ent->s.pos.trType = TR_STATIONARY;
    ent->s.apos.trType = TR_STATIONARY;

    Scr_SetString(&ent->vehicle->pathPosition.targetNode.targetname, 0);
    Scr_SetString(&ent->vehicle->pathPosition.cachedNode.targetname, 0);
    Scr_SetString(&ent->vehicle->pathPosition.targetNode.target, 0);
    Scr_SetString(&ent->vehicle->pathPosition.cachedNode.target, 0);

    ent->vehicle->entityNum = ENTITYNUM_NONE;
    ent->vehicle = NULL;
}

/* ------------------------------------------------------------------ */
/*  0x8afdf  G_FreeVehicleRefs                                        */
/* ------------------------------------------------------------------ */

void G_FreeVehicleRefs(gentity_t *ent)
{
    {
        int index = 0;
        for (; index < VEH_MAX_SCR_VEHICLES; index++) {
            vehicle_state_t *vehicleState = &vehClientPhysicsRecords[index];

            if (vehicleState->entityNum == ENTITYNUM_NONE) {
                continue;
            }

            if (vehicleState->soundBlendEntityNums[0] == ent->s.number) {
                vehicleState->soundBlendEntityNums[0] = ENTITYNUM_NONE;
            }
            if (vehicleState->soundBlendEntityNums[1] == ent->s.number) {
                vehicleState->soundBlendEntityNums[1] = ENTITYNUM_NONE;
            }
            if (vehicleState->soundBlendEntityNums[2] == ent->s.number) {
                vehicleState->soundBlendEntityNums[2] = ENTITYNUM_NONE;
            }
            if (vehicleState->soundBlendEntityNums[3] == ent->s.number) {
                vehicleState->soundBlendEntityNums[3] = ENTITYNUM_NONE;
            }

            if (vehicleState->gunnerEntityNum == ent->s.number) {
                vehicleState->gunnerEntityNum = ENTITYNUM_NONE;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8b0ce  G_VehicleClientThink                                     */
/* ------------------------------------------------------------------ */

void G_VehicleClientThink(void)
{
    vehClientThinkRecursing = 1;
    {
        int index = 0;
        for (; index < VEH_MAX_SCR_VEHICLES; index++) {
            if (vehClientPhysicsRecords[index].entityNum != ENTITYNUM_NONE) {
                gentity_t *ent =
                    &g_entities[vehClientPhysicsRecords[index].entityNum];

                if (ent->activeState ==
                    VEH_COLLISION_MODE_ALT_TRACE) {
                    G_RunThink(ent);
                }
            }
        }
    }
    vehClientThinkRecursing = 0;
}

/* ------------------------------------------------------------------ */
/*  0x8b16c  G_UpdateVehicleTags                                      */
/* ------------------------------------------------------------------ */

void G_UpdateVehicleTags(gentity_t *ent)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    vehicleState->driverTagIndex =
        trap_DObjGetBoneIndex(ent, BG_GetVehiclePosTag(1));
    vehicleState->detachTagIndex = trap_DObjGetBoneIndex(ent, "tag_detach");
    vehicleState->popoutTagIndex = trap_DObjGetBoneIndex(ent, "tag_popout");
    vehicleState->bodyTagIndex = trap_DObjGetBoneIndex(ent, "tag_body");
    vehicleState->primaryBaseTagIndex = trap_DObjGetBoneIndex(ent, "tag_turret");
    vehicleState->primaryTurretTagIndex = trap_DObjGetBoneIndex(ent, "tag_barrel");
    vehicleState->primaryAltTurretTagIndex =
        trap_DObjGetBoneIndex(ent, "tag_coaxel");
    vehicleState->gunnerTagIndex =
        trap_DObjGetBoneIndex(ent, BG_GetVehiclePosTag(2));
    vehicleState->gunnerTurretTagIndex =
        trap_DObjGetBoneIndex(ent, "tag_secondary_gun");
    vehicleState->secondaryBaseTagIndex =
        trap_DObjGetBoneIndex(ent, "tag_secondary_base");
    vehicleState->chasecamTagIndex = trap_DObjGetBoneIndex(ent, "tag_chasecam");
    vehicleState->aimDownBarrelTagIndex =
        trap_DObjGetBoneIndex(ent, "tag_aimdownbarrel");

    {
        int index = 0;
        for (; index < VEH_TAG_FLASH_COUNT; index++) {
            vehicleState->primaryFlashTagIndices[index] =
                trap_DObjGetBoneIndex(ent, vehiclePrimaryFlashTagNames[index]);
        }
    }

    {
        int index = 0;
        for (; index < VEH_TAG_FLASH_COUNT; index++) {
            vehicleState->altFireTagIndices[index] =
                trap_DObjGetBoneIndex(ent, vehicleAltFireTagNames[index]);
        }
    }

    {
        int index = 0;
        for (; index < VEH_TAG_FLASH_COUNT; index++) {
            vehicleState->secondaryFlashTagIndices[index] =
                trap_DObjGetBoneIndex(ent, vehicleSecondaryFlashTagNames[index]);
        }
    }

    {
        int index = 0;
        for (; index < VEH_WHEEL_TAG_COUNT; index++) {
            vehicleState->wheelTagIndices[index] =
                trap_DObjGetBoneIndex(ent, vehicleWheelTagNames[index]);
        }
    }

    {
        int index = 0;
        for (; index < VEH_PASSENGER_TAG_COUNT; index++) {
            if (index == 0) {
                vehicleState->passengerTagIndices[index] = trap_DObjGetBoneIndex(ent, "tag_passenger");
            } else {
                vehicleState->passengerTagIndices[index] = trap_DObjGetBoneIndex(ent, va("tag_passenger%i", index + 1));
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8b46a  G_GetVehicleInfoIndex                                    */
/* ------------------------------------------------------------------ */

int16_t G_GetVehicleInfoIndex(const char *name)
{
    return VEH_FindVehicleInfoIndex(name);
}

/* ------------------------------------------------------------------ */
/*  0x8b485  G_GetVehicleInfoName                                     */
/* ------------------------------------------------------------------ */

const char *G_GetVehicleInfoName(int16_t vehicleInfoIndex)
{
    return g_vehicleInfoTable[vehicleInfoIndex].name;
}

/* ------------------------------------------------------------------ */
/*  0x8b4b9  GScr_GetNumVehicles                                      */
/* ------------------------------------------------------------------ */

void GScr_GetNumVehicles(void)
{
    int count = 0;

    {
        int index = 0;
        for (; index < VEH_MAX_SCR_VEHICLES; index++) {
            if (vehClientPhysicsRecords[index].entityNum != ENTITYNUM_NONE) {
                count++;
            }
        }
    }

    Scr_AddInt(count);
}

/* ------------------------------------------------------------------ */
/*  0x8b51c  GScr_PrecacheVehicle                                     */
/* ------------------------------------------------------------------ */

void GScr_PrecacheVehicle(void)
{
    level_locals_t *lvl = &level;
    const char *vehicleName = Scr_GetString(0);
    int16_t vehicleInfoIndex;
    int weaponIndex;
    const vehicleInfo_t *vehicleInfo;

    if (lvl->spawning == 0) {
        Scr_Error("precacheVehicle must be called before any wait statements in the level script\n");
    }

    vehicleInfoIndex = VEH_FindVehicleInfoIndex(vehicleName);
    if (vehicleInfoIndex < 0) {
        Scr_Error(va("Cannot find vehicle info for [%s]\n", vehicleName));
    }

    vehicleInfo = &g_vehicleInfoTable[vehicleInfoIndex];
    if (vehicleInfo->turretWeapon != NULL && vehicleInfo->turretWeapon[0] != '\0') {
        weaponIndex = BG_GetWeaponIndexForName(vehicleInfo->turretWeapon) & 0xff;
        if (weaponIndex != 0) {
            RegisterItem(weaponIndex, qtrue);
        }
    }
    if (vehicleInfo->turretAltWeapon != NULL && vehicleInfo->turretAltWeapon[0] != '\0') {
        weaponIndex = BG_GetWeaponIndexForName(vehicleInfo->turretAltWeapon) & 0xff;
        if (weaponIndex != 0) {
            RegisterItem(weaponIndex, qtrue);
        }
    }
    if (vehicleInfo->turretGunnerWeapon != NULL && vehicleInfo->turretGunnerWeapon[0] != '\0') {
        weaponIndex = BG_GetWeaponIndexForName(vehicleInfo->turretGunnerWeapon) & 0xff;
        if (weaponIndex != 0) {
            RegisterItem(weaponIndex, qtrue);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8b673  G_IsVehicleUsable                                        */
/* ------------------------------------------------------------------ */

qboolean G_IsVehicleUsable(gentity_t *vehicle, gentity_t *player)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)vehicle->vehicle;
    gclient_t *client = player->client;
    int passengerSlot;

    if (client == NULL) {
        return qfalse;
    }

    if ((client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        return qfalse;
    }

    if (player->passEntityNum != ENTITYNUM_NONE) {
        return qfalse;
    }

    passengerSlot = VEH_FindNextPassengerSlot(vehicleState, 0, qfalse);
    if (passengerSlot == 0) {
        return qfalse;
    }

    if (vehicle->maxSpeed > VEH_USABLE_MAX_SPEED || vehicle->health <= 0) {
        return qfalse;
    }

    if ((vehicle->scriptContents & VEH_USABLE_SCRIPT_CONTENTS) == 0) {
        return qfalse;
    }

    if (client->ps.grenadeTimeLeft != 0) {
        return qfalse;
    }

    {
        int slot = VEH_PASSENGER_SLOT_DRIVER;
        for (;
             slot < VEH_PASSENGER_SLOT_COUNT; slot++) {
            const int occupantNum = vehicleState->passengerEntityNums[slot];

            if (occupantNum != ENTITYNUM_NONE &&
                OnSameTeam(&g_entities[occupantNum], player) == 0) {
                return qfalse;
            }
        }
    }

    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x8b7ed  G_IsVehicleUnusable                                      */
/* ------------------------------------------------------------------ */

gentity_t *G_IsVehicleUnusable(gentity_t *player)
{
    gentity_t *vehicle;

    if (player->client == NULL) {
        return NULL;
    }

    if ((player->client->ps.entityStateFlags & EF_IN_VEHICLE) == 0) {
        return NULL;
    }

    if (player->passEntityNum == ENTITYNUM_NONE) {
        return NULL;
    }

    vehicle = &g_entities[player->passEntityNum];
    if ((vehicle->scriptContents & VEH_USABLE_SCRIPT_CONTENTS) == 0) {
        return NULL;
    }

    return vehicle;
}

/* ------------------------------------------------------------------ */
/*  0x8b893  G_IsVehicleImmune                                        */
/* ------------------------------------------------------------------ */

qboolean G_IsVehicleImmune(gentity_t *vehicle, int meansOfDeath)
{
    const vehicle_state_t *vehicleState =
        (const vehicle_state_t *)vehicle->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];

    switch (meansOfDeath) {
    case MOD_PISTOL_BULLET:
    case MOD_RIFLE_BULLET:
        if (g_vehicleForceBulletDamage.integer != 0) {
            return qfalse;
        }
        return vehicleInfo->bulletDamageEnabled == 0;

    case MOD_GRENADE:
    case MOD_GRENADE_SPLASH:
        if (g_vehicleForceGrenadeDamage.integer != 0) {
            return qfalse;
        }
        return vehicleInfo->grenadeDamageEnabled == 0;

    case MOD_PROJECTILE:
    case MOD_PROJECTILE_SPLASH:
    case MOD_ARTILLERY:
    case MOD_ARTILLERY_SPLASH:
        return vehicleInfo->explosiveDamageEnabled == 0;

    case MOD_WATER:
    case MOD_EXPLOSIVE:
    case MOD_COLLISION:
        return qfalse;

    default:
        return qtrue;
    }
}

/* ------------------------------------------------------------------ */
/*  0x8b96b  G_IsVehicleOccupantInvulnerable                          */
/* ------------------------------------------------------------------ */

int G_IsVehicleOccupantInvulnerable(gentity_t *player)
{
    const vehicle_state_t *vehicleState;
    const vehicleInfo_t *vehicleInfo;

    if (player->client == NULL ||
        (player->client->ps.entityStateFlags & EF_IN_VEHICLE) == 0 ||
        (player->client->ps.entityStateFlags & EF_VEHICLE_POPOUT) != 0 ||
        player->passEntityNum == ENTITYNUM_NONE ||
        g_entities[player->passEntityNum].vehicle == NULL) {
        return qfalse;
    }

    vehicleState = g_entities[player->passEntityNum].vehicle;
    vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];

    return vehicleInfo->type == VEHICLE_TYPE_TANK &&
           player->client->ps.vehiclePosition == VEH_PASSENGER_SLOT_DRIVER;
}

/* ------------------------------------------------------------------ */
/*  0x8ba86  G_VehicleOccupantRadiusDamageScale                       */
/* ------------------------------------------------------------------ */

float G_VehicleOccupantRadiusDamageScale(gentity_t *player)
{
    const vehicle_state_t *vehicleState;
    const vehicleInfo_t *vehicleInfo;

    if (player->client != NULL &&
        (player->client->ps.entityStateFlags & EF_IN_VEHICLE) != 0 &&
        (player->client->ps.entityStateFlags & EF_VEHICLE_POPOUT) == 0 &&
        player->passEntityNum != ENTITYNUM_NONE &&
        g_entities[player->passEntityNum].vehicle != NULL) {
        vehicleState = g_entities[player->passEntityNum].vehicle;
        vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];

        if (vehicleInfo->type == VEHICLE_TYPE_ARTILLERY) {
            return 0.2f;
        }

        if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL) {
            return 0.1f;
        }
        return 0.1f;
    }

    return 1.0f;
}

/* ------------------------------------------------------------------ */
/*  0x8bbb0  G_VehiclePopOut                                          */
/* ------------------------------------------------------------------ */

void G_VehiclePopOut(gentity_t *player)
{
    gentity_t *vehicleEnt;

    gclient_t *client = player->client;
    const char *tagName;
    int boneIndex;
    DObjSkelMat boneMatrix;

    Com_Error(ERR_DROP, VEH_POPOUT_DISABLED_ERROR);

    if ((client->ps.entityStateFlags & EF_IN_VEHICLE) == 0) {
        return;
    }
    if (player->passEntityNum == ENTITYNUM_NONE) {
        return;
    }

    vehicleEnt = &g_entities[player->passEntityNum];
    if (vehicleEnt->passEntityNum == ENTITYNUM_NONE ||
        (vehicleEnt->scriptContents & VEH_USABLE_SCRIPT_CONTENTS) != 0) {
        return;
    }

    if ((client->ps.entityStateFlags & EF_VEHICLE_POPOUT) != 0) {
        client->ps.entityStateFlags &= ~EF_VEHICLE_POPOUT;
        boneIndex = vehicleEnt->vehicle->driverTagIndex;
        tagName = VEH_TAG_PLAYER;
    } else {
        client->ps.entityStateFlags |= EF_VEHICLE_POPOUT;
        boneIndex = vehicleEnt->vehicle->popoutTagIndex;
        tagName = VEH_TAG_POPOUT;
    }

    if (boneIndex < 0) {
        Com_Error(ERR_DROP, VEH_POPOUT_BONE_ERROR, tagName);
    }

    G_EntUnlink(player);
    G_DObjGetWorldBoneIndexMatrix(vehicleEnt, boneIndex, &boneMatrix);
    SetClientOrigin(player, boneMatrix.origin);

    if (!G_EntLinkToWithOffset(player, vehicleEnt, tagName, vec3_origin,
                               vec3_origin)) {
        Com_Error(ERR_DROP, VEH_POPOUT_LINK_ERROR, tagName);
    }
}

/* ------------------------------------------------------------------ */
/*  0x8bd83  G_GetTankIndex                                           */
/* ------------------------------------------------------------------ */

int G_GetTankIndex(int entNum)
{
    gentity_t *ent = &g_entities[entNum];
    vehicle_state_t *vehicleState = ent->vehicle;

    if (vehicleState == NULL || ent->health <= 0 || ent->passEntityNum != ENTITYNUM_NONE ||
        vehicleState->entityNum == ENTITYNUM_NONE ||
        g_vehicleInfoTable[vehicleState->typeIndex].type != VEHICLE_TYPE_TANK ||
        vehicleState->compassVisible == 0) {
        return -1;
    }

    return (int)(vehicleState - level.vehicleStateBase);
}

/* ------------------------------------------------------------------ */
/*  0x8be7e  G_GetTankEntNum                                          */
/* ------------------------------------------------------------------ */

int G_GetTankEntNum(int tankIndex)
{
    const vehicle_state_t *vehicleState = &level.vehicleStateBase[tankIndex];
    gentity_t *ent;

    if (vehicleState->entityNum == ENTITYNUM_NONE ||
        g_vehicleInfoTable[vehicleState->typeIndex].type != VEHICLE_TYPE_TANK ||
        vehicleState->compassVisible == 0) {
        return ENTITYNUM_NONE;
    }

    ent = &g_entities[vehicleState->entityNum];
    if (ent->vehicle == NULL || ent->health <= 0 || ent->passEntityNum != ENTITYNUM_NONE) {
        return ENTITYNUM_NONE;
    }

    return ent->s.number;
}

/* ------------------------------------------------------------------ */
/*  0x8bf6d  G_GetNonPVSTankInfo                                      */
/* ------------------------------------------------------------------ */

int G_GetNonPVSTankInfo(gentity_t *viewer, const float *origin,
                        int previousEntNum)
{
    const int firstEntNum =
        previousEntNum == VEH_NONPVS_TANK_ENTITY_NONE ? 0 : previousEntNum + 1;

    {
        int scan = 0;
        for (; scan < level.num_entities; scan++) {
            const int entNum = (firstEntNum + scan) % level.num_entities;
            gentity_t *tank = &g_entities[entNum];
            vehicle_state_t *vehicleState;
            int driverEntNum;
            int delta[2];
            vec2_t difference;
            vec2_t scale;
            int tankIndex;
            uint32_t yaw;

            if (tank->linked == 0) {
                continue;
            }

            tankIndex = G_GetTankIndex(tank->s.number);
            if (tankIndex == -1 || trap_InSnapshot(origin, tank->s.number) != 0) {
                continue;
            }

            vehicleState = (vehicle_state_t *)tank->vehicle;
            driverEntNum =
                vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER];
            if (driverEntNum == ENTITYNUM_NONE ||
                driverEntNum == viewer->s.number) {
                continue;
            }

            if (OnSameTeam(viewer, &g_entities[driverEntNum]) == 0) {
                continue;
            }

            tankIndex = G_GetTankIndex(tank->s.number);
            /* Win32 0x49631..0x49663: X remains live; Y is stored to float before
             * the half-offset sums are converted by the original CRT. */
            difference[0] = tank->currentOrigin[0] - origin[0];
            difference[1] = tank->currentOrigin[1] - origin[1];
            delta[0] = (int)(difference[0] + VEH_NONPVS_TANK_ROUND_BIAS);
            delta[1] = (int)(difference[1] + VEH_NONPVS_TANK_ROUND_BIAS);

            scale[0] = 1.0f;
            scale[1] = 1.0f;
            if (delta[0] > VEH_NONPVS_TANK_ENCODE_MAX) {
                scale[0] = VEH_NONPVS_TANK_ORIGIN_LIMIT_POS / delta[0];
            } else if (delta[0] < VEH_NONPVS_TANK_ENCODE_MIN) {
                scale[0] = VEH_NONPVS_TANK_ORIGIN_LIMIT_NEG / delta[0];
            }
            if (delta[1] > VEH_NONPVS_TANK_ENCODE_MAX) {
                scale[1] = VEH_NONPVS_TANK_ORIGIN_LIMIT_POS / delta[1];
            } else if (delta[1] < VEH_NONPVS_TANK_ENCODE_MIN) {
                scale[1] = VEH_NONPVS_TANK_ORIGIN_LIMIT_NEG / delta[1];
            }
            if (scale[0] < 1.0f || scale[1] < 1.0f) {
                /* 0x8c19b/0x8c1bb: fild * scale feeds fistp directly. */
                if (scale[0] < scale[1]) {
                    delta[1] = (int)(delta[1] * scale[0]);
                } else if (scale[1] < scale[0]) {
                    delta[0] = (int)(delta[0] * scale[1]);
                }
            }

            if (delta[0] > VEH_NONPVS_TANK_ENCODE_MAX) {
                delta[0] = VEH_NONPVS_TANK_ENCODE_MAX;
            } else if (delta[0] < VEH_NONPVS_TANK_ENCODE_MIN) {
                delta[0] = VEH_NONPVS_TANK_ENCODE_MIN;
            }
            if (delta[1] > VEH_NONPVS_TANK_ENCODE_MAX) {
                delta[1] = VEH_NONPVS_TANK_ENCODE_MAX;
            } else if (delta[1] < VEH_NONPVS_TANK_ENCODE_MIN) {
                delta[1] = VEH_NONPVS_TANK_ENCODE_MIN;
            }
            /* 0x8c289: the yaw product feeds fistp directly (no float store). */
            yaw = (uint32_t)(int)(tank->currentAngles[1] *
                                  VEH_NONPVS_TANK_YAW_SCALE);

            return (yaw << 24) |
                   ((((uint32_t)((delta[1] + 2) / 4) + VEH_NONPVS_TANK_COORD_BIAS) & VEH_NONPVS_TANK_COORD_MASK) << 15) |
                   ((((uint32_t)((delta[0] + 2) / 4) + VEH_NONPVS_TANK_COORD_BIAS) & VEH_NONPVS_TANK_COORD_MASK) << 6) |
                   ((uint32_t)tankIndex & VEH_NONPVS_TANK_INDEX_MASK);
        }
    }

    return 0;
}

/* ------------------------------------------------------------------ */
/*  0x8c2d2  Scr_Vehicle_Controller                                   */
/* ------------------------------------------------------------------ */

void Scr_Vehicle_Controller(gentity_t *ent, uint32_t *partBits)
{
    int boneIndex;

    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    vec3_t angles[2];
    angles[1][0] = (ent->s.vehicleBodyPitchPacked - VEH_MOTION_ANIM_CENTER) * VEH_MOTION_ANIM_DEGREES / VEH_MOTION_ANIM_CENTER;
    angles[1][1] = 0.0f;
    angles[1][2] = (ent->s.vehicleBodyRollPacked - VEH_MOTION_ANIM_CENTER) * VEH_MOTION_ANIM_DEGREES / VEH_MOTION_ANIM_CENTER;


    boneIndex = vehicleState->bodyTagIndex;
    if (boneIndex >= 0) {
        G_DObjSetLocalBoneIndex(ent, partBits, boneIndex, vec3_origin,
                                angles[1]);
    }

    angles[1][0] = 0.0f;
    angles[1][1] = ent->s.vehicleTurret.primaryYaw;
    angles[1][2] = 0.0f;
    angles[0][0] = ent->s.vehicleTurret.primaryPitch;
    angles[0][1] = 0.0f;
    angles[0][2] = 0.0f;

    boneIndex = vehicleState->primaryBaseTagIndex;
    if (boneIndex >= 0) {
        G_DObjSetLocalBoneIndex(ent, partBits, boneIndex, vec3_origin,
                                angles[1]);
    }

    boneIndex = vehicleState->primaryTurretTagIndex;
    if (boneIndex >= 0) {
        G_DObjSetLocalBoneIndex(ent, partBits, boneIndex, vec3_origin,
                                angles[0]);
    }

    if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL) {
        angles[0][0] = 0.0f;
        angles[0][1] = ent->s.vehicleSecondaryBaseYaw;
        angles[0][2] = 0.0f;
        angles[1][0] = ent->s.vehicleTurret.gunnerPitch;
        angles[1][1] = 0.0f;
        angles[1][2] = 0.0f;

        boneIndex = vehicleState->secondaryBaseTagIndex;
        if (boneIndex >= 0) {
            G_DObjSetLocalBoneIndex(ent, partBits, boneIndex, vec3_origin, angles[0]);
        }

        boneIndex = vehicleState->gunnerTurretTagIndex;
        if (boneIndex >= 0) {
            G_DObjSetLocalBoneIndex(ent, partBits, boneIndex, vec3_origin, angles[1]);
        }
    } else {
        angles[0][0] = 0.0f;
        angles[0][1] = ent->s.vehicleSecondaryBaseYaw;
        angles[0][2] = 0.0f;
        angles[1][0] = ent->s.vehicleTurret.gunnerPitch;
        angles[1][1] = 0.0f;
        angles[1][2] = 0.0f;

        boneIndex = vehicleState->gunnerTagIndex;
        if (boneIndex >= 0) {
            G_DObjSetLocalBoneIndex(ent, partBits, boneIndex, vec3_origin, angles[0]);
        }

        boneIndex = vehicleState->gunnerTurretTagIndex;
        if (boneIndex >= 0) {
            G_DObjSetLocalBoneIndex(ent, partBits, boneIndex, vec3_origin, angles[1]);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8c5ab  Scr_Vehicle_Init                                         */
/* ------------------------------------------------------------------ */

void Scr_Vehicle_Init(gentity_t *ent)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    DObjSkelMat tagMatrix;
    vec3_t flashOrigin;

    if (ent->activeState ==
            VEH_COLLISION_MODE_ALT_TRACE &&
        vehClientThinkRecursing == 0) {
        ent->nextthink = level.time;
        return;
    }

    {
        int wheel = 0;
        for (; wheel < VEH_WHEEL_TAG_COUNT; wheel++) {
            if (G_DObjGetWorldTagMatrix(ent, vehicleWheelTagNames[wheel],
                                        &tagMatrix) != 0) {
                physics->wheelGroundZ[wheel] = tagMatrix.origin[2];
            }
        }
    }

    if (vehicleState->primaryFlashTagIndices[0] >= 0) {
        G_DObjGetWorldBoneIndexMatrix(ent,
                                      vehicleState->primaryFlashTagIndices[0],
                                      &tagMatrix);
        flashOrigin[0] = tagMatrix.origin[0];
        flashOrigin[1] = tagMatrix.origin[1];
        flashOrigin[2] = tagMatrix.origin[2];
        if (vehicleState->primaryTurretTagIndex >= 0) {
            /* Preserve the inlined return's float store/reload before the field store. */
            volatile float distance;
            G_DObjGetWorldBoneIndexMatrix(
                ent, vehicleState->primaryTurretTagIndex,
                &tagMatrix);
            distance = VectorDistance(tagMatrix.origin, flashOrigin);
            vehicleState->turretMuzzleBackDistance = distance;
        }
    }

    if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL ||
        vehicleInfo->type == VEHICLE_TYPE_TANK) {
        VEH_GroundPlant(ent, qfalse);
    }

    VEH_SetPosition(ent, physics->origin, physics->viewClampTargetAngles, vec3_origin);

    physics->previousOrigin[0] = physics->origin[0];
    physics->previousOrigin[1] = physics->origin[1];
    physics->previousOrigin[2] = physics->origin[2];
    physics->previousAngles[0] = physics->viewClampTargetAngles[0];
    physics->previousAngles[1] = physics->viewClampTargetAngles[1];
    physics->previousAngles[2] = physics->viewClampTargetAngles[2];

    G_DoTouchTriggers(ent, ent->currentOrigin);
    ent->think = Scr_Vehicle_Think;
    ent->nextthink = level.time + VEH_ENTITY_THINK_INTERVAL_MS;
}

/* ------------------------------------------------------------------ */
/*  0x8c7cc  Scr_Vehicle_Think                                        */
/* ------------------------------------------------------------------ */

void Scr_Vehicle_Think(gentity_t *ent)
{
    int pass;

    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo =
        &g_vehicleInfoTable[vehicleState->typeIndex];

    if (ent->activeState ==
            VEH_COLLISION_MODE_ALT_TRACE &&
        vehClientThinkRecursing == 0) {
        ent->nextthink = level.time;
        return;
    }

    VEH_Backup(ent);
    memset(&vehGroundTrace, 0, sizeof(vehGroundTrace));

    {
        int slot = 1;
        for (; slot < VEH_PASSENGER_SLOT_COUNT; slot++) {
            if (vehicleState->passengerEntityNums[slot] != ENTITYNUM_NONE &&
                g_entities[vehicleState->passengerEntityNums[slot]].health <= 0) {
                VEH_UnlinkPlayer(&g_entities[vehicleState->passengerEntityNums[slot]], qfalse);
            }
        }
    }

    pass = 0;
    while (pass++ < 2) {
        if (vehicleInfo->type != VEHICLE_TYPE_ARTILLERY) {
            switch (ent->activeState) {
            case VEH_COLLISION_MODE_PATH:
                VEH_UpdatePath(ent);
                break;
            case VEH_COLLISION_MODE_ALT_TRACE:
                VEH_UpdateClient(ent);
                break;
            default:
                VEH_UpdateClient(ent);
                break;
            }
        }

        if (vehicleInfo->type == VEHICLE_TYPE_ARTILLERY) {
            break;
        }

        if (!VEH_VerifyPosition(ent, pass)) {
            vehicleState->previousPhysicsState = *physics;
        } else {
            vehicleState->previousPhysicsState = *physics;
            break;
        }
    }

    if (vehicleState->lastSolidTime < level.time - 1000) {
        vehicleState->lastStableTime = level.time;
    }

    VEH_SetPosition(ent, physics->origin, physics->viewClampTargetAngles, physics->velocity);
    G_DoTouchTriggers(ent, ent->currentOrigin);

    if (g_vehicleDebug.integer != 0) {
        VEH_DebugBox(physics->origin, 4.0f, 1.0f, 1.0f, 0.0f);
    }

    vehicleState->turretMuzzleBackActive = qfalse;
    if (vehicleState->altHeat >= 1.0f &&
        vehicleState->altOverheating == 0) {
        vehicleState->altOverheating = 1;
        if (vehicleInfo->type != VEHICLE_TYPE_4_WHEEL) {
            G_AddEvent(ent, EV_OVERHEATING, 0);
        }
    } else if (vehicleState->altOverheating != 0 &&
               vehicleState->altHeat <= 0.5f) {
        vehicleState->altOverheating = 0;
    }

    if (vehicleInfo->turretAltWeapon != NULL && vehicleInfo->turretAltWeapon[0] != '\0') {
        const weaponInfo_t *weaponInfo =
            (const weaponInfo_t *)BG_GetInfoForWeapon(
                BG_GetWeaponIndexForName(vehicleInfo->turretAltWeapon) &
                0xff);

        if (vehicleState->altHeat > 0.0f) {
            vehicleState->altHeat -= weaponInfo->turretHeatDecay;
        } else {
            vehicleState->altHeat = 0.0f;
        }
    } else if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL) {
        if (vehicleState->altHeat > 0.0f) {
            vehicleState->altHeat -= 0.01f;
        } else {
            vehicleState->altHeat = 0.0f;
        }
    }

    if (ent->activeState ==
        VEH_COLLISION_MODE_ALT_TRACE) {
        VEH_UpdateWeapon(ent);
    }

    VEH_UpdateGunnerWeapon(ent);
    VEH_UpdateAim(ent);
    VEH_UpdateGunnerAim(ent);
    VEH_UpdateBody(ent);
    VEH_UpdateSteering(ent);
    VEH_UpdateShaderTime(ent);
    VEH_UpdateSounds(ent);

    /*
     * Vehicle entities encode suspension travel in entity-state time2 as
     * milliseconds-style integer units: round(suspensionTravel * 1000).
     */
    /* 0x8cc1a: the product feeds fistp directly (no float store). */
    ent->s.time2 =
        (int)(vehicleInfo->suspensionTravel * VEH_SUSPENSION_MS_PER_SECOND);
    if (g_vehicleTrafficStressTest.integer < 0) {
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        const int stressCount = abs(g_vehicleTrafficStressTest.integer);

        if (stressCount > vehicleState->slotIndex &&
            vehicleInfo->gunnerSeatEnabled != 0) {
            G_VEH_FireGunner((uint32_t)ent->s.number, qtrue);
        }
    }

    ent->nextthink = level.time + VEH_ENTITY_THINK_INTERVAL_MS;
}

/* ------------------------------------------------------------------ */
/*  0x8ccad  Scr_Vehicle_DamageScale                                  */
/* ------------------------------------------------------------------ */

/* Win32 RVA 0x49e80: classify splash damage before building the horizontal
 * direction; preserve the float dot and scale locals used by the final blend. */
float Scr_Vehicle_DamageScale(gentity_t *vehicle, gentity_t *attacker,
                              gentity_t *inflictor, const float *point,
                              int mod)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)vehicle->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    const float damageDirectionCosine =
        (float)cos((double)VEH_DAMAGE_SCALE_ANGLE_RADIANS);
    axis_t axis;
    vec3_t delta;
    float bulletScale, dominantDot;
    int dominantAxis;
    qboolean radiusDamage;

    (void)attacker;

    switch (mod) {
    case MOD_GRENADE_SPLASH:
    case MOD_PROJECTILE_SPLASH:
    case MOD_MORTAR_SPLASH:
    case MOD_DYNAMITE_SPLASH:
    case MOD_ARTILLERY_SPLASH:
        radiusDamage = qtrue;
        break;
    default:
        radiusDamage = qfalse;
        break;
    }

    if (mod > MOD_UNKNOWN && mod <= MOD_RIFLE_BULLET) {
        bulletScale = vehicleInfo->damageScaleBullet * VEH_DAMAGE_SCALE_PERCENT;
    } else {
        bulletScale = 1.0f;
    }

    AnglesToAxis(vehicleState->viewClampTargetAngles, axis);
    delta[0] = point[0] - vehicleState->origin[0];
    delta[1] = point[1] - vehicleState->origin[1];
    delta[2] = point[2] - vehicleState->origin[2];
    delta[2] = 0.0f;
    VectorNormalize(delta);

    dominantDot = 0.0f;
    dominantAxis = -1;
    {
        int axisIndex = 0;
        for (; axisIndex < 2; axisIndex++) {
            const float dot =
                delta[0] * axis[axisIndex][0] +
                delta[1] * axis[axisIndex][1] +
                delta[2] * axis[axisIndex][2];

            if (dominantAxis < 0 || fabs((double)dot) > fabs((double)dominantDot)) {
                dominantDot = dot;
                dominantAxis = axisIndex;
            }
        }
    }

    if (!radiusDamage) {
        switch (dominantAxis) {
        case 0:
            if (dominantDot < 0.0f) {
                if (-dominantDot < damageDirectionCosine) {
                    return bulletScale * VEH_DAMAGE_SCALE_PERCENT * vehicleInfo->damageScaleSide;
                }
                return bulletScale * VEH_DAMAGE_SCALE_PERCENT * vehicleInfo->damageScaleRear;
            }
            return bulletScale * VEH_DAMAGE_SCALE_PERCENT * vehicleInfo->damageScaleFront;
        case 1:
            return bulletScale * VEH_DAMAGE_SCALE_PERCENT * vehicleInfo->damageScaleSide;
        }
    } else {
        float directScale = 1.0f;
        float blendScale = 1.0f;
        const float radius = vehicle->maxs[1] * VEH_DAMAGE_SCALE_GRENADE_RADIUS_MULT;
        const float height = vehicle->maxs[2] * 0.5f;
        const float distanceSq = VectorDistanceSquared(point, vehicleState->origin);

        if (mod == MOD_GRENADE_SPLASH) {
            float weaponScale = 1.0f;

            /* 0x8cfdb-0x8cfff: machine checks only inflictor != NULL, then
             * NULL-checks the returned weapon-info pointer (weapon 0 is
             * looked up too; there is no weapon != 0 pre-check). */
            if (inflictor != NULL) {
                const weaponInfo_t *weaponInfo =
                    (const weaponInfo_t *)BG_GetInfoForWeapon(
                        inflictor->s.weapon);

                if (weaponInfo != NULL) {
                    if (weaponInfo->grenadeSplashVehicleDamageScale > 0.0f) {
                        weaponScale = weaponInfo->grenadeSplashVehicleDamageScale;
                    }
                }
            }

            if (point[2] - VEH_DAMAGE_SCALE_GRENADE_HEIGHT < vehicleState->origin[2] + height &&
                radius * radius > distanceSq) {
                return bulletScale * VEH_DAMAGE_SCALE_PERCENT * vehicleInfo->damageScaleTop * weaponScale;
            }
            return bulletScale * weaponScale;
        }

        switch (dominantAxis) {
        case 0:
            if (dominantDot < 0.0f) {
                directScale = vehicleInfo->damageScaleRear * VEH_DAMAGE_SCALE_PERCENT;
            } else {
                directScale = vehicleInfo->damageScaleFront * VEH_DAMAGE_SCALE_PERCENT;
            }
            blendScale = vehicleInfo->damageScaleSide * VEH_DAMAGE_SCALE_PERCENT;
            break;
        case 1:
            directScale = vehicleInfo->damageScaleSide * VEH_DAMAGE_SCALE_PERCENT;
            if (delta[0] * axis[0][0] + delta[1] * axis[0][1] + delta[2] * axis[0][2] < 0.0f) {
                blendScale = vehicleInfo->damageScaleRear * VEH_DAMAGE_SCALE_PERCENT;
            } else {
                blendScale = vehicleInfo->damageScaleFront * VEH_DAMAGE_SCALE_PERCENT;
            }
            break;
        }

        dominantDot = (float)fabs((double)dominantDot);
        return ((1.0f - dominantDot) * blendScale + directScale * dominantDot) *
               bulletScale * VEH_DAMAGE_SCALE_RADIUS_BLEND;
    }

    return 0.0f;
}

/* ------------------------------------------------------------------ */
/*  0x8d1ca  Scr_Vehicle_Pain                                         */
/* ------------------------------------------------------------------ */

void Scr_Vehicle_Pain(gentity_t *ent, gentity_t *attacker, int damage,
                      const float *point, int mod, const float *dir,
                      int hitLocation)
{
    const weaponInfo_t *weaponInfo = NULL;

    (void)hitLocation;

    if (mod != MOD_COLLISION && attacker != NULL &&
        attacker->s.weapon != 0) {
        weaponInfo =
            (const weaponInfo_t *)BG_GetInfoForWeapon(
                attacker->s.weapon);
    }

    if ((weaponInfo != NULL &&
         (damage > 200 ||
          weaponInfo->weaponType == WEAPTYPE_PROJECTILE ||
          weaponInfo->weaponType == WEAPTYPE_GRENADE)) ||
        mod == MOD_EXPLOSIVE) {
        VEH_UpdateScriptedInput(ent, dir, 1.0f, 0.0f, 0.0f);
    }

    if (ent->s.vehicleEntityNum >= 0 && ent->s.vehicleEntityNum < level.maxclients) {
        gentity_t *feedbackEnt = &g_entities[ent->s.vehicleEntityNum];

        if (feedbackEnt->client != NULL &&
            feedbackEnt->client->connectedState == CON_CONNECTED) {
            feedbackEnt->client->damageTaken += damage;
            if (attacker != ent) {
                feedbackEnt->client->damageFrom[0] = ent->currentOrigin[0] - point[0];
                feedbackEnt->client->damageFrom[1] = ent->currentOrigin[1] - point[1];
                feedbackEnt->client->damageFrom[2] = ent->currentOrigin[2] - point[2];
                feedbackEnt->client->damageFromWorld = 0;
            } else {
                feedbackEnt->client->damageFrom[0] = point[0];
                feedbackEnt->client->damageFrom[1] = point[1];
                feedbackEnt->client->damageFrom[2] = point[2];
                feedbackEnt->client->damageFromWorld = 1;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8d3bc  Scr_Vehicle_PushAway                                     */
/* ------------------------------------------------------------------ */

qboolean Scr_Vehicle_PushAway(gentity_t *player, gentity_t *vehicle)
{
    const vehicle_state_t *vehicleState =
        (const vehicle_state_t *)vehicle->vehicle;
    const vehicleInfo_t *vehicleInfo =
        &g_vehicleInfoTable[vehicleState->typeIndex];
    vec3_t direction;
    vec3_t pushedOrigin;

    direction[0] = player->currentOrigin[0] - vehicle->currentOrigin[0];
    direction[1] = player->currentOrigin[1] - vehicle->currentOrigin[1];
    /* 0x8d427/0x8d43c: the origin delta is stored to direction[2] first,
     * then the mins delta is added in a second rounded store. */
    direction[2] = player->currentOrigin[2] - vehicle->currentOrigin[2];
    /* origin delta above is a single sub (native); the second store adds the
     * mins delta: (mins_p - mins_v) + direction[2] is sub+add kept 80-bit until
     * the store -> shim. */
    direction[2] = (player->mins[2] - vehicle->mins[2]) + direction[2];
    VectorNormalize(direction);

    pushedOrigin[0] = player->currentOrigin[0];
    pushedOrigin[1] = player->currentOrigin[1];
    pushedOrigin[2] = player->currentOrigin[2];

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    for (;;) {
        /* Windows 0x4a471..0x4a48a: the distance result stores and reloads
         * as float, then remains live for the comparison with the unrounded
         * collision width plus radius/padding. */
        if (!((double)VectorDistance(pushedOrigin, vehicle->currentOrigin) <
              VEH_PUSH_AWAY_PLAYER_RADIUS + vehicleInfo->collisionMaxs[0] + kVehSafetyBuffer)) {
            return qfalse;
        }

        /* pushedOrigin += direction*STEP: mul then add-into, 80-bit, one store */
        pushedOrigin[0] += direction[0] * VEH_PUSH_AWAY_STEP;
        pushedOrigin[1] += direction[1] * VEH_PUSH_AWAY_STEP;
        pushedOrigin[2] += direction[2] * VEH_PUSH_AWAY_STEP;

        if (G_TestEntityPosition(player, pushedOrigin) == NULL) {
            break;
        }
    }

    player->currentOrigin[0] = pushedOrigin[0];
    player->currentOrigin[1] = pushedOrigin[1];
    player->currentOrigin[2] = pushedOrigin[2];
    player->s.pos.trBase[0] = pushedOrigin[0];
    player->s.pos.trBase[1] = pushedOrigin[1];
    player->s.pos.trBase[2] = pushedOrigin[2];

    if (player->client != NULL) {
        player->client->ps.psOrigin[0] = pushedOrigin[0];
        player->client->ps.psOrigin[1] = pushedOrigin[1];
        player->client->ps.psOrigin[2] = pushedOrigin[2];
    }

    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x8d5a1  Scr_Vehicle_Touch                                        */
/* ------------------------------------------------------------------ */

void Scr_Vehicle_Touch(gentity_t *self, gentity_t *other, int traceMode)
{
    (void)self;
    (void)other;
    (void)traceMode;
}

/* ------------------------------------------------------------------ */
/*  0x8d5a6  VEH_GetMinsMaxs                                          */
/* ------------------------------------------------------------------ */

void VEH_GetMinsMaxs(gentity_t *ent, float *mins, float *maxs)
{
    const vehicle_state_t *vehicleState =
        (const vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo =
        &g_vehicleInfoTable[vehicleState->typeIndex];
    const float *padding;

    /* 0x8d5e9..0x8d77d: the scaled bounds are stored first, then the pad
     * vector (tv(-50,-50,0) / tv(50,50,20)) is added in a second rounded
     * store per component - including the mins[2] + 0.0f add. */
    mins[0] = vehicleInfo->collisionBoundsSource[0] *
              VEH_BOUNDS_EXPANSION_SCALE;
    mins[1] = vehicleInfo->collisionBoundsSource[1] *
              VEH_BOUNDS_EXPANSION_SCALE;
    mins[2] = vehicleInfo->collisionBoundsSource[2] *
              VEH_BOUNDS_EXPANSION_SCALE;
    padding = tv(VEH_BOUNDS_MINS_PAD_XY, VEH_BOUNDS_MINS_PAD_XY,
                 VEH_BOUNDS_MINS_PAD_Z);
    mins[0] = mins[0] + padding[0];
    padding = tv(VEH_BOUNDS_MINS_PAD_XY, VEH_BOUNDS_MINS_PAD_XY,
                 VEH_BOUNDS_MINS_PAD_Z);
    mins[1] = mins[1] + padding[1];
    padding = tv(VEH_BOUNDS_MINS_PAD_XY, VEH_BOUNDS_MINS_PAD_XY,
                 VEH_BOUNDS_MINS_PAD_Z);
    mins[2] = mins[2] + padding[2];

    maxs[0] = vehicleInfo->collisionBoundsSource[3] *
              VEH_BOUNDS_EXPANSION_SCALE;
    maxs[1] = vehicleInfo->collisionBoundsSource[4] *
              VEH_BOUNDS_EXPANSION_SCALE;
    maxs[2] = vehicleInfo->collisionBoundsSource[5] *
              VEH_BOUNDS_EXPANSION_SCALE;
    padding = tv(VEH_BOUNDS_MAXS_PAD_XY, VEH_BOUNDS_MAXS_PAD_XY,
                 VEH_BOUNDS_MAXS_PAD_Z);
    maxs[0] = maxs[0] + padding[0];
    padding = tv(VEH_BOUNDS_MAXS_PAD_XY, VEH_BOUNDS_MAXS_PAD_XY,
                 VEH_BOUNDS_MAXS_PAD_Z);
    maxs[1] = maxs[1] + padding[1];
    padding = tv(VEH_BOUNDS_MAXS_PAD_XY, VEH_BOUNDS_MAXS_PAD_XY,
                 VEH_BOUNDS_MAXS_PAD_Z);
    maxs[2] = maxs[2] + padding[2];
}

/* ------------------------------------------------------------------ */
/*  0x8d787  VEH_CheckPushClients                                     */
/* ------------------------------------------------------------------ */

void VEH_CheckPushClients(gentity_t *vehicle)
{
    const vehicle_state_t *vehicleState =
        (const vehicle_state_t *)vehicle->vehicle;
    const vehicleInfo_t *vehicleInfo =
        &g_vehicleInfoTable[vehicleState->typeIndex];
    vec3_t mins;
    vec3_t maxs;
    int entityNums[VEH_CHECK_PUSH_MAX_CLIENTS];
    int entityCount;

    /* 0x8d7cb..0x8d8a7: the origin+bounds sums are stored first (unrolled),
     * then the pad is applied in a second rounded store per component. */
    mins[0] = vehicle->currentOrigin[0] + vehicleInfo->collisionMins[0];
    mins[1] = vehicle->currentOrigin[1] + vehicleInfo->collisionMins[1];
    mins[2] = vehicle->currentOrigin[2] + vehicleInfo->collisionMins[2];
    maxs[0] = vehicle->currentOrigin[0] + vehicleInfo->collisionMaxs[0];
    maxs[1] = vehicle->currentOrigin[1] + vehicleInfo->collisionMaxs[1];
    maxs[2] = vehicle->currentOrigin[2] + vehicleInfo->collisionMaxs[2];
    {
        int axis = 0;
        for (; axis < 3; axis++) {
            mins[axis] = mins[axis] - kVehSafetyBuffer;
            maxs[axis] = maxs[axis] + kVehSafetyBuffer;
        }
    }

    entityCount = trap_EntitiesInBox(mins, maxs, entityNums,
                                     VEH_CHECK_PUSH_MAX_CLIENTS,
                                     CONTENTS_BODY);
    {
        int index = 0;
        for (; index < entityCount; index++) {
            trace_t trace;
            gentity_t *clientEnt;

            if (vehicle->passEntityNum == entityNums[index]) {
                continue;
            }

            clientEnt = &g_entities[entityNums[index]];
            if (clientEnt->client == NULL) {
                continue;
            }

            trap_Trace(&trace, clientEnt->currentOrigin, clientEnt->mins,
                       clientEnt->maxs, clientEnt->currentOrigin,
                       clientEnt->s.number, clientEnt->clipmask);
            if ((trace.startsolid != 0 || trace.allsolid != 0) &&
                trace.entityNum == vehicle->s.number) {
                Scr_Vehicle_Touch(vehicle, clientEnt, 1);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8da1e  G_VEH_CycleSlot                                          */
/* ------------------------------------------------------------------ */

void G_VEH_CycleSlot(gentity_t *player, int previous)
{
    gentity_t *vehicle;
    vehicle_state_t *vehicleState;
    int currentSlot;
    int nextSlot;
    int savedControlTime;

    vehicle = &g_entities[player->passEntityNum];
    vehicleState = (vehicle_state_t *)vehicle->vehicle;
    if (VEH_FindNextPassengerSlot(vehicleState, 0, qfalse) == 0) {
        return;
    }

    if (g_vehicleInfoTable[vehicleState->typeIndex].type ==
            VEHICLE_TYPE_TANK &&
        player->client->vehicleExitState == 0) {
        savedControlTime = player->client->vehicleControlTime;
        player->client->vehicleControlTime = 0;
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (player->client != NULL && player->client->vehicleControlTime <= level.time - VEH_CYCLE_SLOT_RETRY_MS) {
        currentSlot = player->client->ps.vehiclePosition;
        player->client->vehicleControlTime = 0;
        ++player->client->vehicleExitState;
        VEH_UnlinkPlayer(player, 0);

        nextSlot = VEH_FindNextPassengerSlot(vehicleState, currentSlot, previous);
        player->client->vehicleControlTime = 0;
        VEH_LinkPlayer(vehicle, player, nextSlot, qtrue);
        player->client->vehicleControlTime = level.time + VEH_CYCLE_SLOT_RELINK_DELAY_MS;
    } else if (player->client->vehicleDelayIgnoreTime < level.time - VEH_CYCLE_SLOT_COMMAND_REPEAT_MS) {
        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0, va(VEH_CLIENT_COMMAND_DELAY_IGNORE));
        player->client->vehicleDelayIgnoreTime = level.time;
    }
}

/* ------------------------------------------------------------------ */
/*  0x8dc43  Scr_Vehicle_Use                                          */
/* ------------------------------------------------------------------ */

void Scr_Vehicle_Use(gentity_t *self, gentity_t *other, gentity_t *activator)
{
    gentity_t *player = other;

    (void)activator;

    if (player->client == NULL) {
        return;
    }

    if ((player->client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        VEH_UnlinkPlayer(player, 1);
    } else {
        VEH_LinkPlayer(self, player, 0, qfalse);
        player->client->vehicleExitState = 0;
    }
}

/* ------------------------------------------------------------------ */
/*  0x8dccb  Scr_Vehicle_Die                                          */
/* ------------------------------------------------------------------ */

void Scr_Vehicle_Die(gentity_t *ent, gentity_t *inflictor,
                     gentity_t *attacker, int damage, int mod, int weapon,
                     const float *dir, int hitLocation)
{
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    (void)inflictor;
    (void)damage;
    (void)mod;
    (void)weapon;
    (void)hitLocation;

    {
        int slot = 1;
        for (; slot < VEH_PASSENGER_SLOT_COUNT; slot++) {
            int passengerNum = vehicleState->passengerEntityNums[slot];
            gentity_t *passenger;
            int oldHealth;
            int keepVehicle;
            vec3_t raisedOrigin;

            if (passengerNum == ENTITYNUM_NONE) {
                continue;
            }

            if (g_entities[passengerNum].client == NULL) {
                continue;
            }

            passenger = &g_entities[passengerNum];
            oldHealth = passenger->health;
            passenger->health += VEH_DIE_PASSENGER_DAMAGE_BOOST;
            G_Damage(passenger, attacker, attacker, vec3_origin,
                     passenger->client->ps.psOrigin, VEH_DIE_PASSENGER_DAMAGE, 0,
                     MOD_EXPLOSIVE, 0);
            keepVehicle =
                passenger->health == oldHealth + VEH_DIE_PASSENGER_DAMAGE_BOOST;
            passenger->health = oldHealth;
            VEH_UnlinkPlayer(passenger, keepVehicle);

            raisedOrigin[0] = passenger->currentOrigin[0];
            raisedOrigin[1] = passenger->currentOrigin[1];
            raisedOrigin[2] =
                passenger->currentOrigin[2] + VEH_DIE_PASSENGER_Z_RAISE;
            G_SetOrigin(passenger, raisedOrigin);
        }
    }

    if (attacker != NULL && attacker->s.weapon != 0) {
        const weaponInfo_t *weaponInfo =
            (const weaponInfo_t *)BG_GetInfoForWeapon(
                attacker->s.weapon);

        if (weaponInfo->weaponType == WEAPTYPE_PROJECTILE ||
            weaponInfo->weaponType == WEAPTYPE_GRENADE) {
            VEH_UpdateScriptedInput(ent, dir, 1.0f, 0.0f, 0.0f);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8dec6  SP_script_vehicle                                        */
/* ------------------------------------------------------------------ */

void SP_script_vehicle(gentity_t *ent)
{
    const char *delayDefault = g_vehicleBurnTime.string;
    const char *vehicleName;

    G_SpawnFloat("delay", delayDefault, &ent->concussiveFxEndTime);
    if (level.spawningMapEntities != 0) {
        G_BackupSpawnVars(ent);
    }

    vehicleName = SL_ConvertToString(ent->vehicleSpawnName);
    G_SpawnVehicle(ent, vehicleName, level.spawningMapEntities);
}

/* ------------------------------------------------------------------ */
/*  0x8df52  SP_script_vehicle_collmap                                */
/* ------------------------------------------------------------------ */

void SP_script_vehicle_collmap(gentity_t *ent)
{
    ent->scriptContents = 0;
    ent->s.eType = VEH_COLLMAP_ENTITY_TYPE;
}


/* ------------------------------------------------------------------ */
/*  0x8df6e  ScriptVehicle_GetMethod                                  */
/* ------------------------------------------------------------------ */

script_method_callback_t ScriptVehicle_GetMethod(const char **name)
{
    {
        uint32_t index = 0;
        for (;
             index < sizeof(scriptVehicleMethods) / sizeof(scriptVehicleMethods[0]);
             index++) {
            if (strcmp(*name, scriptVehicleMethods[index].name) == 0) {
                *name = scriptVehicleMethods[index].name;
                return scriptVehicleMethods[index].callback;
            }
        }
    }

    return NULL;
}

/* ------------------------------------------------------------------ */
/*  0x8dfe9  CMD_VEH_AttachPath                                       */
/* ------------------------------------------------------------------ */

void CMD_VEH_AttachPath(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    vehicle_physics_state_t *physics = &vehicleState->physicsState;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    int16_t nodeIndex = GScr_GetVehicleNodeIndex(0);

    if (ent->activeState ==
        VEH_COLLISION_MODE_USED) {
        Scr_Error(va(VEH_PATH_ALREADY_USED_ERROR));
    }

    G_VehSetUpPathPos(&vehicleState->pathPosition, nodeIndex);

    {
        int axis = 0;
        for (; axis < 3; axis++) {
            physics->origin[axis] = vehicleState->pathPosition.origin[axis];
        }
    }
    {
        int axis = 0;
        for (; axis < 3; axis++) {
            physics->viewClampTargetAngles[axis] =
                vehicleState->pathPosition.currentAngles[axis];
        }
    }

    VEH_SetPosition(ent, physics->origin, physics->viewClampTargetAngles, vec3_origin);

    physics->previousOrigin[0] = physics->origin[0];
    physics->previousOrigin[1] = physics->origin[1];
    physics->previousOrigin[2] = physics->origin[2];
    physics->previousAngles[0] = physics->viewClampTargetAngles[0];
    physics->previousAngles[1] = physics->viewClampTargetAngles[1];
    physics->previousAngles[2] = physics->viewClampTargetAngles[2];

    {
        int wheel = 0;
        for (; wheel < VEH_WHEEL_TAG_COUNT; wheel++) {
            DObjSkelMat tagMatrix;

            if (G_DObjGetWorldTagMatrix(ent, vehicleWheelTagNames[wheel],
                                        &tagMatrix) != 0) {
                physics->wheelGroundZ[wheel] = tagMatrix.origin[2];
            }
        }
    }

    if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL ||
        vehicleInfo->type == VEHICLE_TYPE_TANK) {
        VEH_GroundPlant(ent, qfalse);
    }

    VEH_SetPosition(ent, physics->origin, physics->viewClampTargetAngles, vec3_origin);

    physics->previousOrigin[0] = physics->origin[0];
    physics->previousOrigin[1] = physics->origin[1];
    physics->previousOrigin[2] = physics->origin[2];
    physics->previousAngles[0] = physics->viewClampTargetAngles[0];
    physics->previousAngles[1] = physics->viewClampTargetAngles[1];
    physics->previousAngles[2] = physics->viewClampTargetAngles[2];
}

/* ------------------------------------------------------------------ */
/*  0x8e21c  CMD_VEH_StartPath                                        */
/* ------------------------------------------------------------------ */

void CMD_VEH_StartPath(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    if (ent->activeState ==
        VEH_COLLISION_MODE_USED) {
        Scr_Error(va(VEH_PATH_ALREADY_USED_ERROR));
    }

    if (vehicleState->pathPosition.nodeIndex < 0) {
        Scr_Error(va(VEH_PATH_NOT_ATTACHED_ERROR));
    }

    ent->activeState = VEH_PATH_ACTIVE_MODE;
}

/* ------------------------------------------------------------------ */
/*  0x8e299  CMD_VEH_SetSwitchNode                                    */
/* ------------------------------------------------------------------ */

void CMD_VEH_SetSwitchNode(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    int16_t fromNodeIndex = GScr_GetVehicleNodeIndex(0);
    int16_t toNodeIndex = GScr_GetVehicleNodeIndex(1);

    if (ent->activeState ==
        VEH_COLLISION_MODE_USED) {
        Scr_Error(va(VEH_PATH_ALREADY_USED_ERROR));
    }

    G_VehSetSwitchNode(&vehicleState->pathPosition, fromNodeIndex,
                       toNodeIndex);
}

/* ------------------------------------------------------------------ */
/*  0x8e328  CMD_VEH_SetWaitNode                                      */
/* ------------------------------------------------------------------ */

void CMD_VEH_SetWaitNode(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    if (ent->activeState ==
        VEH_COLLISION_MODE_USED) {
        Scr_Error(va(VEH_PATH_ALREADY_USED_ERROR));
    }

    vehicleState->pathNodeIndex = GScr_GetVehicleNodeIndex(0);
}

/* ------------------------------------------------------------------ */
/*  0x8e394  CMD_VEH_SetWaitSpeed                                     */
/* ------------------------------------------------------------------ */

void CMD_VEH_SetWaitSpeed(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    if (ent->activeState ==
        VEH_COLLISION_MODE_USED) {
        Scr_Error(va(VEH_PATH_ALREADY_USED_ERROR));
    }

    vehicleState->waitNodeSpeedThreshold = Scr_GetFloat(0) * VEH_WAIT_SPEED_SCALE;
    if (vehicleState->waitNodeSpeedThreshold < 0.0f) {
        Scr_ParamError(0, VEH_WAIT_SPEED_NEGATIVE_ERROR);
    }
}

/* ------------------------------------------------------------------ */
/*  0x8e435  CMD_VEH_SetSpeed                                        */
/* ------------------------------------------------------------------ */

void CMD_VEH_SetSpeed(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    if (ent->activeState ==
        VEH_COLLISION_MODE_USED) {
        Scr_Error(va(VEH_PATH_ALREADY_USED_ERROR));
    }

    vehicleState->pathSpeedMode = VEH_PATH_SPEED_MODE_SCRIPT;
    vehicleState->pathTargetSpeed = Scr_GetFloat(0) * VEH_WAIT_SPEED_SCALE;
    vehicleState->pathAcceleration = Scr_GetFloat(1) * VEH_WAIT_SPEED_SCALE;

    if (vehicleState->pathTargetSpeed < 0.0f) {
        Scr_ParamError(0, VEH_SET_SPEED_NEGATIVE_ERROR);
    }
    if (vehicleState->pathAcceleration < 0.0f) {
        Scr_ParamError(1, VEH_SET_ACCELERATION_NEGATIVE_ERROR);
    }
}

/* ------------------------------------------------------------------ */
/*  0x8e52e  CMD_VEH_ResumeSpeed                                     */
/* ------------------------------------------------------------------ */

void CMD_VEH_ResumeSpeed(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    if (ent->activeState ==
        VEH_COLLISION_MODE_USED) {
        Scr_Error(va(VEH_PATH_ALREADY_USED_ERROR));
    }

    vehicleState->pathSpeedMode = VEH_PATH_SPEED_MODE_PATH;
    vehicleState->pathAcceleration = Scr_GetFloat(0) * VEH_WAIT_SPEED_SCALE;

    if (vehicleState->pathAcceleration < 0.0f) {
        Scr_ParamError(0, VEH_SET_ACCELERATION_NEGATIVE_ERROR);
    }
}

/* ------------------------------------------------------------------ */
/*  0x8e5dc  CMD_VEH_JoltBody                                        */
/* ------------------------------------------------------------------ */

void CMD_VEH_JoltBody(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    const int paramCount = Scr_GetNumParam();
    vec3_t source;
    vec3_t inputVector;
    float inputScale;
    float speedFraction;
    float deceleration;

    Scr_GetVector(0, source);
    inputScale = Scr_GetFloat(1);

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (paramCount > 2) {
        speedFraction = Scr_GetFloat(2);
        if (speedFraction < 0.0f || speedFraction > 1.0f) {
            Scr_ParamError(2, VEH_JOLT_SPEED_FRACTION_ERROR);
        }

        deceleration = Scr_GetFloat(3) * VEH_WAIT_SPEED_SCALE;
        if (deceleration < 0.0f) {
            Scr_ParamError(3, VEH_JOLT_DECELERATION_NEGATIVE_ERROR);
        }
    } else {
        speedFraction = 0.0f;
        deceleration = 0.0f;
    }

    {
        int axis = 0;
        for (; axis < 3; axis++) {
            inputVector[axis] = ent->currentOrigin[axis] - source[axis];
        }
    }
    VectorNormalize(inputVector);

    VEH_UpdateScriptedInput(ent, inputVector, inputScale, speedFraction,
                            deceleration);
}

/* ------------------------------------------------------------------ */
/*  0x8e72f  CMD_VEH_FreeVehicle                                     */
/* ------------------------------------------------------------------ */

void CMD_VEH_FreeVehicle(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    G_FreeVehicle(ent);
    ent->s.eType = VEH_FREE_ENTITY_TYPE;
    Scr_SetString(&ent->scriptClassname,
                  scr_const_script_vehicle_corpse);
    Scr_Notify(ent, scr_const_death, 0);
    Scr_FreeEntityNum(ent->s.number, 0);
}

/* ------------------------------------------------------------------ */
/*  0x8e7c1  CMD_VEH_GetWheelSurface                                 */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetWheelSurface(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    const uint16_t wheelName = Scr_GetConstString(0);
    int32_t wheelIndex = 0;
    int32_t surfaceType;

    if (vehicleInfo->type != VEHICLE_TYPE_TANK &&
        vehicleInfo->type != VEHICLE_TYPE_4_WHEEL) {
        Scr_Error(va(VEH_WHEEL_SURFACE_NO_WHEELS_ERROR, vehicleInfo->name));
    }

    if (wheelName == scr_const_front_left) {
        wheelIndex = 0;
    } else if (wheelName == scr_const_front_right) {
        wheelIndex = 1;
    } else if (wheelName == scr_const_back_left) {
        wheelIndex = 2;
    } else if (wheelName == scr_const_back_right) {
        wheelIndex = 3;
    } else if (wheelName == scr_const_middle_left) {
        wheelIndex = 4;
    } else if (wheelName == scr_const_middle_right) {
        wheelIndex = 5;
    } else {
        Scr_ParamError(0, VEH_WHEEL_SURFACE_VALID_NAMES_ERROR);
    }
    if (vehicleInfo->type == VEHICLE_TYPE_4_WHEEL &&
        wheelIndex > VEH_SUSPENSION_WHEEL_COUNT_4WHEEL - 1) {
        Scr_ParamError(0, VEH_WHEEL_SURFACE_NO_MIDDLE_ERROR);
    }

    surfaceType = vehicleState->wheelMaterial[wheelIndex];
    if (surfaceType != 0) {
        Scr_AddString(trap_SurfaceTypeToName(surfaceType));
    } else {
        Scr_AddString(VEH_WHEEL_SURFACE_DEFAULT);
    }
}

/* ------------------------------------------------------------------ */
/*  0x8e97f  CMD_VEH_GetSpeedMPH                                     */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetSpeedMPH(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    Scr_AddFloat(ent->maxSpeed / VEH_INFO_SPEED_SCALE);
}

/* ------------------------------------------------------------------ */
/*  0x8e9cb  CMD_VEH_GetVehicleOwner                                 */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetVehicleOwner(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    if (ent->passEntityNum != ENTITYNUM_NONE) {
        Scr_AddEntity(&g_entities[ent->passEntityNum]);
    }
}

/* ------------------------------------------------------------------ */
/*  0x8ea21  CMD_VEH_MakeVehicleUsable                               */
/* ------------------------------------------------------------------ */

void CMD_VEH_MakeVehicleUsable(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    ent->spawnflags |= VEH_ENTITY_SPAWNFLAG_TRIGGER;
    ent->scriptContents |= VEH_USABLE_SCRIPT_CONTENTS;
}

/* ------------------------------------------------------------------ */
/*  0x8ea63  CMD_VEH_MakeVehicleUnusable                             */
/* ------------------------------------------------------------------ */

void CMD_VEH_MakeVehicleUnusable(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    if (ent->passEntityNum != ENTITYNUM_NONE) {
        Scr_Error(va(VEH_ALREADY_IN_USE_ERROR));
    }

    ent->spawnflags &= ~VEH_ENTITY_SPAWNFLAG_TRIGGER;
    ent->scriptContents &= ~VEH_USABLE_SCRIPT_CONTENTS;
}

/* ------------------------------------------------------------------ */
/*  0x8eada  CMD_VEH_AddVehicleToCompass                              */
/* ------------------------------------------------------------------ */

void CMD_VEH_AddVehicleToCompass(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    ent->vehicle->compassVisible = qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x8eb09  CMD_VEH_RemoveVehicleFromCompass                         */
/* ------------------------------------------------------------------ */

void CMD_VEH_RemoveVehicleFromCompass(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    ent->vehicle->compassVisible = qfalse;
}

/* ------------------------------------------------------------------ */
/*  0x8eb38  CMD_VEH_StartEngineSound                                 */
/* ------------------------------------------------------------------ */

void CMD_VEH_StartEngineSound(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    ent->vehicle->suspensionEnabled = 1;
}

/* ------------------------------------------------------------------ */
/*  0x8eb67  CMD_VEH_StopEngineSound                                  */
/* ------------------------------------------------------------------ */

void CMD_VEH_StopEngineSound(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);

    ent->vehicle->suspensionEnabled = 0;
}

/* ------------------------------------------------------------------ */
/*  0x8eb96  CMD_VEH_SetTurretTargetVec                               */
/* ------------------------------------------------------------------ */

void CMD_VEH_SetTurretTargetVec(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    vec3_t target;

    if (ent->health <= 0.0f) {
        Scr_Error(va(VEH_TURRET_HEALTH_ERROR));
    }
    vehicleState->turretTargetActive = qtrue;
    vehicleState->gunnerEntityNum = ENTITYNUM_NONE;
    Scr_GetVector(0, target);
    vehicleState->motionControl[0] = target[0];
    vehicleState->motionControl[1] = target[1];
    vehicleState->motionControl[2] = target[2];
    vehicleState->motionControl[3] = 0.0f;
    vehicleState->motionControl[4] = 0.0f;
    vehicleState->motionControl[5] = 0.0f;
}

/* ------------------------------------------------------------------ */
/*  0x8ec6e  CMD_VEH_SetTurretTargetEnt                               */
/* ------------------------------------------------------------------ */

void CMD_VEH_SetTurretTargetEnt(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    gentity_t *targetEnt;
    vec3_t offset;

    if (ent->health <= 0.0f) {
        Scr_Error(va(VEH_TURRET_HEALTH_ERROR));
    }
    targetEnt = Scr_GetEntity(0);
    vehicleState->turretTargetActive = qtrue;
    vehicleState->gunnerEntityNum =
        targetEnt != NULL ? targetEnt->s.number : ENTITYNUM_NONE;
    Scr_GetVector(1, offset);
    vehicleState->motionControl[0] = 0.0f;
    vehicleState->motionControl[1] = 0.0f;
    vehicleState->motionControl[2] = 0.0f;
    vehicleState->motionControl[3] = offset[0];
    vehicleState->motionControl[4] = offset[1];
    vehicleState->motionControl[5] = offset[2];
}

/* ------------------------------------------------------------------ */
/*  0x8ed78  CMD_VEH_ClearTurretTarget                                */
/* ------------------------------------------------------------------ */

void CMD_VEH_ClearTurretTarget(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    vehicleState->turretTargetActive = qfalse;
    vehicleState->gunnerEntityNum = ENTITYNUM_NONE;
    {
        int axis = 0;
        for (; axis < 6; axis++) {
            vehicleState->motionControl[axis] = 0.0f;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x8ee02  CMD_VEH_FireTurret                                       */
/* ------------------------------------------------------------------ */

void CMD_VEH_FireTurret(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    gentity_t *attacker;
    DObjSkelMat barrelMatrix, tagMatrix;
    vec3_t impulse, tagAngles, targetAngles, deltaAngles;
    weapon_muzzle_t muzzle;
    int flash, flashCount, flashStart, tagIndex, fireEvent;
    qboolean bulletHit = qfalse;

    if (ent->health <= 0.0f) {
        Scr_Error(va(VEH_TURRET_HEALTH_ERROR));
    }
    if (vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] ==
        ENTITYNUM_NONE) {
        return;
    }

    ent->s.weapon = (uint8_t)BG_GetWeaponIndexForName(vehicleInfo->turretWeapon);
    if (ent->s.weapon == 0) {
        Scr_Error(va(VEH_TURRET_NO_WEAPON_ERROR, SL_ConvertToString(ent->targetname)));
    }
    muzzle.weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);

    if (muzzle.weaponInfo->weaponType != WEAPTYPE_BULLET &&
        muzzle.weaponInfo->weaponType != WEAPTYPE_PROJECTILE) {
        Scr_Error(va(VEH_TURRET_WEAPON_TYPE_ERROR));
    }
    if (vehicleState->primaryTurretTagIndex < 0) {
        Scr_Error(va(VEH_TURRET_NO_BARREL_ERROR,
                     SL_ConvertToString(ent->targetname)));
    }

    G_DObjGetWorldBoneIndexMatrix(
        ent, vehicleState->primaryTurretTagIndex, &barrelMatrix);

    {
        attacker = &g_entities[vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER]];
        if (vehicleInfo->primaryDualFlash) {
            flashCount = 2;
            flashStart = vehicleState->primaryFlashSelector ? flashCount : 0;
            fireEvent = vehicleState->primaryFlashSelector ? EV_FIRE_QUADBARREL_2 : EV_FIRE_QUADBARREL_1;
        } else {
            flashCount = 1;
            flashStart = 0;
            fireEvent = EV_FIRE_WEAPON;
        }

        {
            for (flash = 0; flash < flashCount; flash++) {
                tagIndex = flashStart + flash;
                if (!G_DObjGetWorldTagMatrix(ent, vehiclePrimaryFlashTagNames[tagIndex], &tagMatrix)) {
                    G_Printf(va(VEH_TURRET_NO_FLASH_WARNING, vehiclePrimaryFlashTagNames[tagIndex], SL_ConvertToString(ent->targetname)));
                }

                if (ent->passEntityNum != ENTITYNUM_NONE && flashCount == 1 &&
                    vehicleState->turretMuzzleBackActive == 0) {
                    muzzle.extraVector[0] = vehicleState->motionControl[0] - tagMatrix.origin[0];
                    muzzle.extraVector[1] = vehicleState->motionControl[1] - tagMatrix.origin[1];
                    muzzle.extraVector[2] = vehicleState->motionControl[2] - tagMatrix.origin[2];
                    VectorNormalize(muzzle.extraVector);
                    vectoangles(tagMatrix.axis[0], tagAngles);
                    vectoangles(muzzle.extraVector, targetAngles);
                    AnglesSubtract(tagAngles, targetAngles, deltaAngles);
                    deltaAngles[0] = VEH_ACCEL_CLAMP(deltaAngles[0], -VEH_TURRET_AIM_PITCH_CLAMP, VEH_TURRET_AIM_PITCH_CLAMP);
                    deltaAngles[1] = VEH_ACCEL_CLAMP(deltaAngles[1], -VEH_TURRET_AIM_YAW_CLAMP, VEH_TURRET_AIM_YAW_CLAMP);
                    deltaAngles[2] = 0.0f;
                    AnglesSubtract(tagAngles, deltaAngles, tagAngles);
                    AngleVectors(tagAngles, muzzle.extraVector, NULL, NULL);
                } else {
                    muzzle.extraVector[0] = tagMatrix.axis[0][0];
                    muzzle.extraVector[1] = tagMatrix.axis[0][1];
                    muzzle.extraVector[2] = tagMatrix.axis[0][2];
                }

                muzzle.forward[0] = muzzle.extraVector[0];
                muzzle.forward[1] = muzzle.extraVector[1];
                muzzle.forward[2] = muzzle.extraVector[2];
                muzzle.right[0] = tagMatrix.axis[1][0];
                muzzle.right[1] = tagMatrix.axis[1][1];
                muzzle.right[2] = tagMatrix.axis[1][2];
                muzzle.up[0] = tagMatrix.axis[2][0];
                muzzle.up[1] = tagMatrix.axis[2][1];
                muzzle.up[2] = tagMatrix.axis[2][2];
                if (vehicleState->turretMuzzleBackActive) {
                    muzzle.origin[0] = (double)(-vehicleState->turretMuzzleBackDistance) * muzzle.extraVector[0] + tagMatrix.origin[0];
                    muzzle.origin[1] = (double)(-vehicleState->turretMuzzleBackDistance) * muzzle.extraVector[1] + tagMatrix.origin[1];
                    muzzle.origin[2] = (double)(-vehicleState->turretMuzzleBackDistance) * muzzle.extraVector[2] + tagMatrix.origin[2];
                } else {
                    muzzle.origin[0] = tagMatrix.origin[0];
                    muzzle.origin[1] = tagMatrix.origin[1];
                    muzzle.origin[2] = tagMatrix.origin[2];
                }

                if (muzzle.weaponInfo->weaponType == WEAPTYPE_BULLET) {
                    float spread = (float)rand() / VEH_RANDOM_CARDINALITY * muzzle.weaponInfo->maxSpread + muzzle.weaponInfo->hipSpreadStandMin;
                    bulletHit = Bullet_Fire(attacker, spread, muzzle.weaponInfo->flameDamage, &muzzle, ent);
                } else {
                    Weapon_Artillery_Fire(ent, 0.0f, &muzzle);
                }
            }
        }

        if (muzzle.weaponInfo->weaponType == WEAPTYPE_BULLET) {
            int eventParm = !bulletHit * VEH_EVENT_MISS_FLAG | ent->s.weapon;
            G_AddEvent(ent, fireEvent, eventParm);
        } else {
            G_AddEvent(ent, fireEvent, 0);
        }

        impulse[0] = -barrelMatrix.axis[0][0];
        impulse[1] = -barrelMatrix.axis[0][1];
        impulse[2] = -barrelMatrix.axis[0][2];
        VEH_UpdateScriptedInput(ent, impulse, VEH_TURRET_SCRIPTED_INPUT_SCALE, 0.0f, 0.0f);

        vehicleState->primaryFireTime = muzzle.weaponInfo->fireTime;
        vehicleState->primaryFlashSelector =
            vehicleState->primaryFlashSelector == 0;
    }
}

/* ------------------------------------------------------------------ */
/*  0x8f57e  CMD_VEH_FireAltTurret                                    */
/* ------------------------------------------------------------------ */

void CMD_VEH_FireAltTurret(uint32_t scriptObject)
{
    gentity_t *attacker;

    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    weapon_muzzle_t muzzle;
    DObjSkelMat tagMatrix;
    vec3_t tagAngles, targetAngles, deltaAngles;
    qboolean bulletHit = qfalse;

    if (ent->health <= 0.0f) {
        Scr_Error(va(VEH_TURRET_HEALTH_ERROR));
    }
    if (vehicleState->altOverheating != 0 ||
        vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER] == ENTITYNUM_NONE) {
        return;
    }

    ent->s.weapon = (uint8_t)BG_GetWeaponIndexForName(vehicleInfo->turretAltWeapon);
    if (ent->s.weapon == 0) {
        Scr_Error(va(VEH_TURRET_NO_WEAPON_ERROR, SL_ConvertToString(ent->targetname)));
    }
    muzzle.weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);

    if (muzzle.weaponInfo->weaponType != WEAPTYPE_BULLET &&
        muzzle.weaponInfo->weaponType != WEAPTYPE_PROJECTILE) {
        Scr_Error(va(VEH_TURRET_WEAPON_TYPE_ERROR));
    }
    if (vehicleState->primaryAltTurretTagIndex < 0) {
        Scr_Error(va(VEH_TURRET_NO_BARREL_ERROR,
                     SL_ConvertToString(ent->targetname)));
    }

    G_DObjGetWorldBoneIndexMatrix(
        ent, vehicleState->primaryAltTurretTagIndex, &tagMatrix);

    attacker = &g_entities[vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_DRIVER]];
    if (attacker->client != NULL &&
        attacker->client->sessionState == VEH_CLIENT_SESSION_STATE_SPECTATOR) {
        return;
    }

    {
        int flash = 0;
        for (; flash < 1; flash++) {
            if (!G_DObjGetWorldTagMatrix(ent, vehicleAltFireTagNames[flash], &tagMatrix)) {
                G_Printf(va(VEH_TURRET_NO_FLASH_WARNING, vehicleAltFireTagNames[flash], SL_ConvertToString(ent->targetname)));
            }

            if (ent->passEntityNum != ENTITYNUM_NONE && vehicleState->turretMuzzleBackActive == 0) {
                muzzle.extraVector[0] = vehicleState->motionControl[0] - tagMatrix.origin[0];
                muzzle.extraVector[1] = vehicleState->motionControl[1] - tagMatrix.origin[1];
                muzzle.extraVector[2] = vehicleState->motionControl[2] - tagMatrix.origin[2];
                VectorNormalize(muzzle.extraVector);
                vectoangles(tagMatrix.axis[0], tagAngles);
                vectoangles(muzzle.extraVector, targetAngles);
                deltaAngles[0] = AngleSubtract(tagAngles[0], targetAngles[0]);
                deltaAngles[1] = AngleSubtract(tagAngles[1], targetAngles[1]);
                if (deltaAngles[0] < -VEH_TURRET_AIM_PITCH_CLAMP) {
                    deltaAngles[0] = -VEH_TURRET_AIM_PITCH_CLAMP;
                } else if (deltaAngles[0] > VEH_TURRET_AIM_PITCH_CLAMP) {
                    deltaAngles[0] = VEH_TURRET_AIM_PITCH_CLAMP;
                }
                if (deltaAngles[1] < -VEH_TURRET_AIM_YAW_CLAMP) {
                    deltaAngles[1] = -VEH_TURRET_AIM_YAW_CLAMP;
                } else if (deltaAngles[1] > VEH_TURRET_AIM_YAW_CLAMP) {
                    deltaAngles[1] = VEH_TURRET_AIM_YAW_CLAMP;
                }
                tagAngles[0] = AngleSubtract(tagAngles[0], deltaAngles[0]);
                tagAngles[1] = AngleSubtract(tagAngles[1], deltaAngles[1]);
                AngleVectors(tagAngles, muzzle.extraVector, NULL, NULL);
            } else {
                muzzle.extraVector[0] = tagMatrix.axis[0][0];
                muzzle.extraVector[1] = tagMatrix.axis[0][1];
                muzzle.extraVector[2] = tagMatrix.axis[0][2];
            }

            muzzle.forward[0] = muzzle.extraVector[0];
            muzzle.forward[1] = muzzle.extraVector[1];
            muzzle.forward[2] = muzzle.extraVector[2];
            muzzle.right[0] = tagMatrix.axis[1][0];
            muzzle.right[1] = tagMatrix.axis[1][1];
            muzzle.right[2] = tagMatrix.axis[1][2];
            muzzle.up[0] = tagMatrix.axis[2][0];
            muzzle.up[1] = tagMatrix.axis[2][1];
            muzzle.up[2] = tagMatrix.axis[2][2];
            if (vehicleState->turretMuzzleBackActive) {
                muzzle.origin[0] = (double)(-vehicleState->turretMuzzleBackDistance) * muzzle.extraVector[0] + tagMatrix.origin[0];
                muzzle.origin[1] = (double)(-vehicleState->turretMuzzleBackDistance) * muzzle.extraVector[1] + tagMatrix.origin[1];
                muzzle.origin[2] = (double)(-vehicleState->turretMuzzleBackDistance) * muzzle.extraVector[2] + tagMatrix.origin[2];
            } else {
                muzzle.origin[0] = tagMatrix.origin[0];
                muzzle.origin[1] = tagMatrix.origin[1];
                muzzle.origin[2] = tagMatrix.origin[2];
            }

            if (muzzle.weaponInfo->weaponType == WEAPTYPE_BULLET) {
                float spread = (float)rand() / VEH_RANDOM_CARDINALITY * muzzle.weaponInfo->maxSpread + muzzle.weaponInfo->hipSpreadStandMin;
                bulletHit = Bullet_Fire(attacker, spread, muzzle.weaponInfo->flameDamage, &muzzle, ent);
                vehicleState->altHeat += muzzle.weaponInfo->turretHeatPerShot;
            } else {
                Weapon_Artillery_Fire(ent, 0.0f, &muzzle);
            }
        }
    }

    if (muzzle.weaponInfo->weaponType == WEAPTYPE_BULLET) {
        G_AddEvent(ent, EV_FIRE_WEAPONB, !bulletHit * VEH_EVENT_MISS_FLAG | ent->s.weapon);
    } else {
        G_AddEvent(ent, EV_FIRE_WEAPONB, 0);
    }
    vehicleState->altFireTime = muzzle.weaponInfo->fireTime;
    vehicleState->altWeaponSoundTime = VEH_WEAPON_SOUND_TIME_MS;
}

/* ------------------------------------------------------------------ */
/*  0x8fc7a  G_VEH_FireGunner                                         */
/* ------------------------------------------------------------------ */

void G_VEH_FireGunner(uint32_t scriptObject, qboolean ignoreReady)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;
    const vehicleInfo_t *vehicleInfo = &g_vehicleInfoTable[vehicleState->typeIndex];
    weapon_muzzle_t muzzle;
    DObjSkelMat tagMatrix;
    gentity_t *attacker;
    qboolean bulletHit = qfalse;

    if (!ignoreReady) {
        if (ent->health <= 0.0f) {
            Scr_Error(va(VEH_TURRET_HEALTH_ERROR));
        }
    }

    if (!ignoreReady &&
        (vehicleState->gunnerOverheating != 0 ||
         vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_GUNNER] ==
             ENTITYNUM_NONE)) {
        return;
    }

    ent->s.weapon = (uint8_t)BG_GetWeaponIndexForName(vehicleInfo->turretGunnerWeapon);
    if (ent->s.weapon == 0) {
        Scr_Error(va(VEH_TURRET_NO_WEAPON_ERROR, SL_ConvertToString(ent->targetname)));
    }
    muzzle.weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);

    if (muzzle.weaponInfo->weaponType != WEAPTYPE_BULLET &&
        muzzle.weaponInfo->weaponType != WEAPTYPE_PROJECTILE) {
        Scr_Error(va(VEH_TURRET_WEAPON_TYPE_ERROR));
    }
    if (vehicleState->gunnerTurretTagIndex < 0) {
        Scr_Error(va(VEH_GUNNER_NO_BARREL_ERROR,
                     SL_ConvertToString(ent->targetname)));
    }

    G_DObjGetWorldBoneIndexMatrix(
        ent, vehicleState->gunnerTurretTagIndex, &tagMatrix);

    if (!ignoreReady) {
        attacker = &g_entities[vehicleState->passengerEntityNums[VEH_PASSENGER_SLOT_GUNNER]];
        if (attacker->client != NULL && attacker->client->sessionState == VEH_CLIENT_SESSION_STATE_SPECTATOR) {
            return;
        }
    } else {
        attacker = &g_entities[0];
    }

    if (!G_DObjGetWorldTagMatrix(ent, vehicleSecondaryFlashTagNames[0], &tagMatrix)) {
        G_Printf(va(VEH_TURRET_NO_FLASH_WARNING, vehicleSecondaryFlashTagNames[0], SL_ConvertToString(ent->targetname)));
    }

    muzzle.extraVector[0] = tagMatrix.axis[0][0];
    muzzle.extraVector[1] = tagMatrix.axis[0][1];
    muzzle.extraVector[2] = tagMatrix.axis[0][2];
    muzzle.forward[0] = muzzle.extraVector[0];
    muzzle.forward[1] = muzzle.extraVector[1];
    muzzle.forward[2] = muzzle.extraVector[2];
    muzzle.right[0] = tagMatrix.axis[1][0];
    muzzle.right[1] = tagMatrix.axis[1][1];
    muzzle.right[2] = tagMatrix.axis[1][2];
    muzzle.up[0] = tagMatrix.axis[2][0];
    muzzle.up[1] = tagMatrix.axis[2][1];
    muzzle.up[2] = tagMatrix.axis[2][2];
    if (vehicleState->turretMuzzleBackActive) {
        {
            int axis = 0;
            for (; axis < 3; axis++) {
                const float back = -vehicleState->turretMuzzleBackDistance;
                muzzle.origin[axis] = back * tagMatrix.axis[0][axis] + tagMatrix.origin[axis];
            }
        }
    } else {
        muzzle.origin[0] = tagMatrix.origin[0];
        muzzle.origin[1] = tagMatrix.origin[1];
        muzzle.origin[2] = tagMatrix.origin[2];
    }

    if (muzzle.weaponInfo->weaponType == WEAPTYPE_BULLET) {
        float spread = (float)rand() / VEH_RANDOM_CARDINALITY * (double)muzzle.weaponInfo->maxSpread + muzzle.weaponInfo->hipSpreadStandMin;
        bulletHit = Bullet_Fire(attacker, spread, muzzle.weaponInfo->flameDamage, &muzzle, ent);
        vehicleState->gunnerHeat += muzzle.weaponInfo->turretHeatPerShot;
    } else {
        Weapon_Artillery_Fire(ent, 0.0f, &muzzle);
    }

    if (muzzle.weaponInfo->weaponType == WEAPTYPE_BULLET) {
        G_AddEvent(ent, EV_FIRE_WEAPONC, !bulletHit * VEH_EVENT_MISS_FLAG | ent->s.weapon);
    } else {
        G_AddEvent(ent, EV_FIRE_WEAPONC, 0);
    }
    vehicleState->gunnerFireTime = muzzle.weaponInfo->fireTime;
    vehicleState->gunnerWeaponSoundTime = VEH_WEAPON_SOUND_TIME_MS;
}

/* ------------------------------------------------------------------ */
/*  0x901b0  CMD_VEH_FireGunner                                       */
/* ------------------------------------------------------------------ */

void CMD_VEH_FireGunner(uint32_t scriptObject)
{
    G_VEH_FireGunner(scriptObject, qfalse);
}

/* ------------------------------------------------------------------ */
/*  0x901db  CMD_VEH_IsTurretReady                                    */
/* ------------------------------------------------------------------ */

void CMD_VEH_IsTurretReady(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    if (ent->activeState != VEH_COLLISION_MODE_ALT_TRACE) {
        Scr_Error(va(VEH_PLAYER_CONTROLLED_VEHICLE_ERROR));
    }
    if (vehicleState->primaryFireTime <= 0) {
        Scr_AddInt(qtrue);
    } else {
        Scr_AddInt(qfalse);
    }
}

/* ------------------------------------------------------------------ */
/*  0x90255  CMD_VEH_GetFireTime                                      */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetFireTime(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    if (ent->activeState != VEH_COLLISION_MODE_ALT_TRACE) {
        Scr_Error(va(VEH_PLAYER_CONTROLLED_VEHICLE_ERROR));
    }
    Scr_AddInt(vehicleState->primaryFireTime);
}

/* ------------------------------------------------------------------ */
/*  0x902ba  CMD_VEH_GetAltHeat                                       */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetAltHeat(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    Scr_AddFloat(vehicleState->altHeat);
}

/* ------------------------------------------------------------------ */
/*  0x902fd  CMD_VEH_GetAltOverheating                                */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetAltOverheating(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    Scr_AddInt(vehicleState->altOverheating);
}

/* ------------------------------------------------------------------ */
/*  0x90340  CMD_VEH_GetGunnerOverheating                             */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetGunnerOverheating(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    Scr_AddInt(vehicleState->gunnerOverheating);
}

/* ------------------------------------------------------------------ */
/*  0x90383  CMD_VEH_GetGunnerHeat                                    */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetGunnerHeat(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vehicle_state_t *vehicleState = (vehicle_state_t *)ent->vehicle;

    Scr_AddFloat(vehicleState->gunnerHeat);
}

/* ------------------------------------------------------------------ */
/*  0x903c6  CMD_VEH_GetDismountSpot                                  */
/* ------------------------------------------------------------------ */

void CMD_VEH_GetDismountSpot(uint32_t scriptObject)
{
    gentity_t *ent = VEH_GetEntity((int)scriptObject);
    vec3_t dismountMins = { -15.0f, -15.0f, 15.0f };
    vec3_t dismountMaxs = { 15.0f, 15.0f, 70.0f };
    vec3_t dismountOrigin = {
        ent->currentOrigin[0],
        ent->currentOrigin[1],
        ent->currentOrigin[2]
    };

    if (VEH_FindValidDismountSpot(ent, ent->currentOrigin, dismountMins,
                                  dismountMaxs, dismountOrigin, 0)) {
        Scr_AddVector(dismountOrigin);
    } else {
        Scr_AddVector(ent->currentOrigin);
    }
}

/* ------------------------------------------------------------------ */
/*  0x9048f  G_PlayerVehiclePositionAndBlend                          */
/* ------------------------------------------------------------------ */

/* Windows 0x4c8e0..0x4d32a: seat/type branches own all animation side effects;
 * the tag axes are copied once before the nine position updates and angle calls. */
qboolean G_PlayerVehiclePositionAndBlend(gentity_t *player)
{
    clientInfo_t *clientInfo;
    gentity_t *vehicleEnt;
    const char *tagName;
    const float *tagOffset;
    int vehicleType;
    int vehiclePosition;
    DObjSkelMat tagMatrix;
    axis_t axis;
    XAnimTree *animTree;
    scr_anim_t rootAnim, topAnim, centerAnim, leanAnim;
    XAnim *anims;
    const bg_anim_slot_t *legs;
    int topCount, childCount, childIndex;
    float delta, blendRate, centerWeight;
    float leanWeight, lean;

    if (player->s.vehicleEntityNum < VEH_PHYSICS_CLIENT_COUNT ||
        player->s.vehicleEntityNum == ENTITYNUM_NONE) {
        return qfalse;
    }

    vehiclePosition = player->client->ps.vehiclePosition;
    if (vehiclePosition <= 0 || vehiclePosition >= VEH_PASSENGER_SLOT_COUNT) {
        return qfalse;
    }

    clientInfo = &bgs.clientinfo[player->s.clientNum];
    vehicleEnt = &g_entities[player->passEntityNum];

    legs = (const bg_anim_slot_t *)&clientInfo->legsYawAngle;
    if (legs->animationWord != 0 &&
        legs->animation != NULL &&
        (legs->animation->flags & BG_ANIM_ENTRY_TURRET) != 0) {
        if ((vehiclePosition == VEH_PASSENGER_SLOT_DRIVER || vehiclePosition == VEH_PLAYER_BLEND_LEAN_PASSENGER_SLOT) &&
            vehicleEnt->s.vehicleType == VEHICLE_TYPE_4_WHEEL) {
            lean = vehicleEnt->s.clientInfoLeanFraction;

            animTree = clientInfo->animTree;

            anims = bgs.animationTable.animTreeHandle;
            rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
            rootAnim.animIndex = (uint16_t)(legs->animationWord & ~ANIM_TOGGLEBIT);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            topCount = trap_XAnimGetNumChildren(rootAnim);
            if (topCount == 0) {
                Com_Error(ERR_DROP, VEH_PLAYER_BLEND_ANIM_CHILD_ERROR, trap_XAnimGetAnimName(rootAnim));
            }
            childIndex = topCount / 2;
            topAnim = trap_XAnimGetChildAt(rootAnim, childIndex);
            childCount = trap_XAnimGetNumChildren(topAnim);
            if (childCount == 0) {
                Com_Error(ERR_DROP, VEH_PLAYER_BLEND_ANIM_CHILD_ERROR, trap_XAnimGetAnimName(topAnim));
            }
            childIndex = childCount / 2;
            centerAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            if (lean > 0.0f) {
                const float scaled = lean / VEH_PLAYER_BLEND_LEAN_YAW_LIMIT;
                leanWeight = scaled < 1.0f ? scaled : 1.0f;
                childIndex = childCount - 1;
                leanAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            } else if (lean < 0.0f) {
                const double scaled = fabs((double)lean) / VEH_PLAYER_BLEND_LEAN_YAW_LIMIT;
                leanWeight = scaled < 1.0 ? scaled : 1.0;
                childIndex = 0;
                leanAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            } else {
                leanWeight = 0.0f;
                leanAnim = trap_XAnimGetChildAt(topAnim, 0);
            }
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);

            centerWeight = 1.0f - leanWeight;
            delta = (float)fabs(trap_XAnimGetWeight(animTree, centerAnim) - centerWeight);
            blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
            trap_XAnimSetGoalWeight(animTree, centerAnim, centerWeight, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            if (leanWeight != 0.0f) {
                delta = (float)fabs(trap_XAnimGetWeight(animTree, leanAnim) - leanWeight);
                blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
                trap_XAnimSetGoalWeight(animTree, leanAnim, leanWeight, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            }
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, topAnim) - 1.0f);
            blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
        } else if (vehiclePosition == VEH_PASSENGER_SLOT_GUNNER && vehicleEnt->s.vehicleType == VEHICLE_TYPE_4_WHEEL) {
            animTree = clientInfo->animTree;

            anims = bgs.animationTable.animTreeHandle;
            rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
            rootAnim.animIndex = (uint16_t)(legs->animationWord & ~ANIM_TOGGLEBIT);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            topCount = trap_XAnimGetNumChildren(rootAnim);
            if (topCount == 0) {
                Com_Error(ERR_DROP, VEH_PLAYER_BLEND_ANIM_CHILD_ERROR, trap_XAnimGetAnimName(rootAnim));
            }
            childIndex = topCount / 2;
            topAnim = trap_XAnimGetChildAt(rootAnim, childIndex);
            childCount = trap_XAnimGetNumChildren(topAnim);
            if (childCount == 0) {
                Com_Error(ERR_DROP, VEH_PLAYER_BLEND_ANIM_CHILD_ERROR, trap_XAnimGetAnimName(topAnim));
            }
            childIndex = childCount / 2;
            centerAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, centerAnim) - 1.0f);
            blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, topAnim) - 1.0f);
            blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
        } else if (vehicleEnt->s.vehicleType == VEHICLE_TYPE_ARTILLERY) {
            animTree = clientInfo->animTree;

            anims = bgs.animationTable.animTreeHandle;
            rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
            rootAnim.animIndex = (uint16_t)(legs->animationWord & ~ANIM_TOGGLEBIT);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            topCount = trap_XAnimGetNumChildren(rootAnim);
            if (topCount == 0) {
                Com_Error(ERR_DROP, VEH_PLAYER_BLEND_ANIM_CHILD_ERROR, trap_XAnimGetAnimName(rootAnim));
            }
            childIndex = topCount / 2;
            topAnim = trap_XAnimGetChildAt(rootAnim, childIndex);
            childCount = trap_XAnimGetNumChildren(topAnim);
            if (childCount == 0) {
                Com_Error(ERR_DROP, VEH_PLAYER_BLEND_ANIM_CHILD_ERROR, trap_XAnimGetAnimName(topAnim));
            }
            childIndex = childCount / 2;
            centerAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, centerAnim) - 1.0f);
            blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, topAnim) - 1.0f);
            blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
        } else if (vehicleEnt->s.vehicleType == VEHICLE_TYPE_TANK && vehiclePosition == VEH_PASSENGER_SLOT_GUNNER) {
            animTree = clientInfo->animTree;

            anims = bgs.animationTable.animTreeHandle;
            rootAnim.treeIndex = Scr_GetAnimsIndex(anims);
            rootAnim.animIndex = (uint16_t)(legs->animationWord & ~ANIM_TOGGLEBIT);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            topCount = trap_XAnimGetNumChildren(rootAnim);
            if (topCount == 0) {
                Com_Error(ERR_DROP, VEH_PLAYER_BLEND_ANIM_CHILD_ERROR, trap_XAnimGetAnimName(rootAnim));
            }
            childIndex = topCount / 2;
            topAnim = trap_XAnimGetChildAt(rootAnim, childIndex);
            childCount = trap_XAnimGetNumChildren(topAnim);
            if (childCount == 0) {
                Com_Error(ERR_DROP, VEH_PLAYER_BLEND_ANIM_CHILD_ERROR, trap_XAnimGetAnimName(topAnim));
            }
            childIndex = childCount / 2;
            centerAnim = trap_XAnimGetChildAt(topAnim, childIndex);
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            trap_XAnimClearTreeGoalWeightsStrict(animTree, rootAnim, 0.0f);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, centerAnim) - 1.0f);
            blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
            trap_XAnimSetGoalWeight(animTree, centerAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, 1.0f, 1.0f, 0, 0);
            delta = (float)fabs(trap_XAnimGetWeight(animTree, topAnim) - 1.0f);
            blendRate = delta * VEH_PLAYER_BLEND_RATE_SCALE;
            trap_XAnimSetGoalWeight(animTree, topAnim, 1.0f, blendRate > 0 ? 1.0f / blendRate : 0, 1.0f, 0, 0);
        }
    }

    tagName = BG_GetVehiclePosTag(player->client->ps.vehiclePosition);
    if (G_DObjGetWorldTagMatrix(vehicleEnt, tagName, &tagMatrix) == 0) {
        Com_Printf(VEH_PLAYER_BLEND_TAG_FAIL_WARNING, tagName);
        return qfalse;
    }

    axis[0][0] = tagMatrix.axis[0][0];
    axis[0][1] = tagMatrix.axis[0][1];
    axis[0][2] = tagMatrix.axis[0][2];
    axis[1][0] = tagMatrix.axis[1][0];
    axis[1][1] = tagMatrix.axis[1][1];
    axis[1][2] = tagMatrix.axis[1][2];
    axis[2][0] = tagMatrix.axis[2][0];
    axis[2][1] = tagMatrix.axis[2][1];
    axis[2][2] = tagMatrix.axis[2][2];
    player->client->ps.psOrigin[0] = tagMatrix.origin[0];
    player->client->ps.psOrigin[1] = tagMatrix.origin[1];
    player->client->ps.psOrigin[2] = tagMatrix.origin[2];

    vehicleType = vehicleEnt->s.vehicleType;
    tagOffset = BG_GetVehiclePosOffset((vehicle_type_t)vehicleType, player->client->ps.vehiclePosition);
    /* 0x916e1..0x91837: nine separate += stores, one rounded store per
     * axis term (offset component groups of three), not three collapsed
     * dot products. */
    player->client->ps.psOrigin[0] += tagMatrix.axis[0][0] * tagOffset[0];
    player->client->ps.psOrigin[1] += tagMatrix.axis[0][1] * tagOffset[0];
    player->client->ps.psOrigin[2] += tagMatrix.axis[0][2] * tagOffset[0];
    player->client->ps.psOrigin[0] += tagMatrix.axis[1][0] * tagOffset[1];
    player->client->ps.psOrigin[1] += tagMatrix.axis[1][1] * tagOffset[1];
    player->client->ps.psOrigin[2] += tagMatrix.axis[1][2] * tagOffset[1];
    player->client->ps.psOrigin[0] += tagMatrix.axis[2][0] * tagOffset[2];
    player->client->ps.psOrigin[1] += tagMatrix.axis[2][1] * tagOffset[2];
    player->client->ps.psOrigin[2] += tagMatrix.axis[2][2] * tagOffset[2];

    BG_PlayerStateToEntityState(&player->client->ps, &player->s, qtrue);
    player->currentOrigin[0] = player->client->ps.psOrigin[0];
    player->currentOrigin[1] = player->client->ps.psOrigin[1];
    player->currentOrigin[2] = player->client->ps.psOrigin[2];
    AxisToAngles(axis, player->currentAngles);
    AxisToAngles(axis, clientInfo->turretOverrideAngles);
    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x918e2  script_vehicle_owner_enable                              */
/* ------------------------------------------------------------------ */

void script_vehicle_owner_enable(gentity_t *ent)
{
    gentity_t *owner = ent->vehicleOwner;

    if (owner != NULL && owner->client != NULL &&
        (ent->svFlags & VEH_OWNER_ICON_SVFLAG_LINKED) == 0) {
        ent->s.pos.trBase[0] = ent->currentOrigin[0];
        ent->s.pos.trBase[1] = ent->currentOrigin[1];
        ent->s.pos.trBase[2] = ent->currentOrigin[2];
        ent->tempClientNumFc = owner->s.number;
        ent->svFlags |= VEH_OWNER_ICON_SVFLAG_LINKED;
        /*
         * Owner-icon entities reuse entity-state time for the rounded absolute
         * expiry time.
         */
        /* Windows 0x4d35e..0x4d398: multiply by the float scale, add the
         * integer clock with FIADD, and truncate the live sum through _ftol2. */
        ent->s.time = (int)(ent->ownerIconDelaySeconds * VEH_OWNER_ICON_TIME_SCALE + level.time);
        /*
         * Owner-icon entities write enemyScanRadius as a float at gentity_t+0x0d8,
         * reusing the player client-info lean-fraction word.
         */
        ent->s.clientInfoLeanFraction = (float)ent->enemyScanRadius;
        trap_LinkEntity(ent);
    }

    ent->nextthink = level.time + VEH_OWNER_ICON_DELAY_MS;
}

/* ------------------------------------------------------------------ */
/*  0x919fd  SP_script_vehicle_owner_icon                             */
/* ------------------------------------------------------------------ */

void SP_script_vehicle_owner_icon(gentity_t *ent)
{
    ent->s.eType = ET_VEHICLE_OWNER_ICON;
    ent->think = script_vehicle_owner_enable;
    ent->nextthink = level.time + VEH_OWNER_ICON_DELAY_MS;
}
