/*
 * Retail game g_svcmds translation unit (0x2004e970..0x2004f240): functions in
 * retail address order.
 */
#include <stdint.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
 * (g_svcmds.c) are tentative definitions. */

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


/* ---- data of this retail unit (former game_globals.c) ---- */
static ipFilter_t ipFilters[MAX_IP_FILTERS];
static int numIPFilters;



qboolean StringToFilter(const char *text, ipFilter_t *filter)
{
    uint8_t mask[IP_FILTER_OCTET_COUNT];
    uint8_t compare[IP_FILTER_OCTET_COUNT];
    char octet[IP_FILTER_OCTET_BUFFER_SIZE];

    memset(mask, 0, sizeof(mask));
    memset(compare, 0, sizeof(compare));

    {
        int index = 0;
        for (; index < IP_FILTER_OCTET_COUNT; index++) {
        int length;

            if (text[0] < '0' || text[0] > '9') {
                G_Printf("Bad filter address: %s\n", text);
                return qfalse;
            }

            length = 0;
            while (text[0] >= '0' && text[0] <= '9') {
                octet[length] = text[0];
                length++;
                text++;
            }
            octet[length] = '\0';

            compare[index] = (uint8_t)atoi(octet);
            if (compare[index] != 0) {
                mask[index] = 0xffu;
            }

            if (text[0] == '\0') {
                break;
            }
            text++;
        }
    }

    memcpy(&filter->mask, mask, sizeof(filter->mask));
    memcpy(&filter->compare, compare, sizeof(filter->compare));
    return qtrue;
}

void UpdateIPBans(void)
{
    char cvarValue[MAX_STRING_CHARS];

    cvarValue[0] = '\0';
    {
        int index = 0;
        for (; index < numIPFilters; index++) {
        uint8_t octets[IP_FILTER_OCTET_COUNT];

            if (ipFilters[index].compare == UINT32_MAX) {
                continue;
            }


            memcpy(octets, &ipFilters[index].compare, sizeof(octets));
            Com_sprintf(cvarValue + strlen(cvarValue), sizeof(cvarValue) - strlen(cvarValue),
                        "%i.%i.%i.%i ", octets[0], octets[1], octets[2], octets[3]);
        }
    }

    trap_Cvar_Set(IP_FILTER_CVAR_NAME, cvarValue);
}

qboolean G_FilterPacket(const char *from)
{
    uint8_t octets[IP_FILTER_OCTET_COUNT];
    uint32_t in;

    {
        int index = 0;
        /* The outer guard and digit loop read the character separately. */
        for (; *(const volatile char *)from != '\0' && index < IP_FILTER_OCTET_COUNT;) {
            octets[index] = 0;
            while (from[0] >= '0' && from[0] <= '9') {
                octets[index] = (uint8_t)(octets[index] * 10 + from[0] - '0');
                from++;
            }

            if (from[0] == '\0' || from[0] == ':') {
                break;
            }
            index++;
            from++;
        }
    }

    memcpy(&in, octets, sizeof(in));
    {
        int index = 0;
        for (; index < numIPFilters; index++) {
            if ((in & ipFilters[index].mask) == ipFilters[index].compare) {
                return g_filterBan.integer != 0;
            }
        }
    }

    return g_filterBan.integer == 0;
}

void AddIP(const char *ip)
{
    int index;

    for (index = 0; index < numIPFilters; index++) {
        if (ipFilters[index].compare == UINT32_MAX) {
            break;
        }
    }

    if (index == numIPFilters) {
        if (numIPFilters == MAX_IP_FILTERS) {
            G_Printf(IP_FILTER_FULL_MESSAGE);
            return;
        }
        numIPFilters++;
    }

    if (StringToFilter(ip, &ipFilters[index]) == qfalse) {
        ipFilters[index].compare = UINT32_MAX;
    }

    UpdateIPBans();
}

void G_ProcessIPBans(void)
{
    char banIPs[MAX_STRING_CHARS];
    char *token;
    char *cursor;

    numIPFilters = 0;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    Q_strncpyz(banIPs, g_banIPs.string, sizeof(banIPs));

    cursor = g_banIPs.string;
    token = cursor;
    while (cursor[0] != '\0') {
        cursor = strchr(cursor, ' ');
        if (cursor == 0) {
            break;
        }

        while (cursor[0] == ' ') {
            cursor[0] = '\0';
            cursor++;
        }

        if (token[0] != '\0') {
            AddIP(token);
        }
        token = cursor;
    }
}

void Svcmd_AddIP_f(void)
{
    char ip[MAX_STRING_CHARS];

    if (trap_Argc() < 2) {
        G_Printf(IP_FILTER_ADD_USAGE);
    } else {
        trap_Argv(1, ip, sizeof(ip));
        AddIP(ip);
    }
}

void Svcmd_RemoveIP_f(void)
{
    char ip[MAX_STRING_CHARS];
    ipFilter_t filter;

    if (trap_Argc() < 2) {
        G_Printf(IP_FILTER_REMOVE_USAGE);
        return;
    }

    trap_Argv(1, ip, sizeof(ip));
    if (StringToFilter(ip, &filter) == qfalse) {
        return;
    }

    {
        int index = 0;
        for (; index < numIPFilters; index++) {
            if (ipFilters[index].mask == filter.mask &&
                ipFilters[index].compare == filter.compare) {
                ipFilters[index].compare = UINT32_MAX;
                G_Printf(IP_FILTER_REMOVED_MESSAGE);
                UpdateIPBans();
                return;
            }
        }
    }

    G_Printf(IP_FILTER_NOT_FOUND_FORMAT, ip);
}

void Svcmd_EntityList_f(void)
{
    gentity_t *ent = &g_entities[1];
    int usedCount = 0;

    {
        int entityNum = 1;
        for (; entityNum < level.num_entities; entityNum++, ent++) {
            if (ent->linked == 0) {
                continue;
            }

            usedCount++;
            G_Printf(CONSOLE_ENTITY_INDEX_FORMAT, entityNum);

            switch (ent->s.eType) {
            case ET_GENERAL:
                G_Printf("ET_GENERAL          ");
                break;
            case ET_PLAYER:
                G_Printf("ET_PLAYER           ");
                break;
            case ET_ITEM:
                G_Printf("ET_ITEM             ");
                break;
            case ET_MISSILE:
                G_Printf("ET_MISSILE          ");
                break;
            case ET_MOVER:
                G_Printf("ET_MOVER            ");
                break;
            case ET_PORTAL:
                G_Printf("ET_PORTAL           ");
                break;
            case ET_INVISIBLE:
                G_Printf("ET_INVISIBLE        ");
                break;
            case ET_SCRIPTMOVER:
                G_Printf("ET_SCRIPTMOVER      ");
                break;
            case ET_SOUND_BLEND:
                G_Printf("ET_SOUND_BLEND      ");
                break;
            case ET_VEHICLE:
                G_Printf("ET_VEHICLE          ");
                break;
            default:
                G_Printf(CONSOLE_ENTITY_TYPE_FORMAT, ent->s.eType);
                break;
            }

            if (ent->scriptClassname != 0) {
                G_Printf(CONSOLE_ENTITY_ORIGIN_FORMAT,
                         SL_ConvertToString(ent->scriptClassname),
                         (double)ent->currentOrigin[0],
                         (double)ent->currentOrigin[1],
                         (double)ent->currentOrigin[2]);
            }

            G_Printf(CONSOLE_ENTITY_LINE_END);
        }
    }

    G_Printf(CONSOLE_ENTITY_TOTAL_FORMAT, usedCount);
}

gclient_t *ClientForString(const char *text)
{
    if (text[0] >= '0' && text[0] <= '9') {
        int clientNum = atoi(text);
        gclient_t *client;

        if (clientNum < 0 || clientNum >= level.maxclients) {
            Com_Printf(CONSOLE_BAD_CLIENT_SLOT_FORMAT, clientNum);
            return 0;
        }

        client = &level.clients[clientNum];
        if (client->connectedState == 0) {
            G_Printf(CONSOLE_CLIENT_NOT_CONNECTED_FORMAT, clientNum);
            return 0;
        }

        return client;
    }

    {
        int clientNum = 0;
        for (; clientNum < level.maxclients; clientNum++) {
            gclient_t *client = &level.clients[clientNum];

            if (client->connectedState != 0 &&
                Q_stricmp(client->userInfoName, text) == 0) {
                return client;
            }
        }
    }

    G_Printf(CONSOLE_USER_NOT_FOUND_FORMAT, text);
    return 0;
}

int ConsoleCommand(void)
{
    char cmd[MAX_STRING_CHARS];

    trap_Argv(0, cmd, sizeof(cmd));

    if (Q_stricmp(cmd, "entitylist") == 0) {
        Svcmd_EntityList_f();
        return 1;
    }

    if (Q_stricmp(cmd, "addip") == 0) {
        Svcmd_AddIP_f();
        return 1;
    }

    if (Q_stricmp(cmd, "removeip") == 0) {
        Svcmd_RemoveIP_f();
        return 1;
    }

    if (Q_stricmp(cmd, "listip") == 0) {
        trap_SendConsoleCommand(CONSOLE_LISTIP_EXEC_TIME,
                                CONSOLE_LISTIP_COMMAND);
        return 1;
    }

    if (g_dedicated.integer != 0 &&
        Q_stricmp(cmd, CONSOLE_SAY_COMMAND) == 0) {
        trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS,
                               CONSOLE_SAY_RELIABLE,
                               va(CONSOLE_SAY_FORMAT, ConcatArgs(1)));
        return 1;
    }

    return 0;
}
