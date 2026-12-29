/*
 * Game-only part of a retail bg translation unit, included by
 * src/server/game/units/; functions in retail address order.
 */
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "math/vector_macros.h"
#include "recovered_game.h"
#include "bg/bg_pmove.h"
#include "game_globals.h"
#include "level_locals.h"
#include "scr_vm.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "qcommon/info.h"
#include "reference_crt.h"

/* ---- declarations of the former items.c ---- */
#define DROPPED_WEAPON_SLOT_COUNT 32
#define DROPPED_WEAPON_MIN_SLOTS 1
#define ITEM_RESPAWN_PACKED_STATE (0x407c0000u | 0x00000008u)
#define ITEM_SPAWN_PACKED_STATE (0x407c0000u | 0x00000108u)
#define ITEM_SVF_RESPAWNING 0x00000001u
#define ITEM_DELAYED_SPAWN_MS 200
#define ITEM_WEAPON_ANGLE_ADJUST 90.0f
#define ITEM_DROP_TRACE_DISTANCE 4096.0f
#define ITEM_STARTSOLID_RETRY_Z 15.0f
#define ITEM_TRACE_CONTENTS 0x411
#define DROPPED_ITEM_CLIPMASK 0x81
#define DROPPED_ITEM_FLAGS 0x00000010u
#define DROPPED_ITEM_CLEAR_OWNER_MS 1000
#define DROPPED_ITEM_PICKUP_FREE_DELAY_MS 100
#define DROPPED_ITEM_THROW_SPEED 150.0f
#define DROPPED_ITEM_THROW_UP 200.0f
#define DROPPED_ITEM_THROW_UP_RANDOM 50.0f
#define DROPPED_WEAPON_RAND_SCALE (1.0f / (RAND_MAX + 1.0f))
#define DROPPED_WEAPON_SPIN(draw, magnitude) ((((draw) * DROPPED_WEAPON_RAND_SCALE) * 2.0f - 1.0f) * (magnitude))
#define DROPPED_WEAPON_TAG_YAW_RANDOM 50.0f
#define DROPPED_WEAPON_TAG_PITCH_RANDOM 40.0f
#define DROPPED_WEAPON_TAG_ROLL_RANDOM 60.0f
#define WEAPON_REDROP_TRACE_DISTANCE 256.0f
#define ITEM_DEFAULT_CLIPMASK 0x491
#define ITEM_POINT_CONTENTS_MASK 0x80000000u
/* Item spawn flags. Entity/server-state bits use the shared FL_*, EF_*, and
 * SVF_* domains rather than item-specific aliases. */
#define ITEM_SPAWNFLAG_NO_DROP_TO_FLOOR 0x00000001u
#define ITEM_SPAWNFLAG_WEAPON_RESPAWN 0x00000008u
#define ITEM_BOUNCE_RETRACE_Z 128.0f
#define ITEM_BOUNCE_STOP_Z 40.0f
#define ITEM_BOUNCE_SETTLE_MIN_Z 0.5f
#define ITEM_BOUNCE_SETTLE_RANDOM_Z 0.5f
#define PICKUP_AMMO_RESPAWN_TIME 40
#define PICKUP_HEALTH_NO_RESPAWN -1
#define PICKUP_HEALTH_SMALL 5
#define PICKUP_HEALTH_LARGE 100
#define ITEM_REGISTERED_COUNT 256
#define ITEM_CONFIGSTRING_REGISTERED 8
#define ITEM_REGISTERED_NIBBLE_BITS 4
#define ITEM_INDEX_MIN 1
#define ITEM_INDEX_MAX 133
#define ITEM_TOUCH_XY_RANGE 36.0f
#define ITEM_TOUCH_Z_ABOVE 18.0f
#define ITEM_TOUCH_Z_BELOW 88.0f
#define ITEM_TOUCH_MANUAL 0
#define ITEM_TOUCH_AUTOGRAB 2
#define GCLIENT_OFFSET_WEAPON_SLOT_BASE 0x544
#define PICKUP_EVENT_EXISTING_WEAPON_AMMO EV_AMMO_PICKUP
#define CLIENT_CLEAN_NAME_LEN 64
#define WEAPON_FILE_BUFFER_SIZE 8192
#define WEAPON_FILE_LIST_BUFFER_SIZE 4096
#define WEAPON_FILE_MAX_STRING_CHARS 8192
#define WEAPON_CONFIGSTRING_FILES 7
#define HINTSTRING_WEAPON_MAX 32
#define WEAPON_FILE_MAGIC "WEAPONFILE"
#define WEAPON_FILE_LIST_EXTENSION ""
#define WEAPON_AMMO_NONE_NAME "none"


weaponInfo_t *BG_AllocWeaponInfoDefaults(int weapon, const parseField_t *fields, int fieldCount);

#define PM_DEBUG_STATE_UNSET (-1)


int BG_PlayerTouchesItem(gclient_t *client, gentity_t *itemEnt, int time)
{
    vec3_t itemOrigin;

    BG_EvaluateTrajectory(&itemEnt->s.pos, time, itemOrigin);

    if (client->ps.psOrigin[0] - itemOrigin[0] > ITEM_TOUCH_XY_RANGE ||
        client->ps.psOrigin[0] - itemOrigin[0] < -ITEM_TOUCH_XY_RANGE ||
        client->ps.psOrigin[1] - itemOrigin[1] > ITEM_TOUCH_XY_RANGE ||
        client->ps.psOrigin[1] - itemOrigin[1] < -ITEM_TOUCH_XY_RANGE ||
        client->ps.psOrigin[2] - itemOrigin[2] > ITEM_TOUCH_Z_ABOVE ||
        client->ps.psOrigin[2] - itemOrigin[2] < -ITEM_TOUCH_Z_BELOW) {
        return qfalse;
    }

    return qtrue;
}
