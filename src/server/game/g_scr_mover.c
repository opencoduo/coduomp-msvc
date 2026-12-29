/*
 * Retail game g_scr_mover translation unit (0x2003dad0..0x2003f020): functions in
 * retail address order. A C unit (/TP to).
 */
#include <stdint.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "recovered_game.h"
#include "reference_crt.h"
#include "qcommon/info.h"
#include "game_globals.h"
#include "level_locals.h"
#include "scr_vm.h"
#include "g_syscalls.h"
#include "bg_state.h"
#include "qcommon/com_sprintf.h"
#include "qcommon/q_string.h"
#include "qcommon/com_parse.h"
#include "bg/bg_player_state.h"

/* ---- declarations of the former script_builtins.c ---- */
typedef struct script_entity_field_s script_entity_field_t;
typedef void (*script_entity_field_setter_t)(gentity_t *ent,
                                              uint32_t fieldIndex);

typedef struct script_spawn_entry_s {
    const char *classname;
    void (*spawn)(gentity_t *ent);
} script_spawn_entry_t;

struct script_entity_field_s {
    const char *name;
    size_t offset;
    script_spawn_field_type_t type;
    script_entity_field_setter_t setter;
};

typedef struct script_function_s {
    const char *name;
    script_function_callback_t callback;
    int32_t developerOnly;
} script_function_t;

#define SCRIPT_IPRINTLN_COMMAND "f"
#define SCRIPT_IPRINTLN_BOLD_COMMAND "g"
#define SCRIPT_LOCALIZED_SEPARATOR '\x14'
#define SCRIPT_PLAIN_SEPARATOR '\x15'
#define SCRIPT_ESCAPE_CHAR '\x16'
#define SCRIPT_PLAYER_NAME_MESSAGE_FORMAT "%s^7"
#define SCRIPT_MESSAGE_CONTROL_FIRST 1
#define SCRIPT_MESSAGE_CONTROL_LAST 31
#define SCRIPT_MESSAGE_ASCII_LIMIT 127
#define SCRIPT_DEBUG_DEFAULT_SCALE 1.0f
#define SCRIPT_DEBUG_DEFAULT_DEPTH_TEST 0
#define SCRIPT_DEBUG_LINE_DURATION 0
#define SCRIPT_WEAPON_NONE "none"
#define SCRIPT_EMPTY_STRING ""
#define BULLETTRACE_MASK MASK_BULLETTRACE
#define BULLETTRACE_CHARACTER_CONTENTS CONTENTS_BODY
#define GRENADE_EXPLOSION_TEMP_EVENT EV_PROJECTILE_EXPLODE
#define GRENADE_EXPLOSION_TEMP_DC_VALUE 0
#define GRENADE_EXPLOSION_TRACE_DROP 17.0f
#define GRENADE_EXPLOSION_TRACE_CONTENTS MASK_GRENADE_TRACE
#define SCRIPT_SPAWN_ERROR_FORMAT "unable to spawn \"%s\" entity"
#define SCRIPT_PRECACHE_TURRET_INIT_ERROR      "precacheTurret must be called before any wait statements in the level script\n"
#define OBITUARY_TEMP_EVENT EV_OBITUARY
#define OBITUARY_TEMP_FLAG 0x00000008u
#define OBITUARY_MOD_EVENT_FLAG 0x80
#define POSITION_TELEFRAG_MAX_ENTITIES 1024
#define POSITION_TELEFRAG_PLAYER_CONTENTS CONTENTS_BODY
/*
 * The second pass is observed as contents mask 0x80 plus s.eType == 12.
 * The console entity-list path names value 12 ET_VEHICLE; no separate global
 * player-corpse entity enum has been recovered from the game module.
 */
#define POSITION_TELEFRAG_SECONDARY_CONTENTS CONTENTS_TELEFRAG_BLOCKER
#define POSITION_TELEFRAG_SECONDARY_ENTITY_TYPE ET_VEHICLE
#define SCRIPT_MENU_CONFIGSTRING_BASE CS_SCRIPTMENUS
#define SCRIPT_MENU_CONFIGSTRING_COUNT CS_SCRIPTMENUS_COUNT
#define STATUS_ICON_CONFIGSTRING_BASE CS_STATUS_ICONS
#define STATUS_ICON_CONFIGSTRING_COUNT CS_STATUS_ICONS_COUNT
#define HEAD_ICON_CONFIGSTRING_BASE CS_HEAD_ICONS
#define HEAD_ICON_CONFIGSTRING_COUNT CS_HEAD_ICONS_COUNT
#define SCRIPT_PI 3.141592653589793f /* Windows float32 0x40490fdb */
#define SCRIPT_HALF_CIRCLE_DEGREES_FLOAT 180.0f /* original float32 0x43340000 */
#define RELIABLE_SERVER_COMMAND 1
#define SCRIPT_SECONDS_TO_MILLISECONDS 1000.0f
#define SCRIPT_MUSIC_PLAY_COMMAND "o %s"
#define SCRIPT_MUSIC_STOP_COMMAND "p %i"
#define SCRIPT_SOUNDFADE_COMMAND "q %f %i\n"
#define SCRIPT_AMBIENT_CONFIGSTRING CS_AMBIENT
#define SCRIPT_AMBIENT_PLAY_CONFIGSTRING "n\\%s\\t\\%i"
#define SCRIPT_AMBIENT_STOP_CONFIGSTRING "t\\%i"
#define UNRELIABLE_SERVER_COMMAND 0
#define SCRIPT_REWINDFX_COMMAND "F %d"
#define SCRIPT_REWINDFX_TIME_SCALE 1000
#define SCRIPT_ATMOS_DEFAULT "-1"
#define SCRIPT_FX_CONFIGSTRING_BASE CS_EFFECTS
#define SCRIPT_LOADFX_ERROR      "loadFx must be called before any wait statements in the gametype or level "      "script, or on an already loaded effect\n"
#define SCRIPT_REWINDFX_USAGE "USAGE: rewindfx <entity> <time>"
#define SCRIPT_PLAYFX_USAGE      "USAGE: playFx <effect id from loadFx> <vector position of effect> "      "<optional forward vector>"
#define SCRIPT_PLAYFX_UNLOADED "not successfully loaded"
#define SCRIPT_PLAYFX_ZERO_FORWARD      "playFx called with (0 0 0) forward direction (effect = %s)\n"
#define SCRIPT_FX_TAG_CONFIGSTRING_BASE CS_FX
#define SCRIPT_FX_TAG_CONFIGSTRING_COUNT CS_FX_COUNT
#define SCRIPT_FX_ID_MAX 79
#define SCRIPT_PLAYFXONTAG_USAGE      "USAGE: playFxOnTag <effect id from loadFx> <entity> <tag name>"
#define SCRIPT_INVALID_EFFECT_ID "effect id %i is invalid\n"
#define SCRIPT_PLAYFXONTAG_NO_MODEL "cannot play fx on entity with no model"
#define SCRIPT_PLAYFXONTAG_QUOTE_ERROR "cannot use \" characters in tag names\n"
#define SCRIPT_PLAYFXONTAG_MISSING_TAG      "tag '%s' does not exist on entity with model '%s'"
#define SCRIPT_FX_ON_TAG_CONFIGSTRING_FORMAT "%02d%s"
#define SCRIPT_ATMOS_CVAR "cg_atmos"
#define SCRIPT_ATMOS_EFFECT_ID_BUFFER_SIZE 32
#define SCRIPT_SETWIND_USAGE "USAGE: SetWind <vector angles> <strength>"
#define SCRIPT_WIND_CONFIGSTRING CS_WIND
#define SCRIPT_WIND_CONFIGSTRING_FORMAT "%.2f %.2f %.2f %.2f"
#define SCRIPT_PLAYLOOPEDFX_USAGE      "USAGE: playLoopedFx <effect id from loadFx> <repeat delay> "      "<vector position of effect> <optional cull distance (0 = never cull)> "      "<optional forward vector>"
#define SCRIPT_PLAYLOOPEDFX_ZERO_FORWARD      "playLoopedFx called with (0 0 0) forward direction (effect = %s)\n"
#define LOOPED_FX_ENTITY_FLAG SVF_LOOPED_FX
#define SCRIPT_SETCULLFOG_USAGE      "USAGE: setCullFog(near distance, far distance, red, green, blue, transition time);\n"
#define SCRIPT_SETEXPFOG_USAGE      "USAGE: setExpFog(density, red, green, blue, transition time);\n"      "Density must be greater than 0 and less than 1, and typically less than .001.  "      "For example, .0002 means the fog gets .02%% more dense for every 1 unit of "      "distance (about 1%% thicker every 50 units of distance)\n"
#define SCRIPT_SETEXPFOG_DENSITY_ERROR      "setExpFog: distance must be greater than 0 and less than 1"
#define SCRIPT_FOG_FORMAT "%g %g %g %g %g %g %.0f"
#define SCRIPT_MAX_PLAYER_NUMBER 63
#define SCRIPT_GAMESTATE_CONFIGSTRING CS_GAMESTATE
#define SCRIPT_WINNER_KEY "winner"
#define SCRIPT_WINNER_FORMAT "%i"
#define SCRIPT_WINNER_ALLIES -2
#define SCRIPT_WINNER_AXIS -1
#define SCRIPT_WINNER_NONE 0
#define SCRIPT_WINNING_TEAM_ERROR      "Illegal team string '%s'. Must be allies, axis, or none."
#define SCRIPT_ANNOUNCEMENT_COMMAND "c \"%s\" 2"
#define SCRIPT_TEAM_SCORE_ERROR      "Illegal team string '%s'. Must be allies, or axis."
#define SCRIPT_AXIS_SCORE_CONFIGSTRING CS_TEAM_SCORE_AXIS
#define SCRIPT_ALLIES_SCORE_CONFIGSTRING CS_TEAM_SCORE_ALLIES
#define SCRIPT_TEAM_SCORE_FORMAT "%i"
#define SCRIPT_CLIENT_NAME_MODE_UNKNOWN "Unknown mode"
#define SCRIPT_CLIENT_NAME_MANUAL_ONLY "Only works in [manual_change] mode"
#define CLIENT_NAME_SIZE 32
#define EARTHQUAKE_TEMP_EVENT EV_EARTHQUAKE
#define SCRIPT_SHELLSHOCK_CONFIGSTRING_BASE CS_SHELLSHOCKS
#define SCRIPT_SHELLSHOCK_CONFIGSTRING_COUNT CS_SHELLSHOCKS_COUNT
#define SCRIPT_SHELLSHOCK_FIRST_INDEX 1
#define SCRIPT_SHELLSHOCK_LAST_INDEX 15
#define SCRIPT_SHELLSHOCK_USAGE      "USAGE: <player> shellshock(<shellshockname>, <duration>)\n"
#define SCRIPT_SHELLSHOCK_NOT_PRECACHED "shellshock '%s' was not precached\n"
#define SCRIPT_SHELLSHOCK_DURATION_ERROR "duration %g should be >= 0 and <= 60"
#define SCRIPT_SHELLSHOCK_DURATION_MAX_MS 60000
#define SCRIPT_SHELLSHOCK_SECONDS_PER_MS 0.001f
#define SCRIPT_STOPSHELLSHOCK_USAGE "USAGE: <player> stopshellshock()\n"
#define SCRIPT_VIEWKICK_USAGE      "USAGE: <player> viewkick <force 0-127> <source position>\n"
#define SCRIPT_VIEWKICK_DAMAGE_ERROR "viewkick: damage %g < 0\n"
#define SCRIPT_VIEWKICK_DAMAGE_ROUND 50
#define SCRIPT_VIEWKICK_DAMAGE_SCALE 100
#define SCRIPT_PART_INDEX_RANGE "index out of range (0 - %d)"
#define SCRIPT_PART_BAD_MODEL "bad model"
#define TURRET_NOT_TURRET_ERROR "entity is not a turret"
#define SPAWNPOINT_TRACE_MASK 0x02810011u
#define SPAWNPOINT_TRACE_UP 128.0f
#define SPAWNPOINT_TRACE_DOWN 262144.0f
#define SPAWNPOINT_SOLID_WARNING      "WARNING: Spawn point entity %i is in solid at (%i, %i, %i)\n"
#define SCRIPT_EXEC_NO_FILENAME "exec command requires a filename"
#define SCRIPT_EXEC_COMMAND_FORMAT "exec %s\n"
#define SCRIPT_EXIT_STATE_NONE 0
#define SCRIPT_EXIT_STATE_MAP_RESTART 1
#define SCRIPT_EXIT_STATE_EXIT_LEVEL 2
#define SCRIPT_MAP_RESTART_ALREADY_CALLED "map_restart already called"
#define SCRIPT_EXIT_LEVEL_ALREADY_CALLED "exitlevel already called"
#define SCRIPT_MAP_RESTART_COMMAND "map_restart\n"
#define SCRIPT_CONSOLE_COMMAND_NOW 2
#define SCRIPT_SPAWNDUPLICATE_NO_DETAILS      "Attempted to spawn duplicate of an entity that didn't save it's spawn details"
#define GAMETYPE_LIST_PATH "maps/mp/gametypes"
#define GAMETYPE_LIST_EXTENSION "gsc"
#define GAMETYPE_SCRIPT_EXTENSION ".gsc"
#define GAMETYPE_SCRIPT_EXTENSION_LENGTH 4u
#define GAMETYPE_DESCRIPTION_PATH "maps/mp/gametypes/%s.txt"
#define GAMETYPE_SCRIPT_PATH "maps/mp/gametypes/%s"
#define GAMETYPE_CALLBACK_SETUP_SCRIPT "maps/mp/gametypes/_callbacksetup"
#define SCRIPT_MAIN_LABEL "main"
#define SCRIPT_CALLBACK_START_GAMETYPE "CodeCallback_StartGameType"
#define SCRIPT_CALLBACK_PLAYER_CONNECT "CodeCallback_PlayerConnect"
#define SCRIPT_CALLBACK_PLAYER_DISCONNECT "CodeCallback_PlayerDisconnect"
#define SCRIPT_CALLBACK_PLAYER_DAMAGE "CodeCallback_PlayerDamage"
#define SCRIPT_CALLBACK_PLAYER_KILLED "CodeCallback_PlayerKilled"
#define LEVEL_SCRIPT_PATH "maps/mp/%s"
#define LEVEL_MAPNAME_CVAR "mapname"
#define LEVEL_MAPNAME_CVAR_FLAGS      (CVAR_SERVERINFO | CVAR_ROM)
#define SCRIPT_CLASS_ENTITY_NAME "entity"
#define SCRIPT_CLASS_HUDELEM_NAME "hudelem"
#define SCRIPT_CLASS_VEHICLE_NODE_NAME "vehiclenode"
#define GAMETYPE_TEAM_TOKEN "team"
#define GAMETYPE_FILE_LIST_BUFFER_SIZE 4096
#define GAMETYPE_DESCRIPTION_MAX_LENGTH 1023
#define SCRIPT_BAD_MEANS_OF_DEATH "badMOD"
#define SCRIPT_MOVER_COMMAND_BLOCKED_FLAG 0x00000004u
#define SCRIPT_MOVER_SVFLAGS 0x80u
#define SCRIPT_MODEL_CONTENTS 0x2080
#define SCRIPT_ORIGIN_CONTENTS 0
#define SCRIPT_SPAWN_FIELD_ERROR_FORMAT      COM_ERROR_MARKER "classname '%s', key '%s', value '%s': %s"
#define SCRIPT_READ_ONLY_ENTITY_FIELD_ERROR      "Tried to set a read only entity field"
#define SCRIPT_NEW_STRING_MAX_LENGTH 65536u
#define WORLDSPAWN_CLASSNAME "worldspawn"
#define WORLDSPAWN_GAME_VALUE "cod"
#define WORLDSPAWN_START_TIME_FORMAT "%i"
#define WORLDSPAWN_AMBIENT_FORMAT "n\\%s"
#define WORLDSPAWN_DEFAULT_GRAVITY "800"
#define WORLDSPAWN_DEFAULT_ZERO "0"
#define SCRIPT_MOVER_LIGHT_DEFAULT "100"
enum { SCRIPT_MOVER_LIGHT_COMPONENT_MAX = 255 };
#define WORLDSPAWN_CONFIGSTRING_GAME 2
#define WORLDSPAWN_CONFIGSTRING_MESSAGE 4
#define WORLDSPAWN_CONFIGSTRING_NORTHYAW 11
#define WORLDSPAWN_CONFIGSTRING_START_TIME 14
#define SCRIPT_ENTITY_FIELD_CLIENT_MASK 0xc000u
#define SCRIPT_ENTITY_FIELD_CLIENT_VALUE SCRIPT_ENTITY_FIELD_CLIENT_MASK
#define SCRIPT_ENTITY_FIELD_CLIENT_INDEX_MASK 0xffff3fffu
#define SCRIPT_VEHICLE_NODE_READ_ONLY "vehicle node is read-only\n"
#define SCRIPT_HUDELEM_COUNT 2048
#define SPAWN_FIELD_CLASSNAME_OFFSET offsetof(gentity_t, scriptClassname)
#define SPAWN_FIELD_ORIGIN_OFFSET offsetof(gentity_t, currentOrigin)
#define SPAWN_FIELD_MODEL_INDEX_OFFSET offsetof(gentity_t, modelIndex)
#define SPAWN_FIELD_BRUSHMODEL_INDEX_OFFSET offsetof(gentity_t, s.itemIndex)
#define SPAWN_FIELD_SPAWNFLAGS_OFFSET offsetof(gentity_t, spawnflags)
#define SPAWN_FIELD_SPEED_OFFSET offsetof(gentity_t, maxSpeed)
#define SPAWN_FIELD_CLOSESPEED_OFFSET offsetof(gentity_t, doorAltSpeed)
#define SPAWN_FIELD_TARGET_OFFSET offsetof(gentity_t, target)
#define SPAWN_FIELD_TARGETNAME_OFFSET offsetof(gentity_t, targetname)
#define SPAWN_FIELD_MESSAGE_OFFSET offsetof(gentity_t, targetLocationMessage)
#define SPAWN_FIELD_TEAMNAME_OFFSET offsetof(gentity_t, teamName)
#define SPAWN_FIELD_WAIT_OFFSET offsetof(gentity_t, itemWait)
#define SPAWN_FIELD_RANDOM_OFFSET offsetof(gentity_t, itemRandom)
#define SPAWN_FIELD_COUNT_OFFSET offsetof(gentity_t, itemCount)
#define SPAWN_FIELD_HEALTH_OFFSET offsetof(gentity_t, health)
#define SPAWN_FIELD_LIGHT_OFFSET ((size_t)0u)
#define SPAWN_FIELD_DMG_OFFSET offsetof(gentity_t, damage)
#define SPAWN_FIELD_ANGLES_OFFSET offsetof(gentity_t, currentAngles)
#define SPAWN_FIELD_DURATION_OFFSET offsetof(gentity_t, ownerIconDelaySeconds)
#define SPAWN_FIELD_ROTATE_OFFSET offsetof(gentity_t, damageDir)
#define SPAWN_FIELD_DEGREES_OFFSET offsetof(gentity_t, doorYawOffset)
#define SPAWN_FIELD_COLOR_OFFSET offsetof(gentity_t, abiGap_2ac_2b7)
#define SPAWN_FIELD_KEY_OFFSET offsetof(gentity_t, doorLocked)
#define SPAWN_FIELD_HARC_OFFSET offsetof(gentity_t, vehiclePrimaryYawClamp)
#define SPAWN_FIELD_VARC_OFFSET offsetof(gentity_t, scriptVehiclePrimaryPitchClamp)
#define SPAWN_FIELD_DELAY_OFFSET offsetof(gentity_t, concussiveFxEndTime)
#define SPAWN_FIELD_RADIUS_OFFSET offsetof(gentity_t, enemyScanRadius)
#define SPAWN_FIELD_MISSIONLEVEL_OFFSET offsetof(gentity_t, missionLevel)
#define SPAWN_FIELD_START_SIZE_OFFSET offsetof(gentity_t, startSize)
#define SPAWN_FIELD_END_SIZE_OFFSET offsetof(gentity_t, endSize)
#define SPAWN_FIELD_SPAWNITEM_OFFSET offsetof(gentity_t, spawnItem)
#define SPAWN_FIELD_TRACK_OFFSET offsetof(gentity_t, scriptTrack)
#define SPAWN_FIELD_VEHICLETYPE_OFFSET offsetof(gentity_t, vehicleSpawnName)
#define SPAWN_FIELD_CAPTURING_OFFSET offsetof(gentity_t, vehiclePrimaryDisabled)
#define SPAWN_FIELD_VEHICLE_OWNER_OFFSET offsetof(gentity_t, vehicleOwner)
#define IP_FILTER_OCTET_COUNT 4
#define IP_FILTER_OCTET_BUFFER_SIZE 128
#define IP_FILTER_CVAR_NAME "g_banIPs"
#define IP_FILTER_FULL_MESSAGE "IP filter list is full\n"
#define IP_FILTER_ADD_USAGE "Usage:  addip <ip-mask>\n"
#define IP_FILTER_REMOVE_USAGE "Usage:  sv removeip <ip-mask>\n"
#define IP_FILTER_REMOVED_MESSAGE "Removed.\n"
#define IP_FILTER_NOT_FOUND_FORMAT "Didn't find %s.\n"
#define CONSOLE_LISTIP_EXEC_TIME 1
#define CONSOLE_SAY_RELIABLE 0
#define CONSOLE_ENTITY_INDEX_FORMAT "%3i:"
#define CONSOLE_ENTITY_TYPE_FORMAT "%3i                 "
#define CONSOLE_ENTITY_ORIGIN_FORMAT "%s, origin: %g %g %g"
#define CONSOLE_ENTITY_LINE_END "\n"
#define CONSOLE_ENTITY_TOTAL_FORMAT "Total entities used: %i\n"
#define CONSOLE_BAD_CLIENT_SLOT_FORMAT "Bad client slot: %i\n"
#define CONSOLE_CLIENT_NOT_CONNECTED_FORMAT "Client %i is not connected\n"
#define CONSOLE_USER_NOT_FOUND_FORMAT "User %s is not on the server\n"
#define CONSOLE_LISTIP_COMMAND "g_banIPs\n"
#define CONSOLE_SAY_COMMAND "say"
#define CONSOLE_SAY_FORMAT "e \"GAME_SERVER\x15: %s\""
#define SPAWN_CLASS_INFO_VEHICLE_NODE "info_vehicle_node"
#define SPAWN_CLASS_INFO_VEHICLE_NODE_ROTATE "info_vehicle_node_rotate"
#define SPAWN_NULL_CLASSNAME "G_CallSpawn: NULL classname\n"
#define SPAWN_ENTITY_NULL_CLASSNAME "G_CallSpawnEntity: NULL classname\n"
#define SPAWN_NO_FUNCTION_FORMAT "%s doesn't have a spawn function\n"


const char *ConcatArgs(int start);
int G_IndexForMeansOfDeath(const char *name);
uint16_t G_GetHitLocationString(int hitLocation);
int G_RadiusDamage(const float *origin, gentity_t *inflictor,
                          gentity_t *attacker, float damage, float minDamage,
                          float radius, gentity_t *ignore, int meansOfDeath);
int G_EffectIndex(const char *name);
int G_FindConfigstringIndex(const char *name, int start, int max,
                                   qboolean create, const char *errormsg);
const char *G_ModelName(int modelIndex);
void G_AddEvent(gentity_t *ent, int event, int eventParm);
gentity_t *G_Spawn(void);
gentity_t *G_CallSpawn(void);
gentity_t *G_TempEntity(const float *origin, int event);
void G_SetOrigin(gentity_t *ent, const float *origin);
void G_SetAngle(gentity_t *ent, const float *angles);
void G_setfog(const char *fog);
qboolean G_CallSpawnEntity(gentity_t *ent);
void G_SpawnItem(gentity_t *ent, gitem_t *item);
void SP_trigger_mount_no_brush(gentity_t *ent, qboolean largeTrigger);
void G_SpawnTurret(gentity_t *ent, const char *weaponName);
void SP_info_null(gentity_t *ent);
void SP_info_notnull(gentity_t *ent);
void SP_light(gentity_t *ent);
void SP_misc_teleporter_dest(gentity_t *ent);
void SP_misc_model(gentity_t *ent);
void SP_corona(gentity_t *ent);
void SP_misc_spawner(gentity_t *ent);
void SP_turret(gentity_t *ent);
void SP_info_vehicle_node(qboolean useNodeAngles);
void SP_func_door(gentity_t *ent);
void SP_func_static(gentity_t *ent);
void SP_func_rotating(gentity_t *ent);
void SP_func_bobbing(gentity_t *ent);
void SP_func_pendulum(gentity_t *ent);
void SP_func_door_rotating(gentity_t *ent);
void SP_trigger_multiple(gentity_t *ent);
void SP_trigger_hurt(gentity_t *ent);
void SP_trigger_damage(gentity_t *ent);
void SP_trigger_mount(gentity_t *ent);
void SP_trigger_once(gentity_t *ent);
void SP_target_location(gentity_t *ent);
void trigger_use(gentity_t *ent);
void SP_trigger_lookat(gentity_t *ent);
void SP_script_vehicle(gentity_t *ent);
void SP_script_vehicle_collmap(gentity_t *ent);
void SP_script_vehicle_owner_icon(gentity_t *ent);
int G_LocalizedStringIndex(const char *value);
int G_ModelIndex(const char *modelName);
int G_ShaderIndex(const char *name);
int G_ShellShockIndex(const char *name);
void RegisterItem(int itemIndex, int updateConfigString);
void Com_Error(errorParm_t code, const char *format, ...);
void Com_Printf(const char *format, ...);
void Com_DPrintf(const char *format, ...);
void G_Error(const char *format, ...);
void G_Printf(const char *format, ...);
void G_DPrintf(const char *format, ...);
void G_LogPrintf(const char *format, ...);
void ClientUserinfoChanged(int clientNum);
void ExitLevel(void);


void G_DObjUpdate(gentity_t *ent);
int G_SpawnFloat(const char *key, const char *defaultValue, float *out);
int G_SpawnVector(const char *key, const char *defaultValue, float *out);
/* spawn_field_key/value (g_spawn.c), ipFilters and numIPFilters
 * (g_svcmds.c) are unit-local statics. */

void Scr_SetOrigin(gentity_t *ent, uint32_t fieldIndex);
void Scr_SetAngles(gentity_t *ent, uint32_t fieldIndex);
void Scr_SetHealth(gentity_t *ent, uint32_t fieldIndex);
void Scr_SetEntityFieldReadOnly(gentity_t *ent, uint32_t fieldIndex);
void Scr_GetGenericField(void *base, int type, size_t offset);
void Scr_SetGenericField(void *base, int type, size_t offset);
void SP_script_brushmodel(gentity_t *ent);
void SP_script_model(gentity_t *ent);
void SP_script_origin(gentity_t *ent);
int ScriptMover_Updatemove(trajectory_t *trajectory,
                           const float *currentValue, float speed,
                           float linearTime, float decelTime,
                           const float *linearStart,
                           const float *decelStart,
                           const float *targetValue);
void Reached_ScriptMover(gentity_t *ent);

/* NOT_FROM_ORIGINAL_SOURCE: Windows inlines this rounding at 0x3ae84, 0x3b0f0
 * and 0x3b1c4 (no retail body): a binary64 2^-30 bias, then FISTP under the
 * ambient rounding mode. Macros, not functions: a used helper keeps an
 * out-of-line copy that retail lacks. The block locals stand for the
 * inlined parameter and the original inline x87 block's stores. */

#define SCRIPT_ROUND_BIAS 0.000000000931322574615478515625
#define SCRIPT_BIASED_ROUND_TO_INT(result, input) \
    { \
        float scriptRoundValue = (input); \
        double scriptRoundBias = SCRIPT_ROUND_BIAS; \
        int scriptRoundResult; \
        __asm { \
            __asm fld scriptRoundValue \
            __asm fadd scriptRoundBias \
            __asm fistp scriptRoundResult \
        } \
        (result) = scriptRoundResult; \
    }

/* NOT_FROM_ORIGINAL_SOURCE: Windows 0x3a77d..0x3a792 inlines the register
 * saves, FSINCOS, and cosine-then-sine float stores (no retail body; a macro
 * as above). The pointer locals are evaluated before the angle, as inlined
 * right-to-left arguments. */
#define SCRIPT_SIN_COS(radians, sineOut, cosineOut) \
    { \
        float *scriptCosine = (cosineOut); \
        float *scriptSine = (sineOut); \
        float scriptRadians = (radians); \
        __asm { \
            __asm push eax \
            __asm push ecx \
            __asm fld scriptRadians \
            __asm fsincos \
            __asm mov ecx, scriptCosine \
            __asm mov eax, scriptSine \
            __asm fstp dword ptr [ecx] \
            __asm fstp dword ptr [eax] \
            __asm pop ecx \
            __asm pop eax \
        } \
    }


void script_func_getangledelta(void);

#define SCRIPT_FUNCTION_COUNT 120u
#define SCRIPTBUILTIN_METHOD_COUNT 56u
#define SCRIPTENT_METHOD_COUNT 12u

void GScr_GetCvar(void);
void GScr_GetCvarInt(void);
void GScr_GetCvarFloat(void);
void GScr_SetCvar(void);
void GScr_MakeCvarServerInfo(void);
void Scr_Objective_Add(void);
void Scr_Objective_Delete(void);
void Scr_Objective_State(void);
void Scr_Objective_Icon(void);
void Scr_Objective_Position(void);
void Scr_Objective_OnEntity(void);
void Scr_Objective_Current(void);
void GScr_Objective_Team(void);
void GScr_PrecacheVehicle(void);
void GScr_GetNumVehicles(void);
void GScr_NewHudElem(void);
void GScr_NewClientHudElem(void);
void GScr_NewTeamHudElem(void);
void Scr_Prof_Begin(void);
void Scr_Prof_End(void);
script_method_callback_t Player_GetMethod(const char **name);
script_method_callback_t ScriptEnt_GetMethod(const char **name);
script_method_callback_t ScriptVehicle_GetMethod(const char **name);
void (*HudElem_GetMethod(const char **name))(int);
script_method_callback_t BuiltIn_GetMethod(const char **name);

void ScrCmd_GetStance(uint32_t scriptObject);
void ScrCmd_attach(uint32_t scriptObject);
void ScrCmd_detach(uint32_t scriptObject);
void ScrCmd_detachAll(uint32_t scriptObject);
void ScrCmd_GetAttachSize(uint32_t scriptObject);
void ScrCmd_GetAttachModelName(uint32_t scriptObject);
void ScrCmd_GetAttachTagName(uint32_t scriptObject);
void ScrCmd_GetAttachIgnoreCollision(
    uint32_t scriptObject);
void ScrCmd_LinkTo(uint32_t scriptObject);
void ScrCmd_Unlink(uint32_t scriptObject);
void ScrCmd_EnableLinkTo(uint32_t scriptObject);
void ScrCmd_GetOrigin(uint32_t scriptObject);
void ScrCmd_GetEye(uint32_t scriptObject);
void ScrCmd_UseBy(uint32_t scriptObject);
void ScrCmd_IsTouching(uint32_t scriptObject);
void ScrCmd_LockDoor(uint32_t scriptObject);
void ScrCmd_UnlockDoor(uint32_t scriptObject);
void ScrCmd_IsDoorLocked(uint32_t scriptObject);
void ScrCmd_PlaySound(uint32_t scriptObject);
void ScrCmd_PlayLoopSound(uint32_t scriptObject);
void ScrCmd_StopLoopSound(uint32_t scriptObject);
void ScrCmd_Delete(uint32_t scriptObject);
void ScrCmd_SetModel(uint32_t scriptObject);
void ScrCmd_GetNormalHealth(uint32_t scriptObject);
void ScrCmd_SetNormalHealth(uint32_t scriptObject);
void ScrCmd_DoDamage(uint32_t scriptObject);
void ScrCmd_DoDamageMod(uint32_t scriptObject);
void ScrCmd_SetTakeDamage(uint32_t scriptObject);
void ScrCmd_Show(uint32_t scriptObject);
void ScrCmd_Hide(uint32_t scriptObject);
void ScrCmd_UnlinkFromWorld(uint32_t scriptObject);
void ScrCmd_LinkIntoWorld(uint32_t scriptObject);
void ScrCmd_VerifyPosition(uint32_t scriptObject);
void ScrCmd_ClearVehiclePosition(uint32_t scriptObject);
void ScrCmd_SetContents(uint32_t scriptObject);
void ScrCmd_SetBounds(uint32_t scriptObject);
void GScr_SetCursorHint(uint32_t scriptObject);
void GScr_SetHintString(uint32_t scriptObject);
void GScr_GetEntityNumber(uint32_t scriptObject);
void GScr_GetTurretHeat(uint32_t scriptObject);
void GScr_GetTurretOverheating(uint32_t scriptObject);
void GScr_EnableGrenadeTouchDamage(
    uint32_t scriptObject);
void GScr_DisableGrenadeTouchDamage(
    uint32_t scriptObject);
void GScr_EnableGrenadeBounce(uint32_t scriptObject);
void GScr_DisableGrenadeBounce(uint32_t scriptObject);

void ScriptEntCmd_MoveTo(uint32_t scriptObject);
void ScriptEntCmd_MoveX(uint32_t scriptObject);
void ScriptEntCmd_MoveY(uint32_t scriptObject);
void ScriptEntCmd_MoveZ(uint32_t scriptObject);
void ScriptEntCmd_GravityMove(uint32_t scriptObject);
void ScriptEntCmd_RotateTo(uint32_t scriptObject);
void ScriptEntCmd_RotatePitch(uint32_t scriptObject);
void ScriptEntCmd_RotateYaw(uint32_t scriptObject);
void ScriptEntCmd_RotateRoll(uint32_t scriptObject);
void ScriptEntCmd_RotateVelocity(uint32_t scriptObject);
void ScriptEntCmd_Solid(uint32_t scriptObject);
void ScriptEntCmd_NotSolid(uint32_t scriptObject);

extern scr_data_t g_scr_data; /* common, defined in g_scr_main.c */

#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorScale(a, b, c) ((c)[0] = (a)[0] * (b), (c)[1] = (a)[1] * (b), (c)[2] = (a)[2] * (b))
#define VectorMA(a, b, c, d) ((d)[0] = (a)[0] + (b) * (c)[0], (d)[1] = (a)[1] + (b) * (c)[1], (d)[2] = (a)[2] + (b) * (c)[2])



int ScriptMover_Updatemove(trajectory_t *trajectory,
                           const float *currentValue, float speed,
                           float linearTime, float decelTime,
                           const float *linearStart,
                           const float *decelStart,
                           const float *targetValue)
{
    vec3_t direction;
    float inverseDuration;

    (void)currentValue;

    if (trajectory->trType == TR_ACCELERATE && linearTime > 0.0f) {
        trajectory->trTime = level.time;
        /* Convert the live seconds * 1000 product without a +0.5 bias. */
        trajectory->trDuration = (int)(linearTime * SCRIPT_SECONDS_TO_MILLISECONDS);
        VectorCopy(linearStart, trajectory->trBase);

        /* X/Y differences remain extended. X uses the live reciprocal;
         * Y/Z use its float copy, and Z also uses a float difference. */
        VectorSubtract(decelStart, linearStart, direction);
        inverseDuration = SCRIPT_SECONDS_TO_MILLISECONDS / trajectory->trDuration;
        VectorScale(direction, inverseDuration, trajectory->trDelta);
        trajectory->trType = TR_LINEAR_STOP;
        return 0;
    }

    if (((trajectory->trType == TR_ACCELERATE && linearTime <= 0.0f) ||
         trajectory->trType == TR_LINEAR_STOP) &&
        decelTime > 0.0f) {
        trajectory->trTime = level.time;
        /* The live product goes directly to _ftol2, without a +0.5 bias. */
        trajectory->trDuration = (int)(decelTime * SCRIPT_SECONDS_TO_MILLISECONDS);
        VectorCopy(decelStart, trajectory->trBase);

        direction[0] = targetValue[0] - decelStart[0];
        direction[1] = targetValue[1] - decelStart[1];
        direction[2] = targetValue[2] - decelStart[2];
        VectorNormalize(direction);
        VectorScale(direction, speed, direction);
        VectorCopy(direction, trajectory->trDelta);
        trajectory->trType = TR_DECCELERATE;
        return 0;
    }

    if (trajectory->trType == TR_GRAVITY) {
        BG_EvaluateTrajectory(trajectory, level.time, trajectory->trBase);
    } else {
        VectorCopy(targetValue, trajectory->trBase);
    }

    trajectory->trTime = level.time;
    trajectory->trType = TR_STATIONARY;
    return 1;
}

void Reached_ScriptMover(gentity_t *ent)
{
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (ent->s.pos.trType != TR_STATIONARY &&
        ent->s.pos.trTime + ent->s.pos.trDuration <= level.time) {
        int reached = ScriptMover_Updatemove(
            &ent->s.pos, ent->currentOrigin,
            ent->maxSpeed,
            ent->itemWait,
            ent->concussiveFxEndTime,
            ent->moverPos1,
            ent->moverPos2,
            ent->damagePoint);

        BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->currentOrigin);
        trap_LinkEntity(ent);

        if (reached != 0) {
            Scr_Notify(ent, scr_const_movedone, 0);
        }
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (ent->s.apos.trType != TR_STATIONARY &&
        ent->s.apos.trTime + ent->s.apos.trDuration <= level.time) {
        int reached = ScriptMover_Updatemove(
            &ent->s.apos, ent->currentAngles,
            ent->doorAltSpeed,
            ent->doorYawOffset,
            ent->itemRandom,
            ent->moverDir,
            ent->damageDir,
            ent->scriptMoverAngleTarget);

        BG_EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
        trap_LinkEntity(ent);

        if (reached != 0) {
            ent->currentAngles[0] = AngleNormalize180(ent->currentAngles[0]);
            ent->currentAngles[1] = AngleNormalize360(ent->currentAngles[1]);
            ent->currentAngles[2] = AngleNormalize180(ent->currentAngles[2]);
            Scr_Notify(ent, scr_const_rotatedone, 0);
        }
    }
}

void ScriptMover_SetupMove(trajectory_t *trajectory,
                           const float *targetValue,
                           float totalTime, float accelTime,
                           float decelTime, float *currentValue,
                           float *speed, float *linearTime,
                           float *storedDecelTime,
                           float *linearStart,
                           float *decelStart,
                           float *storedTargetValue)
{
    vec3_t delta;
    vec3_t velocity;
    vec3_t linearDelta;
    float distance;
    float inverseDuration;

    delta[0] = targetValue[0] - currentValue[0];
    delta[1] = targetValue[1] - currentValue[1];
    delta[2] = targetValue[2] - currentValue[2];

    if (trajectory->trType != TR_STATIONARY) {
        BG_EvaluateTrajectory(trajectory, level.time, currentValue);
    }

    if (accelTime == 0.0f && decelTime == 0.0f) {
        trajectory->trTime = level.time;
        trajectory->trDuration = (int)(totalTime * SCRIPT_SECONDS_TO_MILLISECONDS);
        *linearTime = totalTime;
        *storedDecelTime = 0.0f;
        VectorCopy(targetValue, storedTargetValue);
        VectorCopy(currentValue, trajectory->trBase);

        /* Windows retains the reciprocal through all three velocity products. */
        inverseDuration = SCRIPT_SECONDS_TO_MILLISECONDS / trajectory->trDuration;
        VectorScale(delta, inverseDuration, trajectory->trDelta);
        trajectory->trType = TR_LINEAR_STOP;
        BG_EvaluateTrajectory(trajectory, level.time, currentValue);
    } else {

        /* totalTime - accelTime - decelTime kept 80-bit, one store -> shim. */
        *linearTime = totalTime - accelTime - decelTime;
        *storedDecelTime = decelTime;

        {
            /* Windows keeps the square root live until the speed is stored. */
            distance = (float)sqrt((double)(float)(delta[2] * delta[2] + delta[1] * delta[1] + delta[0] * delta[0]));

            /* Double the live square root, divide, then store speed as float. */
            *speed = (distance + distance) / ((totalTime + totalTime) - accelTime - decelTime);
            VectorNormalize2(delta, velocity);
            VectorScale(velocity, *speed, velocity);

            if (accelTime != 0.0f) {
                trajectory->trTime = level.time;
                trajectory->trDuration = (int)(accelTime * SCRIPT_SECONDS_TO_MILLISECONDS);
                VectorCopy(currentValue, trajectory->trBase);
                VectorCopy(velocity, trajectory->trDelta);
                trajectory->trType = TR_ACCELERATE;
                BG_EvaluateTrajectory(trajectory,
                                      level.time + trajectory->trDuration,
                                      linearStart);
            } else {
                VectorCopy(currentValue, linearStart);

                if (*linearTime != 0.0f) {

                    trajectory->trTime = level.time;
                    trajectory->trDuration =
                        (int)(*linearTime * SCRIPT_SECONDS_TO_MILLISECONDS);
                    VectorCopy(currentValue, trajectory->trBase);

                    /* Windows retains X/Y products and uses the live reciprocal for X. */
                    VectorScale(velocity, *linearTime, linearDelta);
                    VectorScale(linearDelta, SCRIPT_SECONDS_TO_MILLISECONDS / trajectory->trDuration, trajectory->trDelta);
                    trajectory->trType = TR_LINEAR_STOP;
                } else {
                    trajectory->trTime = level.time;
                    trajectory->trDuration =
                        (int)(*storedDecelTime * SCRIPT_SECONDS_TO_MILLISECONDS);
                    VectorCopy(currentValue, trajectory->trBase);
                    VectorCopy(velocity, trajectory->trDelta);
                    trajectory->trType = TR_DECCELERATE;
                }
            }

            /* linearStart[k] + velocity[k]*linearTime, MA one store -> shim. */
            VectorMA(linearStart, *linearTime, velocity, decelStart);
            VectorCopy(targetValue, storedTargetValue);
        }

        BG_EvaluateTrajectory(trajectory, level.time, currentValue);
    }
}

void ScriptMover_SetupMoveSpeed(trajectory_t *trajectory,
                                const float *velocity,
                                float totalTime, float accelTime,
                                float decelTime,
                                float *currentValue, float *speed,
                                float *linearTime,
                                float *storedDecelTime,
                                float *linearStart,
                                float *decelStart,
                                float *targetValue)
{
    if (trajectory->trType != TR_STATIONARY) {
        BG_EvaluateTrajectory(trajectory, level.time, currentValue);
    }

    if (accelTime == 0.0f && decelTime == 0.0f) {
        trajectory->trTime = level.time;
        trajectory->trDuration = (int)(totalTime * SCRIPT_SECONDS_TO_MILLISECONDS);
        *linearTime = totalTime;
        *storedDecelTime = 0.0f;
        VectorCopy(currentValue, trajectory->trBase);
        VectorCopy(velocity, trajectory->trDelta);
        trajectory->trType = TR_LINEAR_STOP;
        BG_EvaluateTrajectory(trajectory, level.time, currentValue);
        BG_EvaluateTrajectory(trajectory, level.time + trajectory->trDuration,
                              targetValue);
    } else {

        /* Two time subtractions before the float store; the velocity dot
         * stays live through FSQRT and then stores speed as float. */
        *linearTime = totalTime - accelTime - decelTime;
        *storedDecelTime = decelTime;
        /* Written as the C++ <math.h> sqrtf body spells it, parenthesized
         * whole: MSVC then keeps the root on the x87 stack (FSTP ST(3), then the
         * float store), as retail; the unparenthesized cast stores the root first. */
        *speed = ((float)sqrt((double)(velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2])));

        if (accelTime != 0.0f) {
            trajectory->trTime = level.time;
            trajectory->trDuration = (int)(accelTime * SCRIPT_SECONDS_TO_MILLISECONDS);
            VectorCopy(currentValue, trajectory->trBase);
            VectorCopy(velocity, trajectory->trDelta);
            trajectory->trType = TR_ACCELERATE;
            BG_EvaluateTrajectory(trajectory, level.time + trajectory->trDuration,
                                  linearStart);
        } else {
            VectorCopy(currentValue, linearStart);

            if (*linearTime != 0.0f) {
                trajectory->trTime = level.time;
                trajectory->trDuration =
                    (int)(*linearTime * SCRIPT_SECONDS_TO_MILLISECONDS);
                VectorCopy(currentValue, trajectory->trBase);
                VectorCopy(velocity, trajectory->trDelta);
                trajectory->trType = TR_LINEAR_STOP;
            } else {
                trajectory->trTime = level.time;
                trajectory->trDuration =
                    (int)(*storedDecelTime * SCRIPT_SECONDS_TO_MILLISECONDS);
                VectorCopy(currentValue, trajectory->trBase);
                VectorCopy(velocity, trajectory->trDelta);
                trajectory->trType = TR_DECCELERATE;
            }
        }

        /* linearStart[k] + velocity[k]*linearTime, MA one store -> shim. */
        VectorMA(linearStart, *linearTime, velocity, decelStart);

        if (*storedDecelTime != 0.0f) {
            trajectory_t decelTrajectory;

            decelTrajectory.trType = TR_DECCELERATE;
            decelTrajectory.trTime = level.time;
            decelTrajectory.trDuration =
                (int)(*storedDecelTime * SCRIPT_SECONDS_TO_MILLISECONDS);
            VectorCopy(decelStart, decelTrajectory.trBase);
            VectorCopy(velocity, decelTrajectory.trDelta);
            BG_EvaluateTrajectory(&decelTrajectory,
                                  level.time + decelTrajectory.trDuration,
                                  targetValue);
        } else {
            VectorCopy(decelStart, targetValue);
        }

        BG_EvaluateTrajectory(trajectory, level.time, currentValue);
    }
}

void ScriptMover_Move(gentity_t *ent, const float *targetValue,
                      float totalTime, float accelTime, float decelTime)
{
    ScriptMover_SetupMove(
        &ent->s.pos, targetValue, totalTime, accelTime, decelTime,
        ent->currentOrigin,
        &ent->maxSpeed,
        &ent->itemWait,
        &ent->concussiveFxEndTime,
        ent->moverPos1,
        ent->moverPos2,
        ent->damagePoint);
    trap_LinkEntity(ent);
}

void ScriptMover_GravityMove(gentity_t *ent, const float *velocity,
                             float duration)
{
    trajectory_t *trajectory = &ent->s.pos;

    trajectory->trTime = level.time;
    trajectory->trDuration = (int)(duration * SCRIPT_SECONDS_TO_MILLISECONDS);
    trajectory->trBase[0] = ent->currentOrigin[0];
    trajectory->trBase[1] = ent->currentOrigin[1];
    trajectory->trBase[2] = ent->currentOrigin[2];
    trajectory->trDelta[0] = velocity[0];
    trajectory->trDelta[1] = velocity[1];
    trajectory->trDelta[2] = velocity[2];
    trajectory->trType = TR_GRAVITY;
    BG_EvaluateTrajectory(trajectory, level.time, ent->currentOrigin);
    trap_LinkEntity(ent);
}

void ScriptMover_Rotate(gentity_t *ent, const float *targetAngles,
                        float totalTime, float accelTime,
                        float decelTime)
{
    ScriptMover_SetupMove(
        &ent->s.apos, targetAngles, totalTime, accelTime, decelTime,
        ent->currentAngles,
        &ent->doorAltSpeed,
        &ent->doorYawOffset,
        &ent->itemRandom,
        ent->moverDir,
        ent->damageDir,
        ent->scriptMoverAngleTarget);
    trap_LinkEntity(ent);
}

void ScriptMover_RotateSpeed(gentity_t *ent, const float *velocity,
                             float totalTime, float accelTime,
                             float decelTime)
{
    ScriptMover_SetupMoveSpeed(
        &ent->s.apos, velocity, totalTime, accelTime, decelTime,
        ent->currentAngles,
        &ent->doorAltSpeed,
        &ent->doorYawOffset,
        &ent->itemRandom,
        ent->moverDir,
        ent->damageDir,
        ent->scriptMoverAngleTarget);
    trap_LinkEntity(ent);
}

void InitScriptMover(gentity_t *ent)
{
    float light;
    vec3_t color;
    int hasLight = G_SpawnFloat("light", SCRIPT_MOVER_LIGHT_DEFAULT, &light);
    int hasColor = G_SpawnVector("color", "1 1 1", color);

    if (hasLight != 0 || hasColor != 0) {
    int green;
    int blue;
    int intensity;

        int red = (int)(color[0] * 255.0f);
        if (red > SCRIPT_MOVER_LIGHT_COMPONENT_MAX) red = SCRIPT_MOVER_LIGHT_COMPONENT_MAX;
        green = (int)(color[1] * 255.0f);
        if (green > SCRIPT_MOVER_LIGHT_COMPONENT_MAX) green = SCRIPT_MOVER_LIGHT_COMPONENT_MAX;
        blue = (int)(color[2] * 255.0f);
        if (blue > SCRIPT_MOVER_LIGHT_COMPONENT_MAX) blue = SCRIPT_MOVER_LIGHT_COMPONENT_MAX;
        intensity = (int)(light * 0.25f);
        if (intensity > SCRIPT_MOVER_LIGHT_COMPONENT_MAX) intensity = SCRIPT_MOVER_LIGHT_COMPONENT_MAX;

        ent->s.constantLight = ((((((uint32_t)intensity << 8) | (uint32_t)blue) << 8) | (uint32_t)green) << 8) | (uint32_t)red;
    }

    ent->moverReached = Reached_ScriptMover;
    ent->svFlags = SCRIPT_MOVER_SVFLAGS;
    ent->s.eType = ET_SCRIPTMOVER;
    VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
    ent->s.pos.trType = TR_STATIONARY;
    VectorCopy(ent->currentAngles, ent->s.apos.trBase);
    ent->s.apos.trType = TR_STATIONARY;
    ent->flags |= FL_SUPPORTS_LINKTO;
}

void SP_script_brushmodel(gentity_t *ent)
{
    trap_SetBrushModel(ent);
    InitScriptMover(ent);
    ent->scriptContents = CONTENTS_SOLID;
    trap_LinkEntity(ent);
}

void SP_script_model(gentity_t *ent)
{
    G_DObjUpdate(ent);
    InitScriptMover(ent);
    ent->svFlags |= SVF_DOBJ_USE_MODEL_BOUNDS;
    ent->scriptContents = SCRIPT_MODEL_CONTENTS;
    trap_LinkEntity(ent);
}

void SP_script_origin(gentity_t *ent)
{
    InitScriptMover(ent);
    ent->scriptContents = SCRIPT_ORIGIN_CONTENTS;
    trap_LinkEntity(ent);

    if (ent->s.constantLight != 0) {
        ent->s.eFlags |= EF_NODRAW;
    } else {
        ent->svFlags |= SVF_NOCLIENT;
    }
}

void ScriptEntCmdGetCommandTimes(float *totalTime, float *accelTime,
                                 float *decelTime)
{
    int paramCount;

    *totalTime = Scr_GetFloat(1);
    if (*totalTime <= 0.0f) {
        Scr_ParamError(1, "total time must be positive");
    }

    paramCount = Scr_GetNumParam();
    if (paramCount > 2) {
        *accelTime = Scr_GetFloat(2);
        if (*accelTime < 0.0f) {
            Scr_ParamError(2, "accel time must be nonnegative");
        }

        if (paramCount > 3) {
            *decelTime = Scr_GetFloat(3);
            if (*decelTime < 0.0f) {
                Scr_ParamError(3, "decel time must be nonnegative");
            }
        } else {
            *decelTime = 0.0f;
        }
    } else {
        *accelTime = 0.0f;
        *decelTime = 0.0f;
    }

    /* Compare the live sum before any binary32 rounding. */
    if (*totalTime < *accelTime + *decelTime) {
        Scr_Error("accel time plus decel time is greater than total time");
    }
}

void ScriptEntCmd_MoveTo(uint32_t scriptObject)
{
    gentity_t *ent;
    vec3_t target;
    float totalTime;
    float accelTime;
    float decelTime;

    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
        if (ent->scriptClassname != scr_const_script_brushmodel && ent->scriptClassname != scr_const_script_model && ent->scriptClassname != scr_const_script_origin) {
            Scr_Error(va("entity %i is not a script_brushmodel, script_model, or script_origin", scriptObject));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", scriptObject));
        ent = NULL;
    }

    if ((ent->flags & SCRIPT_MOVER_COMMAND_BLOCKED_FLAG) != 0) {
        return;
    }

    Scr_GetVector(0, target);
    ScriptEntCmdGetCommandTimes(&totalTime, &accelTime, &decelTime);
    ScriptMover_Move(ent, target, totalTime, accelTime, decelTime);
}

void ScriptEntCmd_GravityMove(uint32_t scriptObject)
{
    gentity_t *ent;
    vec3_t velocity;
    float duration;

    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
        if (ent->scriptClassname != scr_const_script_brushmodel && ent->scriptClassname != scr_const_script_model && ent->scriptClassname != scr_const_script_origin) {
            Scr_Error(va("entity %i is not a script_brushmodel, script_model, or script_origin", scriptObject));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", scriptObject));
        ent = NULL;
    }

    if ((ent->flags & SCRIPT_MOVER_COMMAND_BLOCKED_FLAG) != 0) {
        return;
    }

    Scr_GetVector(0, velocity);
    duration = Scr_GetFloat(1);
    ScriptMover_GravityMove(ent, velocity, duration);
}

void ScriptEnt_MoveAxis(uint32_t scriptObject, int axis)
{
    gentity_t *ent;
    vec3_t target;
    float distance;
    float totalTime;
    float accelTime;
    float decelTime;

    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
        if (ent->scriptClassname != scr_const_script_brushmodel && ent->scriptClassname != scr_const_script_model && ent->scriptClassname != scr_const_script_origin) {
            Scr_Error(va("entity %i is not a script_brushmodel, script_model, or script_origin", scriptObject));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", scriptObject));
        ent = NULL;
    }

    if ((ent->flags & SCRIPT_MOVER_COMMAND_BLOCKED_FLAG) != 0) {
        return;
    }

    distance = Scr_GetFloat(0);
    ScriptEntCmdGetCommandTimes(&totalTime, &accelTime, &decelTime);
    target[0] = ent->currentOrigin[0];
    target[1] = ent->currentOrigin[1];
    target[2] = ent->currentOrigin[2];
    target[axis] += distance;
    ScriptMover_Move(ent, target, totalTime, accelTime, decelTime);
}

void ScriptEntCmd_MoveX(uint32_t scriptObject)
{
    ScriptEnt_MoveAxis(scriptObject, 0);
}

void ScriptEntCmd_MoveY(uint32_t scriptObject)
{
    ScriptEnt_MoveAxis(scriptObject, 1);
}

void ScriptEntCmd_MoveZ(uint32_t scriptObject)
{
    ScriptEnt_MoveAxis(scriptObject, 2);
}

void ScriptEntCmd_RotateTo(uint32_t scriptObject)
{
    gentity_t *ent;
    vec3_t target;
    vec3_t adjustedTarget;
    float totalTime;
    float accelTime;
    float decelTime;

    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
        if (ent->scriptClassname != scr_const_script_brushmodel && ent->scriptClassname != scr_const_script_model && ent->scriptClassname != scr_const_script_origin) {
            Scr_Error(va("entity %i is not a script_brushmodel, script_model, or script_origin", scriptObject));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", scriptObject));
        ent = NULL;
    }

    if ((ent->flags & SCRIPT_MOVER_COMMAND_BLOCKED_FLAG) != 0) {
        return;
    }

    Scr_GetVector(0, target);
    ScriptEntCmdGetCommandTimes(&totalTime, &accelTime, &decelTime);

    {
        int axis = 0;
        for (; axis < 3; axis++) {
            adjustedTarget[axis] =
                ent->currentAngles[axis] +
                AngleSubtract(target[axis], ent->currentAngles[axis]);
        }
    }

    ScriptMover_Rotate(ent, adjustedTarget, totalTime, accelTime, decelTime);
}

void ScriptEnt_RotateAxis(uint32_t scriptObject, int axis)
{
    gentity_t *ent;
    vec3_t target;
    float distance;
    float totalTime;
    float accelTime;
    float decelTime;

    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
        if (ent->scriptClassname != scr_const_script_brushmodel && ent->scriptClassname != scr_const_script_model && ent->scriptClassname != scr_const_script_origin) {
            Scr_Error(va("entity %i is not a script_brushmodel, script_model, or script_origin", scriptObject));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", scriptObject));
        ent = NULL;
    }

    if ((ent->flags & SCRIPT_MOVER_COMMAND_BLOCKED_FLAG) != 0) {
        return;
    }

    distance = Scr_GetFloat(0);
    ScriptEntCmdGetCommandTimes(&totalTime, &accelTime, &decelTime);
    target[0] = ent->currentAngles[0];
    target[1] = ent->currentAngles[1];
    target[2] = ent->currentAngles[2];
    target[axis] += distance;
    ScriptMover_Rotate(ent, target, totalTime, accelTime, decelTime);
}

void ScriptEntCmd_RotatePitch(uint32_t scriptObject)
{
    ScriptEnt_RotateAxis(scriptObject, 0);
}

void ScriptEntCmd_RotateYaw(uint32_t scriptObject)
{
    ScriptEnt_RotateAxis(scriptObject, 1);
}

void ScriptEntCmd_RotateRoll(uint32_t scriptObject)
{
    ScriptEnt_RotateAxis(scriptObject, 2);
}

void ScriptEntCmd_RotateVelocity(uint32_t scriptObject)
{
    gentity_t *ent;
    vec3_t velocity;
    float totalTime;
    float accelTime;
    float decelTime;

    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
        if (ent->scriptClassname != scr_const_script_brushmodel && ent->scriptClassname != scr_const_script_model && ent->scriptClassname != scr_const_script_origin) {
            Scr_Error(va("entity %i is not a script_brushmodel, script_model, or script_origin", scriptObject));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", scriptObject));
        ent = NULL;
    }

    if ((ent->flags & SCRIPT_MOVER_COMMAND_BLOCKED_FLAG) != 0) {
        return;
    }

    Scr_GetVector(0, velocity);
    ScriptEntCmdGetCommandTimes(&totalTime, &accelTime, &decelTime);
    ScriptMover_RotateSpeed(ent, velocity, totalTime, accelTime, decelTime);
}

void ScriptEntCmd_Solid(uint32_t scriptObject)
{
    gentity_t *ent;

    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
        if (ent->scriptClassname != scr_const_script_brushmodel && ent->scriptClassname != scr_const_script_model && ent->scriptClassname != scr_const_script_origin) {
            Scr_Error(va("entity %i is not a script_brushmodel, script_model, or script_origin", scriptObject));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", scriptObject));
        ent = NULL;
    }

    if (ent->scriptClassname == scr_const_script_origin) {
        G_DPrintf("cannot use the solid/notsolid commands on a script_origin entity\n");
    } else if (ent->scriptClassname == scr_const_script_model) {
        G_DPrintf("cannot use the solid/notsolid commands on a script_model entity\n");
    } else {
        ent->scriptContents = CONTENTS_SOLID;
    }
}

void ScriptEntCmd_NotSolid(uint32_t scriptObject)
{
    gentity_t *ent;

    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
        if (ent->scriptClassname != scr_const_script_brushmodel && ent->scriptClassname != scr_const_script_model && ent->scriptClassname != scr_const_script_origin) {
            Scr_Error(va("entity %i is not a script_brushmodel, script_model, or script_origin", scriptObject));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", scriptObject));
        ent = NULL;
    }

    if (ent->scriptClassname == scr_const_script_origin) {
        G_DPrintf("cannot use the solid/notsolid commands on a script_origin entity\n");
    } else if (ent->scriptClassname == scr_const_script_model) {
        G_DPrintf("cannot use the solid/notsolid commands on a script_model entity\n");
    } else {
        ent->scriptContents = SCRIPT_ORIGIN_CONTENTS;
    }
}

const script_method_t scriptent_methods[SCRIPTENT_METHOD_COUNT] = {
    {"moveto", ScriptEntCmd_MoveTo},
    {"movex", ScriptEntCmd_MoveX},
    {"movey", ScriptEntCmd_MoveY},
    {"movez", ScriptEntCmd_MoveZ},
    {"movegravity", ScriptEntCmd_GravityMove},
    {"rotateto", ScriptEntCmd_RotateTo},
    {"rotatepitch", ScriptEntCmd_RotatePitch},
    {"rotateyaw", ScriptEntCmd_RotateYaw},
    {"rotateroll", ScriptEntCmd_RotateRoll},
    {"rotatevelocity", ScriptEntCmd_RotateVelocity},
    {"solid", ScriptEntCmd_Solid},
    {"notsolid", ScriptEntCmd_NotSolid},
};

typedef char scriptent_methods_count_check[
    (sizeof(scriptent_methods) / sizeof(scriptent_methods[0]) ==
     SCRIPTENT_METHOD_COUNT) ? 1 : -1];

script_method_callback_t ScriptEnt_GetMethod(const char **name)
{
    {
        uint32_t index = 0;
        for (; index < SCRIPTENT_METHOD_COUNT; index++) {
            if (strcmp(*name, scriptent_methods[index].name) == 0) {
                *name = scriptent_methods[index].name;
                return scriptent_methods[index].callback;
            }
        }
    }

    return 0;
}

#ifdef __cplusplus
}
#endif
