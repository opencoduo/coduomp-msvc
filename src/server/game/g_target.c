/*
 * Retail game g_target translation unit (0x20050110..0x20050250): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
#include "recovered_game.h"
#include "g_public.h"
#include "game_globals.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "level_locals.h"
#include "scr_vm.h"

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


/* ------------------------------------------------------------------ */
/*  0x75a34  target_location_linkup                                   */
/* ------------------------------------------------------------------ */

void target_location_linkup(gentity_t *ent)
{
    int targetLocationConfigIndex;
    int entityIndex;

    (void)ent;

    if (level.targetLocationsLinked != 0) {
        return;
    }

    level.targetLocationsLinked = 1;
    level.targetLocationHead = NULL;
    trap_SetConfigstring(TARGET_LOCATION_CONFIGSTRING_BASE, "unknown");

    targetLocationConfigIndex = 1;
    for (entityIndex = 0; entityIndex < level.num_entities; ++entityIndex) {
        gentity_t *candidate =
            &g_entities[entityIndex];

        if (candidate->scriptClassname == scr_const_target_location) {
            /* target_location reuses gentity +0x240, the generic health slot,
             * as its configstring index. */
            candidate->health = targetLocationConfigIndex;
            trap_SetConfigstring(
                TARGET_LOCATION_CONFIGSTRING_BASE +
                    targetLocationConfigIndex,
                SL_ConvertToString(candidate->targetLocationMessage));

            ++targetLocationConfigIndex;
            candidate->targetLocationNext = level.targetLocationHead;
            level.targetLocationHead = candidate;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x75b43  SP_target_location                                       */
/* ------------------------------------------------------------------ */

void SP_target_location(gentity_t *ent)
{
    Scr_SetString(&ent->scriptClassname, scr_const_target_location);
    ent->think = target_location_linkup;
    ent->nextthink = level.time + TARGET_LOCATION_LINK_DELAY;
    G_SetOrigin(ent, ent->currentOrigin);
}
