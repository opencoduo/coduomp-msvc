/*
 * Retail game g_trigger translation unit (0x200506f0..0x200515f0): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "recovered_game.h"
#include "entity_dispatch_private.h"
#include "g_public.h"
#include "game_globals.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "level_locals.h"
#include "scr_vm.h"
#include "reference_crt.h"
#include "math/q_math.h"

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


/* ---- declarations of the former trigger_damage.c ---- */
#define TRIGGER_HURT_DEFAULT_SOUND "world_hurt_me"
#define TRIGGER_HURT_LIFE_KEY "life"
#define TRIGGER_HURT_DEFAULT_DAMAGE 5
#define TRIGGER_HURT_REPEAT_MS 100
#define TRIGGER_HURT_SLOW_REPEAT_MS 1000
#define TRIGGER_HURT_TIMER_THINK_MS 50
#define TRIGGER_HURT_DURATION_SCALE 1000.0f

#define TRIGGER_HURT_SPAWNFLAG_START_OFF 0x01u
#define TRIGGER_HURT_SPAWNFLAG_SILENT 0x04u
#define TRIGGER_HURT_SPAWNFLAG_NO_PROTECTION 0x08
#define TRIGGER_HURT_SPAWNFLAG_SLOW 0x10u
#define TRIGGER_HURT_SPAWNFLAG_ONCE 0x20u

#define TRIGGER_DAMAGE_HEALTH_SENTINEL 32000
#define TRIGGER_DAMAGE_FREE_DELAY_MS 100
#define TRIGGER_DAMAGE_DURATION_SCALE 1000.0f
#define TRIGGER_DAMAGE_RANDOM_RANGE 32768.0f
#define TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_PISTOL 0x01u
#define TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_RIFLE 0x02u
#define TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_GRENADE_PROJECTILE_ARTILLERY 0x04u
#define TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_EXPLOSIVE 0x08u
#define TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_SPLASH 0x10u
#define TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_MELEE 0x20u
#define TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_WORLD 0x100u
#define TRIGGER_DAMAGE_DEFAULT_WAIT "0.5"
#define TRIGGER_DAMAGE_DEFAULT_RANDOM "0"
#define TRIGGER_DAMAGE_GRENADE_TOUCH_FLAG 0x8000u
#define TRIGGER_DAMAGE_SCAN_MAX_ENTITIES 1024

#define TRIGGER_LOOKAT_CONTENTS 0x20000000u
#define TRIGGER_ENTITY_STATE_FLAG 0x00000002u
#define TRIGGER_MOUNT_SPAWNFLAG_LARGE 0x01
#define TRIGGER_MOUNT_NO_BRUSH_BASE_CONTENTS 0x401c0008u
#define TRIGGER_MOUNT_POINT_EPSILON 0.1f
#define TRIGGER_MOUNT_CONTENTS 0x00004000u
#define TRIGGER_MOUNT_CONTENTS_LARGE 0x00400000u
#define EXPLOSIVE_INDICATOR_THINK_MS 100



/* ------------------------------------------------------------------ */
/*  0x76218  G_Trigger                                                */
/* ------------------------------------------------------------------ */

void G_Trigger(gentity_t *ent, gentity_t *activator)
{
    level_trigger_notify_watch_entry_t *watchBase;
    level_trigger_notify_watch_entry_t *watch;
    int watchCount;

    if (Scr_IsSystemActive(1) == 0) {
        return;
    }

    watchCount = level.notifyWatchCount;
    if (watchCount == LEVEL_TRIGGER_NOTIFY_WATCH_LIMIT) {
        Scr_AddEntity(activator);
        Scr_Notify(ent, scr_const_trigger, 1);
        return;
    }

    watchBase = level.triggerNotifyWatch;
    watch = &watchBase[watchCount];
    level.notifyWatchCount = watchCount + 1;

    watch->entNum1 = (uint16_t)ent->s.number;
    watch->entNum2 = (uint16_t)activator->s.number;
    watch->token1 = ent->validationToken;
    watch->token2 = activator->validationToken;
}

/* ------------------------------------------------------------------ */
/*  0x762f6  InitTrigger                                              */
/* ------------------------------------------------------------------ */

void InitTrigger(gentity_t *ent)
{
    if (ent->currentAngles[0] != 0.0f ||
        ent->currentAngles[1] != 0.0f ||
        ent->currentAngles[2] != 0.0f) {
        G_SetMovedir(ent->currentAngles,
                     ent->moverDir);
    }

    trap_SetBrushModel(ent);
    ent->scriptContents = MASK_TRIGGER;
    ent->svFlags = TRIGGER_SVFLAGS;
    ent->s.eFlags |= TRIGGER_ENTITY_STATE_FLAG;
}

/* ------------------------------------------------------------------ */
/*  0x763b6  InitSentientTrigger                                      */
/* ------------------------------------------------------------------ */

void InitSentientTrigger(gentity_t *ent)
{
    ent->scriptContents = 0;

    if ((ent->spawnflags & TRIGGER_SPAWNFLAG_NO_PLAYER) == 0) {
        ent->scriptContents |= CONTENTS_TRIGGER_TOUCH_CLIENT;
    }
    if ((ent->spawnflags & TRIGGER_SPAWNFLAG_SENTIENT_1) != 0) {
        ent->scriptContents |= CONTENTS_TRIGGER_SENTIENT_1;
    }
    if ((ent->spawnflags & TRIGGER_SPAWNFLAG_SENTIENT_2) != 0) {
        ent->scriptContents |= CONTENTS_TRIGGER_SENTIENT_2;
    }
    if ((ent->spawnflags & TRIGGER_SPAWNFLAG_SENTIENT_3) != 0) {
        ent->scriptContents |= CONTENTS_TRIGGER_SENTIENT_3;
    }
    if ((ent->spawnflags & TRIGGER_SPAWNFLAG_VEHICLE) != 0) {
        ent->scriptContents |= CONTENTS_TRIGGER_TOUCH_VEHICLE;
    }
}

/* ------------------------------------------------------------------ */
/*  0x7648d  multi_wait                                               */
/* ------------------------------------------------------------------ */

void multi_wait(gentity_t *ent)
{
    ent->nextthink = 0;
}

/* ------------------------------------------------------------------ */
/*  0x7649f  multi_trigger                                            */
/* ------------------------------------------------------------------ */

void multi_trigger(gentity_t *ent, gentity_t *activator)
{
    ent->triggerActivator = activator;

    if (ent->think == Think_GeneralLink || ent->nextthink != 0) {
        return;
    }

    if (ent->itemWait > 0.0f) {
        float randomValue;
        ent->think = multi_wait;
        randomValue = (float)rand() / TRIGGER_RANDOM_RANGE;
        /* Apply the signed normalized sample before the wait and millisecond
         * conversion; MSVC retains the live x87 value through the integer cast. */
        ent->nextthink = level.time +
            (int32_t)((ent->itemWait + (randomValue * 2.0f - 1.0f) *
                       ent->itemRandom) * TRIGGER_DURATION_SCALE);
    } else {
        ent->touch = NULL;
        ent->nextthink = level.time + TRIGGER_FREE_DELAY_MS;
        ent->think = G_FreeEntity;
    }
}

/* ------------------------------------------------------------------ */
/*  0x765c7  Use_Multi                                                */
/* ------------------------------------------------------------------ */

void Use_Multi(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)other;

    multi_trigger(ent, activator);
}

/* ------------------------------------------------------------------ */
/*  0x765f1  Touch_Multi                                              */
/* ------------------------------------------------------------------ */

void Touch_Multi(gentity_t *ent, gentity_t *other, int traceMode)
{
    (void)traceMode;

    G_Trigger(ent, other);
    multi_trigger(ent, other);
}

/* ------------------------------------------------------------------ */
/*  0x7662d  SP_trigger_multiple                                      */
/* ------------------------------------------------------------------ */

void SP_trigger_multiple(gentity_t *ent)
{
    G_SpawnFloat("wait", TRIGGER_DEFAULT_WAIT, &ent->itemWait);
    G_SpawnFloat("random", TRIGGER_DEFAULT_RANDOM, &ent->itemRandom);
    /* The Windows clamp compares the parsed value before float rounding. */

    if (ent->itemRandom >= ent->itemWait && ent->itemWait >= 0.0f) {
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        ent->itemRandom = ent->itemWait - 100.0f;
        G_Printf("trigger_multiple has random >= wait\n");
    }

    ent->touch = Touch_Multi;
    ent->use = Use_Multi;

    InitTrigger(ent);
    InitSentientTrigger(ent);
    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x7672b  hurt_touch                                               */
/* ------------------------------------------------------------------ */

void hurt_touch(gentity_t *ent, gentity_t *other, int traceMode)
{
    int damageFlags;

    (void)traceMode;

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (other->takeDamage == 0 ||
        ent->dynaSinkEndTime > level.time) {
        return;
    }

    G_Trigger(ent, other);

    if ((ent->spawnflags & TRIGGER_HURT_SPAWNFLAG_SLOW) != 0) {
        ent->dynaSinkEndTime = level.time + TRIGGER_HURT_SLOW_REPEAT_MS;
    } else {
        ent->dynaSinkEndTime = level.time + TRIGGER_HURT_REPEAT_MS;
    }

    if ((ent->spawnflags & TRIGGER_HURT_SPAWNFLAG_SILENT) == 0) {
        G_PlaySoundAliasAtPoint(other->currentOrigin, ent->itemSoundAlias);
    }

    if ((ent->spawnflags & TRIGGER_HURT_SPAWNFLAG_NO_PROTECTION) != 0) {
        damageFlags = DAMAGE_NO_PROTECTION;
    } else {
        damageFlags = 0;
    }

    G_Damage(other, ent, ent, NULL, NULL, ent->damage, damageFlags,
             MOD_TRIGGER_HURT, 0);

    if ((ent->spawnflags & TRIGGER_HURT_SPAWNFLAG_ONCE) != 0) {
        ent->touch = NULL;
    }
}

/* ------------------------------------------------------------------ */
/*  0x7687f  hurt_think                                               */
/* ------------------------------------------------------------------ */

void hurt_think(gentity_t *ent)
{
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    ent->nextthink = level.time + TRIGGER_HURT_REPEAT_MS;

    /* 0x768b2: fild level.time — the integer time is compared in extended
     * precision, never rounded to float. */
    if (ent->itemWait < level.time) {
        G_FreeEntity(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x768da  hurt_use                                                 */
/* ------------------------------------------------------------------ */

void hurt_use(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)other;
    (void)activator;

    if (ent->touch == NULL) {
        ent->touch = hurt_touch;
    } else {
        ent->touch = NULL;
    }

    if (ent->concussiveFxEndTime != 0.0f) {
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        ent->nextthink = level.time + TRIGGER_HURT_TIMER_THINK_MS;
        ent->think = hurt_think;
        /* 0x7695f..0x76978: fild level.time joins the 80-bit chain directly;
         * the only rounding is the final store to the end-time slot. */
        ent->itemWait =
            ent->concussiveFxEndTime * TRIGGER_HURT_DURATION_SCALE +
            level.time;
    }
}

/* ------------------------------------------------------------------ */
/*  0x76981  SP_trigger_hurt                                          */
/* ------------------------------------------------------------------ */

void SP_trigger_hurt(gentity_t *ent)
{
    const char *soundName;
    const char *duration;

    InitTrigger(ent);

    G_SpawnString("sound", TRIGGER_HURT_DEFAULT_SOUND, &soundName);
    ent->itemSoundAlias = G_SoundAliasIndex(soundName);

    if (ent->damage == 0) {
        ent->damage = TRIGGER_HURT_DEFAULT_DAMAGE;
    }

    ent->scriptContents = MASK_TRIGGER;
    ent->use = hurt_use;

    if ((ent->spawnflags & TRIGGER_HURT_SPAWNFLAG_START_OFF) == 0) {
        ent->touch = hurt_touch;
    }

    G_SpawnString(TRIGGER_HURT_LIFE_KEY, "0", &duration);
    ent->concussiveFxEndTime = (float)atof(duration);
}

/* ------------------------------------------------------------------ */
/*  0x76a66  SP_trigger_once                                          */
/* ------------------------------------------------------------------ */

void SP_trigger_once(gentity_t *ent)
{
    ent->itemWait = -1.0f;
    ent->touch = Touch_Multi;
    ent->use = Use_Multi;

    InitTrigger(ent);
    InitSentientTrigger(ent);
    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x76aca  Respond_trigger_damage                                   */
/* ------------------------------------------------------------------ */

int Respond_trigger_damage(gentity_t *trigger, int mod)
{
    if ((trigger->spawnflags & TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_PISTOL) != 0 &&
        mod == MOD_PISTOL_BULLET) {
        return 0;
    }

    if ((trigger->spawnflags & TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_RIFLE) != 0 &&
        mod == MOD_RIFLE_BULLET) {
        return 0;
    }

    if ((trigger->spawnflags &
         TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_GRENADE_PROJECTILE_ARTILLERY) != 0) {
        switch (mod) {
        case MOD_GRENADE:
        case MOD_GRENADE_SPLASH:
        case MOD_PROJECTILE:
        case MOD_PROJECTILE_SPLASH:
        case MOD_ARTILLERY:
        case MOD_ARTILLERY_SPLASH:
            return 0;
        default:
            break;
        }
    }

    if ((trigger->spawnflags & TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_EXPLOSIVE) != 0) {
        switch (mod) {
        case MOD_GRENADE:
        case MOD_GRENADE_SPLASH:
        case MOD_PROJECTILE:
        case MOD_PROJECTILE_SPLASH:
        case MOD_MORTAR:
        case MOD_MORTAR_SPLASH:
        case MOD_DYNAMITE:
        case MOD_DYNAMITE_SPLASH:
        case MOD_ARTILLERY:
        case MOD_ARTILLERY_SPLASH:
        case MOD_EXPLOSIVE:
            return 0;
        default:
            break;
        }
    }

    if ((trigger->spawnflags & TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_SPLASH) != 0) {
        switch (mod) {
        case MOD_GRENADE_SPLASH:
        case MOD_PROJECTILE_SPLASH:
        case MOD_MORTAR_SPLASH:
        case MOD_DYNAMITE_SPLASH:
        case MOD_ARTILLERY_SPLASH:
            return 0;
        default:
            break;
        }
    }

    if ((trigger->spawnflags & TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_MELEE) != 0 &&
        mod == MOD_MELEE) {
        return 0;
    }

    if ((trigger->spawnflags & TRIGGER_DAMAGE_SPAWNFLAG_IGNORE_WORLD) != 0) {
        switch (mod) {
        case MOD_UNKNOWN:
        case MOD_WATER:
        case MOD_CRUSH:
        case MOD_TELEFRAG:
        case MOD_FALLING:
        case MOD_SUICIDE:
        case MOD_TRIGGER_HURT:
            return 0;
        default:
            break;
        }
    }

    return 1;
}

/* ------------------------------------------------------------------ */
/*  0x76c2f  Activate_trigger_damage                                  */
/* ------------------------------------------------------------------ */

void Activate_trigger_damage(gentity_t *trigger, gentity_t *activator,
                             int damage, int mod)
{
    int triggerTeam;
    int activatorTeam;

    if (trigger->client != NULL) {
        triggerTeam = trigger->client->sessionTeam;
    } else {
        triggerTeam = trigger->droppedClipCount;
    }
    /* A non-client activator falls back to the trigger's stored team field. */
    if (activator->client != NULL) {
        activatorTeam = activator->client->sessionTeam;
    } else {
        activatorTeam = trigger->droppedClipCount;
    }

    if (((triggerTeam == activatorTeam || triggerTeam == 0 || activatorTeam == 0) &&
         (trigger->nextthink == 0 || trigger->think == Think_GeneralLink) &&
         (trigger->doorLocked <= 0 || damage >= trigger->doorLocked) &&
         Respond_trigger_damage(trigger, mod) != 0 &&
         (trigger->itemCount == 0 ||
          TRIGGER_DAMAGE_HEALTH_SENTINEL - trigger->health >=
              trigger->itemCount))) {
        trigger->triggerActivator = activator;

        if (mod != -1) {
            G_Trigger(trigger, trigger->triggerActivator);
        }

        if (trigger->think != Think_GeneralLink) {
            /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
            if (trigger->itemWait > 0.0f) {
                float randomValue;
                trigger->think = multi_wait;
                randomValue = (float)rand() / TRIGGER_DAMAGE_RANDOM_RANGE;
                /* Win32 RVA 0x50e40..0x50e71 retains the live x87 expression;
                 * MSVC lowers this cast through _ftol2 and uses its low dword. */
                trigger->nextthink =
                    level.time +
                    (int32_t)((trigger->itemWait +
                               (randomValue * 2.0f - 1.0f) *
                                   trigger->itemRandom) * TRIGGER_DAMAGE_DURATION_SCALE);
            } else {
                trigger->touch = NULL;
                trigger->nextthink = level.time + TRIGGER_DAMAGE_FREE_DELAY_MS;
                trigger->think = G_FreeEntity;
            }
        }

        trigger->health = TRIGGER_DAMAGE_HEALTH_SENTINEL;
    }
}

/* ------------------------------------------------------------------ */
/*  0x76e77  Use_trigger_damage                                       */
/* ------------------------------------------------------------------ */

void Use_trigger_damage(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)activator;

    Activate_trigger_damage(ent, other, ent->itemCount + 1,
                            -1);
}

/* ------------------------------------------------------------------ */
/*  0x76eb7  Pain_trigger_damage                                      */
/* ------------------------------------------------------------------ */

void Pain_trigger_damage(gentity_t *ent, gentity_t *attacker, int damage,
                         const float *point, int mod, const float *dir,
                         int hitLocation)
{
    (void)point;
    (void)dir;
    (void)hitLocation;

    Activate_trigger_damage(ent, attacker, damage, mod);

    if (ent->itemCount == 0) {
        ent->health = TRIGGER_DAMAGE_HEALTH_SENTINEL;
    }
}

/* ------------------------------------------------------------------ */
/*  0x76f08  Die_trigger_damage                                       */
/* ------------------------------------------------------------------ */

void Die_trigger_damage(gentity_t *ent, gentity_t *inflictor,
                        gentity_t *attacker, int damage, int mod, int weapon,
                        const float *dir, int hitLocation)
{
    (void)inflictor;
    (void)weapon;
    (void)dir;
    (void)hitLocation;

    Activate_trigger_damage(ent, attacker, damage, mod);

    if (ent->itemCount == 0) {
        ent->health = TRIGGER_DAMAGE_HEALTH_SENTINEL;
    }
}

/* ------------------------------------------------------------------ */
/*  0x76f59  SP_trigger_damage                                        */
/* ------------------------------------------------------------------ */

void SP_trigger_damage(gentity_t *ent)
{
    const char *teamString;

    teamString = SL_ConvertToString((uint16_t)ent->teamName);

    G_SpawnFloat("wait", TRIGGER_DAMAGE_DEFAULT_WAIT, &ent->itemWait);
    G_SpawnFloat("random", TRIGGER_DAMAGE_DEFAULT_RANDOM, &ent->itemRandom);
    /* The Windows clamp compares the parsed value before float rounding. */

    if (ent->itemRandom >= ent->itemWait && ent->itemWait >= 0.0f) {
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        ent->itemRandom = ent->itemWait - 100.0f;
        G_Printf("trigger_damage has random >= wait\n");
    }

    G_SpawnInt("accumulate", TRIGGER_DAMAGE_DEFAULT_RANDOM, &ent->itemCount);
    G_SpawnInt("threshold", TRIGGER_DAMAGE_DEFAULT_RANDOM, &ent->doorLocked);

    ent->droppedClipCount = TEAM_FREE;
    if (teamString != NULL) {
        if (stricmp(teamString, "axis") == 0) {
            ent->droppedClipCount = TEAM_AXIS;
        } else if (stricmp(teamString, "allies") == 0) {
            ent->droppedClipCount = TEAM_ALLIES;
        }
    }

    ent->health = TRIGGER_DAMAGE_HEALTH_SENTINEL;
    ent->takeDamage = 1;
    ent->use = Use_trigger_damage;
    ent->pain = Pain_trigger_damage;
    ent->die = Die_trigger_damage;

    InitTrigger(ent);
    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x77130  G_CheckHitTriggerDamage                                  */
/* ------------------------------------------------------------------ */

void G_CheckHitTriggerDamage(gentity_t *activator, const float *start,
                             const float *end, int damage, int mod)
{
    vec3_t mins;
    vec3_t maxs;
    int entityList[TRIGGER_DAMAGE_SCAN_MAX_ENTITIES];
    int entityCount;
    int i;

    /* Initialize each bound from the start point before extending it to the endpoint. */
    mins[0] = start[0];
    mins[1] = start[1];
    mins[2] = start[2];
    maxs[0] = start[0];
    maxs[1] = start[1];
    maxs[2] = start[2];

    AddPointToBounds(end, mins, maxs);

    entityCount = trap_EntitiesInBox(mins, maxs, entityList,
                                     TRIGGER_DAMAGE_SCAN_MAX_ENTITIES,
                                     CONTENTS_TRIGGER_DAMAGE);

    for (i = 0; i < entityCount; i++) {
        gentity_t *trigger = &g_entities[entityList[i]];

        if (trigger->scriptClassname != scr_const_trigger_damage) {
            continue;
        }

        if (trap_SightTraceToEntity(start, vec3_origin, vec3_origin, end,
                                    trigger->s.number, (int32_t)MASK_ALL) == 0) {
            continue;
        }

        Scr_AddEntity(activator);
        Scr_AddInt(damage);
        Scr_Notify(trigger, scr_const_damage, 2);
        Activate_trigger_damage(trigger, activator, damage, mod);

        if (trigger->itemCount == 0) {
            trigger->health = TRIGGER_DAMAGE_HEALTH_SENTINEL;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x773bf  G_GrenadeTouchTriggerDamage                              */
/* ------------------------------------------------------------------ */

void G_GrenadeTouchTriggerDamage(gentity_t *grenade, const float *grenadePos,
                                  const float *explosionPos, int damage, int mod)
{
    vec3_t mins;
    vec3_t maxs;
    int entityList[TRIGGER_DAMAGE_SCAN_MAX_ENTITIES];
    int entityCount;
    int i;

    mins[0] = grenadePos[0];
    mins[1] = grenadePos[1];
    mins[2] = grenadePos[2];
    maxs[0] = grenadePos[0];
    maxs[1] = grenadePos[1];
    maxs[2] = grenadePos[2];
    AddPointToBounds(explosionPos, mins, maxs);
    entityCount = trap_EntitiesInBox(mins, maxs, entityList,
                                    TRIGGER_DAMAGE_SCAN_MAX_ENTITIES,
                                    CONTENTS_TRIGGER_DAMAGE);

    for (i = 0; i < entityCount; i++) {
        gentity_t *trigger = &g_entities[entityList[i]];
        if (trigger->scriptClassname != scr_const_trigger_damage) {
            continue;
        }
        if ((trigger->flags & TRIGGER_DAMAGE_GRENADE_TOUCH_FLAG) == 0) {
            continue;
        }
        if (trap_SightTraceToEntity(grenadePos, vec3_origin, vec3_origin, explosionPos,
                                  trigger->s.number, (int32_t)MASK_ALL) == 0) {
            continue;
        }

        Scr_AddEntity(grenade);
        Scr_AddInt(damage);
        Scr_Notify(trigger, scr_const_damage, 2);
        Activate_trigger_damage(trigger, grenade, damage, mod);
        if (trigger->itemCount == 0) {
            trigger->health = TRIGGER_DAMAGE_HEALTH_SENTINEL;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x775b8  explosive_indicator_think                                */
/* ------------------------------------------------------------------ */

void explosive_indicator_think(gentity_t *ent)
{
    gentity_t *owner = &g_entities[ent->passEntityNum];

    if (owner->linked != 0 &&
        owner->scriptClassname == scr_const_trigger_objective_info) {
        ent->nextthink = level.time + EXPLOSIVE_INDICATOR_THINK_MS;
        return;
    }

    ent->think = G_FreeEntity;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    ent->nextthink = level.time + EXPLOSIVE_INDICATOR_THINK_MS;
}

/* ------------------------------------------------------------------ */
/*  0x77654  SP_trigger_lookat                                        */
/* ------------------------------------------------------------------ */

void SP_trigger_lookat(gentity_t *ent)
{
    trap_SetBrushModel(ent);
    ent->scriptContents = TRIGGER_LOOKAT_CONTENTS;
    ent->svFlags = SVF_NOCLIENT;
    ent->s.eFlags |= TRIGGER_ENTITY_STATE_FLAG;
    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x776ab  Touch_trigger_mount                                      */
/* ------------------------------------------------------------------ */

void Touch_trigger_mount(gentity_t *ent, gentity_t *other, int traceMode)
{
    (void)traceMode;

    G_Trigger(ent, other);
}

/* ------------------------------------------------------------------ */
/*  0x776d5  SP_trigger_mount                                         */
/* ------------------------------------------------------------------ */

void SP_trigger_mount(gentity_t *ent)
{
    ent->touch = Touch_trigger_mount;

    InitTrigger(ent);

    if ((ent->spawnflags & TRIGGER_MOUNT_SPAWNFLAG_LARGE) != 0) {
        ent->scriptContents |= TRIGGER_MOUNT_CONTENTS_LARGE;
    } else {
        ent->scriptContents |= TRIGGER_MOUNT_CONTENTS;
    }

    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x77754  SP_trigger_mount_no_brush                                */
/* ------------------------------------------------------------------ */

void SP_trigger_mount_no_brush(gentity_t *ent, qboolean largeTrigger)
{
    ent->touch = Touch_trigger_mount;
    ent->scriptContents = TRIGGER_MOUNT_NO_BRUSH_BASE_CONTENTS;
    ent->svFlags = SVF_NOCLIENT;
    ent->s.eFlags |= TRIGGER_ENTITY_STATE_FLAG;

    if (largeTrigger) {
        ent->spawnflags |= TRIGGER_MOUNT_SPAWNFLAG_LARGE;
        ent->scriptContents |= TRIGGER_MOUNT_CONTENTS_LARGE;
    } else {
        ent->spawnflags &= ~TRIGGER_MOUNT_SPAWNFLAG_LARGE;
        ent->scriptContents |= TRIGGER_MOUNT_CONTENTS;
    }

    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x7780f  G_CheckPointInsideTriggerMount                           */
/* ------------------------------------------------------------------ */

int G_CheckPointInsideTriggerMount(gentity_t *ent, const float *point,
                                   int *mountHintData)
{
    vec3_t mins;
    vec3_t maxs;
    int entityList[TRIGGER_DAMAGE_SCAN_MAX_ENTITIES];
    int entityCount;

    (void)ent;

    mins[0] = point[0] - TRIGGER_MOUNT_POINT_EPSILON;
    mins[1] = point[1] - TRIGGER_MOUNT_POINT_EPSILON;
    mins[2] = point[2] - TRIGGER_MOUNT_POINT_EPSILON;
    maxs[0] = point[0] + TRIGGER_MOUNT_POINT_EPSILON;
    maxs[1] = point[1] + TRIGGER_MOUNT_POINT_EPSILON;
    maxs[2] = point[2] + TRIGGER_MOUNT_POINT_EPSILON;

    entityCount = trap_EntitiesInBox(mins, maxs, entityList,
                                     TRIGGER_DAMAGE_SCAN_MAX_ENTITIES,
                                     MASK_TRIGGER);

    {
        int i = 0;
        for (; i < entityCount; i++) {
            gentity_t *trigger = &g_entities[entityList[i]];

            if (trigger->scriptClassname != scr_const_trigger_mount) {
                continue;
            }

            if (mountHintData != NULL) {
                if ((trigger->spawnflags & TRIGGER_MOUNT_SPAWNFLAG_LARGE) != 0) {
                    *mountHintData = 1;
                } else {
                    *mountHintData = 0;
                }
            }

            return 1;
        }
    }

    return 0;
}
