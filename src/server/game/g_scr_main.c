/*
 * Retail game g_scr_main translation unit (0x20035530..0x2003dad0): functions in
 * retail address order.
 */
#include <stdint.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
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
#include "game_functions.h"

extern gitem_t bg_itemlist[];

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


/* ---- declarations of the former script_cvar.c ---- */
void trap_Cvar_VariableStringBuffer(const char *name, char *buffer, int size);
int trap_Cvar_VariableIntegerValue(const char *name);
float trap_Cvar_VariableValue(const char *name);
void trap_Cvar_Register(vmCvar_t *cvar, const char *name, const char *value,
                        int flags);
void trap_Cvar_Set(const char *name, const char *value);

#define SCRIPT_CVAR_CLEAN_LIMIT 8192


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

/* ---- declarations of the former spatial_methods.c ---- */
#define SCRIPT_STANCE_FLAG_PRONE UINT32_C(1)
#define SCRIPT_STANCE_FLAG_CROUCHED UINT32_C(2)


/* ---- declarations of the former script_entity_methods.c ---- */
#define ENTITY_FLAG_HIDDEN 0x00001000u
#define ENTITY_FLAG_GRENADE_TOUCH_DAMAGE 0x00008000u
#define ENTITY_FLAG_NO_GRENADE_BOUNCE 0x00010000u
#define CLEARVEHICLEPOSITION_MAX_ENTITIES 10
#define CLEARVEHICLEPOSITION_CONTENTS_MASK MASK_CLEAR_VEHICLE_POSITION
#define VERIFYPOSITION_MAX_ENTITIES 10
#define VERIFYPOSITION_EXTRA_CONTENTS 0x00800000u
#define VERIFYPOSITION_CONTENTS_MASK      (CONTENTS_BODY | VERIFYPOSITION_EXTRA_CONTENTS)
#define VERIFYPOSITION_VEHICLE_BOUNDS_SCALE 1.2f
#define VERIFYPOSITION_VEHICLE_BOTTOM_ADJUST 32.0f
#define HINT_STRING_CONFIGSTRING_BASE CS_HINTSTRINGS
#define HINT_STRING_CONFIGSTRING_COUNT CS_HINTSTRINGS_COUNT
#define CURSOR_HINT_TABLE_LIMIT 267
#define HINTSTRING_INHERIT 255
#define HINTSTRING_INHERIT_TEXT ""
#define HINT_INHERIT_STRING "HINT_INHERIT"
#define SET_HINTSTRING_TRIGGER_USE_ERROR      "The setHintString command only works on trigger_use entities.\n"
#define HINTSTRING_LIMIT_ERROR      "Too many different hintstring values. Max allowed is %i different strings"
#define SOUND_EVENT_DURATION_MSEC 300
#define SCRIPT_ENTITY_FREE_DELAY_MSEC 100

qboolean trap_EntityContact(const float *mins, const float *maxs,
                            gentity_t *ent);
qboolean trap_EntityContactCapsule(const float *mins, const float *maxs,
                                   gentity_t *ent);
int trap_EntitiesInBox(const float *mins, const float *maxs,
                              int *entityList, int maxCount, int contentMask);
void trap_Trace(trace_t *trace, const float *start, const float *mins,
                       const float *maxs, const float *end, int passEntityNum,
                       int contentMask);

/* ---- declarations of the former script_objectives.c ---- */
#define OBJECTIVE_ADD_USAGE_ERROR      "objective_add needs at least the first two parameters out of its parameter list of: index state [string] [position]\n"
#define OBJECTIVE_INDEX_ERROR      "index %i is an illegal objective index. Valid indexes are 0 to %i\n"
#define OBJECTIVE_STATE_ERROR      "Illegal objective state \"%s\". Valid states are \"empty\", \"invisible\", \"current\"\n"
#define OBJECTIVE_TEAM_ERROR      "Illegal team string '%s'. Must be allies, axis, or none."

enum { OBJECTIVE_ICON_MAX_LEN = MAX_QPATH - 1 };
enum { OBJECTIVE_ADD_POSITION_ARGS = 3, OBJECTIVE_ADD_ICON_ARGS = 4 };

int G_ShaderIndex(const char *name);

/* ---- declarations of the former script_getangledelta.c ---- */
#pragma intrinsic(atan2)


/* Functions used before their definition in retail order. */
void ClearObjective(objective_t *objective);
void GScr_PrecacheVehicle(void);
void Scr_GetEntArray(void);
void GScr_NewClientHudElem(void);
void GScr_NewTeamHudElem(void);
void GScr_GetNumVehicles(void);
void GScr_NewHudElem(void);
void Scr_GetEnt(void);


const char *script_class_names[SCRIPT_CLASS_MAP_COUNT] = {
    SCRIPT_CLASS_ENTITY_NAME, SCRIPT_CLASS_HUDELEM_NAME, SCRIPT_CLASS_VEHICLE_NODE_NAME
};

/* ---- data of this retail unit (former game_globals.c) ---- */
scr_data_t g_scr_data;
scr_const_t scr_const;


uint16_t GScr_AllocString(const char *value)
{
    return Scr_AllocString(value, 1);
}

void GScr_LoadConsts(void)
{
    scr_const.active = GScr_AllocString("active");
    scr_const.air_strike = GScr_AllocString("air strike");
    scr_const.allies = GScr_AllocString("allies");
    scr_const.animdone = GScr_AllocString("animdone");
    scr_const.axis = GScr_AllocString("axis");
    scr_const.bodyque = GScr_AllocString("bodyque");
    scr_const.combat = GScr_AllocString("combat");
    scr_const.connected = GScr_AllocString("connected");
    scr_const.connecting = GScr_AllocString("connecting");
    scr_const.count = GScr_AllocString("count");
    scr_const.crouch = GScr_AllocString("crouch");
    scr_const.crowbar = GScr_AllocString("crowbar");
    scr_const.current = GScr_AllocString("current");
    scr_const.damage = GScr_AllocString("damage");
    scr_const.death = GScr_AllocString("death");
    scr_const.disconnected = GScr_AllocString("disconnected");
    scr_const.dlight = GScr_AllocString("dlight");
    scr_const.done = GScr_AllocString("done");
    scr_const.empty = GScr_AllocString("empty");
    scr_const.enemy = GScr_AllocString("enemy");
    scr_const.enemyhidden = GScr_AllocString("enemyhidden");
    scr_const.enemyvisible = GScr_AllocString("enemyvisible");
    scr_const.entity = GScr_AllocString("entity");
    scr_const.failed = GScr_AllocString("failed");
    scr_const.flamebarrel = GScr_AllocString("flamebarrel");
    scr_const.fraction = GScr_AllocString("fraction");
    scr_const.func_door = GScr_AllocString("func_door");
    scr_const.func_door_rotating = GScr_AllocString("func_door_rotating");
    scr_const.func_rotating = GScr_AllocString("func_rotating");
    scr_const.func_tramcar = GScr_AllocString("func_tramcar");
    scr_const.goal = GScr_AllocString("goal");
    scr_const.grenade_projectile = GScr_AllocString("grenade");
    scr_const.info_notnull = GScr_AllocString("info_notnull");
    scr_const.invisible = GScr_AllocString("invisible");
    scr_const.key1 = GScr_AllocString("key1");
    scr_const.key2 = GScr_AllocString("key2");
    scr_const.killanimscript = GScr_AllocString("killanimscript");
    scr_const.left = GScr_AllocString("left");
    scr_const.misc_flak = GScr_AllocString("misc_flak");
    scr_const.misc_mg42 = GScr_AllocString("misc_mg42");
    scr_const.misc_turret = GScr_AllocString("misc_turret");
    scr_const.misc_tagemitter = GScr_AllocString("misc_tagemitter");
    scr_const.mortar = GScr_AllocString("mortar");
    scr_const.movedone = GScr_AllocString("movedone");
    scr_const.noclass = GScr_AllocString("noclass");
    scr_const.noenemy = GScr_AllocString("noenemy");
    scr_const.noncombat = GScr_AllocString("noncombat");
    scr_const.normal = GScr_AllocString("normal");
    scr_const.pistol = GScr_AllocString("pistol");
    scr_const.plane_waypoint = GScr_AllocString("plane_waypoint");
    scr_const.player = GScr_AllocString("player");
    scr_const.position = GScr_AllocString("position");
    scr_const.primary = GScr_AllocString("primary");
    scr_const.primaryb = GScr_AllocString("primaryb");
    scr_const.prone = GScr_AllocString("prone");
    scr_const.reached_end_node = GScr_AllocString("reached_end_node");
    scr_const.reached_wait_node = GScr_AllocString("reached_wait_node");
    /* Apparent ORIGINAL-source bug, preserved: stock loads the same string
     * into both slots (uo_game_mp_x86.dll 0x20035979 and 0x2003598c push
     * rodata 0x2007aaf8 back-to-back into table slots 0x20110370/0x20110372;
     * no "reached_wait_speed"-like sibling exists in rdata). Do not "fix". */
    scr_const.reached_wait_node_threshold = GScr_AllocString("reached_wait_node");
    scr_const.right = GScr_AllocString("right");
    scr_const.rocket_projectile = GScr_AllocString("rocket");
    scr_const.rotatedone = GScr_AllocString("rotatedone");
    scr_const.script_brushmodel = GScr_AllocString("script_brushmodel");
    scr_const.script_model = GScr_AllocString("script_model");
    scr_const.script_origin = GScr_AllocString("script_origin");
    scr_const.script_vehicle = GScr_AllocString("script_vehicle");
    scr_const.script_vehicle_corpse = GScr_AllocString("script_vehicle_corpse");
    scr_const.script_vehicle_node = GScr_AllocString("script_vehicle_collmap");
    scr_const.front_left = GScr_AllocString("front_left");
    scr_const.front_right = GScr_AllocString("front_right");
    scr_const.back_left = GScr_AllocString("back_left");
    scr_const.back_right = GScr_AllocString("back_right");
    scr_const.middle_left = GScr_AllocString("middle_left");
    scr_const.middle_right = GScr_AllocString("middle_right");
    scr_const.scriptcamera = GScr_AllocString("scriptcamera");
    scr_const.spawned = GScr_AllocString("spawned");
    scr_const.spectator = GScr_AllocString("spectator");
    scr_const.stand = GScr_AllocString("stand");
    scr_const.surfacetype = GScr_AllocString("surfacetype");
    scr_const.tag_engine1 = GScr_AllocString("tag_engine1");
    scr_const.tag_engine2 = GScr_AllocString("tag_engine2");
    scr_const.target_location = GScr_AllocString("target_location");
    scr_const.target_script_trigger = GScr_AllocString("target_script_trigger");
    scr_const.tempEntity = GScr_AllocString("tempEntity");
    scr_const.muzzleEntity = GScr_AllocString("muzzleEntity");
    scr_const.smokegrenade = GScr_AllocString("smokegrenade");
    scr_const.touch = GScr_AllocString("touch");
    scr_const.trigger = GScr_AllocString("trigger");
    scr_const.trigger_use = GScr_AllocString("trigger_use");
    scr_const.trigger_damage = GScr_AllocString("trigger_damage");
    scr_const.trigger_mount = GScr_AllocString("trigger_mount");
    scr_const.trigger_friendlyfire = GScr_AllocString("trigger_lookat");
    scr_const.truck_cam = GScr_AllocString("truck_cam");
    scr_const.turret_fire = GScr_AllocString("turret_fire");
    scr_const.turret_alt_fire = GScr_AllocString("turret_alt_fire");
    scr_const.turret_gunner_fire = GScr_AllocString("turret_gunner_fire");
    scr_const.turret_on_target = GScr_AllocString("turret_on_target");
    scr_const.turret_on_vistarget = GScr_AllocString("turret_on_vistarget");
    scr_const.xmodel_airborne = GScr_AllocString("xmodel/airborne");
    scr_const.xmodel_wehrmacht = GScr_AllocString("xmodel/wehrmacht");
    scr_const.worldspawn = GScr_AllocString("worldspawn");
    scr_const.begin = GScr_AllocString("begin");
    scr_const.dynamite = GScr_AllocString("dynamite");
    scr_const.explosive_indicator = GScr_AllocString("explosive_indicator");
    scr_const.flamechunk = GScr_AllocString("flamechunk");
    scr_const.follow = GScr_AllocString("follow");
    scr_const.free = GScr_AllocString("free");
    scr_const.freed = GScr_AllocString("freed");
    scr_const.func_leaky = GScr_AllocString("func_leaky");
    scr_const.info_player_checkpoint = GScr_AllocString("info_player_checkpoint");
    scr_const.initialize = GScr_AllocString("initialize");
    scr_const.intermission = GScr_AllocString("intermission");
    scr_const.item_stamina_brandy = GScr_AllocString("item_stamina_brandy");
    scr_const.menuresponse = GScr_AllocString("menuresponse");
    scr_const.misc_gunner_gun = GScr_AllocString("misc_gunner_gun");
    scr_const.misc_gunner_ring = GScr_AllocString("misc_gunner_ring");
    scr_const.mp_info_player_deathmatch = GScr_AllocString("mp_info_player_deathmatch");
    scr_const.mp_info_player_intermission = GScr_AllocString("mp_info_player_intermission");
    scr_const.mp_team_alliedplayer_respawn = GScr_AllocString("mp_team_alliedplayer_respawn");
    scr_const.mp_team_alliedplayer_start = GScr_AllocString("mp_team_alliedplayer_start");
    scr_const.mp_team_axisplayer_respawn = GScr_AllocString("mp_team_axisplayer_respawn");
    scr_const.mp_team_axisplayer_start = GScr_AllocString("mp_team_axisplayer_start");
    scr_const.nail = GScr_AllocString("nail");
    scr_const.not_ = GScr_AllocString("not");
    scr_const.playing = GScr_AllocString("playing");
    scr_const.prox_mine = GScr_AllocString("prox_mine");
    scr_const.reset = GScr_AllocString("reset");
    scr_const.script_mover = GScr_AllocString("script_mover");
    scr_const.script_multiplayer = GScr_AllocString("script_multiplayer");
    scr_const.spear = GScr_AllocString("spear");
    scr_const.sprint = GScr_AllocString("sprint");
    scr_const.tag_hand = GScr_AllocString("tag_hand");
    scr_const.tag_rider = GScr_AllocString("tag_rider");
    scr_const.tag_ring = GScr_AllocString("tag_ring");
    scr_const.team_CTF_blueflag = GScr_AllocString("team_CTF_blueflag");
    scr_const.team_CTF_redflag = GScr_AllocString("team_CTF_redflag");
    scr_const.team_WOLF_checkpoint = GScr_AllocString("team_WOLF_checkpoint");
    scr_const.team_WOLF_objective = GScr_AllocString("team_WOLF_objective");
    scr_const.trigger_aidoor = GScr_AllocString("trigger_aidoor");
    scr_const.trigger_flagonly = GScr_AllocString("trigger_flagonly");
    scr_const.trigger_multiple = GScr_AllocString("trigger_multiple");
    scr_const.trigger_objective_info = GScr_AllocString("trigger_objective_info");
    scr_const.waiting_for_players = GScr_AllocString("waiting_for_players");
    scr_const.no_bounce_missile = GScr_AllocString("WP");
    scr_const.zombiespit = GScr_AllocString("zombiespit");
    scr_const.none = GScr_AllocString("none");
    scr_const.dead = GScr_AllocString("dead");
    scr_const.auto_change = GScr_AllocString("auto_change");
    scr_const.manual_change = GScr_AllocString("manual_change");
    scr_const.freelook = GScr_AllocString("freelook");
    scr_const.activated = GScr_AllocString("activated");
    scr_const.deactivated = GScr_AllocString("deactivated");
    scr_const.vehicle_collision = GScr_AllocString("vehicle_collision");
    scr_const.vehicle_activated = GScr_AllocString("vehicle_activated");
    scr_const.vehicle_deactivated = GScr_AllocString("vehicle_deactivated");
    scr_const.vsay = GScr_AllocString("vsay");
    scr_const.artillery_impact = GScr_AllocString("artillery");
    scr_const.overheating = GScr_AllocString("overheating");
    scr_const.squad_alpha = GScr_AllocString("squad_alpha");
    scr_const.squad_bravo = GScr_AllocString("squad_bravo");
}

void Scr_LoadLevel(void)
{
    if (g_scr_data.levelScriptMain != 0) {
        uint16_t threadId = Scr_ExecThread(g_scr_data.levelScriptMain, 0);

        Scr_FreeThread(threadId);
    }
}

uint32_t Script_LoadFunctionHandle(const char *scriptName, const char *labelName,
                                   qboolean required)
{
    uint32_t handle;

    if (Scr_LoadScript(scriptName) == 0 && required) {
        G_Error("Could not find script '%s'", scriptName);
    }

    handle = Scr_GetFunctionHandle(scriptName, labelName);
    if (handle == 0 && required) {
        G_Error("Could not find label '%s' in script '%s'", labelName,
                scriptName);
    }

    return handle;
}

void GScr_LoadGameTypeScript(void)
{
    char scriptName[MAX_QPATH];

    Com_sprintf(scriptName, sizeof(scriptName), GAMETYPE_SCRIPT_PATH,
                g_gametype.string);
    g_scr_data.gametypeScriptMain =
        Script_LoadFunctionHandle(scriptName, SCRIPT_MAIN_LABEL, qtrue);
    g_scr_data.gametypeStart =
        Script_LoadFunctionHandle(GAMETYPE_CALLBACK_SETUP_SCRIPT,
                                  SCRIPT_CALLBACK_START_GAMETYPE, qtrue);
    g_scr_data.playerConnect =
        Script_LoadFunctionHandle(GAMETYPE_CALLBACK_SETUP_SCRIPT,
                                  SCRIPT_CALLBACK_PLAYER_CONNECT, qtrue);
    g_scr_data.playerDisconnect =
        Script_LoadFunctionHandle(GAMETYPE_CALLBACK_SETUP_SCRIPT,
                                  SCRIPT_CALLBACK_PLAYER_DISCONNECT, qtrue);
    g_scr_data.playerDamage =
        Script_LoadFunctionHandle(GAMETYPE_CALLBACK_SETUP_SCRIPT,
                                  SCRIPT_CALLBACK_PLAYER_DAMAGE, qtrue);
    g_scr_data.playerKilled =
        Script_LoadFunctionHandle(GAMETYPE_CALLBACK_SETUP_SCRIPT,
                                  SCRIPT_CALLBACK_PLAYER_KILLED, qtrue);
}

void GScr_LoadLevelScript(void)
{
    vmCvar_t mapname;
    char scriptName[MAX_QPATH];

    trap_Cvar_Register(&mapname, LEVEL_MAPNAME_CVAR, "",
                       LEVEL_MAPNAME_CVAR_FLAGS);
    Com_sprintf(scriptName, sizeof(scriptName), LEVEL_SCRIPT_PATH,
                mapname.string);
    g_scr_data.levelScriptMain =
        Script_LoadFunctionHandle(scriptName, SCRIPT_MAIN_LABEL, qfalse);
}

void GScr_RegisterScriptClasses(void)
{
    g_scr_data.classMap[SCRIPT_OBJECT_ENTITY].name =
        script_class_names[SCRIPT_OBJECT_ENTITY];
    g_scr_data.classMap[SCRIPT_OBJECT_HUDELEM].name =
        script_class_names[SCRIPT_OBJECT_HUDELEM];
    g_scr_data.classMap[SCRIPT_OBJECT_VEHICLE_NODE].name =
        script_class_names[SCRIPT_OBJECT_VEHICLE_NODE];

    Scr_SetClassMap(g_scr_data.classMap, (int)SCRIPT_CLASS_MAP_COUNT);
    GScr_AddFieldsForEntity();
    GScr_AddFieldsForHudElems();
    GScr_AddFieldsForRadiant();
}

void *GScr_AllocAnimTreeMemory(size_t size)
{
    return trap_Hunk_AllocLowInternal(size);
}

void GScr_LoadScripts(void)
{
    int32_t runtimeAnimationCount = 0;
    bg_runtime_animation_t runtimeAnimations[BG_ANIM_MAX_ANIMATIONS];

    trap_Cvar_Set(SCRIPT_ATMOS_CVAR, SCRIPT_ATMOS_DEFAULT);
    Scr_BeginLoadScripts();
    GScr_LoadGameTypeScript();
    GScr_LoadLevelScript();
    GScr_RegisterScriptClasses();
    Scr_EndLoadScripts();
    BG_FindAnims();
    BG_AnimParseAnimScript(&bgs.animationTable, runtimeAnimations,
                           &runtimeAnimationCount);
    Scr_PrecacheAnimTrees(GScr_AllocAnimTreeMemory);
    BG_FindAnimTrees();
    Scr_EndLoadAnimTrees();
    BG_FinalizePlayerAnims();
    BG_LoadAnimTreeInstances();
}

void GScr_FreeScripts(void)
{
    Scr_RemoveClassMap();
}

/* Original Win32 RVA 0x365f0: unsigned object-id bound and entity-array lookup. */
gentity_t *script_object_to_gentity(uint32_t scriptObject)
{
    gentity_t *result;

    if (scriptObject < MAX_GENTITIES) {
        result = &g_entities[scriptObject];
    } else {
        Scr_ObjectError("not an entity");
        result = 0;
    }

    return result;
}

/* Original Win32 RVA 0x36620: client check, target-name fallback and diagnostic arguments. */
gentity_t *script_object_to_player(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->client == 0) {
        const char *targetname = ent->targetname != 0 ? SL_ConvertToString(ent->targetname) : "<undefined>";

        Scr_Error(va("only valid on players; called on entity %i at %.0f %.0f %.0f classname %s targetname %s\n",
                     (int)scriptObject,
                     (double)ent->currentOrigin[0],
                     (double)ent->currentOrigin[1],
                     (double)ent->currentOrigin[2],
                     SL_ConvertToString(ent->scriptClassname),
                     targetname));
    }

    return ent;
}

void script_func_print(void)
{
    int paramCount;

    if (g_NoScriptSpam.integer != 0) {
        return;
    }

    paramCount = Scr_GetNumParam();
    {
        int index = 0;
        for (; index < paramCount; index++) {
            Com_Printf("%s", Scr_GetDebugString(index));
        }
    }
}

void script_func_println(void)
{
    if (g_NoScriptSpam.integer != 0) {
        return;
    }

    script_func_print();
    Com_Printf("\n");
}

void Scr_LocalizationError(uint32_t index, const char *message)
{
    (void)index;
    /* The maintained product uses a literal conversion here; this private
     * reference retains the original format argument. */
    Com_Error(ERR_LOCALIZATION, message);
}

void Scr_ConstructMessageString(uint32_t index, char *buffer, uint32_t size,
                                script_message_mode_t mode)
{
    int charIndex;
    int paramIndex;
    int paramCount;
    int used;
    int textLength;
    script_variable_type_t type;
    int prefixLength;
    const char *text;
    qboolean needsPlainMarker = qtrue;
    const char *modeName;
    char *out;

    switch (mode) {
    case SCRIPT_MESSAGE_MODE_GAME:
        modeName = "Game Message";
        break;
    case SCRIPT_MESSAGE_MODE_CVAR_VALUE:
        modeName = "Cvar Value";
        break;
    case SCRIPT_MESSAGE_MODE_HINT_STRING:
        modeName = "Hint String";
        break;
    case SCRIPT_MESSAGE_MODE_ANNOUNCEMENT:
        modeName = "Announcement String";
        break;
    case SCRIPT_MESSAGE_MODE_CLIENT_CVAR_VALUE:
        modeName = "Client Cvar Value";
        break;
    case SCRIPT_MESSAGE_MODE_CLIENT_CHAT:
        modeName = "Client Chat Message";
        break;
    default:
        modeName = "BAD";
        break;
    }

    used = 0;
    buffer[used] = '\0';
    paramCount = Scr_GetNumParam();

    for (paramIndex = (int)index; paramIndex < paramCount; paramIndex++) {
        type = Scr_GetType(paramIndex);
        prefixLength = 0;

        if (type == SCRIPT_VAR_LOCALIZED_STRING) {
            text = Scr_GetIString(paramIndex);
            textLength = strlen(text);
            for (charIndex = 0; charIndex < textLength; charIndex++) {
                if (!isalnum(text[charIndex]) && text[charIndex] != '_') {
                    Scr_ParamError(paramIndex, va("Illegal localized string reference: %s (must contain only alpha-numeric characters and underscores", text));
                }
            }

            if (used) {
                prefixLength = 1;
            }
            if (textLength + used + prefixLength >= (int)size) {
                Scr_ParamError(paramIndex, va("%s is too long. Max length is %i\n", modeName, size));
            }
            if (prefixLength != 0) {
                buffer[used] = SCRIPT_LOCALIZED_SEPARATOR;
                buffer[used + 1] = '\0';
                used += prefixLength;
            }
            needsPlainMarker = qtrue;
        } else if (type == SCRIPT_VAR_OBJECT &&
                   Scr_GetPointerType(paramIndex) == SCRIPT_VAR_ENTITY) {
            gentity_t *ent = Scr_GetEntity(paramIndex);

            if (ent->client == 0) {
                Scr_ParamError(paramIndex, "Entity is not a player");
            }

            text = va(SCRIPT_PLAYER_NAME_MESSAGE_FORMAT,
                      ent->client->userInfoName);
            textLength = strlen(text);
            if (needsPlainMarker) {
                prefixLength = 1;
            }
            if (textLength + used + prefixLength >= (int)size) {
                Scr_ParamError(paramIndex, va("%s is too long. Max length is %i\n", modeName, size));
            }
            if (prefixLength != 0) {
                buffer[used] = SCRIPT_PLAIN_SEPARATOR;
                buffer[used + 1] = '\0';
                used += prefixLength;
            }
            needsPlainMarker = qfalse;
        } else {
            qboolean hasLetters = qfalse;
            text = Scr_GetString(paramIndex);
            textLength = strlen(text);
            for (charIndex = 0; charIndex < textLength; charIndex++) {
                if (text[charIndex] == SCRIPT_LOCALIZED_SEPARATOR || text[charIndex] == SCRIPT_PLAIN_SEPARATOR || text[charIndex] == SCRIPT_ESCAPE_CHAR) {
                    Scr_ParamError(paramIndex, va("bad escape character (%i) present in string", (int)text[charIndex]));
                }
                if (isalpha(text[charIndex])) {
                    if (!hasLetters && g_languagewarnings.integer) {
                        if (g_languagewarningsaserrors.integer) {
                            Scr_LocalizationError(paramIndex, va("non-localized %s strings are not allowed to have letters in them: \"%s\"", modeName, text));
                        } else {
                            Com_Printf("^3WARNING: Non-localized %s string is not allowed to have letters in it. Must be changed over to a localized string: \"%s\"\n", modeName, text);
                        }
                    }
                    hasLetters = qtrue;
                }
            }

            if (hasLetters) {
                if (used) {
                    prefixLength = 1;
                }
            } else if (needsPlainMarker) {
                prefixLength = 1;
            }

            if (textLength + used + prefixLength >= (int)size) {
                Scr_ParamError(paramIndex, va("%s is too long. Max length is %i\n", modeName, size));
            }
            if (hasLetters) {
                if (prefixLength) {
                    buffer[used] = SCRIPT_LOCALIZED_SEPARATOR;
                    buffer[used + 1] = '\0';
                    used += prefixLength;
                }
            } else if (prefixLength) {
                buffer[used] = SCRIPT_PLAIN_SEPARATOR;
                buffer[used + 1] = '\0';
                used += prefixLength;
            }
            needsPlainMarker = qfalse;
        }

        out = buffer + used;
        for (charIndex = 0; charIndex < textLength; charIndex++) {
            if (((unsigned char)text[charIndex] >= SCRIPT_MESSAGE_CONTROL_FIRST && (unsigned char)text[charIndex] <= SCRIPT_MESSAGE_CONTROL_LAST) || (unsigned char)text[charIndex] >= SCRIPT_MESSAGE_ASCII_LIMIT) {
                out[charIndex] = '.';
            } else {
                out[charIndex] = text[charIndex];
            }
        }
        out[charIndex] = '\0';
        used += textLength;
    }

    if (needsPlainMarker) {
        buffer[used] = SCRIPT_PLAIN_SEPARATOR;
        buffer[used + 1] = '\0';
    }
}

void Scr_MakeGameMessage(int entityNum, const char *command)
{
    char message[MAX_STRING_CHARS];

    Scr_ConstructMessageString(0, message, sizeof(message),
                               SCRIPT_MESSAGE_MODE_GAME);
    trap_SendServerCommand(entityNum, UNRELIABLE_SERVER_COMMAND,
                           va("%s \"%s\"", command, message));
}

void script_func_iprintln(void)
{
    Scr_MakeGameMessage(SERVER_COMMAND_ALL_CLIENTS,
                        SCRIPT_IPRINTLN_COMMAND);
}

void script_func_iprintlnbold(void)
{
    Scr_MakeGameMessage(SERVER_COMMAND_ALL_CLIENTS,
                        SCRIPT_IPRINTLN_BOLD_COMMAND);
}

void script_func_print3d(void)
{
    float scale = SCRIPT_DEBUG_DEFAULT_SCALE;
    vec4_t color = {1.0f, 1.0f, 1.0f, 1.0f};
    vec3_t rgb;
    vec3_t origin;
    const char *text;
    switch (Scr_GetNumParam()) {
    default:
        scale = Scr_GetFloat(4);
    case 4:
        color[3] = Scr_GetFloat(3);
    case 3:
        Scr_GetVector(2, rgb);
        color[0] = rgb[0];
        color[1] = rgb[1];
        color[2] = rgb[2];
    case 2:
        break;
    }

    text = Scr_GetString(1);
    Scr_GetVector(0, origin);
    trap_AddDebugString(origin, color, scale, text);
}

void script_func_line(void)
{
    int depthTest = SCRIPT_DEBUG_DEFAULT_DEPTH_TEST;
    vec4_t color = {1.0f, 1.0f, 1.0f, 1.0f};
    vec3_t rgb;
    vec3_t start;
    vec3_t end;
    switch (Scr_GetNumParam()) {
    default:
        depthTest = Scr_GetInt(4);
    case 4:
        color[3] = Scr_GetFloat(3);
    case 3:
        Scr_GetVector(2, rgb);
        color[0] = rgb[0];
        color[1] = rgb[1];
        color[2] = rgb[2];
    case 2:
        break;
    }

    Scr_GetVector(1, end);
    Scr_GetVector(0, start);
    trap_AddDebugLine(start, end, color, depthTest, SCRIPT_DEBUG_LINE_DURATION);
}

void script_func_assert(void)
{
}

void script_func_isdefined(void)
{
    script_variable_type_t type = Scr_GetType(0);

    if (type == SCRIPT_VAR_OBJECT) {
        int pointerType = Scr_GetPointerType(0);
        Scr_AddInt(pointerType < SCRIPT_VAR_DEAD_THREAD);
    } else {
        Scr_AddInt(type != SCRIPT_VAR_UNDEFINED);
    }
}

void script_func_isalive(void)
{
    if (Scr_GetType(0) != SCRIPT_VAR_OBJECT) {
        Scr_AddInt(qfalse);
        return;
    }
    if (Scr_GetPointerType(0) != SCRIPT_VAR_ENTITY) {
        Scr_AddInt(qfalse);
        return;
    }

    if (Scr_GetEntity(0)->health > 0) {
        Scr_AddInt(qtrue);
    } else {
        Scr_AddInt(qfalse);
    }
}

void script_func_isvalidplayer(void)
{
    gentity_t *ent;

    if (Scr_GetType(0) != SCRIPT_VAR_OBJECT) {
        Scr_AddInt(qfalse);
        return;
    }
    if (Scr_GetPointerType(0) != SCRIPT_VAR_ENTITY) {
        Scr_AddInt(qfalse);
        return;
    }

    ent = Scr_GetEntity(0);
    if (ent->linked != 0 && ent->client != 0 &&
        ent->client->connectedState == CON_CONNECTED) {
        Scr_AddInt(qtrue);
    } else {
        Scr_AddInt(qfalse);
    }
}

void GScr_GetCvar(void)
{
    const char *name = Scr_GetString(0);
    char value[MAX_STRING_CHARS];

    trap_Cvar_VariableStringBuffer(name, value, MAX_STRING_CHARS);
    Scr_AddString(value);
}

void GScr_GetCvarInt(void)
{
    const char *name = Scr_GetString(0);

    Scr_AddInt(trap_Cvar_VariableIntegerValue(name));
}

void GScr_GetCvarFloat(void)
{
    const char *name = Scr_GetString(0);

    Scr_AddFloat(trap_Cvar_VariableValue(name));
}

void GScr_SetCvar(void)
{
    const char *name = Scr_GetString(0);
    char messageValue[MAX_STRING_CHARS];
    char observedCleaned[MAX_STRING_CHARS];
    const char *value;
    int index;
    qboolean serverInfo;

    if (Scr_GetType(1) == SCRIPT_VAR_LOCALIZED_STRING) {
        Scr_ConstructMessageString(1, messageValue, MAX_STRING_CHARS, SCRIPT_MESSAGE_MODE_CVAR_VALUE);
        value = messageValue;
    } else {
        value = Scr_GetString(1);
    }

    (void)strlen(value);
    /* The retail clean pass has no consumer in this function. Its loop limit
     * exceeds the local array; retain that behavior in this private reference. */
    for (index = 0; index < SCRIPT_CVAR_CLEAN_LIMIT && value[index] != '\0'; index++) {
        observedCleaned[index] = Q_CleanCharacter(value[index]);
        if (observedCleaned[index] == '"') {
            observedCleaned[index] = '\'';
        }
    }

    serverInfo = Scr_GetNumParam() >= 3 && Scr_GetBool(2);
    trap_Cvar_Register(0, name, value, CVAR_SCRIPT_SETCVAR + (serverInfo ? CVAR_SCRIPT_SETCVAR_SERVERINFO : 0));
    trap_Cvar_Set(name, value);
}

void script_func_gettime(void)
{
    Scr_AddInt(level.time);
}

void script_func_getentbynum(void)
{
    uint32_t entityNumber = (uint32_t)Scr_GetInt(0);

    if (entityNumber < MAX_GENTITIES) {
        gentity_t *ent = script_object_to_gentity(entityNumber);

        if (ent->linked != 0) {
            Scr_AddEntity(ent);
        }
    }
}

void script_func_getweaponmodel(void)
{
    const char *weaponName = Scr_GetString(0);
    int weapon = (BG_GetWeaponIndexForName(weaponName) & 0xff);

    if (weapon == 0) {
        if (weaponName[0] != '\0' && Q_stricmp(weaponName, SCRIPT_WEAPON_NONE) != 0) {
            Com_Printf(va("unknown weapon '%s' in getWeaponModel\n", weaponName));
        }
        Scr_AddString(SCRIPT_EMPTY_STRING);
        return;
    }

    Scr_AddString(((weaponInfo_t*)BG_GetInfoForWeapon(weapon))->worldModel);
}

void script_func_getweaponclassname(void)
{
    const char *weaponName = Scr_GetString(0);
    int weapon = (BG_GetWeaponIndexForName(weaponName) & 0xff);
    int currentWeapon;

    if (weapon == 0) {
        if (weaponName[0] != '\0' && Q_stricmp(weaponName, SCRIPT_WEAPON_NONE) != 0) {
            Com_Printf(va("unknown weapon '%s' in getWeaponClassname\n", weaponName));
        }
        Scr_AddUndefined();
        return;
    }

    currentWeapon = weapon;
    do {
        const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(currentWeapon);
        const char *classname = weaponInfo->scriptClassname;
        if (classname[0] != '\0') {
            Scr_AddString(BG_GetInfoForWeapon(currentWeapon)->scriptClassname);
            return;
        }
        currentWeapon = weaponInfo->altWeapon;
    } while (currentWeapon != 0 && currentWeapon != weapon);
    Com_Printf(va("^3WARNING^7: no Radiant name found for weapon '%s' in "
                  "getWeaponClassname\n", weaponName));
    Scr_AddUndefined();
}

void script_func_getanimlength(void)
{
    scr_anim_t animRef;

    animRef = Scr_GetAnim(0, NULL);
    if (!trap_XAnimIsPrimitive(animRef)) {
        Scr_ParamError(0, "non-primitive animation has no concept of length");
    }

    Scr_AddFloat(trap_XAnimGetLengthSeconds(animRef));
}

void script_func_animhasnotetrack(void)
{
    scr_anim_t animRef;
    uint16_t notetrack;

    animRef = Scr_GetAnim(0, NULL);
    notetrack = Scr_GetConstString(1);
    Scr_AddBool(trap_XAnimNotetrackExists(animRef, notetrack));
}

void script_func_getbrushmodelcenter(void)
{
    gentity_t *ent = Scr_GetEntity(0);
    vec3_t center;

    /*
     * Windows 0x372a0..0x372ed keeps the X/Y sums live through scaling.
     * Z alone is stored to float and reloaded before multiplication.
     */
    center[0] = ent->absMin[0] + ent->absMax[0];
    center[1] = ent->absMin[1] + ent->absMax[1];
    center[2] = ent->absMin[2] + ent->absMax[2];
    center[0] *= 0.5f;
    center[1] *= 0.5f;
    center[2] *= 0.5f;
    Scr_AddVector(center);
}

void script_func_getfullclipammo(void)
{
    const char *weaponName = Scr_GetString(0);
    int weapon = (BG_GetWeaponIndexForName(weaponName) & 0xff);
    const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(weapon);

    Scr_AddInt(weaponInfo->clipSize);
}

void script_func_spawn(void)
{
    uint16_t classname = Scr_GetConstString(0);
    vec3_t origin;
    int spawnflags;
    gentity_t *ent;

    Scr_GetVector(1, origin);
    if (Scr_GetNumParam() > 2) {
        spawnflags = Scr_GetInt(2);
    } else {
        spawnflags = 0;
    }

    ent = G_Spawn();
    Scr_SetString(&ent->scriptClassname, classname);
    ent->currentOrigin[0] = origin[0];
    ent->currentOrigin[1] = origin[1];
    ent->currentOrigin[2] = origin[2];
    ent->spawnflags = spawnflags;

    if (G_CallSpawnEntity(ent)) {
        Scr_AddEntity(ent);
    } else {
        Scr_Error(va(SCRIPT_SPAWN_ERROR_FORMAT, SL_ConvertToString(classname)));
    }
}

void script_func_spawntriggermount(void)
{
    vec3_t mins;
    vec3_t maxs;
    qboolean largeTrigger;
    gentity_t *ent;

    Scr_GetVector(0, mins);
    Scr_GetVector(1, maxs);
    largeTrigger = Scr_GetBool(2);

    {
        uint32_t axis = 0;
        for (; axis < 3; axis++) {
            if (mins[axis] > maxs[axis]) {
                float swap = mins[axis];
                mins[axis] = maxs[axis];
                maxs[axis] = swap;
            }
        }
    }

    ent = G_Spawn();
    Scr_SetString(&ent->scriptClassname, scr_const_trigger_mount);
    ent->mins[0] = mins[0];
    ent->mins[1] = mins[1];
    ent->mins[2] = mins[2];
    ent->maxs[0] = maxs[0];
    ent->maxs[1] = maxs[1];
    ent->maxs[2] = maxs[2];
    SP_trigger_mount_no_brush(ent, largeTrigger);
    Scr_AddEntity(ent);
}

void script_func_spawnturret(void)
{
    uint16_t classname = Scr_GetConstString(0);
    vec3_t origin;
    const char *weaponName;
    gentity_t *ent;

    Scr_GetVector(1, origin);
    weaponName = Scr_GetString(2);

    ent = G_Spawn();
    Scr_SetString(&ent->scriptClassname, classname);
    ent->currentOrigin[0] = origin[0];
    ent->currentOrigin[1] = origin[1];
    ent->currentOrigin[2] = origin[2];
    G_SpawnTurret(ent, weaponName);
    Scr_AddEntity(ent);
}

void script_func_precacheturret(void)
{
    const char *weaponName = Scr_GetString(0);
    int weapon;

    if (level.spawning == 0) {
        Scr_Error(SCRIPT_PRECACHE_TURRET_INIT_ERROR);
    }

    weapon = (BG_GetWeaponIndexForName(weaponName) & 0xff);
    if (weapon != 0) {
        RegisterItem(weapon, 1);
    }
}

/* 0x67bb6 ScrCmd_attach */
void ScrCmd_attach(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    const char *modelName = Scr_GetString(0);
    const char *tagName;
    qboolean ignoreCollision;

    if (Scr_GetNumParam() >= 2) {
        tagName = Scr_GetString(1);
    } else {
        tagName = "";
    }

    if (Scr_GetNumParam() >= 3) {
        ignoreCollision = Scr_GetBool(2);
    } else {
        ignoreCollision = 0;
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (G_EntDetach(ent, modelName, tagName)) {
        Scr_Error(va("model '%s' already attached to tag '%s'", modelName, tagName));
    }

    if (!G_EntAttach(ent, modelName, tagName, ignoreCollision)) {
        Scr_Error("maximum attached models exceeded");
    }
}

/* 0x67cb0 ScrCmd_detach */
void ScrCmd_detach(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    const char *modelName = Scr_GetString(0);
    const char *tagName;

    if (Scr_GetNumParam() >= 2) {
        tagName = Scr_GetString(1);
    } else {
        tagName = "";
    }

    if (!G_EntDetach(ent, modelName, tagName)) {
        Com_Printf("Current attachments:\n");
        {
            int slot = 0;
            for (; slot < DOBJ_ATTACH_SLOT_COUNT; slot++) {
                uint16_t attachedTag;
                if (ent->attachModelIndex[slot] != 0 && (attachedTag = ent->attachTagIndex[slot]) != 0) {
                    const char *attachedModel = G_ModelName(ent->attachModelIndex[slot]);
                    Com_Printf("model: '%s', tag: '%s'\n", attachedModel, SL_ConvertToString(attachedTag));
                }
            }
        }
        Scr_Error(va("failed to detach model '%s' from tag '%s'", modelName, tagName));
    }
}

/* 0x67de6 ScrCmd_detachAll */
void ScrCmd_detachAll(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    G_EntDetachAll(ent);
}

/* 0x67e17 ScrCmd_GetAttachSize */
void ScrCmd_GetAttachSize(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    int count;

    for (count = 0;
         count < DOBJ_ATTACH_SLOT_COUNT && ent->attachModelIndex[count] != 0;
         count++) {
    }

    Scr_AddInt(count);
}

/* 0x67e71 ScrCmd_GetAttachModelName */
void ScrCmd_GetAttachModelName(uint32_t scriptObject)
{
    gentity_t *ent;
    int index;
    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
    } else {
        Scr_ObjectError("not an entity");
        ent = NULL;
    }
    index = Scr_GetInt(0);

    if ((unsigned)index >= DOBJ_ATTACH_SLOT_COUNT ||
        ent->attachModelIndex[index] == 0) {
        Scr_ParamError(0, "bad index");
    }

    Scr_AddString(G_ModelName(ent->attachModelIndex[index]));
}

/* 0x67ef2 ScrCmd_GetAttachTagName */
void ScrCmd_GetAttachTagName(uint32_t scriptObject)
{
    gentity_t *ent;
    int index;
    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
    } else {
        Scr_ObjectError("not an entity");
        ent = NULL;
    }
    index = Scr_GetInt(0);

    if ((unsigned)index >= DOBJ_ATTACH_SLOT_COUNT ||
        ent->attachModelIndex[index] == 0) {
        Scr_ParamError(0, "bad index");
    }

    Scr_AddConstString(ent->attachTagIndex[index]);
}

/* 0x67f6a ScrCmd_GetAttachIgnoreCollision */
void ScrCmd_GetAttachIgnoreCollision(uint32_t scriptObject)
{
    gentity_t *ent;
    int index;
    if (scriptObject < MAX_GENTITIES) {
        ent = &g_entities[scriptObject];
    } else {
        Scr_ObjectError("not an entity");
        ent = NULL;
    }
    index = Scr_GetInt(0);

    if ((unsigned)index >= DOBJ_ATTACH_SLOT_COUNT ||
        ent->attachModelIndex[index] == 0) {
        Scr_ParamError(0, "bad index");
    }

    Scr_AddBool((ent->attachIgnoreCollision & (1 << index)) != 0);
}

/* 0x67fe7 ScrCmd_LinkTo */
void ScrCmd_LinkTo(uint32_t scriptObject)
{
    gentity_t *child = script_object_to_gentity(scriptObject);
    gentity_t *parent;
    const char *tagName;
    int paramCount;

    if (Scr_GetType(0) != SCRIPT_VAR_OBJECT || Scr_GetPointerType(0) != SCRIPT_VAR_ENTITY) {
        Scr_ParamError(0, "not an entity");
    }

    if ((child->flags & FL_SUPPORTS_LINKTO) == 0) {
        Scr_ObjectError(va("entity (classname: '%s') does not currently support linkTo",
                           SL_ConvertToString(child->scriptClassname)));
    }

    parent = Scr_GetEntity(0);
    paramCount = Scr_GetNumParam();
    if (paramCount >= 2) {
        tagName = Scr_GetString(1);
    } else {
        tagName = LINKTO_DEFAULT_TAG;
    }

    if (paramCount <= 2) {
        if (G_EntLinkTo(child, parent, tagName)) {
            return;
        }
    } else {
        vec3_t originOffset;
        vec3_t anglesOffset;

        Scr_GetVector(2, originOffset);
        Scr_GetVector(3, anglesOffset);
        if (G_EntLinkToWithOffset(child, parent, tagName, originOffset, anglesOffset)) {
            return;
        }
    }

    if (!trap_DObjExists(parent)) {
        if (parent->modelIndex == 0) {
            Scr_Error("failed to link entity since parent has no model");
        }
        Scr_Error(va("failed to link entity since parent model '%s' is invalid", G_ModelName(parent->modelIndex)));
    }

    if (tagName[0] != '\0' && trap_DObjGetBoneIndex(parent, tagName) < 0) {
        trap_DObjDumpInfo(parent);
        Scr_Error(va("failed to link entity since tag '%s' does not exist in parent model '%s'", tagName, G_ModelName(parent->modelIndex)));
    }

    Scr_Error("failed to link entity due to link cycle");
}

/* 0x681ff ScrCmd_Unlink */
void ScrCmd_Unlink(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    G_EntUnlink(ent);
}

/* 0x68230 ScrCmd_EnableLinkTo */
void ScrCmd_EnableLinkTo(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if ((ent->flags & FL_SUPPORTS_LINKTO) != 0) {
        Scr_ObjectError("entity already has linkTo enabled");
    }

    if (ent->s.eType != ET_GENERAL || ent->linkedByte16d != 0 ||
        ((ent->nextthink != 0 || ent->think != NULL) &&
         stricmp(SL_ConvertToString(ent->scriptClassname), TRIGGER_MULTIPLE_CLASSNAME))) {
        Scr_ObjectError(va("entity (classname: '%s') does not currently support enableLinkTo",
                           SL_ConvertToString(ent->scriptClassname)));
    }

    ent->nextthink = level.time;
    ent->think = Think_GeneralLink;
    ent->flags |= FL_SUPPORTS_LINKTO;
}

/* 0x68338 ScrCmd_GetOrigin */
void ScrCmd_GetOrigin(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    vec3_t origin;

    origin[0] = ent->currentOrigin[0];
    origin[1] = ent->currentOrigin[1];
    origin[2] = ent->currentOrigin[2];

    Scr_AddVector(origin);
}

/* 0x68590 ScrCmd_GetStance */
void ScrCmd_GetStance(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->client != 0) {
        if ((ent->client->ps.playerStateFlags & SCRIPT_STANCE_FLAG_PRONE) != 0) {
            Scr_AddConstString(scr_const_prone);
        } else if ((ent->client->ps.playerStateFlags & SCRIPT_STANCE_FLAG_CROUCHED) != 0) {
            Scr_AddConstString(scr_const_crouch);
        } else {
            Scr_AddConstString(scr_const_stand);
        }
    } else {
        Scr_Error("GetStance is only defined for players.");
    }
}

/* 0x68635 ScrCmd_GetEye */
void ScrCmd_GetEye(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    vec3_t eye;

    eye[0] = ent->currentOrigin[0];
    eye[1] = ent->currentOrigin[1];
    eye[2] = ent->currentOrigin[2] + 40.0f;

    Scr_AddVector(eye);
}

void ScrCmd_UseBy(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    gentity_t *user = Scr_GetEntity(0);

    Scr_AddEntity(user);
    Scr_Notify(ent, scr_const_trigger, 1);

    if (ent->use != 0) {
        ent->use(ent, user, user);
    }
}

void ScrCmd_IsTouching(uint32_t scriptObject)
{
    gentity_t *boundsEnt = script_object_to_gentity(scriptObject);
    gentity_t *contactEnt;
    vec3_t mins;
    vec3_t maxs;
    qboolean touching;

    if (boundsEnt->contents != 0) {
        boundsEnt = Scr_GetEntity(0);
        contactEnt = script_object_to_gentity(scriptObject);
    } else {
        contactEnt = Scr_GetEntity(0);
    }

    mins[0] = boundsEnt->currentOrigin[0] + boundsEnt->mins[0];
    mins[1] = boundsEnt->currentOrigin[1] + boundsEnt->mins[1];
    mins[2] = boundsEnt->currentOrigin[2] + boundsEnt->mins[2];
    maxs[0] = boundsEnt->currentOrigin[0] + boundsEnt->maxs[0];
    maxs[1] = boundsEnt->currentOrigin[1] + boundsEnt->maxs[1];
    maxs[2] = boundsEnt->currentOrigin[2] + boundsEnt->maxs[2];

    if (boundsEnt->contents != 0 && contactEnt->contents != 0) {
        vec3_t otherMins;
        vec3_t otherMaxs;

        otherMins[0] = contactEnt->currentOrigin[0] + contactEnt->mins[0];
        otherMins[1] = contactEnt->currentOrigin[1] + contactEnt->mins[1];
        otherMins[2] = contactEnt->currentOrigin[2] + contactEnt->mins[2];
        otherMaxs[0] = contactEnt->currentOrigin[0] + contactEnt->maxs[0];
        otherMaxs[1] = contactEnt->currentOrigin[1] + contactEnt->maxs[1];
        otherMaxs[2] = contactEnt->currentOrigin[2] + contactEnt->maxs[2];
        touching = mins[0] < otherMaxs[0] || mins[1] < otherMaxs[1] || mins[2] < otherMaxs[2] ||
                   otherMins[0] < maxs[0] || otherMins[1] < maxs[1] || otherMins[2] < maxs[2];
    } else {
        if ((boundsEnt->svFlags & SVF_CAPSULE) != 0) {
            touching = trap_EntityContactCapsule(mins, maxs, contactEnt);
        } else {
            touching = trap_EntityContact(mins, maxs, contactEnt);
        }
    }

    if (touching) {
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void ScrCmd_LockDoor(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->scriptClassname == scr_const_func_door_rotating || ent->scriptClassname == scr_const_func_door) {
        ent->doorLocked = 1;
    }
}

void ScrCmd_UnlockDoor(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->scriptClassname == scr_const_func_door_rotating || ent->scriptClassname == scr_const_func_door) {
        ent->doorLocked = 0;
    }
}

void ScrCmd_IsDoorLocked(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if ((ent->scriptClassname == scr_const_func_door_rotating || ent->scriptClassname == scr_const_func_door) && ent->doorLocked != 0) {
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void ScrCmd_PlaySound(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    int soundAlias = G_SoundAliasIndex(Scr_GetString(0));

    ent->soundTime = level.time + SOUND_EVENT_DURATION_MSEC;
    G_PlaySoundAlias(ent, (uint8_t)soundAlias);
}

void ScrCmd_PlayLoopSound(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    int soundAlias = G_SoundAliasIndex(Scr_GetString(0));

    ent->soundTime = -1;
    ent->s.clientSound = soundAlias;
}

void ScrCmd_StopLoopSound(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    ent->soundTime = level.time + SOUND_EVENT_DURATION_MSEC;
    ent->s.clientSound = 0;
}

void ScrCmd_Delete(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->client != 0) {
        Scr_Error("Cannot delete a client entity");
    }

    Scr_AddEntity(ent);
    Scr_Notify(ent, scr_const_death, 1);
    trap_UnlinkEntity(ent);
    ent->use = 0;
    ent->touch = 0;
    ent->think = G_FreeEntity;
    ent->nextthink = level.time + SCRIPT_ENTITY_FREE_DELAY_MSEC;
}

void ScrCmd_SetModel(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    G_SetModel(ent, Scr_GetString(0));
    G_DObjUpdate(ent);
    trap_LinkEntity(ent);
}

void ScrCmd_GetNormalHealth(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->client != 0) {
        /* 0x68d2a..0x68d41: fild health, fild normalMaxHealth, fdivp, one
         * float rounding at the argument store — neither integer is rounded
         * to float before the divide. */
        if (ent->health != 0) {
            Scr_AddFloat((float)ent->health / ent->client->normalMaxHealth);
        } else {
            Scr_AddFloat(0.0f);
        }
    } else {
        Scr_AddFloat((float)ent->health);
    }
}

void ScrCmd_SetNormalHealth(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    float value = Scr_GetFloat(0);
    int health;

    if (value > 1.0f) {
        value = 1.0f;
    }

    /* Integer scales feed a live x87 product and the compiler's _ftol2 conversion. */
    if (ent->client != 0) {
        health = (int)(ent->client->normalMaxHealth * value);
    } else if (ent->maxHealth != 0) {
        health = (int)(ent->maxHealth * value);
    } else {
        health = (int)value;
    }

    if (health <= 0) {
        Com_Printf("ERROR: Cannot setnormalhealth to 0 or below.\n");
    } else {
        ent->health = health;
    }
}

void ScrCmd_DoDamage(uint32_t scriptObject)
{
    gentity_t *target;
    gentity_t *attacker;
    gentity_t *inflictor;
    float damageAmount;
    vec3_t source;
    vec3_t point;
    vec3_t dir;
    const float *dirPtr;
    int meansOfDeath = 0;

    if (Scr_GetNumParam() < 2) {
        Scr_Error("DoDamage damageAmount sourceVec [attacker] [inflictor] [mod]\n");
    }

    target = script_object_to_gentity(scriptObject);
    damageAmount = Scr_GetFloat(0);
    Scr_GetVector(1, source);

    point[0] = source[0];
    point[1] = source[1];
    point[2] = source[2];
    if (target->client != 0) {
        dir[0] = target->client->ps.psOrigin[0] - source[0];
        dir[1] = target->client->ps.psOrigin[1] - source[1];
        dir[2] = target->client->ps.psOrigin[2] - source[2];
    } else {
        dir[0] = target->currentOrigin[0] - source[0];
        dir[1] = target->currentOrigin[1] - source[1];
        dir[2] = target->currentOrigin[2] - source[2];
    }
    dirPtr = VectorNormalize(dir) == 0.0f ? 0 : dir;

    attacker = Scr_GetNumParam() > 2 ? Scr_GetEntity(2) : 0;
    inflictor = Scr_GetNumParam() > 3 ? Scr_GetEntity(3) : attacker;

    if (Scr_GetNumParam() > 4) {
        meansOfDeath = G_IndexForMeansOfDeath(Scr_GetString(4));
    }

    G_Damage(target, inflictor, attacker, dirPtr, point,
             (int)damageAmount,
             0, meansOfDeath, 0);
}

void ScrCmd_DoDamageMod(uint32_t scriptObject)
{
    gentity_t *target;
    float damageAmount;
    vec3_t source;
    vec3_t point;
    vec3_t dir;
    const float *dirPtr;
    int meansOfDeath;

    if (Scr_GetNumParam() < 3) {
        Scr_Error("DoDamageMod damageAmount sourceVec mod\n");
    }

    target = script_object_to_gentity(scriptObject);
    damageAmount = Scr_GetFloat(0);
    Scr_GetVector(1, source);

    point[0] = source[0];
    point[1] = source[1];
    point[2] = source[2];
    if (target->client != 0) {
        dir[0] = target->client->ps.psOrigin[0] - source[0];
        dir[1] = target->client->ps.psOrigin[1] - source[1];
        dir[2] = target->client->ps.psOrigin[2] - source[2];
    } else {
        dir[0] = target->currentOrigin[0] - source[0];
        dir[1] = target->currentOrigin[1] - source[1];
        dir[2] = target->currentOrigin[2] - source[2];
    }
    dirPtr = VectorNormalize(dir) == 0.0f ? 0 : dir;
    meansOfDeath = G_IndexForMeansOfDeath(Scr_GetString(2));

    G_Damage(target, 0, 0, dirPtr, point,
             (int)damageAmount,
             0, meansOfDeath, 0);
}

void ScrCmd_SetTakeDamage(uint32_t scriptObject)
{
    gentity_t *ent;

    if (Scr_GetNumParam() != 1) {
        Scr_Error("SetTakeDamage true/false\n");
    }

    ent = script_object_to_gentity(scriptObject);
    ent->takeDamage = (uint8_t)Scr_GetBool(0);
}

void ScrCmd_Show(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    ent->flags &= ~ENTITY_FLAG_HIDDEN;
}

void ScrCmd_Hide(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    ent->flags |= ENTITY_FLAG_HIDDEN;
}

void ScrCmd_UnlinkFromWorld(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    trap_UnlinkEntity(ent);
}

void ScrCmd_LinkIntoWorld(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    trap_LinkEntity(ent);
}

void ScrCmd_VerifyPosition(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    int entityNumbers[VERIFYPOSITION_MAX_ENTITIES];
    vec3_t mins;
    vec3_t maxs;
    vec3_t origin;
    int count;
    trace_t trace;

    if (ent->s.eType == ET_VEHICLE) {
        VEH_GetMinsMaxs(ent, mins, maxs);

        /*
         * 0x6933b..0x693f4: all six components are scaled by 1.2f in place
         * (rounded to float), then the origin is added in place (rounded
         * again), then mins[2] alone gets the 32.0f bottom adjust as a third
         * separate rounding on Linux. Windows retains the X/Y minimum products
         * until their origin additions, and the Z origin sum until subtraction.
         */
        mins[0] *= VERIFYPOSITION_VEHICLE_BOUNDS_SCALE;
        mins[1] *= VERIFYPOSITION_VEHICLE_BOUNDS_SCALE;
        mins[2] *= VERIFYPOSITION_VEHICLE_BOUNDS_SCALE;
        maxs[0] *= VERIFYPOSITION_VEHICLE_BOUNDS_SCALE;
        maxs[1] *= VERIFYPOSITION_VEHICLE_BOUNDS_SCALE;
        maxs[2] *= VERIFYPOSITION_VEHICLE_BOUNDS_SCALE;
        origin[0] = ent->currentOrigin[0];
        origin[1] = ent->currentOrigin[1];
        origin[2] = ent->currentOrigin[2];
        mins[0] += origin[0];
        mins[1] += origin[1];
        mins[2] += origin[2];
        maxs[0] += origin[0];
        maxs[1] += origin[1];
        maxs[2] += origin[2];
        mins[2] -= VERIFYPOSITION_VEHICLE_BOTTOM_ADJUST;

        count = trap_EntitiesInBox(mins, maxs, entityNumbers,
                                   VERIFYPOSITION_MAX_ENTITIES,
                                   VERIFYPOSITION_CONTENTS_MASK);
        if (count == 0 ||
            (count == 1 && entityNumbers[0] == (int)scriptObject)) {
            if (Scr_GetNumParam() == 1 && Scr_GetInt(0) != 0) {
                VEH_InitPhysics(ent);
            }
            Scr_AddInt(1);
        } else {
            Scr_AddInt(0);
        }
    } else {
        trap_Trace(&trace, ent->currentOrigin, ent->mins, ent->maxs,
                   ent->currentOrigin, ent->s.number, ent->clipmask);
        if (trace.startsolid == 0 && trace.allsolid == 0) {
            Scr_AddInt(1);
        } else {
            Scr_AddInt(0);
        }
    }
}

void ScrCmd_ClearVehiclePosition(uint32_t scriptObject)
{
    gentity_t *vehicle = script_object_to_gentity(scriptObject);
    int entityNumbers[CLEARVEHICLEPOSITION_MAX_ENTITIES];
    vec3_t mins;
    vec3_t maxs;
    vec3_t origin;
    int count;
    int i;

    if (vehicle->s.eType != ET_VEHICLE) {
        return;
    }

    VEH_GetMinsMaxs(vehicle, mins, maxs);
    origin[0] = vehicle->currentOrigin[0];
    origin[1] = vehicle->currentOrigin[1];
    origin[2] = vehicle->currentOrigin[2];
    mins[0] += origin[0];
    mins[1] += origin[1];
    mins[2] += origin[2];
    maxs[0] += origin[0];
    maxs[1] += origin[1];
    maxs[2] += origin[2];

    count = trap_EntitiesInBox(mins, maxs, entityNumbers,
                               CLEARVEHICLEPOSITION_MAX_ENTITIES,
                               CLEARVEHICLEPOSITION_CONTENTS_MASK);

    for (i = 0; i < count; i++) {
        gentity_t *ent = script_object_to_gentity((uint32_t)entityNumbers[i]);
        Scr_AddEntity(ent);
        Scr_Notify(ent, scr_const_death, 1);
        trap_UnlinkEntity(ent);
        ent->use = 0;
        ent->touch = 0;
        ent->think = G_FreeEntity;
        ent->nextthink = level.time + SCRIPT_ENTITY_FREE_DELAY_MSEC;
    }
}

void ScrCmd_SetContents(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    int contents = Scr_GetInt(0);

    Scr_AddInt(ent->scriptContents);
    ent->scriptContents = contents;
    trap_LinkEntity(ent);
}

void ScrCmd_SetBounds(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    Scr_GetVector(0, ent->mins);
    Scr_GetVector(1, ent->maxs);
    trap_LinkEntity(ent);
}

void GScr_SetCursorHint(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    const char *hint = Scr_GetString(0);
    int index;

    if (ent->scriptClassname == scr_const_trigger_use &&
        Q_strcasecmp(hint, HINT_INHERIT_STRING) == 0) {
        ent->s.cursorHint = CURSOR_HINT_INHERIT;
    } else {
        for (index = CURSOR_HINT_NONE;
             index < CURSOR_HINT_TABLE_LIMIT && hintStrings[index] != 0;
             index++) {
            if (Q_strcasecmp(hint, hintStrings[index]) == 0) {
                ent->s.cursorHint = (cursorHint_t)index;
                return;
            }
        }

        Com_Printf("List of valid hint type strings\n");
        if (ent->scriptClassname == scr_const_trigger_use) {
            Com_Printf("HINT_INHERIT (for trigger_use entities only)\n");
        }

        for (index = CURSOR_HINT_NONE;
             index < CURSOR_HINT_TABLE_LIMIT && hintStrings[index] != 0;
             index++) {
            Com_Printf("%s\n", hintStrings[index]);
        }

        Scr_Error(va("%s is not a valid hint type. See above for list of valid hint types\n",
                     hint));
    }
}

qboolean G_GetHintStringIndex(int *outIndex, const char *value)
{
    char configString[MAX_STRING_CHARS];
    int index;

    for (index = 0; index < HINT_STRING_CONFIGSTRING_COUNT; index++) {
        trap_GetConfigstring(HINT_STRING_CONFIGSTRING_BASE + index,
                             configString, MAX_STRING_CHARS);

        if (configString[0] == '\0') {
            trap_SetConfigstring(HINT_STRING_CONFIGSTRING_BASE + index, value);
            *outIndex = index;
            return 1;
        }

        if (strcmp(value, configString) == 0) {
            *outIndex = index;
            return 1;
        }
    }

    *outIndex = -1;
    return 0;
}

/* An empty ordinary string selects inherited hint text. Other values are
 * constructed and registered as hint strings before storing the index. */
void GScr_SetHintString(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    char message[MAX_STRING_CHARS];
    int index;

    if (ent->scriptClassname != scr_const_trigger_use) {
        Scr_Error(SET_HINTSTRING_TRIGGER_USE_ERROR);
    }

    if (Scr_GetType(0) == SCRIPT_VAR_STRING &&
        Q_stricmp(Scr_GetString(0), HINTSTRING_INHERIT_TEXT) == 0) {
        ent->s.hintStringIndex = HINTSTRING_INHERIT;
        return;
    }

    Scr_ConstructMessageString(0, message, MAX_STRING_CHARS,
                               SCRIPT_MESSAGE_MODE_HINT_STRING);

    if (!G_GetHintStringIndex(&index, message)) {
        Scr_Error(va(HINTSTRING_LIMIT_ERROR,
                     HINT_STRING_CONFIGSTRING_COUNT));
    }

    ent->s.hintStringIndex = (unsigned char)index;
}

void GScr_GetEntityNumber(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    Scr_AddInt(ent->s.number);
}

/* Forward declarations for the table below. */
void Scr_Objective_Add(void);
void Scr_Objective_Delete(void);
void Scr_Objective_State(void);
void Scr_Objective_Icon(void);
void Scr_Objective_Position(void);
void Scr_Objective_OnEntity(void);
void Scr_Objective_Current(void);
void GScr_Objective_Team(void);
void script_func_logprint(void);
void script_func_worldentnumber(void);
void script_func_obituary(void);
void script_func_positionwouldtelefrag(void);
void script_func_getstarttime(void);
void script_func_precachemenu(void);
void script_func_precachestatusicon(void);
void script_func_precacheheadicon(void);
void script_func_bullettrace(void);
void script_func_randomint(void);
void script_func_randomfloat(void);
void script_func_randomintrange(void);
void script_func_randomfloatrange(void);
void script_func_sin(void);
void script_func_cos(void);
void script_func_tan(void);
void script_func_asin(void);
void script_func_acos(void);
void script_func_atan(void);
void script_func_distance(void);
void script_func_distancesquared(void);
void script_func_length(void);
void script_func_lengthsquared(void);
void script_func_closer(void);
void script_func_vectordot(void);
void script_func_vectornormalize(void);
void script_func_vectortoangles(void);
void script_func_anglestoup(void);
void script_func_anglestoright(void);
void script_func_anglestoforward(void);
void script_func_musicplay(void);
void script_func_musicstop(void);
void script_func_soundfade(void);
void script_func_precachemodel(void);
void script_func_precacheshellshock(void);
void script_func_precacheitem(void);
void script_func_precacheshader(void);
void script_func_precachestring(void);
void script_func_ambientplay(void);
void script_func_ambientstop(void);
void script_func_grenadeexplosioneffect(void);
void script_func_radiusdamage(void);
void script_func_setplayerignoreradiusdamage(void);
void script_func_getmovedelta(void);
void script_func_getangledelta(void);
void script_func_loadfx(void);
void script_func_rewindfx(void);
void script_func_playfx(void);
void script_func_playfxontag(void);
void script_func_playfxonplayer(void);
void script_func_setwind(void);
void script_func_playloopedfx(void);
void Scr_SetLinearFog(void);
void Scr_SetExponentialFog(void);
void script_func_isplayer(void);
void script_func_isplayernumber(void);
void script_func_setwinningplayer(void);
void script_func_setwinningteam(void);
void script_func_announcement(void);
void script_func_clientannouncement(void);
void script_func_getteamscore(void);
void script_func_setteamscore(void);
void script_func_setclientnamemode(void);
void script_func_updateclientnames(void);
void script_func_getteamplayersalive(void);
void GScr_GetNumParts(void);
void GScr_GetPartName(void);
void script_func_earthquake(void);
void script_func_exec(void);
void script_func_map_restart(void);
void script_func_exitlevel(void);
void script_func_addtestclient(void);
void GScr_MakeCvarServerInfo(void);
void script_func_setarchive(void);
void Scr_Prof_Begin(void);
void Scr_Prof_End(void);


void GScr_GetTurretHeat(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->scriptClassname != scr_const_misc_mg42 && ent->scriptClassname != scr_const_misc_turret) {
        Scr_Error("Can only call turret script functions on misc_mg42 or misc_turret");
    }
    Scr_AddFloat(ent->turretState->heat);
}

void GScr_GetTurretOverheating(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->scriptClassname != scr_const_misc_mg42 && ent->scriptClassname != scr_const_misc_turret) {
        Scr_Error("Can only call turret script functions on misc_mg42 or misc_turret");
    }
    Scr_AddBool(ent->turretState->overheating);
}

void GScr_EnableGrenadeTouchDamage(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->scriptClassname != scr_const_trigger_damage) {
        Scr_Error("Currently on supported on damage triggers");
    }
    ent->flags |= ENTITY_FLAG_GRENADE_TOUCH_DAMAGE;
}

void GScr_DisableGrenadeTouchDamage(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    if (ent->scriptClassname != scr_const_trigger_damage) {
        Scr_Error("Currently on supported on damage triggers");
    }
    ent->flags &= ~ENTITY_FLAG_GRENADE_TOUCH_DAMAGE;
}

void GScr_EnableGrenadeBounce(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    ent->flags &= ~ENTITY_FLAG_NO_GRENADE_BOUNCE;
}

void GScr_DisableGrenadeBounce(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);

    ent->flags |= ENTITY_FLAG_NO_GRENADE_BOUNCE;
}

void G_InitObjectives(void)
{
    int index;
    for (index = 0; index < PLAYERSTATE_OBJECTIVE_COUNT; index++) {
        ClearObjective(&level.objectives[index]);
    }
}

qboolean ObjectiveStateIndexFromString(int *outState, uint16_t stateName)
{
    if (stateName == scr_const_empty) {
        *outState = OBJECTIVE_STATE_EMPTY;
    } else if (stateName == scr_const_invisible) {
        *outState = OBJECTIVE_STATE_INVISIBLE;
    } else if (stateName == scr_const_current) {
        *outState = OBJECTIVE_STATE_CURRENT;
    } else {
        *outState = OBJECTIVE_STATE_EMPTY;
        return 0;
    }

    return 1;
}

void ClearObjective_OnEntity(objective_t *objective)
{
    if (objective->entityNum != ENTITYNUM_NONE) {
        gentity_t *ent = &g_entities[objective->entityNum];

        if (ent->linked != 0) {
            ent->svFlags &= ~SVF_OBJECTIVE;
        }

        objective->entityNum = ENTITYNUM_NONE;
    }
}

void ClearObjective(objective_t *objective)
{
    objective->state = OBJECTIVE_STATE_EMPTY;
    objective->origin[2] = 0.0f;
    objective->origin[1] = 0.0f;
    objective->origin[0] = 0.0f;
    objective->entityNum = ENTITYNUM_NONE;
    objective->teamNum = TEAM_FREE;
    objective->icon = 0;
}

void SetObjectiveIcon(objective_t *objective, uint32_t paramIndex)
{
    const char *name = Scr_GetString(paramIndex);
    int index;

    for (index = 0; name[index] != '\0'; index++) {
        if (name[index] <= ' ' - 1 || name[index] >= '\x7f') {
            Scr_ParamError(
                3,
                va("Illegal character '%c'(ascii %i) in objective icon name: %s\n",
                   name[index], (unsigned char)name[index], name));
        }
    }

    if (index >= MAX_QPATH) {
        Scr_ParamError(
            3,
            va("Objective icon name is too long (> %i): %s\n",
               OBJECTIVE_ICON_MAX_LEN, name));
    }

    objective->icon = G_ShaderIndex(name);
}

void Scr_Objective_Add(void)
{
    int index;

    int paramCount = Scr_GetNumParam();
    int state;
    uint16_t stateName;
    objective_t *objective;

    if (paramCount < 2) {
        Scr_Error(OBJECTIVE_ADD_USAGE_ERROR);
    }

    index = Scr_GetInt(0);
    if (index < 0 || index >= PLAYERSTATE_OBJECTIVE_COUNT) {
        Scr_ParamError(0, va(OBJECTIVE_INDEX_ERROR, index, PLAYERSTATE_OBJECTIVE_COUNT - 1));
    }
    objective = &level.objectives[index];
    ClearObjective_OnEntity(objective);

    stateName = Scr_GetConstString(1);
    if (!ObjectiveStateIndexFromString(&state, stateName)) {
        Scr_ParamError(
            1,
            va(OBJECTIVE_STATE_ERROR, SL_ConvertToString(stateName)));
    }

    objective->state = (objectiveState_t)state;

    if (paramCount >= OBJECTIVE_ADD_POSITION_ARGS) {
        Scr_GetVector(2, objective->origin);
        objective->origin[0] = (float)(int)objective->origin[0];
        objective->origin[1] = (float)(int)objective->origin[1];
        objective->origin[2] = (float)(int)objective->origin[2];
        objective->entityNum = ENTITYNUM_NONE;

        if (paramCount >= OBJECTIVE_ADD_ICON_ARGS) {
            SetObjectiveIcon(objective, 3);
        }
    }

    objective->teamNum = TEAM_FREE;
}

void Scr_Objective_Delete(void)
{
    int index = Scr_GetInt(0);

    if (index < 0 || index >= PLAYERSTATE_OBJECTIVE_COUNT) {
        Scr_ParamError(0, va(OBJECTIVE_INDEX_ERROR, index, PLAYERSTATE_OBJECTIVE_COUNT - 1));
    }

    ClearObjective_OnEntity(&level.objectives[index]);
    ClearObjective(&level.objectives[index]);
}

void Scr_Objective_State(void)
{
    objective_t *objective;
    uint16_t stateName;

    int state;
    int index = Scr_GetInt(0);
    if (index < 0 || index >= PLAYERSTATE_OBJECTIVE_COUNT) {
        Scr_ParamError(0, va(OBJECTIVE_INDEX_ERROR, index, PLAYERSTATE_OBJECTIVE_COUNT - 1));
    }
    objective = &level.objectives[index];
    stateName = Scr_GetConstString(1);

    if (!ObjectiveStateIndexFromString(&state, stateName)) {
        Scr_ParamError(1, va(OBJECTIVE_STATE_ERROR, Scr_GetString(1)));
    }

    objective->state = (objectiveState_t)state;

    if (state == OBJECTIVE_STATE_EMPTY ||
        state == OBJECTIVE_STATE_INVISIBLE) {
        ClearObjective_OnEntity(objective);
    }
}

void Scr_Objective_Icon(void)
{
    int index = Scr_GetInt(0);
    if (index < 0 || index >= PLAYERSTATE_OBJECTIVE_COUNT) {
        Scr_ParamError(0, va(OBJECTIVE_INDEX_ERROR, index, PLAYERSTATE_OBJECTIVE_COUNT - 1));
    }
    SetObjectiveIcon(&level.objectives[index], 1);
}

void Scr_Objective_Position(void)
{
    objective_t *objective;

    int index = Scr_GetInt(0);
    if (index < 0 || index >= PLAYERSTATE_OBJECTIVE_COUNT) {
        Scr_ParamError(0, va(OBJECTIVE_INDEX_ERROR, index, PLAYERSTATE_OBJECTIVE_COUNT - 1));
    }
    objective = &level.objectives[index];

    ClearObjective_OnEntity(objective);
    Scr_GetVector(1, objective->origin);
    objective->origin[0] = (float)(int)objective->origin[0];
    objective->origin[1] = (float)(int)objective->origin[1];
    objective->origin[2] = (float)(int)objective->origin[2];
}

void Scr_Objective_OnEntity(void)
{
    objective_t *objective;
    gentity_t *ent;

    int index = Scr_GetInt(0);
    if (index < 0 || index >= PLAYERSTATE_OBJECTIVE_COUNT) {
        Scr_ParamError(0, va(OBJECTIVE_INDEX_ERROR, index, PLAYERSTATE_OBJECTIVE_COUNT - 1));
    }
    objective = &level.objectives[index];


    ClearObjective_OnEntity(objective);
    ent = Scr_GetEntity(1);
    ent->svFlags |= SVF_OBJECTIVE;
    objective->entityNum = ent->s.number;
}

void Scr_Objective_Current(void)
{
    int paramCount = Scr_GetNumParam();
    int selected[PLAYERSTATE_OBJECTIVE_COUNT];
    int paramIndex;
    int objectiveIndex;

    memset(selected, 0, sizeof(selected));

    for (paramIndex = 0; paramIndex < paramCount; paramIndex++) {
        objectiveIndex = Scr_GetInt(paramIndex);
        if (objectiveIndex < 0 || objectiveIndex >= PLAYERSTATE_OBJECTIVE_COUNT) {
            Scr_ParamError(paramIndex, va(OBJECTIVE_INDEX_ERROR, objectiveIndex, PLAYERSTATE_OBJECTIVE_COUNT - 1));
        }
        selected[objectiveIndex] = 1;
    }

    for (objectiveIndex = 0; objectiveIndex < PLAYERSTATE_OBJECTIVE_COUNT; objectiveIndex++) {
        objective_t *objective = &level.objectives[objectiveIndex];

        if (selected[objectiveIndex] != 0) {
            objective->state = OBJECTIVE_STATE_CURRENT;
        } else if (objective->state == OBJECTIVE_STATE_CURRENT) {
            objective->state = OBJECTIVE_STATE_ACTIVE;
        }
    }
}

void GScr_Objective_Team(void)
{
    objective_t *objective;
    uint16_t teamName;

    int index = Scr_GetInt(0);
    if (index < 0 || index >= PLAYERSTATE_OBJECTIVE_COUNT) {
        Scr_ParamError(0, va(OBJECTIVE_INDEX_ERROR, index, PLAYERSTATE_OBJECTIVE_COUNT - 1));
    }
    objective = &level.objectives[index];
    teamName = Scr_GetConstString(1);

    if (teamName == scr_const_allies) {
        objective->teamNum = TEAM_ALLIES;
    } else if (teamName == scr_const_axis) {
        objective->teamNum = TEAM_AXIS;
    } else if (teamName == scr_const_none) {
        objective->teamNum = TEAM_FREE;
    } else {
        Scr_ParamError(1,
                       va(OBJECTIVE_TEAM_ERROR,
                          SL_ConvertToString(teamName)));
    }
}

void script_func_logprint(void)
{
    char buffer[MAX_STRING_CHARS];
    int total;
    int paramCount;
    int index;

    buffer[0] = '\0';
    total = 0;
    paramCount = Scr_GetNumParam();

    for (index = 0; index < paramCount; index++) {
        const char *text = Scr_GetString(index);
        int length = strlen(text);

        if (total + length >= (int)sizeof(buffer)) {
            break;
        }

        strcat(buffer, text);
        total += length;
    }

    /* Win32 0x39b62..0x39b67 passes the assembled text as the format. */
    G_LogPrintf(buffer);
}

void script_func_worldentnumber(void)
{
    Scr_AddInt(ENTITYNUM_WORLD);
}

void script_func_obituary(void)
{
    int weapon;
    int meansOfDeath;
    gentity_t *victim;
    gentity_t *temp;

    if (g_obituary.integer == 0) {
        return;
    }

    weapon = (unsigned char)BG_GetWeaponIndexForName(Scr_GetString(2));
    meansOfDeath = G_IndexForMeansOfDeath(Scr_GetString(3));
    victim = Scr_GetEntity(0);

    temp = G_TempEntity(vec3_origin, OBITUARY_TEMP_EVENT);
    temp->s.vehicleEntityNum = victim->s.number;

    if (Scr_GetType(1) == SCRIPT_VAR_OBJECT &&
        Scr_GetPointerType(1) == SCRIPT_VAR_ENTITY) {
        gentity_t *attacker = Scr_GetEntity(1);

        temp->s.vehicleSlot = attacker->s.number;
    } else {
        temp->s.vehicleSlot = ENTITYNUM_WORLD;
    }

    temp->svFlags = OBITUARY_TEMP_FLAG;

    if (meansOfDeath == MOD_MELEE || meansOfDeath == MOD_MELEE_BINOCULARS ||
        meansOfDeath == MOD_HEAD_SHOT || meansOfDeath == MOD_ARTILLERY ||
        meansOfDeath == MOD_SUICIDE || meansOfDeath == MOD_FALLING ||
        meansOfDeath == MOD_CRUSH || meansOfDeath == MOD_CRUSH_TANK ||
        meansOfDeath == MOD_CRUSH_JEEP || meansOfDeath == MOD_WATER) {
        temp->s.tempEffectId = meansOfDeath | OBITUARY_MOD_EVENT_FLAG;
    } else {
        temp->s.tempEffectId = weapon;
    }
}

void script_func_positionwouldtelefrag(void)
{
    int entityNumbers[POSITION_TELEFRAG_MAX_ENTITIES];
    vec3_t origin;
    vec3_t mins;
    vec3_t maxs;
    int count;
    int index;

    Scr_GetVector(0, origin);
    mins[0] = playerMins[0] + origin[0];
    mins[1] = playerMins[1] + origin[1];
    mins[2] = playerMins[2] + origin[2];
    maxs[0] = playerMaxs[0] + origin[0];
    maxs[1] = playerMaxs[1] + origin[1];
    maxs[2] = playerMaxs[2] + origin[2];

    count = trap_EntitiesInBox(mins, maxs, entityNumbers,
                               POSITION_TELEFRAG_MAX_ENTITIES,
                               POSITION_TELEFRAG_PLAYER_CONTENTS);
    for (index = 0; index < count; index++) {
        gentity_t *ent = &g_entities[entityNumbers[index]];

        if (ent->client != 0 &&
            ent->client->ps.pmType < PM_TYPE_DEAD) {
            Scr_AddInt(1);
            return;
        }
    }

    mins[0] = playerMins[0] + origin[0];
    mins[1] = playerMins[1] + origin[1];
    mins[2] = playerMins[2] + origin[2];
    maxs[0] = playerMaxs[0] + origin[0];
    maxs[1] = playerMaxs[1] + origin[1];
    maxs[2] = playerMaxs[2] + origin[2];
    count = trap_EntitiesInBox(mins, maxs, entityNumbers,
                               POSITION_TELEFRAG_MAX_ENTITIES,
                               POSITION_TELEFRAG_SECONDARY_CONTENTS);
    for (index = 0; index < count; index++) {
        gentity_t *ent = &g_entities[entityNumbers[index]];

        if (ent->s.eType == POSITION_TELEFRAG_SECONDARY_ENTITY_TYPE) {
            Scr_AddInt(1);
            return;
        }
    }

    Scr_AddInt(0);
}

void script_func_getstarttime(void)
{
    Scr_AddInt(level.startTime);
}

void script_func_precachemenu(void)
{
    char buffer[MAX_STRING_CHARS];
    const char *name = Scr_GetString(0);
    int index;

    for (index = 0; index < SCRIPT_MENU_CONFIGSTRING_COUNT; index++) {
        trap_GetConfigstring(SCRIPT_MENU_CONFIGSTRING_BASE + index, buffer, sizeof(buffer));
        if (Q_stricmp(buffer, name) == 0) {
            Com_DPrintf("Script tried to precache the menu '%s' more than once\n", name);
            return;
        }
    }

    for (index = 0; index < SCRIPT_MENU_CONFIGSTRING_COUNT; index++) {
        trap_GetConfigstring(SCRIPT_MENU_CONFIGSTRING_BASE + index, buffer, sizeof(buffer));
        if (buffer[0] == '\0') {
            break;
        }
    }

    if (index == SCRIPT_MENU_CONFIGSTRING_COUNT) {
        Scr_Error(va("Too many menus precached. Max allowed menus is %i", SCRIPT_MENU_CONFIGSTRING_COUNT));
    }
    trap_SetConfigstring(SCRIPT_MENU_CONFIGSTRING_BASE + index, name);
}

/* Win32 RVA 0x39f50: scan menu configstrings and return their zero-based slot;
 * report an unprecached menu after exhausting the table. */
int GScr_GetScriptMenuIndex(const char *menuName)
{
    char menu[MAX_STRING_CHARS];
    int index;

    for (index = 0; index < SCRIPT_MENU_CONFIGSTRING_COUNT; ++index) {
        trap_GetConfigstring(SCRIPT_MENU_CONFIGSTRING_BASE + index, menu, sizeof(menu));
        if (Q_stricmp(menu, menuName) == 0) {
            return index;
        }
    }

    Scr_Error(va("Menu '%s' was not precached\n", menuName));
    return 0;
}

void script_func_precachestatusicon(void)
{
    char buffer[MAX_STRING_CHARS];
    const char *name = Scr_GetString(0);
    int index;

    for (index = 0; index < STATUS_ICON_CONFIGSTRING_COUNT; index++) {
        trap_GetConfigstring(STATUS_ICON_CONFIGSTRING_BASE + index, buffer, sizeof(buffer));
        if (Q_stricmp(buffer, name) == 0) {
            Com_DPrintf("Script tried to precache the player status icon '%s' more than once\n", name);
            return;
        }
    }

    for (index = 0; index < STATUS_ICON_CONFIGSTRING_COUNT; index++) {
        trap_GetConfigstring(STATUS_ICON_CONFIGSTRING_BASE + index, buffer, sizeof(buffer));
        if (buffer[0] == '\0') {
            break;
        }
    }

    if (index == STATUS_ICON_CONFIGSTRING_COUNT) {
        Scr_Error(va("Too many player status icons precached. Max allowed is %i", STATUS_ICON_CONFIGSTRING_COUNT));
    }
    trap_SetConfigstring(STATUS_ICON_CONFIGSTRING_BASE + index, name);
}

int GScr_GetStatusIconIndex(const char *name)
{
    char buffer[MAX_STRING_CHARS];

    if (name[0] == '\0') {
        return 0;
    }
    {
        int index = 0;
        for (; index < STATUS_ICON_CONFIGSTRING_COUNT; index++) {
            trap_GetConfigstring(STATUS_ICON_CONFIGSTRING_BASE + index, buffer, sizeof(buffer));
            if (Q_stricmp(buffer, name) == 0) {
                return index + 1;
            }
        }
    }
    Scr_Error(va("Status icon '%s' was not precached\n", name));
    return 0;
}

void script_func_precacheheadicon(void)
{
    char buffer[MAX_STRING_CHARS];
    const char *name = Scr_GetString(0);
    int index;

    for (index = 0; index < HEAD_ICON_CONFIGSTRING_COUNT; index++) {
        trap_GetConfigstring(HEAD_ICON_CONFIGSTRING_BASE + index, buffer, sizeof(buffer));
        if (Q_stricmp(buffer, name) == 0) {
            Com_DPrintf("Script tried to precache the player head icon '%s' more than once\n", name);
            return;
        }
    }

    for (index = 0; index < HEAD_ICON_CONFIGSTRING_COUNT; index++) {
        trap_GetConfigstring(HEAD_ICON_CONFIGSTRING_BASE + index, buffer, sizeof(buffer));
        if (buffer[0] == '\0') {
            break;
        }
    }

    if (index == HEAD_ICON_CONFIGSTRING_COUNT) {
        Scr_Error(va("Too many player head icons precached. Max allowed is %i", HEAD_ICON_CONFIGSTRING_COUNT));
    }
    trap_SetConfigstring(HEAD_ICON_CONFIGSTRING_BASE + index, name);
}

int GScr_GetHeadIconIndex(const char *name)
{
    char buffer[MAX_STRING_CHARS];

    if (name[0] == '\0') {
        return 0;
    }
    {
        int index = 0;
        for (; index < HEAD_ICON_CONFIGSTRING_COUNT; index++) {
            trap_GetConfigstring(HEAD_ICON_CONFIGSTRING_BASE + index, buffer, sizeof(buffer));
            if (Q_stricmp(buffer, name) == 0) {
                return index + 1;
            }
        }
    }
    Scr_Error(va("Head icon '%s' was not precached\n", name));
    return 0;
}

/* Source: Linux game RVA 0x6b145 and Windows game RVA 0x3a320.
 * Position always uses the trace endpoint; normal uses the hit normal or the
 * normalized trace direction when the trace does not hit. */
void script_func_bullettrace(void)
{
    trace_t trace;
    vec3_t start;
    vec3_t end;
    int passEntityNum = ENTITYNUM_NONE;
    uint32_t contentMask = BULLETTRACE_MASK;
    uint32_t surfaceType;

    Scr_GetVector(0, start);
    Scr_GetVector(1, end);

    if (!Scr_GetBool(2)) {
        contentMask &= ~BULLETTRACE_CHARACTER_CONTENTS;
    }

    if (Scr_GetType(3) == SCRIPT_VAR_OBJECT &&
        Scr_GetPointerType(3) == SCRIPT_VAR_ENTITY) {
        gentity_t *passEntity = Scr_GetEntity(3);

        passEntityNum = passEntity->s.number;
    }

    trap_LocationalTrace(&trace, start, end, passEntityNum, contentMask,
                         bulletPriorityMap);

    Scr_MakeArray();
    Scr_AddFloat(trace.fraction);
    Scr_AddArrayStringIndexed(scr_const_fraction);

    Scr_AddVector(trace.endpos);
    Scr_AddArrayStringIndexed(scr_const_position);

    if (trace.entityNum == ENTITYNUM_NONE || trace.entityNum == ENTITYNUM_WORLD) {
        Scr_AddUndefined();
    } else {
        Scr_AddEntity(&g_entities[trace.entityNum]);
    }
    Scr_AddArrayStringIndexed(scr_const_entity);

    if (trace.fraction < 1.0f) {
        Scr_AddVector(trace.normal);
        Scr_AddArrayStringIndexed(scr_const_normal);
        surfaceType = (trace.surfaceFlags &
                       (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >>
                      SURFACE_TYPE_SHIFT;
        Scr_AddString(trap_SurfaceTypeToName((int)surfaceType));
        Scr_AddArrayStringIndexed(scr_const_surfacetype);
        return;
    } else {
        vec3_t direction;
        direction[0] = end[0] - start[0];
        direction[1] = end[1] - start[1];
        direction[2] = end[2] - start[2];
        VectorNormalize(direction);
        Scr_AddVector(direction);
        Scr_AddArrayStringIndexed(scr_const_normal);
        Scr_AddConstString(scr_const_none);
    }
    Scr_AddArrayStringIndexed(scr_const_surfacetype);
}

void script_func_randomint(void)
{
    int max = Scr_GetInt(0);

    if (max <= 0) {
        Com_Printf("RandomInt parm: %d  ", max);
        Scr_Error("RandomInt parm must be positive integer.\n");
    } else {
        Scr_AddInt(irand(0, max));
    }
}

void script_func_randomfloat(void)
{
    float max = Scr_GetFloat(0);

    Scr_AddFloat(flrand(0.0f, max));
}

void script_func_randomintrange(void)
{
    int min = Scr_GetInt(0);
    int max = Scr_GetInt(1);

    if (max <= min) {
        Com_Printf("RandomIntRange parms: %d %d ", min, max);
        Scr_Error("RandomIntRange range must be positive integer.\n");
    }

    Scr_AddInt(irand(min, max));
}

void script_func_randomfloatrange(void)
{
    float min = Scr_GetFloat(0);
    float max = Scr_GetFloat(1);

    if (max <= min) {
        /* Windows passes promoted doubles to this mismatched integer format. */
        Com_Printf("Scr_RandomFloatRange parms: %d %d ", (double)min,
                   (double)max);
        Scr_Error("Scr_RandomFloatRange range must be positive float.\n");
    }

    Scr_AddFloat(flrand(min, max));
}

void script_func_sin(void)
{
    /* Windows retains both float-constant products through intrinsic FSIN. */
    float radians = Scr_GetFloat(0) * SCRIPT_PI;
    radians /= SCRIPT_HALF_CIRCLE_DEGREES_FLOAT;
    Scr_AddFloat((float)sin((double)radians));
}

void script_func_cos(void)
{
    /* Windows uses the same live products followed by intrinsic FCOS. */
    float radians = Scr_GetFloat(0) * SCRIPT_PI;
    radians /= SCRIPT_HALF_CIRCLE_DEGREES_FLOAT;
    Scr_AddFloat((float)cos((double)radians));
}

void script_func_tan(void)
{
    /* Windows stores the float-constant products once before FSINCOS. */
    float sine;
    float cosine;

    SCRIPT_SIN_COS((float)(Scr_GetFloat(0) * SCRIPT_PI) / SCRIPT_HALF_CIRCLE_DEGREES_FLOAT, &sine, &cosine);

    if (cosine == 0.0f) {
        Scr_Error("divide by 0");
    }

    /* sine / cosine kept 80-bit, one store -> shim. */
    Scr_AddFloat(sine / cosine);
}

void script_func_asin(void)
{
    float value = Scr_GetFloat(0);

    if (value < -1.0f || value > 1.0f) {
        Scr_Error(va("%g out of range", (double)value));
    }
    /* Windows retains the CRT result through FMUL 180.0f and FMUL reciprocal
     * float pi, with one final float store. MSVC keeps this local live. */
    {
        float degrees = (float)asin((double)value);

        /* The reciprocal is folded at float precision by the period compiler. */
        degrees *= SCRIPT_HALF_CIRCLE_DEGREES_FLOAT;
        degrees /= SCRIPT_PI;
        Scr_AddFloat(degrees);
    }
}

void script_func_acos(void)
{
    float value = Scr_GetFloat(0);

    if (value < -1.0f || value > 1.0f) {
        Scr_Error(va("%g out of range", (double)value));
    }
    /* Windows retains the CRT result through the two float-constant products. */
    {
        float degrees = (float)acos((double)value);

        /* The reciprocal is folded at float precision by the period compiler. */
        degrees *= SCRIPT_HALF_CIRCLE_DEGREES_FLOAT;
        degrees /= SCRIPT_PI;
        Scr_AddFloat(degrees);
    }
}

void script_func_atan(void)
{
    /* Windows emits FLD1/FPATAN and retains its result through both products. */
    float degrees = (float)atan((double)Scr_GetFloat(0));

    /* The reciprocal is folded at float precision by the period compiler. */
    degrees *= SCRIPT_HALF_CIRCLE_DEGREES_FLOAT;
    degrees /= SCRIPT_PI;
    Scr_AddFloat(degrees);
}

void script_func_distance(void)
{
    vec3_t a;
    vec3_t b;
    /* The inlined return is stored/reloaded before the script argument store. */
    volatile float distance;

    Scr_GetVector(0, a);
    Scr_GetVector(1, b);
    distance = VectorDistance(a, b);
    Scr_AddFloat(distance);
}

void script_func_distancesquared(void)
{
    vec3_t a;
    vec3_t b;

    Scr_GetVector(0, a);
    Scr_GetVector(1, b);
    Scr_AddFloat(VectorDistanceSquared(a, b));
}

void script_func_length(void)
{
    vec3_t value;

    Scr_GetVector(0, value);
    /* 0x6b8ba..0x6b8d8: the squared-length chain stays in the x87 register and
     * is rounded to DOUBLE at the sqrt argument store (fstp QWORD) — no
     * intermediate float rounding, so the helper (which returns float) is not
     * usable here. */
    /* dot 80-bit -> double at sqrt boundary -> float -> shim. */
    Scr_AddFloat((float)sqrt((double)(value[0] * value[0] +
                                      value[1] * value[1] +
                                      value[2] * value[2])));
}

void script_func_lengthsquared(void)
{
    vec3_t value;

    Scr_GetVector(0, value);
    Scr_AddFloat(value[0] * value[0] + value[1] * value[1] + value[2] * value[2]);
}

void script_func_closer(void)
{
    vec3_t origin;
    vec3_t a;
    vec3_t b;
    float aDistanceSquared;
    float bDistanceSquared;

    Scr_GetVector(0, origin);
    Scr_GetVector(1, a);
    Scr_GetVector(2, b);
    aDistanceSquared = VectorDistanceSquared(a, origin);
    bDistanceSquared = VectorDistanceSquared(b, origin);
    Scr_AddInt(aDistanceSquared < bDistanceSquared);
}

void script_func_vectordot(void)
{
    vec3_t a;
    vec3_t b;

    Scr_GetVector(0, a);
    Scr_GetVector(1, b);
    Scr_AddFloat(a[0] * b[0] + a[1] * b[1] + a[2] * b[2]);
}

void script_func_vectornormalize(void)
{
    vec3_t input;
    vec3_t normalized;
    uint32_t bits;

    Scr_GetVector(0, input);
    /* 0x6ba54..0x6ba68 transports the lanes with ordered integer dword
     * loads/stores, without floating-point evaluation. */
    memcpy(&bits, &input[0], sizeof(bits));
    memcpy(&normalized[0], &bits, sizeof(bits));
    memcpy(&bits, &input[1], sizeof(bits));
    memcpy(&normalized[1], &bits, sizeof(bits));
    memcpy(&bits, &input[2], sizeof(bits));
    memcpy(&normalized[2], &bits, sizeof(bits));
    VectorNormalize(normalized);
    Scr_AddVector(normalized);
}

void script_func_vectortoangles(void)
{
    vec3_t value;
    vec3_t angles;

    Scr_GetVector(0, value);
    vectoangles(value, angles);
    Scr_AddVector(angles);
}

void script_func_anglestoup(void)
{
    vec3_t angles;
    vec3_t up;

    Scr_GetVector(0, angles);
    AngleVectors(angles, 0, 0, up);
    Scr_AddVector(up);
}

void script_func_anglestoright(void)
{
    vec3_t angles;
    vec3_t right;

    Scr_GetVector(0, angles);
    AngleVectors(angles, 0, right, 0);
    Scr_AddVector(right);
}

void script_func_anglestoforward(void)
{
    vec3_t angles;
    vec3_t forward;

    Scr_GetVector(0, angles);
    AngleVectors(angles, forward, 0, 0);
    Scr_AddVector(forward);
}

void script_func_musicplay(void)
{
    const char *alias = Scr_GetString(0);

    trap_SendServerCommand(
        SERVER_COMMAND_ALL_CLIENTS,
        RELIABLE_SERVER_COMMAND,
        va(SCRIPT_MUSIC_PLAY_COMMAND, alias));
}

void script_func_musicstop(void)
{
    int fadeTime;
    switch (Scr_GetNumParam()) {
    case 0:
        fadeTime = 0;
        break;
    case 1:
        SCRIPT_BIASED_ROUND_TO_INT(fadeTime, Scr_GetFloat(0) * SCRIPT_SECONDS_TO_MILLISECONDS);
        break;
    default:
        Scr_Error(va("USAGE: musicStop([fadetime]);\n"));
        return;
    }

    if (fadeTime < 0) {
        Scr_Error(va("musicStop: fade time must be >= 0\n"));
    }

    trap_SendServerCommand(
        SERVER_COMMAND_ALL_CLIENTS,
        RELIABLE_SERVER_COMMAND,
        va(SCRIPT_MUSIC_STOP_COMMAND, fadeTime));
}

void script_func_soundfade(void)
{
    float volume = Scr_GetFloat(0);
    int fadeTime;

    if (Scr_GetNumParam() > 1) {
        fadeTime = (int)(Scr_GetFloat(1) * SCRIPT_SECONDS_TO_MILLISECONDS);
    } else {
        fadeTime = 0;
    }

    trap_SendServerCommand(
        SERVER_COMMAND_ALL_CLIENTS,
        RELIABLE_SERVER_COMMAND,
        va(SCRIPT_SOUNDFADE_COMMAND, (double)volume, fadeTime));
}

void script_func_precachemodel(void)
{
    if (level.spawning == 0) {
        Scr_Error(
            "precacheModel must be called before any wait statements in the gametype or "
            "level script\n");
    }
    G_ModelIndex(Scr_GetString(0));
}

void script_func_precacheshellshock(void)
{
    if (level.spawning == 0) {
        Scr_Error(
            "precacheShellShock must be called before any wait statements in the gametype or "
            "level script\n");
    }
    G_ShellShockIndex(Scr_GetString(0));
}

void script_func_precacheitem(void)
{
    const char *itemName;
    gitem_t *item;

    if (level.spawning == 0) {
        Scr_Error(
            "precacheItem must be called before any wait statements in the gametype or "
            "level script\n");
    }

    itemName = Scr_GetString(0);
    item = BG_FindItem(itemName);
    if (item == 0) {
        Scr_ParamError(0, va("unknown item '%s'", itemName));
    }

    RegisterItem((int)(item - bg_itemlist), 1);
}

void script_func_precacheshader(void)
{
    const char *shaderName;

    if (level.spawning == 0) {
        Scr_Error(
            "precacheShader must be called before any wait statements in the gametype or "
            "level script\n");
    }

    shaderName = Scr_GetString(0);
    if (shaderName[0] == '\0') {
        Scr_ParamError(0, "Shader name string is empty");
    }

    G_ShaderIndex(shaderName);
}

void script_func_precachestring(void)
{
    const char *value;

    if (level.spawning == 0) {
        Scr_Error(
            "precacheString must be called before any wait statements in the gametype or "
            "level script\n");
    }

    value = Scr_GetIString(0);
    if (value[0] != '\0') {
        G_LocalizedStringIndex(value);
    }
}

void script_func_ambientplay(void)
{
    int fadeTime = 0;
    const char *alias;
    switch (Scr_GetNumParam()) {
    case 2:
        SCRIPT_BIASED_ROUND_TO_INT(fadeTime, Scr_GetFloat(1) * SCRIPT_SECONDS_TO_MILLISECONDS);
        break;
    case 1:
        break;
    default:
        Scr_Error(va("USAGE: ambientPlay(alias_name, <fadetime>);\n"));
        return;
    }

    alias = Scr_GetString(0);
    if (alias[0] == '\0') {
        Scr_Error(va("ambientPlay: alias name cannot be the empty string... use stop or "
                     "fade version\n"));
    }

    if (fadeTime < 0) {
        Scr_Error(va("ambientPlay: fade time must be >= 0\n"));
    }

    trap_SetConfigstring(
        SCRIPT_AMBIENT_CONFIGSTRING,
        va(SCRIPT_AMBIENT_PLAY_CONFIGSTRING, alias,
           fadeTime + level.time));
}

void script_func_ambientstop(void)
{
    int fadeTime;
    switch (Scr_GetNumParam()) {
    case 0:
        fadeTime = 0;
        break;
    case 1:
        SCRIPT_BIASED_ROUND_TO_INT(fadeTime, Scr_GetFloat(0) * SCRIPT_SECONDS_TO_MILLISECONDS);
        break;
    default:
        Scr_Error(va("USAGE: ambientStop(<fadetime>);\n"));
        return;
    }

    if (fadeTime < 0) {
        Scr_Error(va("ambientStop: fade time must be >= 0\n"));
    }

    trap_SetConfigstring(
        SCRIPT_AMBIENT_CONFIGSTRING,
        va(SCRIPT_AMBIENT_STOP_CONFIGSTRING,
           fadeTime + level.time));
}

void script_func_grenadeexplosioneffect(void)
{
    trace_t trace;
    vec3_t origin;
    vec3_t eventOrigin;
    vec3_t traceEnd;
    vec3_t up;
    gentity_t *temp;

    Scr_GetVector(0, origin);
    eventOrigin[0] = origin[0];
    eventOrigin[1] = origin[1];
    eventOrigin[2] = origin[2];
    eventOrigin[2] += 1.0f;

    temp = G_TempEntity(eventOrigin, GRENADE_EXPLOSION_TEMP_EVENT);
    temp->s.hintStringIndex = GRENADE_EXPLOSION_TEMP_DC_VALUE;
    up[0] = 0.0f;
    up[1] = 0.0f;
    up[2] = 1.0f;
    temp->s.tempEffectId = DirToByte(up) & 0xff;

    traceEnd[0] = eventOrigin[0];
    traceEnd[1] = eventOrigin[1];
    traceEnd[2] = eventOrigin[2];
    traceEnd[2] -= GRENADE_EXPLOSION_TRACE_DROP;

    trap_Trace(&trace, eventOrigin, vec3_origin, vec3_origin, traceEnd,
               ENTITYNUM_NONE, GRENADE_EXPLOSION_TRACE_CONTENTS);
    temp->s.surfType =
        (int)((trace.surfaceFlags &
               (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >>
              SURFACE_TYPE_SHIFT);
}

void script_func_radiusdamage(void)
{
    vec3_t origin;
    float radius;
    float damage;
    float minDamage;
    gentity_t *attacker = 0;
    gentity_t *inflictor = 0;

    Scr_GetVector(0, origin);
    radius = Scr_GetFloat(1);
    damage = Scr_GetFloat(2);
    minDamage = Scr_GetFloat(3);

    if (Scr_GetNumParam() > 4) {
        attacker = Scr_GetEntity(4);
    }
    if (Scr_GetNumParam() > 5) {
        inflictor = Scr_GetEntity(5);
    }

    level.radiusDamageIgnorePlayersActive = level.radiusDamageIgnorePlayersSetting;
    if (attacker == 0) {
        attacker = &g_entities[ENTITYNUM_WORLD];
    }

    G_RadiusDamage(origin, inflictor, attacker, damage, minDamage, radius, 0,
                   MOD_EXPLOSIVE);
    level.radiusDamageIgnorePlayersActive = 0;
}

void script_func_setplayerignoreradiusdamage(void)
{
    level.radiusDamageIgnorePlayersSetting = Scr_GetBool(0);
}

void script_func_getmovedelta(void)
{
    scr_anim_t animRef;
    vec2_t rotationDelta;
    vec3_t moveDelta;
    float startTime = 0.0f;
    float endTime = 1.0f;

    switch (Scr_GetNumParam()) {
    default:
        endTime = Scr_GetFloat(2);
        if (endTime < 0.0f || endTime > 1.0f) {
            Scr_ParamError(2, "end time must be between 0 and 1");
        }
    case 2:
        startTime = Scr_GetFloat(1);
        if (startTime < 0.0f || startTime > 1.0f) {
            Scr_ParamError(1, "start time must be between 0 and 1");
        }
    case 1:
        break;
    }
    animRef = Scr_GetAnim(0, NULL);
    trap_XAnimGetRelDelta(animRef, rotationDelta, moveDelta, startTime, endTime);
    Scr_AddVector(moveDelta);
}
#pragma optimize("p", on)

void script_func_getangledelta(void)
{
    scr_anim_t animRef;
    vec2_t rotationDelta;
    vec3_t moveDelta;
    float startTime = 0.0f;
    float endTime = 1.0f;

    switch (Scr_GetNumParam()) {
    default:
        endTime = Scr_GetFloat(2);
        if (endTime < 0.0f || endTime > 1.0f) {
            Scr_ParamError(2, "end time must be between 0 and 1");
        }
    case 2:
        startTime = Scr_GetFloat(1);
        if (startTime < 0.0f || startTime > 1.0f) {
            Scr_ParamError(1, "start time must be between 0 and 1");
        }
    case 1:
        break;
    }
    animRef = Scr_GetAnim(0, NULL);
    trap_XAnimGetRelDelta(animRef, rotationDelta, moveDelta, startTime, endTime);
    {
        float x = rotationDelta[0];
        volatile float xSquared = x * x;
        float y = rotationDelta[1];
        float lengthSquared = y * y + xSquared;
        lengthSquared = 2.0f / lengthSquared;
        Scr_AddFloat((float)(atan2((double)(rotationDelta[1] * (lengthSquared * rotationDelta[0])),
                                  (double)(1.0f - xSquared * lengthSquared)) * 57.2957763671875));
    }
}
#pragma optimize("", on)

void script_func_loadfx(void)
{
    int effectId = G_EffectIndex(Scr_GetString(0));

    if (effectId == 0 && level.spawning == 0) {
        Scr_Error(SCRIPT_LOADFX_ERROR);
    }

    Scr_AddInt(effectId);
}

void script_func_rewindfx(void)
{
    gentity_t *ent;
    int rewindTime;

    if (Scr_GetNumParam() != 2) {
        Scr_Error(SCRIPT_REWINDFX_USAGE);
    }

    ent = Scr_GetEntity(0);
    rewindTime = (int32_t)(
        (uint32_t)Scr_GetInt(1) *
        (uint32_t)SCRIPT_REWINDFX_TIME_SCALE);
    trap_SendServerCommand((uint32_t)ent->s.number, UNRELIABLE_SERVER_COMMAND,
                           va(SCRIPT_REWINDFX_COMMAND, rewindTime));
}

void script_func_playfx(void)
{
    uint32_t paramCount = Scr_GetNumParam();
    int effectId;
    vec3_t origin;
    gentity_t *temp;

    if (paramCount < 2 || Scr_GetNumParam() > 3) {
        Scr_Error(SCRIPT_PLAYFX_USAGE);
    }

    effectId = Scr_GetInt(0);
    Scr_GetVector(1, origin);

    if (Scr_GetNumParam() == 3) {
        char effectName[MAX_STRING_CHARS];
        vec3_t forward;

        Scr_GetVector(2, forward);
        if (VectorNormalize(forward) == 0.0f) {
            if (effectId != 0) {
                trap_GetConfigstring(effectId + SCRIPT_FX_CONFIGSTRING_BASE, effectName, sizeof(effectName));
            } else {
                strcpy(effectName, SCRIPT_PLAYFX_UNLOADED);
            }
            Scr_Error(va(SCRIPT_PLAYFX_ZERO_FORWARD, effectName));
        }

        temp = G_TempEntity(origin, EV_PLAY_FX_DIR);
        temp->s.tempEffectId = (unsigned char)effectId;
        temp->s.hintStringIndex = (uint32_t)DirToByte(forward) & 0xff;
        return;
    }

    temp = G_TempEntity(origin, EV_PLAY_FX);
    temp->s.tempEffectId = (unsigned char)effectId;
}

void script_func_playfxontag(void)
{
    int effectId;
    gentity_t *ent;
    const char *tagName;
    int eventParm;

    if (Scr_GetNumParam() != 3) {
        Scr_Error(SCRIPT_PLAYFXONTAG_USAGE);
    }

    effectId = Scr_GetInt(0);
    if (effectId <= 0 || effectId >= SCRIPT_FX_ID_MAX + 1) {
        Scr_ParamError(0, va(SCRIPT_INVALID_EFFECT_ID, effectId));
    }

    ent = Scr_GetEntity(1);
    if (ent->modelIndex == 0) {
        Scr_ParamError(1, SCRIPT_PLAYFXONTAG_NO_MODEL);
    }

    tagName = Scr_GetString(2);
    if (strchr(tagName, '"') != 0) {
        Scr_ParamError(2, SCRIPT_PLAYFXONTAG_QUOTE_ERROR);
    }

    if (trap_DObjGetBoneIndex(ent, tagName) < 0) {
        trap_DObjDumpInfo(ent);
        Scr_ParamError(2, va(SCRIPT_PLAYFXONTAG_MISSING_TAG, tagName,
                             G_ModelName(ent->modelIndex)));
    }

    eventParm = G_FindConfigstringIndex(
        va(SCRIPT_FX_ON_TAG_CONFIGSTRING_FORMAT, effectId, tagName),
        SCRIPT_FX_TAG_CONFIGSTRING_BASE,
        SCRIPT_FX_TAG_CONFIGSTRING_COUNT,
        1,
        0);
    G_AddEvent(ent, EV_PLAY_FX_ON_TAG, eventParm);
}

void script_func_playfxonplayer(void)
{
    int effectId = Scr_GetInt(0);
    char effectIdText[SCRIPT_ATMOS_EFFECT_ID_BUFFER_SIZE];

    if (effectId >= SCRIPT_FX_ID_MAX + 1) {
        Scr_ParamError(0, va(SCRIPT_INVALID_EFFECT_ID, effectId));
    }

    sprintf(effectIdText, "%d", effectId);
    trap_Cvar_Set(SCRIPT_ATMOS_CVAR, effectIdText);
}

void script_func_setwind(void)
{
    uint32_t paramCount = Scr_GetNumParam();
    vec3_t angles;
    float strength;

    if (paramCount < 1 || Scr_GetNumParam() > 2) {
        Scr_Error(SCRIPT_SETWIND_USAGE);
    }

    Scr_GetVector(0, angles);
    strength = Scr_GetFloat(1);
    trap_SetConfigstring(
        SCRIPT_WIND_CONFIGSTRING,
        va(SCRIPT_WIND_CONFIGSTRING_FORMAT,
           (double)angles[0],
           (double)angles[1],
           (double)angles[2],
           (double)strength));
}

void script_func_playloopedfx(void)
{
    uint32_t paramCount = Scr_GetNumParam();
    int effectId;
    vec3_t origin;
    vec3_t forward;
    float cullDistance;
    int repeatDelay;
    gentity_t *ent;

    if (paramCount < 3 || Scr_GetNumParam() > 5) {
        Scr_Error(SCRIPT_PLAYLOOPEDFX_USAGE);
    }

    forward[0] = forward[1] = forward[2] = 0.0f;
    cullDistance = 0.0f;
    effectId = Scr_GetInt(0);

    switch (Scr_GetNumParam()) {
    case 5: {
        char effectName[MAX_STRING_CHARS];

        Scr_GetVector(4, forward);
        if (VectorNormalize(forward) == 0.0f) {
            if (effectId != 0) {
                trap_GetConfigstring(effectId + SCRIPT_FX_CONFIGSTRING_BASE, effectName, sizeof(effectName));
            } else {
                strcpy(effectName, SCRIPT_PLAYFX_UNLOADED);
            }
            Scr_Error(va(SCRIPT_PLAYLOOPEDFX_ZERO_FORWARD, effectName));
        }
    }

    case 4:
        cullDistance = Scr_GetFloat(3);
        break;
    }

    Scr_GetVector(2, origin);
    SCRIPT_BIASED_ROUND_TO_INT(repeatDelay, Scr_GetFloat(1) * SCRIPT_SECONDS_TO_MILLISECONDS);

    ent = G_Spawn();
    ent->s.eType = ET_LOOPED_FX;
    ent->svFlags |= LOOPED_FX_ENTITY_FLAG;
    ent->s.hintStringIndex = (unsigned char)effectId;
    G_SetOrigin(ent, origin);
    ent->s.loopedFxForward[0] = forward[0];
    ent->s.loopedFxForward[1] = forward[1];
    ent->s.loopedFxForward[2] = forward[2];
    ent->s.loopedFx.repeatDelayMs = (float)repeatDelay;
    ent->s.loopedFx.cullDistance = cullDistance;
    trap_LinkEntity(ent);
    Scr_AddEntity(ent);
}

static void Scr_SetFog(const char *caller, float nearDistance,
                           float farDistance, float density, float red,
                           float green, float blue, float transitionSeconds)
{
    if (nearDistance < 0.0f) {
        Scr_Error(va("%s: near distance must be >= 0", caller));
    }
    if (farDistance <= nearDistance) {
        Scr_Error(va("%s: near distance must be less than far distance", caller));
    }
    if (red < 0.0f || red > 1.0f ||
        green < 0.0f || green > 1.0f ||
        blue < 0.0f || blue > 1.0f) {
        Scr_Error(va("%s: red/green/blue color components must be in the range [0, 1]",
                     caller));
    }
    if (transitionSeconds < 0.0f) {
        Scr_Error(va("%s: transition time must be >= 0 seconds", caller));
    }

    G_setfog(va(SCRIPT_FOG_FORMAT,
                (double)nearDistance,
                (double)farDistance,
                (double)density,
                (double)red,
                (double)green,
                (double)blue,
                (double)(transitionSeconds * SCRIPT_SECONDS_TO_MILLISECONDS)));
}

void Scr_SetLinearFog(void)
{
    float nearDistance;
    float farDistance;
    float red;
    float green;
    float blue;
    float transitionSeconds;

    if (Scr_GetNumParam() != 6) {
        Scr_Error(SCRIPT_SETCULLFOG_USAGE);
    }

    nearDistance = Scr_GetFloat(0);
    farDistance = Scr_GetFloat(1);
    red = Scr_GetFloat(2);
    green = Scr_GetFloat(3);
    blue = Scr_GetFloat(4);
    transitionSeconds = Scr_GetFloat(5);

    Scr_SetFog("setCullFog", nearDistance, farDistance, 1.0f,
                   red, green, blue, transitionSeconds);
}

void Scr_SetExponentialFog(void)
{
    float density;
    float red;
    float green;
    float blue;
    float transitionSeconds;

    if (Scr_GetNumParam() != 5) {
        Scr_Error(SCRIPT_SETEXPFOG_USAGE);
    }

    density = Scr_GetFloat(0);
    red = Scr_GetFloat(1);
    green = Scr_GetFloat(2);
    blue = Scr_GetFloat(3);
    transitionSeconds = Scr_GetFloat(4);

    if (density <= 0.0f || density >= 1.0f) {
        Scr_Error(SCRIPT_SETEXPFOG_DENSITY_ERROR);
    }

    Scr_SetFog("setExpFog", 0.0f, 1.0f, density, red, green, blue,
                   transitionSeconds);
}

void script_func_isplayer(void)
{
    if (Scr_GetType(0) == SCRIPT_VAR_OBJECT &&
        Scr_GetPointerType(0) == SCRIPT_VAR_ENTITY &&
        Scr_GetEntity(0)->client != 0) {
        Scr_AddInt(1);
        return;
    }

    Scr_AddInt(0);
}

void script_func_isplayernumber(void)
{
    int playerNumber = Scr_GetInt(0);

    if (playerNumber >= 0 && playerNumber < SCRIPT_MAX_PLAYER_NUMBER + 1) {
        Scr_AddInt(1);
        return;
    }
    Scr_AddInt(0);
}

void script_func_setwinningplayer(void)
{
    gentity_t *ent = Scr_GetEntity(0);
    int winner = ent->s.number + 1;
    char config[MAX_STRING_CHARS];
    const char *winnerValue;

    trap_GetConfigstring(SCRIPT_GAMESTATE_CONFIGSTRING, config, sizeof(config));
    winnerValue = va(SCRIPT_WINNER_FORMAT, winner);
    if (Q_stricmp(Info_ValueForKey(config, SCRIPT_WINNER_KEY), winnerValue) != 0) {
        Info_SetValueForKey(config, SCRIPT_WINNER_KEY, winnerValue);
        trap_SetConfigstring(SCRIPT_GAMESTATE_CONFIGSTRING, config);
    }
}

void script_func_setwinningteam(void)
{
    uint16_t team = Scr_GetConstString(0);
    int winner;
    char config[MAX_STRING_CHARS];
    const char *winnerValue;

    if (team == scr_const_allies) {
        winner = SCRIPT_WINNER_ALLIES;
    } else if (team == scr_const_axis) {
        winner = SCRIPT_WINNER_AXIS;
    } else if (team == scr_const_none) {
        winner = SCRIPT_WINNER_NONE;
    } else {
        Scr_ParamError(0, va(SCRIPT_WINNING_TEAM_ERROR,
                             SL_ConvertToString(team)));
        return;
    }

    trap_GetConfigstring(SCRIPT_GAMESTATE_CONFIGSTRING, config, sizeof(config));
    winnerValue = va(SCRIPT_WINNER_FORMAT, winner);
    if (Q_stricmp(Info_ValueForKey(config, SCRIPT_WINNER_KEY), winnerValue) != 0) {
        Info_SetValueForKey(config, SCRIPT_WINNER_KEY, winnerValue);
        trap_SetConfigstring(SCRIPT_GAMESTATE_CONFIGSTRING, config);
    }
}

void script_func_announcement(void)
{
    char message[MAX_STRING_CHARS];

    Scr_ConstructMessageString(0, message, sizeof(message),
                               SCRIPT_MESSAGE_MODE_ANNOUNCEMENT);
    trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS, UNRELIABLE_SERVER_COMMAND,
                           va(SCRIPT_ANNOUNCEMENT_COMMAND, message));
}

void script_func_clientannouncement(void)
{
    gentity_t *ent = Scr_GetEntity(0);
    char message[MAX_STRING_CHARS];

    Scr_ConstructMessageString(1, message, sizeof(message),
                               SCRIPT_MESSAGE_MODE_ANNOUNCEMENT);
    trap_SendServerCommand((uint32_t)ent->s.number,
                           UNRELIABLE_SERVER_COMMAND,
                           va(SCRIPT_ANNOUNCEMENT_COMMAND, message));
}

void script_func_getteamscore(void)
{
    uint16_t team = Scr_GetConstString(0);
    int score;

    if (team != scr_const_allies && team != scr_const_axis) {
        Scr_Error(va(SCRIPT_TEAM_SCORE_ERROR, SL_ConvertToString(team)));
    }
    if (team == scr_const_allies) {
        score = level.teamScoreAllies;
    } else {
        score = level.teamScoreAxis;
    }
    Scr_AddInt(score);
}

void script_func_setteamscore(void)
{
    uint16_t team = Scr_GetConstString(0);
    int score;

    if (team != scr_const_allies && team != scr_const_axis) {
        Scr_Error(va(SCRIPT_TEAM_SCORE_ERROR, SL_ConvertToString(team)));
    }
    score = Scr_GetInt(1);
    if (team == scr_const_allies) {
        level.teamScoreAllies = score;
        trap_SetConfigstring(SCRIPT_ALLIES_SCORE_CONFIGSTRING, va(SCRIPT_TEAM_SCORE_FORMAT, score));
    } else {
        level.teamScoreAxis = score;
        trap_SetConfigstring(SCRIPT_AXIS_SCORE_CONFIGSTRING, va(SCRIPT_TEAM_SCORE_FORMAT, score));
    }
    level.scoreboardDirty = 1;
}

void script_func_setclientnamemode(void)
{
    uint16_t mode = Scr_GetConstString(0);

    if (mode == scr_const_auto_change) {
        level.clientNameMode = SCRIPT_CLIENT_NAME_MODE_AUTO;
    } else if (mode == scr_const_manual_change) {
        level.clientNameMode = SCRIPT_CLIENT_NAME_MODE_MANUAL;
    } else {
        Scr_Error(SCRIPT_CLIENT_NAME_MODE_UNKNOWN);
    }
}

void script_func_updateclientnames(void)
{
    gclient_t *client;
    int clientNum;
    char previousName[CLIENT_NAME_SIZE];

    if (level.clientNameMode == SCRIPT_CLIENT_NAME_MODE_AUTO) {
        Scr_Error(SCRIPT_CLIENT_NAME_MANUAL_ONLY);
    }

    for (clientNum = 0, client = level.clients; clientNum < level.maxclients; clientNum++, client++) {
        if (client->connectedState == CON_CONNECTED && strcmp(client->userInfoName, client->cleanName) != 0) {
            Q_strncpyz(previousName, client->userInfoName, sizeof(previousName));
            Q_strncpyz(client->userInfoName, client->cleanName, sizeof(client->userInfoName));
            ClientUserinfoChanged(clientNum);
        }
    }
}

void script_func_getteamplayersalive(void)
{
    uint16_t teamName = Scr_GetConstString(0);
    team_t team;
    int count;

    if (teamName != scr_const_allies && teamName != scr_const_axis) {
        Scr_Error(va(SCRIPT_TEAM_SCORE_ERROR, SL_ConvertToString(teamName)));
    }
    if (teamName == scr_const_allies) {
        team = TEAM_ALLIES;
    } else {
        team = TEAM_AXIS;
    }
    count = 0;
    {
        int clientNum = 0;
        for (; clientNum < g_maxclients.integer; clientNum++) {
            gentity_t *ent = &g_entities[clientNum];

            if (ent->linked != 0 && ent->client->sessionTeam == team &&
                ent->health > 0) {
                count++;
            }
        }
    }

    Scr_AddInt(count);
}

void GScr_GetNumParts(void)
{
    XModel *model = trap_XModelGet(Scr_GetString(0));

    Scr_AddInt(trap_XModelNumBones(model));
}

void GScr_GetPartName(void)
{
    XModel *model = trap_XModelGet(Scr_GetString(0));
    uint32_t partIndex = (uint32_t)Scr_GetInt(1);
    int partCount = trap_XModelNumBones(model);
    const uint16_t *boneNames;
    uint16_t partName;

    if (partIndex >= (uint32_t)partCount) {
        Scr_ParamError(1, va(SCRIPT_PART_INDEX_RANGE, partCount - 1));
    }

    boneNames = trap_XModelGetBoneNames(model);
    partName = boneNames[partIndex];
    if (partName == 0) {
        Scr_ParamError(0, SCRIPT_PART_BAD_MODEL);
    }

    Scr_AddConstString(partName);
}

void script_func_earthquake(void)
{
    vec3_t origin;
    float scale = Scr_GetFloat(0);
    int duration;
    float radius;
    float durationValue;
    gentity_t *temp;

    SCRIPT_BIASED_ROUND_TO_INT(duration, Scr_GetFloat(1) * SCRIPT_SECONDS_TO_MILLISECONDS);

    Scr_GetVector(2, origin);
    radius = Scr_GetFloat(3);
    durationValue = (float)duration;

    temp = G_TempEntity(origin, EARTHQUAKE_TEMP_EVENT);
    temp->s.earthquake.scale = scale;
    temp->s.earthquake.durationMs = durationValue;
    temp->s.earthquake.radius = radius;
}

void GScr_ShellShock(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_player(scriptObject);
    const char *name;
    int shellshockIndex;
    int duration;
    char config[MAX_STRING_CHARS];

    if (Scr_GetNumParam() != 2) {
        Scr_Error(SCRIPT_SHELLSHOCK_USAGE);
    }

    name = Scr_GetString(0);
    /* Quake 3 shape, the found block inside the search loop (same code;
     * retail emits the duration error string before the not-precached one). */
    for (shellshockIndex = SCRIPT_SHELLSHOCK_FIRST_INDEX;
         shellshockIndex < SCRIPT_SHELLSHOCK_LAST_INDEX + 1;
         shellshockIndex++) {
        trap_GetConfigstring(SCRIPT_SHELLSHOCK_CONFIGSTRING_BASE + shellshockIndex, config, sizeof(config));
        if (stricmp(config, name) == 0) {
            SCRIPT_BIASED_ROUND_TO_INT(duration, Scr_GetFloat(1) * SCRIPT_SECONDS_TO_MILLISECONDS);
            if (duration < 0 || duration > SCRIPT_SHELLSHOCK_DURATION_MAX_MS) {
                /* 0x3c877..0x3c884: fild duration feeds the multiply directly (no
                 * intermediate float store), then one rounding to double at the
                 * vararg slot. */
                Scr_ParamError(1, va(SCRIPT_SHELLSHOCK_DURATION_ERROR,
                                     (double)(duration * SCRIPT_SHELLSHOCK_SECONDS_PER_MS)));
            }

            /*
             * RECOVERED(UO-GAME-UNK-0119): these offsets overlap the current partial
             * stop-follow velocity view in recovered_game.h; keep explicit offsets until
             * the broader player-state layout resolves ownership.
             */
            ent->client->ps.motionState.shellshock.index = shellshockIndex;
            ent->client->ps.motionState.shellshock.time = level.time;
            ent->client->ps.motionState.shellshock.duration = duration;
            return;
        }
    }
    Scr_Error(va(SCRIPT_SHELLSHOCK_NOT_PRECACHED, name));
}

void GScr_StopShellShock(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_player(scriptObject);

    if (Scr_GetNumParam() != 0) {
        Scr_Error(SCRIPT_STOPSHELLSHOCK_USAGE);
    }

    ent->client->ps.motionState.shellshock.index = 0;
    ent->client->ps.motionState.shellshock.time = 0;
    ent->client->ps.motionState.shellshock.duration = 0;
}

void GScr_ViewKick(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_player(scriptObject);
    vec3_t source;

    if (Scr_GetNumParam() != 2) {
        Scr_Error(SCRIPT_VIEWKICK_USAGE);
    }

    ent->client->damageTaken = (Scr_GetInt(0) * ent->maxHealth + SCRIPT_VIEWKICK_DAMAGE_ROUND) / SCRIPT_VIEWKICK_DAMAGE_SCALE;
    if (ent->client->damageTaken < 0) {
        Scr_Error(va(SCRIPT_VIEWKICK_DAMAGE_ERROR, (double)Scr_GetFloat(0)));
    }

    Scr_GetVector(1, source);
    ent->client->damageFrom[0] = ent->client->ps.psOrigin[0] - source[0];
    ent->client->damageFrom[1] = ent->client->ps.psOrigin[1] - source[1];
    ent->client->damageFrom[2] = ent->client->ps.psOrigin[2] - source[2];
}

void GScr_LocalToWorldCoords(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    vec3_t local;
    axis_t axis;
    vec3_t world;

    Scr_GetVector(0, local);
    AnglesToAxis(ent->currentAngles, axis);
    /* C99 multidimensional-array qualifier bridge; the transform is
     * read-only. */
    MatrixTransformVector(local, (const vec_t (*)[3])axis, world);
    world[0] += ent->currentOrigin[0];
    world[1] += ent->currentOrigin[1];
    world[2] += ent->currentOrigin[2];
    Scr_AddVector(world);
}

void GScr_SetRightArc(uint32_t scriptObject)
{
    turret_state_t *turret = script_object_to_gentity(scriptObject)->turretState;
    if (turret == 0) {
        Scr_Error(TURRET_NOT_TURRET_ERROR);
    }

    turret->arcmin[1] = -Scr_GetFloat(0);
    if (turret->arcmin[1] > 0.0f) {
        turret->arcmin[1] = 0.0f;
    }
}

void GScr_SetLeftArc(uint32_t scriptObject)
{
    turret_state_t *turret = script_object_to_gentity(scriptObject)->turretState;
    if (turret == 0) {
        Scr_Error(TURRET_NOT_TURRET_ERROR);
    }

    turret->arcmax[1] = Scr_GetFloat(0);
    if (turret->arcmax[1] < 0.0f) {
        turret->arcmax[1] = 0.0f;
    }
}

void GScr_SetTopArc(uint32_t scriptObject)
{
    turret_state_t *turret = script_object_to_gentity(scriptObject)->turretState;
    if (turret == 0) {
        Scr_Error(TURRET_NOT_TURRET_ERROR);
    }

    turret->arcmin[0] = -Scr_GetFloat(0);
    if (turret->arcmin[0] > 0.0f) {
        turret->arcmin[0] = 0.0f;
    }
}

void GScr_SetBottomArc(uint32_t scriptObject)
{
    turret_state_t *turret = script_object_to_gentity(scriptObject)->turretState;
    if (turret == 0) {
        Scr_Error(TURRET_NOT_TURRET_ERROR);
    }

    turret->arcmax[0] = Scr_GetFloat(0);
    if (turret->arcmax[0] < 0.0f) {
        turret->arcmax[0] = 0.0f;
    }
}

void GScr_PlaceSpawnPoint(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    trace_t trace;
    vec3_t start;
    vec3_t end;

    start[0] = ent->currentOrigin[0];
    start[1] = ent->currentOrigin[1];
    start[2] = ent->currentOrigin[2];
    end[0] = ent->currentOrigin[0];
    end[1] = ent->currentOrigin[1];
    end[2] = ent->currentOrigin[2];
    end[2] += SPAWNPOINT_TRACE_UP;
    trap_TraceCapsule(&trace, start, playerMins, playerMaxs, end,
                      ent->s.number, SPAWNPOINT_TRACE_MASK);

    start[0] = trace.endpos[0];
    start[1] = trace.endpos[1];
    start[2] = trace.endpos[2];
    end[0] = trace.endpos[0];
    end[1] = trace.endpos[1];
    end[2] = trace.endpos[2];
    end[2] -= SPAWNPOINT_TRACE_DOWN;
    trap_TraceCapsule(&trace, start, playerMins, playerMaxs, end,
                      ent->s.number, SPAWNPOINT_TRACE_MASK);
    ent->s.groundEntityNum = trace.entityNum;

    start[0] = trace.endpos[0];
    start[1] = trace.endpos[1];
    start[2] = trace.endpos[2];
    trap_TraceCapsule(&trace, start, playerMins, playerMaxs, start,
                      ent->s.number, SPAWNPOINT_TRACE_MASK);
    if (trace.allsolid) {
        /* 0x3ce2f..0x3ce54: each coordinate calls the period CRT's _ftol2;
         * the diagnostic consumes the low 32 bits of each truncated result. */
        Com_Printf(
            SPAWNPOINT_SOLID_WARNING, ent->s.number,
            (int)ent->currentOrigin[0],
            (int)ent->currentOrigin[1],
            (int)ent->currentOrigin[2]);
    }

    G_SetOrigin(ent, trace.endpos);
}

void script_func_exec(void)
{
    if (Scr_GetNumParam() == 0) {
        Scr_Error(SCRIPT_EXEC_NO_FILENAME);
    }

    trap_SendConsoleCommand(
        SCRIPT_CONSOLE_COMMAND_NOW,
        va(SCRIPT_EXEC_COMMAND_FORMAT, Scr_GetString(0)));
}

void script_func_map_restart(void)
{
    level_locals_t *lvl = &level;

    if (lvl->exitState != SCRIPT_EXIT_STATE_NONE) {
        Scr_Error(lvl->exitState == SCRIPT_EXIT_STATE_MAP_RESTART ? SCRIPT_MAP_RESTART_ALREADY_CALLED : SCRIPT_EXIT_LEVEL_ALREADY_CALLED);
    }
    lvl->exitState = SCRIPT_EXIT_STATE_MAP_RESTART;
    lvl->scriptExitParam = 0;
    if (Scr_GetNumParam() != 0) {
        lvl->scriptExitParam = Scr_GetInt(0);
    }
    trap_SendConsoleCommand(SCRIPT_CONSOLE_COMMAND_NOW,
                            SCRIPT_MAP_RESTART_COMMAND);
}

void script_func_exitlevel(void)
{
    level_locals_t *lvl = &level;

    if (lvl->exitState != SCRIPT_EXIT_STATE_NONE) {
        Scr_Error(lvl->exitState == SCRIPT_EXIT_STATE_MAP_RESTART ? SCRIPT_MAP_RESTART_ALREADY_CALLED : SCRIPT_EXIT_LEVEL_ALREADY_CALLED);
    }
    lvl->exitState = SCRIPT_EXIT_STATE_EXIT_LEVEL;
    lvl->scriptExitParam = 0;
    if (Scr_GetNumParam() != 0) {
        lvl->scriptExitParam = Scr_GetInt(0);
    }
    ExitLevel();
}

void GScr_RespawnDuplicate(uint32_t scriptObject)
{
    gentity_t *ent = script_object_to_gentity(scriptObject);
    gentity_t *spawned;
    int textLength;
    char *savedText;

    if (ent->savedSpawnVarCount == 0) {
        Scr_Error(SCRIPT_SPAWNDUPLICATE_NO_DETAILS);
    }

    textLength = ent->savedSpawnTextLength;
    savedText = ent->savedSpawnText;
    level.spawnTextLength = textLength;
    memcpy(level.spawnText, savedText, textLength);
    level.spawnVarCount = ent->savedSpawnVarCount;
    {
        int pairIndex = 0;
        for (; pairIndex < level.spawnVarCount; pairIndex++) {
            level.spawnVarPairs[pairIndex][0] = level.spawnText + (ent->savedSpawnVarPairs[pairIndex][0] - savedText);
            level.spawnVarPairs[pairIndex][1] = level.spawnText + (ent->savedSpawnVarPairs[pairIndex][1] - savedText);
        }
    }
    spawned = G_CallSpawn();
    if (spawned != 0) {
        spawned->savedSpawnTextLength = ent->savedSpawnTextLength;
        spawned->savedSpawnText = ent->savedSpawnText;
        spawned->savedSpawnVarCount = ent->savedSpawnVarCount;
        spawned->savedSpawnVarPairs = ent->savedSpawnVarPairs;
        Scr_AddEntity(spawned);
    } else {
        /* The original failure path reads the classname from the failed spawn result. */
        Scr_Error(va(SCRIPT_SPAWN_ERROR_FORMAT,
                     SL_ConvertToString(spawned->scriptClassname)));
    }
}

/* The function table directly precedes the method table, after the bodies:
 * its names follow GScr_RespawnDuplicate's literals' run in retail .rdata
 * (0x2007842c..), as the method table's precede them. */
script_function_t functions[SCRIPT_FUNCTION_COUNT] = {
    {"print", script_func_print, 1},
    {"println", script_func_println, 1},
    {"iprintln", script_func_iprintln, 0},
    {"iprintlnbold", script_func_iprintlnbold, 0},
    {"print3d", script_func_print3d, 0},
    {"line", script_func_line, 0},
    {"getent", Scr_GetEnt, 0},
    {"getentarray", Scr_GetEntArray, 0},
    {"spawn", script_func_spawn, 0},
    {"spawntriggermount", script_func_spawntriggermount, 0},
    {"spawnturret", script_func_spawnturret, 0},
    {"precacheturret", script_func_precacheturret, 0},
    {"spawnstruct", Scr_AddStruct, 0},
    {"assert", script_func_assert, 1},
    {"isdefined", script_func_isdefined, 0},
    {"isalive", script_func_isalive, 0},
    {"isvalidplayer", script_func_isvalidplayer, 0},
    {"getcvar", GScr_GetCvar, 0},
    {"getcvarint", GScr_GetCvarInt, 0},
    {"getcvarfloat", GScr_GetCvarFloat, 0},
    {"setcvar", GScr_SetCvar, 0},
    {"gettime", script_func_gettime, 0},
    {"getentbynum", script_func_getentbynum, 0},
    {"getweaponmodel", script_func_getweaponmodel, 0},
    {"getweaponclassname", script_func_getweaponclassname, 0},
    {"getanimlength", script_func_getanimlength, 0},
    {"animhasnotetrack", script_func_animhasnotetrack, 0},
    {"getbrushmodelcenter", script_func_getbrushmodelcenter, 0},
    {"getfullclipammo", script_func_getfullclipammo, 0},
    {"objective_add", Scr_Objective_Add, 0},
    {"objective_delete", Scr_Objective_Delete, 0},
    {"objective_state", Scr_Objective_State, 0},
    {"objective_icon", Scr_Objective_Icon, 0},
    {"objective_position", Scr_Objective_Position, 0},
    {"objective_onentity", Scr_Objective_OnEntity, 0},
    {"objective_current", Scr_Objective_Current, 0},
    {"bullettrace", script_func_bullettrace, 0},
    {"getmovedelta", script_func_getmovedelta, 0},
    {"getangledelta", script_func_getangledelta, 0},
    {"randomint", script_func_randomint, 0},
    {"randomfloat", script_func_randomfloat, 0},
    {"randomintrange", script_func_randomintrange, 0},
    {"randomfloatrange", script_func_randomfloatrange, 0},
    {"sin", script_func_sin, 0},
    {"cos", script_func_cos, 0},
    {"tan", script_func_tan, 0},
    {"asin", script_func_asin, 0},
    {"acos", script_func_acos, 0},
    {"atan", script_func_atan, 0},
    {"distance", script_func_distance, 0},
    {"distancesquared", script_func_distancesquared, 0},
    {"length", script_func_length, 0},
    {"lengthsquared", script_func_lengthsquared, 0},
    {"closer", script_func_closer, 0},
    {"vectordot", script_func_vectordot, 0},
    {"vectornormalize", script_func_vectornormalize, 0},
    {"vectortoangles", script_func_vectortoangles, 0},
    {"anglestoup", script_func_anglestoup, 0},
    {"anglestoright", script_func_anglestoright, 0},
    {"anglestoforward", script_func_anglestoforward, 0},
    {"musicplay", script_func_musicplay, 0},
    {"musicstop", script_func_musicstop, 0},
    {"soundfade", script_func_soundfade, 0},
    {"ambientplay", script_func_ambientplay, 0},
    {"ambientstop", script_func_ambientstop, 0},
    {"precachemodel", script_func_precachemodel, 0},
    {"precacheshellshock", script_func_precacheshellshock, 0},
    {"precacheitem", script_func_precacheitem, 0},
    {"precacheshader", script_func_precacheshader, 0},
    {"precachestring", script_func_precachestring, 0},
    {"precachevehicle", GScr_PrecacheVehicle, 0},
    {"precacheturret", script_func_precacheturret, 0},
    {"getnumvehicles", GScr_GetNumVehicles, 0},
    {"loadfx", script_func_loadfx, 0},
    {"rewindfx", script_func_rewindfx, 0},
    {"playfx", script_func_playfx, 0},
    {"playfxontag", script_func_playfxontag, 0},
    {"playloopedfx", script_func_playloopedfx, 0},
    {"playfxonplayer", script_func_playfxonplayer, 0},
    {"setwind", script_func_setwind, 0},
    {"setcullfog", Scr_SetLinearFog, 0},
    {"setexpfog", Scr_SetExponentialFog, 0},
    {"grenadeexplosioneffect", script_func_grenadeexplosioneffect, 0},
    {"radiusdamage", script_func_radiusdamage, 0},
    {"setplayerignoreradiusdamage", script_func_setplayerignoreradiusdamage, 0},
    {"getnumparts", GScr_GetNumParts, 0},
    {"getpartname", GScr_GetPartName, 0},
    {"earthquake", script_func_earthquake, 0},
    {"newhudelem", GScr_NewHudElem, 0},
    {"newclienthudelem", GScr_NewClientHudElem, 0},
    {"newteamhudelem", GScr_NewTeamHudElem, 0},
    {"resettimeout", Scr_ResetTimeout, 0},
    {"isplayer", script_func_isplayer, 0},
    {"isplayernumber", script_func_isplayernumber, 0},
    {"setwinningplayer", script_func_setwinningplayer, 0},
    {"setwinningteam", script_func_setwinningteam, 0},
    {"announcement", script_func_announcement, 0},
    {"clientannouncement", script_func_clientannouncement, 0},
    {"getteamscore", script_func_getteamscore, 0},
    {"setteamscore", script_func_setteamscore, 0},
    {"setclientnamemode", script_func_setclientnamemode, 0},
    {"updateclientnames", script_func_updateclientnames, 0},
    {"getteamplayersalive", script_func_getteamplayersalive, 0},
    {"objective_team", GScr_Objective_Team, 0},
    {"logprint", script_func_logprint, 0},
    {"worldentnumber", script_func_worldentnumber, 0},
    {"obituary", script_func_obituary, 0},
    {"positionwouldtelefrag", script_func_positionwouldtelefrag, 0},
    {"getstarttime", script_func_getstarttime, 0},
    {"precachemenu", script_func_precachemenu, 0},
    {"precachestatusicon", script_func_precachestatusicon, 0},
    {"precacheheadicon", script_func_precacheheadicon, 0},
    {"exec", script_func_exec, 0},
    {"map_restart", script_func_map_restart, 0},
    {"exitlevel", script_func_exitlevel, 0},
    {"addtestclient", script_func_addtestclient, 0},
    {"makecvarserverinfo", GScr_MakeCvarServerInfo, 0},
    {"setarchive", script_func_setarchive, 0},
    {"prof_begin", Scr_Prof_Begin, 0},
    {"prof_end", Scr_Prof_End, 0},
};

typedef char script_functions_count_check[
    (sizeof(functions) / sizeof(functions[0]) == SCRIPT_FUNCTION_COUNT) ? 1 : -1];

script_method_t scriptbuiltin_methods[SCRIPTBUILTIN_METHOD_COUNT] = {
    {"getstance", ScrCmd_GetStance},
    {"attach", ScrCmd_attach},
    {"detach", ScrCmd_detach},
    {"detachall", ScrCmd_detachAll},
    {"getattachsize", ScrCmd_GetAttachSize},
    {"getattachmodelname", ScrCmd_GetAttachModelName},
    {"getattachtagname", ScrCmd_GetAttachTagName},
    {"getattachignorecollision",
     ScrCmd_GetAttachIgnoreCollision},
    {"linkto", ScrCmd_LinkTo},
    {"unlink", ScrCmd_Unlink},
    {"enablelinkto", ScrCmd_EnableLinkTo},
    {"getorigin", ScrCmd_GetOrigin},
    {"geteye", ScrCmd_GetEye},
    {"useby", ScrCmd_UseBy},
    {"istouching", ScrCmd_IsTouching},
    {"lockdoor", ScrCmd_LockDoor},
    {"unlockdoor", ScrCmd_UnlockDoor},
    {"isdoorlocked", ScrCmd_IsDoorLocked},
    {"playsound", ScrCmd_PlaySound},
    {"playloopsound", ScrCmd_PlayLoopSound},
    {"stoploopsound", ScrCmd_StopLoopSound},
    {"delete", ScrCmd_Delete},
    {"setmodel", ScrCmd_SetModel},
    {"getnormalhealth", ScrCmd_GetNormalHealth},
    {"setnormalhealth", ScrCmd_SetNormalHealth},
    {"dodamage", ScrCmd_DoDamage},
    {"dodamagemod", ScrCmd_DoDamageMod},
    {"settakedamage", ScrCmd_SetTakeDamage},
    {"show", ScrCmd_Show},
    {"hide", ScrCmd_Hide},
    {"unlinkfromworld", ScrCmd_UnlinkFromWorld},
    {"linkintoworld", ScrCmd_LinkIntoWorld},
    {"verifyposition", ScrCmd_VerifyPosition},
    {"clearvehicleposition", ScrCmd_ClearVehiclePosition},
    {"setcontents", ScrCmd_SetContents},
    {"setbounds", ScrCmd_SetBounds},
    {"setcursorhint", GScr_SetCursorHint},
    {"sethintstring", GScr_SetHintString},
    {"shellshock", GScr_ShellShock},
    {"stopshellshock", GScr_StopShellShock},
    {"viewkick", GScr_ViewKick},
    {"localtoworldcoords", GScr_LocalToWorldCoords},
    {"setrightarc", GScr_SetRightArc},
    {"setleftarc", GScr_SetLeftArc},
    {"settoparc", GScr_SetTopArc},
    {"setbottomarc", GScr_SetBottomArc},
    {"getentitynumber", GScr_GetEntityNumber},
    {"enablegrenadetouchdamage",
     GScr_EnableGrenadeTouchDamage},
    {"disablegrenadetouchdamage",
     GScr_DisableGrenadeTouchDamage},
    {"enablegrenadebounce", GScr_EnableGrenadeBounce},
    {"disablegrenadebounce", GScr_DisableGrenadeBounce},
    {"placespawnpoint", GScr_PlaceSpawnPoint},
    {"spawnduplicate", GScr_RespawnDuplicate},
    {"getentitynumber", GScr_GetEntityNumber},
    {"getturretheat", GScr_GetTurretHeat},
    {"getturretoverheating", GScr_GetTurretOverheating},
};

typedef char scriptbuiltin_methods_count_check[
    (sizeof(scriptbuiltin_methods) / sizeof(scriptbuiltin_methods[0]) ==
     SCRIPTBUILTIN_METHOD_COUNT) ? 1 : -1];

void script_func_addtestclient(void)
{
    gentity_t *ent = trap_AddTestClient();

    if (ent != 0) {
        Scr_AddEntity(ent);
    }
}

void GScr_MakeCvarServerInfo(void)
{
    const char *name = Scr_GetString(0);
    char messageValue[MAX_STRING_CHARS];
    char observedCleaned[MAX_STRING_CHARS];
    const char *value;
    int index;

    if (Scr_GetType(1) == SCRIPT_VAR_LOCALIZED_STRING) {
        Scr_ConstructMessageString(1, messageValue, MAX_STRING_CHARS, SCRIPT_MESSAGE_MODE_CVAR_VALUE);
        value = messageValue;
    } else {
        value = Scr_GetString(1);
    }

    (void)strlen(value);
    /* As in GScr_SetCvar, this result is unobserved; the original value remains
     * the registration value. */
    for (index = 0; index < SCRIPT_CVAR_CLEAN_LIMIT && value[index] != '\0'; index++) {
        observedCleaned[index] = Q_CleanCharacter(value[index]);
        if (observedCleaned[index] == '"') {
            observedCleaned[index] = '\'';
        }
    }

    trap_Cvar_Register(0, name, value,
                       CVAR_SCRIPT_MAKE_SERVERINFO);
}

void script_func_setarchive(void)
{
    trap_SetArchive(Scr_GetBool(0));
}

void Scr_Prof_Begin(void)
{
}

void Scr_Prof_End(void)
{
}

script_function_callback_t Scr_GetFunction(const char **name, int *developerOnly)
{
    {
        uint32_t index = 0;
        for (; index < SCRIPT_FUNCTION_COUNT; index++) {
            if (strcmp(*name, functions[index].name) == 0) {
                *name = functions[index].name;
                *developerOnly = functions[index].developerOnly;
                return functions[index].callback;
            }
        }
    }

    return 0;
}

script_method_callback_t BuiltIn_GetMethod(const char **name)
{
    {
        uint32_t index = 0;
        for (; index < SCRIPTBUILTIN_METHOD_COUNT; index++) {
            if (strcmp(*name, scriptbuiltin_methods[index].name) == 0) {
                *name = scriptbuiltin_methods[index].name;
                return scriptbuiltin_methods[index].callback;
            }
        }
    }

    return 0;
}

script_method_callback_t Scr_GetMethod(const char **name, int *developerOnly)
{
    script_method_callback_t callback;

    *developerOnly = 0;

    callback = Player_GetMethod(name);
    if (callback != 0) {
        return callback;
    }

    callback = ScriptEnt_GetMethod(name);
    if (callback != 0) {
        return callback;
    }

    callback = ScriptVehicle_GetMethod(name);
    if (callback != 0) {
        return callback;
    }

    callback = (script_method_callback_t)HudElem_GetMethod(name);
    if (callback != 0) {
        return callback;
    }

    return BuiltIn_GetMethod(name);
}

void Scr_SetOrigin(gentity_t *ent, uint32_t fieldIndex)
{
    vec3_t origin;

    (void)fieldIndex;
    Scr_GetVector(0, origin);
    G_SetOrigin(ent, origin);
    if (ent->linkedState != 0) {
        trap_LinkEntity(ent);
    }
}

void Scr_SetAngles(gentity_t *ent, uint32_t fieldIndex)
{
    vec3_t angles;

    (void)fieldIndex;
    Scr_GetVector(0, angles);
    G_SetAngle(ent, angles);
}

void Scr_SetHealth(gentity_t *ent, uint32_t fieldIndex)
{
    int health = Scr_GetInt(0);

    (void)fieldIndex;
    ent->health = health;
    if (ent->client != 0) {
        ent->client->ps.stats[STAT_HEALTH] = health;
    } else {
        ent->maxHealth = health;
    }
}

void GScr_AddVector(const float *value)
{
    if (value != 0) {
        Scr_AddVector(value);
    } else {
        Scr_AddUndefined();
    }
}

void GScr_AddEntity(gentity_t *ent)
{
    if (ent != 0) {
        Scr_AddEntity(ent);
    } else {
        Scr_AddUndefined();
    }
}

void Scr_ParseGameTypeList(void)
{
    char fileList[GAMETYPE_FILE_LIST_BUFFER_SIZE];
    char description[MAX_STRING_CHARS];
    char *cursor;
    int gametypeCount;
    int fileCount;
    int fileIndex;
    script_gametype_info_t *entry;
    int entryLength;
    int fileLength;
    int handle;
    char *parse;
    char *token;

    gametypeCount = 0;
    memset(g_scr_data.gametypes, 0, sizeof(g_scr_data.gametypes));

    fileCount = trap_FS_GetFileList(GAMETYPE_LIST_PATH,
                                    GAMETYPE_LIST_EXTENSION, fileList,
                                    sizeof(fileList));
    cursor = fileList;

    for (fileIndex = 0; fileIndex < fileCount; fileIndex++) {
        entry = &g_scr_data.gametypes[gametypeCount];
        entryLength = strlen(cursor);

        if (cursor[0] == '_') {
            cursor = &cursor[entryLength + 1];
            continue;
        }

        if (Q_stricmp(&cursor[entryLength - GAMETYPE_SCRIPT_EXTENSION_LENGTH],
                      GAMETYPE_SCRIPT_EXTENSION) == 0) {
            cursor[entryLength - GAMETYPE_SCRIPT_EXTENSION_LENGTH] = '\0';
        }

        if (gametypeCount == GAMETYPE_MAX_COUNT) {
            /* The original warning prints one less than the table capacity. */
            G_Printf("Too many game type scripts found! Only loading the first %i\n",
                     GAMETYPE_MAX_COUNT - 1);
            break;
        }

        entry->script = (char *)trap_Hunk_AllocLowInternal(strlen(cursor));
        strcpy(entry->script, cursor);
        strlwr(entry->script);

        fileLength = trap_FS_FOpenFile(va(GAMETYPE_DESCRIPTION_PATH, cursor),
                                       &handle, FS_READ);
        if (fileLength <= 0 ||
            fileLength >= MAX_STRING_CHARS) {
            if (fileLength <= 0) {
                Com_Printf("WARNING: Could not load GameType description file %s "
                           "for gametype %s\n",
                           va(GAMETYPE_DESCRIPTION_PATH, cursor), cursor);
            } else {
                Com_Printf("WARNING: GameType description file %s is too big to "
                           "load.\n",
                           va(GAMETYPE_DESCRIPTION_PATH, cursor));
            }

            entry->displayName = entry->script;
            entry->teamBased = qfalse;
        } else {
            memset(description, 0, sizeof(description));
            trap_FS_Read(description, fileLength, handle);
            parse = description;

            token = Com_Parse(&parse);
            entry->displayName = (char *)trap_Hunk_AllocLowInternal(strlen(token));
            strcpy(entry->displayName, token);

            token = Com_Parse(&parse);
            if (token != 0 && Q_stricmp(token, GAMETYPE_TEAM_TOKEN) == 0) {
                entry->teamBased = qtrue;
            } else {
                entry->teamBased = qfalse;
            }
        }

        /* The original close guard tests the file length, including oversized files. */
        if (fileLength > 0) {
            trap_FS_FCloseFile(handle);
        }

        gametypeCount++;
        cursor = &cursor[entryLength + 1];
    }

    g_scr_data.gametypeCount = gametypeCount;
}

const char *Scr_GetGameTypeNameForScript(const char *scriptName)
{
    {
        int index = 0;
        for (; index < g_scr_data.gametypeCount; index++) {
            if (Q_stricmp(g_scr_data.gametypes[index].script, scriptName) == 0) {
                return g_scr_data.gametypes[index].displayName;
            }
        }
    }

    return NULL;
}

qboolean Scr_IsValidGameType(const char *scriptName)
{
    return Scr_GetGameTypeNameForScript(scriptName) != NULL;
}

void Scr_LoadGameType(void)
{
    uint16_t threadId = Scr_ExecThread(g_scr_data.gametypeScriptMain, 0);

    Scr_FreeThread(threadId);
}

void Scr_StartupGameType(void)
{
    uint16_t threadId = Scr_ExecThread(g_scr_data.gametypeStart, 0);

    Scr_FreeThread(threadId);
}

void Scr_PlayerConnect(gentity_t *ent)
{
    uint16_t threadId = Scr_ExecEntThread(ent, g_scr_data.playerConnect, 0);

    Scr_FreeThread(threadId);
}

void Scr_PlayerDisconnect(gentity_t *ent)
{
    uint16_t threadId = Scr_ExecEntThread(ent, g_scr_data.playerDisconnect, 0);

    Scr_FreeThread(threadId);
}

void Scr_PlayerDamage(gentity_t *target, gentity_t *inflictor,
                      gentity_t *attacker, int damage, int flags,
                      int meansOfDeath, int weapon, const float *point,
                      const float *dir, int hitLocation)
{
    uint16_t threadId;

    const weaponInfo_t *weaponInfo;

    Scr_AddConstString(G_GetHitLocationString(hitLocation));
    GScr_AddVector(dir);
    GScr_AddVector(point);
    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(weapon);
    Scr_AddString(weaponInfo->pickupName);
    if (meansOfDeath < 0 || meansOfDeath >= (unsigned)MOD_COUNT) {
        Scr_AddString(SCRIPT_BAD_MEANS_OF_DEATH);
    } else {
        Scr_AddString(modNames[meansOfDeath]);
    }
    Scr_AddInt(flags);
    Scr_AddInt(damage);
    GScr_AddEntity(attacker);
    GScr_AddEntity(inflictor);
    threadId = Scr_ExecEntThread(target, g_scr_data.playerDamage, 9);

    Scr_FreeThread(threadId);
}

void Scr_PlayerKilled(gentity_t *self, gentity_t *inflictor,
                      gentity_t *attacker, int damage, int meansOfDeath,
                      int weapon, const float *dir, int hitLocation)
{
    uint16_t threadId;

    const weaponInfo_t *weaponInfo;

    Scr_AddConstString(G_GetHitLocationString(hitLocation));
    GScr_AddVector(dir);
    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(weapon);
    Scr_AddString(weaponInfo->pickupName);
    if (meansOfDeath < 0 || meansOfDeath >= (unsigned)MOD_COUNT) {
        Scr_AddString(SCRIPT_BAD_MEANS_OF_DEATH);
    } else {
        Scr_AddString(modNames[meansOfDeath]);
    }
    Scr_AddInt(damage);
    GScr_AddEntity(attacker);
    GScr_AddEntity(inflictor);
    threadId = Scr_ExecEntThread(self, g_scr_data.playerKilled, 7);

    Scr_FreeThread(threadId);
}

void *Scr_LoadRead(uint32_t size)
{
    (void)size;
    return NULL;
}
