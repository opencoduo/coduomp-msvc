/*
 * Retail game g_mover translation unit (0x20031b30..0x20035530): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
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
#include "qcommon/info.h"

/* Defined first in the unit: its strings end g_mover's retail .rdata
 * run (0x20077f5c..0x20077fe7), and g_mover has no other initialized data, so
 * .data keeps 0x200876bc directly after g_main's gameCvarTableCount. */
const char *hintStrings[] = {
    "",
    "HINT_NONE",
    "HINT_ACTIVATE",
    "HINT_NOACTIVATE",
    "HINT_DOOR",
    "HINT_DOOR_LOCKED",
    "HINT_MG42",
    "HINT_LMG",
    "HINT_HEALTH",
    "HINT_LADDER",
    "HINT_FRIENDLY",
    NULL
};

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

/* Functions used before their definition in retail order. */
void Blocked_Door(gentity_t *ent, gentity_t *blocker);
void Blocked_DoorRotate(gentity_t *ent, gentity_t *blocker);
void Use_Func_Rotate(gentity_t *ent, gentity_t *other, gentity_t *activator);


mover_push_record_t pushed[MAX_GENTITIES];

/* ---- data of this retail unit (former game_globals.c) ---- */
static mover_push_record_t *moverPushStackCursor;


/* ------------------------------------------------------------------ */
/*  0x60378  G_TestEntityPosition                                     */
/* ------------------------------------------------------------------ */

gentity_t *G_TestEntityPosition(gentity_t *ent, const float *origin)
{
    trace_t trace;
    int contentMask;

    if (ent->clipmask) {
        if (ent->scriptContents == CONTENTS_STUCK_ALT) {
            return NULL;
        }
        contentMask = ent->clipmask;
    } else {
        contentMask = MOVER_TRACE_DEFAULT_CONTENTS;
    }

    if (ent->s.eType == ET_MISSILE) {
        trap_Trace(&trace, origin, ent->mins, ent->maxs, origin, ent->passEntityNum, contentMask);
    } else {
        trap_Trace(&trace, origin, ent->mins, ent->maxs, origin, ent->s.number, contentMask);
    }
    if (trace.startsolid == 0) {
        return NULL;
    }

    return &g_entities[trace.entityNum];
}

/* ------------------------------------------------------------------ */
/*  0x60487  G_CreateRotationMatrix                                   */
/* ------------------------------------------------------------------ */

void G_CreateRotationMatrix(const float *angles, float matrix[3][3])
{
    AngleVectors(angles, matrix[0], matrix[1], matrix[2]);
    VectorInverse(matrix[1]);
}

/* ------------------------------------------------------------------ */
/*  0x604d3  G_TransposeMatrix                                        */
/* ------------------------------------------------------------------ */

void G_TransposeMatrix(float matrix[3][3], float transpose[3][3])
{
    {
        int column = 0;
        for (; column < 3; column++) {
            {
                int row = 0;
                for (; row < 3; row++) {
                    transpose[column][row] = matrix[row][column];
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x6053e  G_RotatePoint                                            */
/* ------------------------------------------------------------------ */

void G_RotatePoint(float *point, float matrix[3][3])
{
    float x = point[0];
    float y = point[1];
    float z = point[2];

    /* Ordinary float dots reproduce the standalone Win32 body at RVA 0x31c10.
     * MSVC reassociates the sums; inlined callers require separate comparison. */
    point[0] = matrix[0][0] * x + matrix[0][1] * y + matrix[0][2] * z;
    point[1] = matrix[1][0] * x + matrix[1][1] * y + matrix[1][2] * z;
    point[2] = matrix[2][0] * x + matrix[2][1] * y + matrix[2][2] * z;
}

/* ------------------------------------------------------------------ */
/*  0x605e5  G_TryPushingEntity                                       */
/* ------------------------------------------------------------------ */

int G_TryPushingEntity(gentity_t *ent, gentity_t *mover,
                       float *posDelta, float *angDelta)
{
    vec3_t originalRelativeOrigin;
    vec3_t relativeOrigin;
    vec3_t rotateDelta;
    gentity_t *blockingEntity;
    float transposeMatrix[3][3];
    float rotationMatrix[3][3];
    float xStep, xOffset, yStep, yOffset, zStep, zOffset;
    vec3_t pushedOrigin;

    if ((mover->s.eFlags & MOVER_ROTATE_GROUND_ONLY_FLAG) != 0 &&
        ent->s.groundEntityNum != mover->s.number) {
        return 0;
    }

    pushedOrigin[0] = ent->currentOrigin[0] + posDelta[0];
    pushedOrigin[1] = ent->currentOrigin[1] + posDelta[1];
    pushedOrigin[2] = ent->currentOrigin[2] + posDelta[2];

    G_CreateRotationMatrix(angDelta, rotationMatrix);
    G_TransposeMatrix(rotationMatrix, transposeMatrix);

    originalRelativeOrigin[0] = pushedOrigin[0] - mover->currentOrigin[0];
    originalRelativeOrigin[1] = pushedOrigin[1] - mover->currentOrigin[1];
    originalRelativeOrigin[2] = pushedOrigin[2] - mover->currentOrigin[2];
    relativeOrigin[0] = originalRelativeOrigin[0];
    relativeOrigin[1] = originalRelativeOrigin[1];
    relativeOrigin[2] = originalRelativeOrigin[2];

    /* The inlined rotation sums its last row X, Z, Y; the standalone
     * G_RotatePoint body sums X, Y, Z. Open-coded: a static helper keeps an
     * out-of-line copy. */
    {
        float *const point = relativeOrigin;
        const float x = relativeOrigin[0];
        const float y = relativeOrigin[1];
        const float z = relativeOrigin[2];
        point[0] = transposeMatrix[0][0] * x + transposeMatrix[0][1] * y + transposeMatrix[0][2] * z;
        point[1] = transposeMatrix[1][0] * x + transposeMatrix[1][1] * y + transposeMatrix[1][2] * z;
        point[2] = (double)transposeMatrix[2][0] * x + transposeMatrix[2][2] * z + transposeMatrix[2][1] * y;
    }
    /* 0x606eb..0x6072d: stock rounds the rotation delta to a float vector
     * first, then adds it to pushedOrigin -- two roundings per component. */
    rotateDelta[0] = relativeOrigin[0] - originalRelativeOrigin[0];
    rotateDelta[1] = relativeOrigin[1] - originalRelativeOrigin[1];
    rotateDelta[2] = relativeOrigin[2] - originalRelativeOrigin[2];
    pushedOrigin[0] += rotateDelta[0];
    pushedOrigin[1] += rotateDelta[1];
    pushedOrigin[2] += rotateDelta[2];

    blockingEntity = G_TestEntityPosition(ent, pushedOrigin);
    if (blockingEntity == NULL) {
        if (ent->s.groundEntityNum != mover->s.number) {
            ent->s.groundEntityNum = ENTITYNUM_NONE;
        }
        ent->currentOrigin[0] = pushedOrigin[0];
        ent->currentOrigin[1] = pushedOrigin[1];
        ent->currentOrigin[2] = pushedOrigin[2];
        ent->s.pos.trBase[0] = pushedOrigin[0];
        ent->s.pos.trBase[1] = pushedOrigin[1];
        ent->s.pos.trBase[2] = pushedOrigin[2];
        if (ent->client) {
            ent->client->ps.deltaAngles[1] += (int)(angDelta[1] * MOVER_ANGLE_SHORT_SCALE) & 0xffff;
            ent->client->ps.psOrigin[0] = pushedOrigin[0];
            ent->client->ps.psOrigin[1] = pushedOrigin[1];
            ent->client->ps.psOrigin[2] = pushedOrigin[2];
        }
        moverPushStackCursor++;
        return 1;
    }

    /* Linux 0x60876/0x608c9/0x6091f/0x60975: the search bound is ent->maxs[0]
     * (not maxs[2]) divided by the DOUBLE constant 2.0, recomputed in the
     * 80-bit register for every comparison and never stored to a float --
     * do not hoist it into a float temporary.
     * Win32 0x31eb8..0x31ed1 stores the first quotient as double and compares
     * bound > step; the following zero-step comparison reuses that store. */
    if (ent->maxs[0] / 2.0 > MOVER_PUSH_STEP) {
        originalRelativeOrigin[0] = pushedOrigin[0];
        originalRelativeOrigin[1] = pushedOrigin[1];
        originalRelativeOrigin[2] = pushedOrigin[2];
        for (zStep = 0.0f; zStep < ent->maxs[0] / 2.0;
             zStep += MOVER_PUSH_STEP) {
            for (zOffset = -zStep; zOffset <= zStep;
                 zOffset += zStep + zStep) {
                for (xStep = MOVER_PUSH_STEP;
                     xStep < ent->maxs[0] / 2.0;
                     xStep += MOVER_PUSH_STEP) {
                    for (xOffset = -xStep; xOffset <= xStep;
                         xOffset += xStep + xStep) {
                        for (yStep = MOVER_PUSH_STEP;
                             yStep < ent->maxs[0] / 2.0;
                             yStep += MOVER_PUSH_STEP) {
                            for (yOffset = -yStep; yOffset <= yStep;
                                 yOffset += yStep + yStep) {
                                rotateDelta[0] = xOffset;
                                rotateDelta[1] = yOffset;
                                rotateDelta[2] = zOffset;
                                relativeOrigin[0] = originalRelativeOrigin[0] + rotateDelta[0];
                                relativeOrigin[1] = originalRelativeOrigin[1] + rotateDelta[1];
                                relativeOrigin[2] = originalRelativeOrigin[2] + rotateDelta[2];

                                blockingEntity = G_TestEntityPosition(ent, relativeOrigin);
                                if (blockingEntity == NULL) {
                                    if (ent->s.groundEntityNum != mover->s.number) {
                                        ent->s.groundEntityNum = ENTITYNUM_NONE;
                                    }
                                    ent->currentOrigin[0] = relativeOrigin[0];
                                    ent->currentOrigin[1] = relativeOrigin[1];
                                    ent->currentOrigin[2] = relativeOrigin[2];
                                    ent->s.pos.trBase[0] = relativeOrigin[0];
                                    ent->s.pos.trBase[1] = relativeOrigin[1];
                                    ent->s.pos.trBase[2] = relativeOrigin[2];
                                    if (ent->client) {
                                        ent->client->ps.deltaAngles[1] += (int)(angDelta[1] * MOVER_ANGLE_SHORT_SCALE) & 0xffff;
                                        ent->client->ps.psOrigin[0] = relativeOrigin[0];
                                        ent->client->ps.psOrigin[1] = relativeOrigin[1];
                                        ent->client->ps.psOrigin[2] = relativeOrigin[2];
                                    }
                                    moverPushStackCursor++;
                                    return 1;
                                }
                            }
                        }
                    }
                }
                if (zOffset == 0.0f) {
                    break;
                }
            }
        }
    }

    blockingEntity = G_TestEntityPosition(ent, ent->currentOrigin);
    if (blockingEntity == NULL) {
        ent->s.groundEntityNum = ENTITYNUM_NONE;
        return 1;
    }

    return 0;
}

static int G_MoverPush(gentity_t *mover, float *posDelta, float *angDelta,
                gentity_t **blocker)
{
    int axis, index;
    gentity_t *check;
    int entityList[MOVER_PUSH_MAX_ENTITIES];
    int pushList[MOVER_PUSH_MAX_ENTITIES];
    int listedEntities;
    int pushCount;
    vec3_t finalMins;
    vec3_t finalMaxs;
    vec3_t queryMins;
    vec3_t queryMaxs;

    *blocker = 0;

    if (mover->currentAngles[0] != 0.0f ||
              mover->currentAngles[1] != 0.0f ||
              mover->currentAngles[2] != 0.0f ||
              angDelta[0] != 0.0f ||
              angDelta[1] != 0.0f ||
              angDelta[2] != 0.0f) {
        float radius = RadiusFromBounds(mover->mins, mover->maxs);

        for (axis = 0; axis < 3; axis++) {
            finalMins[axis] = mover->currentOrigin[axis] - radius + posDelta[axis];
            finalMaxs[axis] = mover->currentOrigin[axis] + radius + posDelta[axis];
            queryMins[axis] = mover->currentOrigin[axis] - radius;
            queryMaxs[axis] = mover->currentOrigin[axis] + radius;
        }
    } else {
        for (axis = 0; axis < 3; axis++) {
            finalMins[axis] = mover->absMin[axis] + posDelta[axis];
            finalMaxs[axis] = mover->absMax[axis] + posDelta[axis];
        }
        queryMins[0] = mover->absMin[0];
        queryMins[1] = mover->absMin[1];
        queryMins[2] = mover->absMin[2];
        queryMaxs[0] = mover->absMax[0];
        queryMaxs[1] = mover->absMax[1];
        queryMaxs[2] = mover->absMax[2];
    }

    for (axis = 0; axis < 3; axis++) {
        if (posDelta[axis] > 0.0f) {
            queryMaxs[axis] += posDelta[axis];
        } else {
            queryMins[axis] += posDelta[axis];
        }
    }

    trap_UnlinkEntity(mover);
    listedEntities = trap_EntitiesInBox(queryMins, queryMaxs, entityList,
                                        MOVER_PUSH_MAX_ENTITIES,
                                        MOVER_PUSH_QUERY_MASK);

    mover->currentOrigin[0] += posDelta[0];
    mover->currentOrigin[1] += posDelta[1];
    mover->currentOrigin[2] += posDelta[2];
    mover->currentAngles[0] += angDelta[0];
    mover->currentAngles[1] += angDelta[1];
    mover->currentAngles[2] += angDelta[2];
    trap_LinkEntity(mover);

    pushCount = 0;
    for (index = 0; index < listedEntities; index++) {
        check = &g_entities[entityList[index]];

        if (check->s.eType != ET_MISSILE && check->s.eType != ET_ITEM &&
            check->s.eType != ET_PLAYER && check->linkedByte16d == 0) {
            continue;
        }

        if (check->s.groundEntityNum != mover->s.number) {
            if (check->absMin[0] >= finalMaxs[0] || check->absMin[1] >= finalMaxs[1] ||
                check->absMin[2] >= finalMaxs[2] || check->absMax[0] <= finalMins[0] ||
                check->absMax[1] <= finalMins[1] || check->absMax[2] <= finalMins[2]) {
                continue;
            }
            if (G_TestEntityPosition(check, check->currentOrigin) != mover) {
                continue;
            }
        }

        pushList[pushCount] = entityList[index];
        pushCount++;
    }

    for (index = 0; index < pushCount; index++) {
        trap_UnlinkEntity(&g_entities[pushList[index]]);
    }

    for (index = 0; index < pushCount; index++) {
        check = &g_entities[pushList[index]];

        moverPushStackCursor->ent = check;
        moverPushStackCursor->origin[0] = check->currentOrigin[0];
        moverPushStackCursor->origin[1] = check->currentOrigin[1];
        moverPushStackCursor->origin[2] = check->currentOrigin[2];
        moverPushStackCursor->yawDelta = angDelta[1];
        if (G_TryPushingEntity(check, mover, posDelta, angDelta)) {
            trap_LinkEntity(check);
        } else {
            if (check->s.eType == ET_ITEM) {
                trap_LinkEntity(check);
            } else if (mover->s.pos.trType != TR_SINE &&
                       mover->s.apos.trType != TR_SINE) {
                *blocker = check;
                return 0;
            } else {
                G_Damage(check, mover, mover, NULL, NULL, MOVER_CRUSH_DAMAGE,
                         0, MOD_CRUSH, 0);
            }
        }
    }

    for (index = 0; index < pushCount; index++) {
        trap_LinkEntity(&g_entities[pushList[index]]);
    }

    return 1;
}

void G_MoverTeam(gentity_t *ent)
{
    gentity_t *blocker;
    gentity_t *current;
    mover_push_record_t *record;
    vec3_t posEval;
    vec3_t angEval;
    vec3_t posDelta;
    vec3_t angDelta;

    blocker = NULL;
    moverPushStackCursor = pushed;
    for (current = ent; current != NULL; current = current->teamChain) {
        BG_EvaluateTrajectory(&current->s.pos, level.time, posEval);
        BG_EvaluateTrajectory(&current->s.apos, level.time, angEval);

        posDelta[0] = posEval[0] - current->currentOrigin[0];
        posDelta[1] = posEval[1] - current->currentOrigin[1];
        posDelta[2] = posEval[2] - current->currentOrigin[2];
        angDelta[0] = angEval[0] - current->currentAngles[0];
        angDelta[1] = angEval[1] - current->currentAngles[1];
        angDelta[2] = angEval[2] - current->currentAngles[2];

        if (G_MoverPush(current, posDelta, angDelta, &blocker) == 0) {
            for (record = moverPushStackCursor - 1; record >= pushed; --record) {
                gentity_t *pushed;

                pushed = record->ent;

                pushed->currentOrigin[0] = record->origin[0];
                pushed->currentOrigin[1] = record->origin[1];
                pushed->currentOrigin[2] = record->origin[2];
                pushed->s.pos.trBase[0] = record->origin[0];
                pushed->s.pos.trBase[1] = record->origin[1];
                pushed->s.pos.trBase[2] = record->origin[2];

                if (pushed->client != NULL) {
                    pushed->client->ps.deltaAngles[1] -= (int)(record->yawDelta * MOVER_ANGLE_SHORT_SCALE) & 0xffff;
                    pushed->client->ps.psOrigin[0] = record->origin[0];
                    pushed->client->ps.psOrigin[1] = record->origin[1];
                    pushed->client->ps.psOrigin[2] = record->origin[2];
                }

                trap_LinkEntity(pushed);
            }

            for (current = ent; current != NULL; current = current->teamChain) {
                current->s.pos.trTime += level.time - level.previousTime;
                current->s.apos.trTime += level.time - level.previousTime;
                BG_EvaluateTrajectory(&current->s.pos, level.time, current->currentOrigin);
                BG_EvaluateTrajectory(&current->s.apos, level.time, current->currentAngles);
                trap_LinkEntity(current);
            }

            if (ent->moverBlocked != NULL) {
                ent->moverBlocked(ent, blocker);
            }
            return;
        }
    }

    for (current = ent; current != NULL; current = current->teamChain) {
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        if (current->s.pos.trType != TR_STATIONARY &&
            level.time >= current->s.pos.trTime + current->s.pos.trDuration &&
            current->moverReached != NULL) {
            current->moverReached(current);
        }
        if (current->s.apos.trType != TR_STATIONARY &&
            level.time >= current->s.apos.trTime + current->s.apos.trDuration &&
            current->moverReached != NULL) {
            current->moverReached(current);
        }
    }
}

void G_RunMover(gentity_t *ent)
{
    if (ent->linkInfo) {
        /* Linked mover: apply link transform */
        G_GeneralLink(ent);
    } else {
        /* Special case: flag at +0x18c bit 2 with model/index checks */
        if ((ent->flags & FUNC_ROTATING_UNLINKED_FLAG) != 0) {
            if (ent->linkedState != 0 &&
                ent->scriptClassname == scr_const_func_tramcar) {
                trap_UnlinkEntity(ent);
                return;
            }
            if (ent->linkedState == 0) {
                return;
            }
            if (ent->scriptClassname != scr_const_func_rotating) {
                return;
            }
            trap_UnlinkEntity(ent);
            return;
        }
        /* Normal mover: simulate trajectory if present */
        if (ent->s.pos.trType != TR_STATIONARY || ent->s.apos.trType != TR_STATIONARY) {
            G_MoverTeam(ent);
        }
    }
    G_RunThink(ent);
}

/* ------------------------------------------------------------------ */
/*  0x631c0  InitMoverRotate                                          */
/* ------------------------------------------------------------------ */


/* ------------------------------------------------------------------ */
/*  0x61791  SetMoverState                                            */
/* ------------------------------------------------------------------ */

void SetMoverState(gentity_t *ent, int moverState, int time)
{
    vec3_t delta;
    float scale;
    int slowRotate = ent->flags & BINARY_MOVER_QUIET_FLAG;

    ent->moverState = (uint8_t)((binary_mover_state_t)moverState);
    ent->s.pos.trTime = time;
    ent->s.apos.trTime = time;

    switch ((binary_mover_state_t)moverState) {
    case MOVER_STATE_DOOR_POS1:
        ent->s.pos.trBase[0] = ent->moverPos1[0];
        ent->s.pos.trBase[1] = ent->moverPos1[1];
        ent->s.pos.trBase[2] = ent->moverPos1[2];
        ent->s.pos.trType = TR_STATIONARY;
        ent->activeState = 0;
        break;
    case MOVER_STATE_DOOR_POS2:
        ent->s.pos.trBase[0] = ent->moverPos2[0];
        ent->s.pos.trBase[1] = ent->moverPos2[1];
        ent->s.pos.trBase[2] = ent->moverPos2[2];
        ent->s.pos.trType = TR_STATIONARY;
        break;
    case MOVER_STATE_DOOR_POS3:
        ent->s.pos.trBase[0] = ent->damagePoint[0];
        ent->s.pos.trBase[1] = ent->damagePoint[1];
        ent->s.pos.trBase[2] = ent->damagePoint[2];
        ent->s.pos.trType = TR_STATIONARY;
        break;
    case MOVER_STATE_DOOR_MOVING_TO_POS3:
        ent->s.pos.trBase[0] = ent->moverPos2[0];
        ent->s.pos.trBase[1] = ent->moverPos2[1];
        ent->s.pos.trBase[2] = ent->moverPos2[2];
        delta[0] = ent->damagePoint[0] - ent->moverPos2[0];
        delta[1] = ent->damagePoint[1] - ent->moverPos2[1];
        delta[2] = ent->damagePoint[2] - ent->moverPos2[2];
        ent->s.pos.trType = TR_LINEAR_STOP;
        scale = 1000.0f / ent->s.pos.trDuration;
        ent->s.pos.trDelta[0] = delta[0] * scale;
        ent->s.pos.trDelta[1] = delta[1] * scale;
        ent->s.pos.trDelta[2] = delta[2] * scale;
        break;
    case MOVER_STATE_DOOR_MOVING_TO_POS2_FROM_POS3:
        ent->s.pos.trBase[0] = ent->damagePoint[0];
        ent->s.pos.trBase[1] = ent->damagePoint[1];
        ent->s.pos.trBase[2] = ent->damagePoint[2];
        delta[0] = ent->moverPos2[0] - ent->damagePoint[0];
        delta[1] = ent->moverPos2[1] - ent->damagePoint[1];
        delta[2] = ent->moverPos2[2] - ent->damagePoint[2];
        ent->s.pos.trType = TR_LINEAR_STOP;
        scale = 1000.0f / ent->s.pos.trDuration;
        ent->s.pos.trDelta[0] = delta[0] * scale;
        ent->s.pos.trDelta[1] = delta[1] * scale;
        ent->s.pos.trDelta[2] = delta[2] * scale;
        break;
    case MOVER_STATE_DOOR_MOVING_TO_POS2:
        ent->s.pos.trBase[0] = ent->moverPos1[0];
        ent->s.pos.trBase[1] = ent->moverPos1[1];
        ent->s.pos.trBase[2] = ent->moverPos1[2];
        delta[0] = ent->moverPos2[0] - ent->moverPos1[0];
        delta[1] = ent->moverPos2[1] - ent->moverPos1[1];
        delta[2] = ent->moverPos2[2] - ent->moverPos1[2];
        ent->s.pos.trDuration = ent->moverDuration;
        ent->s.pos.trType = TR_LINEAR_STOP;
        scale = 1000.0f / ent->s.pos.trDuration;
        ent->s.pos.trDelta[0] = delta[0] * scale;
        ent->s.pos.trDelta[1] = delta[1] * scale;
        ent->s.pos.trDelta[2] = delta[2] * scale;
        break;
    case MOVER_STATE_DOOR_MOVING_TO_POS1:
        ent->s.pos.trBase[0] = ent->moverPos2[0];
        ent->s.pos.trBase[1] = ent->moverPos2[1];
        ent->s.pos.trBase[2] = ent->moverPos2[2];
        delta[0] = ent->moverPos1[0] - ent->moverPos2[0];
        delta[1] = ent->moverPos1[1] - ent->moverPos2[1];
        delta[2] = ent->moverPos1[2] - ent->moverPos2[2];
        if (ent->doorAltSpeed != 0.0f) {
            scale = 1000.0f / ent->moverAltDuration;
            ent->s.pos.trDuration = ent->moverAltDuration;
        } else {
            scale = 1000.0f / ent->moverDuration;
            ent->s.pos.trDuration = ent->moverDuration;
        }
        ent->s.pos.trType = TR_LINEAR_STOP;
        ent->s.pos.trDelta[0] = delta[0] * scale;
        ent->s.pos.trDelta[1] = delta[1] * scale;
        ent->s.pos.trDelta[2] = delta[2] * scale;
        break;
    case MOVER_STATE_ROTATE_POS1:
    case MOVER_STATE_ROTATE_POS2:
        ent->s.apos.trBase[0] = ent->currentAngles[0];
        ent->s.apos.trBase[1] = ent->currentAngles[1];
        ent->s.apos.trBase[2] = ent->currentAngles[2];
        ent->s.apos.trType = TR_STATIONARY;
        break;
    case MOVER_STATE_ROTATE_MOVING_TO_POS2:
        ent->s.apos.trBase[0] = ent->s.apos.trBase[1] = ent->s.apos.trBase[2] = 0.0f;
        if (slowRotate) {
            scale = 500.0f / ent->moverDuration;
            ent->s.apos.trDuration = ent->moverDuration * 2;
        } else {
            scale = 1000.0f / ent->moverDuration;
            ent->s.apos.trDuration = ent->moverDuration;
        }
        ent->s.apos.trDelta[0] = (scale * ent->doorYawOffset) * ent->damageDir[0];
        ent->s.apos.trDelta[1] = (scale * ent->doorYawOffset) * ent->damageDir[1];
        ent->s.apos.trDelta[2] = (scale * ent->doorYawOffset) * ent->damageDir[2];
        ent->s.apos.trType = TR_LINEAR_STOP;
        break;
    case MOVER_STATE_ROTATE_MOVING_TO_POS1:
        /* MSVC retains X/Z across the trajectory-base stores and reloads Y from its float spill. */
        ent->s.apos.trBase[0] = ent->damageDir[0] * ent->doorYawOffset;
        ent->s.apos.trBase[1] = ent->damageDir[1] * ent->doorYawOffset;
        ent->s.apos.trBase[2] = ent->damageDir[2] * ent->doorYawOffset;
        scale = 1000.0f / ent->moverDuration;
        ent->s.apos.trDuration = ent->moverDuration;
        if (slowRotate) {
            ent->s.apos.trDuration *= 2;
            scale *= 0.5f;
        }
        ent->s.apos.trDelta[0] = (-scale) * ent->s.apos.trBase[0];
        ent->s.apos.trDelta[1] = (-scale) * ent->s.apos.trBase[1];
        ent->s.apos.trDelta[2] = (-scale) * ent->s.apos.trBase[2];
        ent->s.apos.trType = TR_LINEAR_STOP;
        ent->activeState = 0;
        break;
    }

    BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->currentOrigin);
    if ((ent->svFlags & BINARY_MOVER_SKIP_LINK_FLAG) == 0 ||
        ent->scriptContents != 0) {
        trap_LinkEntity(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x61e5f  MatchTeam                                                */
/* ------------------------------------------------------------------ */

void MatchTeam(gentity_t *ent, int moverState, int time)
{
    {
        gentity_t *current = ent;
        for (; current != NULL;
             current = current->teamChain) {
            if (ent->flags & BINARY_MOVER_QUIET_FLAG) {
                current->flags |= BINARY_MOVER_QUIET_FLAG;
            }
            SetMoverState(current, moverState, time);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x61ed6  MatchTeamReverseAngleOnSlaves                            */
/* ------------------------------------------------------------------ */

static void MatchTeamReverseAngleOnSlaves(gentity_t *ent, int moverState,
                                          int time)
{
    {
        gentity_t *current = ent;
        for (; current != NULL;
             current = current->teamChain) {
            current->doorYawOffset *= -1.0f;
            if (ent->flags & BINARY_MOVER_QUIET_FLAG) {
                current->flags |= BINARY_MOVER_QUIET_FLAG;
            }
            SetMoverState(current, moverState, time);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x61f67  ReturnToPos1                                             */
/* ------------------------------------------------------------------ */

void ReturnToPos1(gentity_t *ent)
{
    MatchTeam(ent, MOVER_STATE_DOOR_MOVING_TO_POS1, level.time);
    G_PlaySoundAlias(ent, ent->doorSoundClosing);
    ent->s.clientSound = ent->doorSoundCloseLoop;
}

/* Original Win32 RVA 0x32f50. The corresponding Linux symbol identifies
 * ReturnToPos2; behavior remains the matched Windows body. This retained
 * legacy mover has no incoming Windows reference or maintained counterpart. */
void ReturnToPos2(gentity_t *ent)
{
    MatchTeam(ent, MOVER_STATE_DOOR_MOVING_TO_POS2_FROM_POS3, level.time);
    ent->s.clientSound = ent->doorMovingClientSound;
    G_PlaySoundAlias(ent, ent->doorSoundCloseLoop);
}

/* Original Win32 RVA 0x32f90; the corresponding Linux symbol identifies
 * GotoPos3. It has the same retained/unreferenced status as ReturnToPos2. */
void GotoPos3(gentity_t *ent)
{
    MatchTeam(ent, MOVER_STATE_DOOR_MOVING_TO_POS3, level.time);
    ent->s.clientSound = ent->doorMovingClientSound;
    G_PlaySoundAlias(ent, ent->doorSoundOpenLoop);
}

/* ------------------------------------------------------------------ */
/*  0x620c3  ReturnToPos1Rotate                                       */
/* ------------------------------------------------------------------ */

void ReturnToPos1Rotate(gentity_t *ent)
{
    gentity_t *player;

    MatchTeam(ent, MOVER_STATE_ROTATE_MOVING_TO_POS1, level.time);
    player = G_Find(NULL, offsetof(gentity_t, scriptClassname), scr_const_player);
    if (player != NULL && trap_InPVS(player->currentOrigin, ent->currentOrigin)) {
        if (ent->flags & BINARY_MOVER_QUIET_FLAG) {
            G_PlaySoundAlias(ent, ent->doorSoundClosingQuiet);
        } else {
            G_PlaySoundAlias(ent, ent->doorSoundClosing);
        }
    }
    ent->s.clientSound = ent->doorSoundCloseLoop;
}

/* ------------------------------------------------------------------ */
/*  0x621ae  Reached_BinaryMover                                      */
/* ------------------------------------------------------------------ */

void Reached_BinaryMover(gentity_t *ent)
{
    qboolean quiet = qfalse;
    gentity_t *player;

    ent->s.clientSound = 0;

    if (ent->flags & BINARY_MOVER_QUIET_FLAG) {
        quiet = qtrue;
    }

    if (ent->moverState == MOVER_STATE_DOOR_MOVING_TO_POS2) {
        SetMoverState(ent, MOVER_STATE_DOOR_POS2, level.time);
        if (quiet) {
            G_PlaySoundAlias(ent, ent->doorSoundOpenQuietEnd);
        } else {
            G_PlaySoundAlias(ent, ent->doorSoundOpenEnd);
        }
        if (ent->triggerActivator == NULL) {
            ent->triggerActivator = ent;
        }
        if (ent->flags & BINARY_MOVER_TOGGLE_FLAG) {
            ent->activeState = 0;
            ent->think = ReturnToPos1;
            ent->nextthink = 0;
        } else if (ent->itemWait != BINARY_MOVER_NO_AUTORETURN_WAIT) {
            ent->think = ReturnToPos1;
            ent->nextthink = level.time + (int)ent->itemWait;
        }
    } else if (ent->moverState == MOVER_STATE_DOOR_MOVING_TO_POS1) {
        SetMoverState(ent, MOVER_STATE_DOOR_POS1, level.time);
        if (quiet) {
            G_PlaySoundAlias(ent, ent->doorSoundCloseQuietEnd);
        } else {
            G_PlaySoundAlias(ent, ent->doorSoundCloseEnd);
        }
        if (ent->teamMaster == ent || ent->teamMaster == NULL) {
            trap_AdjustAreaPortalState(ent, qfalse);
        }
    } else if (ent->moverState == MOVER_STATE_ROTATE_MOVING_TO_POS2) {
        SetMoverState(ent, MOVER_STATE_ROTATE_POS2, level.time);
        if (quiet) {
            G_PlaySoundAlias(ent, ent->doorSoundOpenQuietEnd);
        } else {
            G_PlaySoundAlias(ent, ent->doorSoundOpenEnd);
        }
        if (ent->triggerActivator == NULL) {
            ent->triggerActivator = ent;
        }
        if (ent->flags & BINARY_MOVER_TOGGLE_FLAG) {
            ent->activeState = 0;
            ent->nextthink = 0;
            ent->think = ReturnToPos1Rotate;
        } else if (ent->itemWait != BINARY_MOVER_NO_AUTORETURN_WAIT) {
            ent->think = ReturnToPos1Rotate;
            ent->nextthink = level.time + (int)ent->itemWait;
        }
    } else if (ent->moverState == MOVER_STATE_ROTATE_MOVING_TO_POS1) {
        SetMoverState(ent, MOVER_STATE_ROTATE_POS1, level.time);
        player = G_Find(NULL, offsetof(gentity_t, scriptClassname), scr_const_player);
        if (player != NULL && trap_InPVS(player->currentOrigin, ent->currentOrigin)) {
            if (quiet) {
                G_PlaySoundAlias(ent, ent->doorSoundCloseQuietEnd);
            } else {
                G_PlaySoundAlias(ent, ent->doorSoundCloseEnd);
            }
        }
        ent->flags &= ~BINARY_MOVER_QUIET_FLAG;
        if (ent->teamMaster == ent || ent->teamMaster == NULL) {
            trap_AdjustAreaPortalState(ent, qfalse);
        }
    } else {
        G_Error("Reached_BinaryMover: bad moverState");
    }
}

/* ------------------------------------------------------------------ */
/*  0x62608  IsBinaryMoverBlocked                                     */
/* ------------------------------------------------------------------ */

static int IsBinaryMoverBlocked(gentity_t *ent, gentity_t *other,
                                gentity_t *activator)
{
    vec3_t center;
    vec3_t toCenter;
    vec3_t angles;
    vec3_t forward;
    vec3_t toActivator;

    (void)other;

    if (ent->scriptClassname != scr_const_func_door_rotating) {
        return 0;
    }
    if ((ent->spawnflags &
         FUNC_DOOR_ROTATING_SPAWNFLAG_SKIP_BLOCK_CHECK) != 0) {
        return 0;
    }

    /* 0x62659..0x626b9: stock rounds each absMin+absMax sum to float,
     * then scales by 0.5f in a second rounding. */
    center[0] = ent->absMin[0] + ent->absMax[0];
    center[1] = ent->absMin[1] + ent->absMax[1];
    center[2] = ent->absMin[2] + ent->absMax[2];
    center[0] *= 0.5f;
    center[1] *= 0.5f;
    center[2] *= 0.5f;

    toCenter[0] = center[0] - ent->currentOrigin[0];
    toCenter[1] = center[1] - ent->currentOrigin[1];
    toCenter[2] = center[2] - ent->currentOrigin[2];
    vectoangles(toCenter, angles);

    if (ent->damageDir[1] != 0.0f) {
        angles[1] += ent->doorYawOffset;
    } else if (ent->damageDir[0] != 0.0f) {
        angles[0] += ent->doorYawOffset;
    } else if (ent->damageDir[2] != 0.0f) {
        angles[2] += ent->doorYawOffset;
    }

    AngleVectors(angles, forward, NULL, NULL);

    toActivator[0] = activator->currentOrigin[0] - center[0];
    toActivator[1] = activator->currentOrigin[1] - center[1];
    toActivator[2] = activator->currentOrigin[2] - center[2];
    VectorNormalize(toActivator);

    /* Windows 0x335f3..0x33617 retains the Z/Y/X dot products and sum in
     * x87, then stores a float before comparison. The center calculation
     * retains separate float sum and half-scale boundaries. */
    {
        float dot = toActivator[0] * forward[0] +
                    toActivator[1] * forward[1] +
                    toActivator[2] * forward[2];

        return dot >= 0.0f;
    }
}

/* ------------------------------------------------------------------ */
/*  0x6282e  Use_BinaryMover                                          */
/* ------------------------------------------------------------------ */

void Use_BinaryMover(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    qboolean quiet = qfalse;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    qboolean suppressSounds = qfalse;
    int blocked = 0;

    if ((ent->flags & BINARY_MOVER_QUIET_FLAG) != 0) {
        quiet = qtrue;
    }
    if (level.time <= BINARY_MOVER_SOUND_STARTUP_MS) {
        suppressSounds = qtrue;
    }

    if ((ent->flags & BINARY_MOVER_TEAM_SLAVE_FLAG) != 0) {
        if (quiet != 0) {
            ent->teamMaster->flags |= BINARY_MOVER_QUIET_FLAG;
        }
        Use_BinaryMover(ent->teamMaster, other, activator);
        return;
    }

    if (ent->moverState == MOVER_STATE_DOOR_POS1 ||
        ent->moverState == MOVER_STATE_ROTATE_POS1) {
        blocked = IsBinaryMoverBlocked(ent, other, activator);
    }

    if (blocked != 0) {
        MatchTeamReverseAngleOnSlaves(ent, MOVER_STATE_ROTATE_MOVING_TO_POS2,
                                      level.time + BINARY_MOVER_START_DELAY_MS);
        if (!suppressSounds) {
            if (quiet) {
                G_PlaySoundAlias(ent, ent->doorSoundOpeningQuiet);
            } else {
                G_PlaySoundAlias(ent, ent->doorSoundOpening);
            }
        }
        ent->s.clientSound = 0;
        if (!suppressSounds) {
            ent->s.clientSound = ent->doorSoundOpenLoop;
        }
        if (ent->teamMaster == ent || ent->teamMaster == NULL) {
            trap_AdjustAreaPortalState(ent, qtrue);
        }
        return;
    }

    ent->triggerActivator = activator;
    if (ent->targetLocationNext != NULL &&
        ent->targetLocationNext->itemWait == BINARY_MOVER_LINK_WAIT_SENTINEL &&
        ent->targetLocationNext->itemCount == BINARY_MOVER_LINK_ITEM_COUNT) {
        ent->targetLocationNext->itemCount = 0;
        return;
    }

    if (ent->moverState == MOVER_STATE_DOOR_POS1) {
        MatchTeam(ent, MOVER_STATE_DOOR_MOVING_TO_POS2,
                  level.time + BINARY_MOVER_START_DELAY_MS);
        if (!suppressSounds) {
            G_PlaySoundAlias(ent, ent->doorSoundOpening);
        }
        ent->s.clientSound = 0;
        if (!suppressSounds) {
            ent->s.clientSound = ent->doorSoundOpenLoop;
        }
        if (ent->teamMaster == ent || ent->teamMaster == NULL) {
            trap_AdjustAreaPortalState(ent, qtrue);
        }
    } else if (ent->moverState == MOVER_STATE_ROTATE_POS1) {
        MatchTeam(ent, MOVER_STATE_ROTATE_MOVING_TO_POS2,
                  level.time + BINARY_MOVER_START_DELAY_MS);
        if (!suppressSounds) {
            if (quiet) {
                G_PlaySoundAlias(ent, ent->doorSoundOpeningQuiet);
            } else {
                G_PlaySoundAlias(ent, ent->doorSoundOpening);
            }
        }
        ent->s.clientSound = 0;
        if (!suppressSounds) {
            ent->s.clientSound = ent->doorSoundOpenLoop;
        }
        if (ent->teamMaster == ent || ent->teamMaster == NULL) {
            trap_AdjustAreaPortalState(ent, qtrue);
        }
    } else if (ent->moverState == MOVER_STATE_DOOR_POS2) {
        if (ent->flags & BINARY_MOVER_TOGGLE_FLAG) {
            ent->nextthink = level.time + BINARY_MOVER_START_DELAY_MS;
        } else if (ent->itemWait != BINARY_MOVER_NO_AUTORETURN_WAIT) {
            ent->nextthink = level.time + (int)ent->itemWait;
        }
    } else if (ent->moverState == MOVER_STATE_ROTATE_POS2) {
        if ((ent->flags & BINARY_MOVER_TOGGLE_FLAG) == 0) {
            ent->nextthink = level.time + (int)ent->itemWait;
        } else {
            ent->nextthink = level.time + BINARY_MOVER_START_DELAY_MS;
        }
    } else if (ent->moverState == MOVER_STATE_DOOR_MOVING_TO_POS1) {
        Blocked_Door(ent, NULL);
        if (!suppressSounds) {
            G_PlaySoundAlias(ent, ent->doorSoundOpening);
        }
    } else if (ent->moverState == MOVER_STATE_DOOR_MOVING_TO_POS2) {
        Blocked_Door(ent, NULL);
        if (!suppressSounds) {
            G_PlaySoundAlias(ent, ent->doorSoundClosing);
        }
    } else if (ent->moverState == MOVER_STATE_ROTATE_MOVING_TO_POS1) {
        Blocked_DoorRotate(ent, NULL);
        if (!suppressSounds) {
            G_PlaySoundAlias(ent, ent->doorSoundOpening);
        }
    } else if (ent->moverState == MOVER_STATE_ROTATE_MOVING_TO_POS2) {
        Blocked_DoorRotate(ent, NULL);
        if (!suppressSounds) {
            if (quiet != 0) {
                G_PlaySoundAlias(ent, ent->doorSoundClosingQuiet);
            } else {
                G_PlaySoundAlias(ent, ent->doorSoundClosing);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x62e2e  InitMover                                                */
/* ------------------------------------------------------------------ */

void InitMover(gentity_t *ent)
{
    const char *noise;
    float light;
    vec3_t color;
    int hasLight;
    int hasColor;
    vec3_t delta;
    float distance;

    if (G_SpawnString("noise", "100", &noise) != 0) {
        ent->s.clientSound = (uint8_t)G_SoundAliasIndex(noise);
    }

    hasLight = G_SpawnFloat("light", "100", &light);
    hasColor = G_SpawnVector("color", "1 1 1", color);
    if (hasLight != 0 || hasColor != 0) {
    int green;
    int blue;
    int intensity;

        int red = (int)(color[0] * 255.0f);
        if (red > MOVER_LIGHT_COMPONENT_MAX) {
            red = MOVER_LIGHT_COMPONENT_MAX;
        }
        green = (int)(color[1] * 255.0f);
        if (green > MOVER_LIGHT_COMPONENT_MAX) {
            green = MOVER_LIGHT_COMPONENT_MAX;
        }
        blue = (int)(color[2] * 255.0f);
        if (blue > MOVER_LIGHT_COMPONENT_MAX) {
            blue = MOVER_LIGHT_COMPONENT_MAX;
        }
        intensity = (int)(light * 0.25f);
        if (intensity > MOVER_LIGHT_COMPONENT_MAX) {
            intensity = MOVER_LIGHT_COMPONENT_MAX;
        }

        ent->s.constantLight =
            ((uint32_t)intensity << 24) | ((uint32_t)blue << 16) | ((uint32_t)green << 8) | (uint32_t)red;
    }

    if (ent->scriptClassname == scr_const_func_rotating) {
        ent->use = Use_Func_Rotate;
        ent->moverReached = NULL;
    } else {
        ent->use = Use_BinaryMover;
        ent->moverReached = Reached_BinaryMover;
    }

    ent->moverState = (uint8_t)(MOVER_STATE_DOOR_POS1);
    ent->svFlags = BINARY_MOVER_SVFLAGS;
    ent->s.eType = ET_MOVER;
    ent->currentOrigin[0] = ent->moverPos1[0];
    ent->currentOrigin[1] = ent->moverPos1[1];
    ent->currentOrigin[2] = ent->moverPos1[2];
    trap_LinkEntity(ent);

    ent->s.pos.trType = TR_STATIONARY;
    ent->s.pos.trBase[0] = ent->moverPos1[0];
    ent->s.pos.trBase[1] = ent->moverPos1[1];
    ent->s.pos.trBase[2] = ent->moverPos1[2];

    delta[0] = ent->moverPos2[0] - ent->moverPos1[0];
    delta[1] = ent->moverPos2[1] - ent->moverPos1[1];
    delta[2] = ent->moverPos2[2] - ent->moverPos1[2];
    /* Windows 0x33b20..0x33b34 retains the sum and FSQRT result in x87. */
    distance = sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);

    if (ent->maxSpeed == 0.0f) {
        ent->maxSpeed =
            BINARY_MOVER_DEFAULT_SPEED;
    }

    /* Windows 0x33b55..0x33b63 keeps distance*1000/speed live until _ftol2. */
    ent->s.pos.trDuration = (int)(distance * 1000.0f / ent->maxSpeed);
    if (ent->s.pos.trDuration <= 0) {
        ent->s.pos.trDuration = 1;
    }

    ent->moverDuration = ent->s.pos.trDuration;
    ent->moverAltDuration = ent->s.pos.trDuration;

    if (ent->doorAltSpeed != 0.0f) {
        /* The alternate speed reuses the live distance*1000 product. */
        ent->moverAltDuration = (int)(distance * 1000.0f / ent->doorAltSpeed);
        if (ent->moverAltDuration <= 0) {
            ent->moverAltDuration = 1;
        }
    }
}

void InitMoverRotate(gentity_t *ent)
{
    float light;
    vec3_t color;
    int hasLight;
    int hasColor;

    hasLight = G_SpawnFloat("light", "100", &light);
    hasColor = G_SpawnVector("color", "1 1 1", color);
    if (hasLight != 0 || hasColor != 0) {
    int green;
    int blue;
    int intensity;

        int red = (int)(color[0] * 255.0f);
        if (red > MOVER_LIGHT_COMPONENT_MAX) {
            red = MOVER_LIGHT_COMPONENT_MAX;
        }
        green = (int)(color[1] * 255.0f);
        if (green > MOVER_LIGHT_COMPONENT_MAX) {
            green = MOVER_LIGHT_COMPONENT_MAX;
        }
        blue = (int)(color[2] * 255.0f);
        if (blue > MOVER_LIGHT_COMPONENT_MAX) {
            blue = MOVER_LIGHT_COMPONENT_MAX;
        }
        intensity = (int)(light * 0.25f);
        if (intensity > MOVER_LIGHT_COMPONENT_MAX) {
            intensity = MOVER_LIGHT_COMPONENT_MAX;
        }

        ent->s.constantLight =
            ((uint32_t)intensity << 24) | ((uint32_t)blue << 16) | ((uint32_t)green << 8) | (uint32_t)red;
    }

    ent->use = Use_BinaryMover;
    if ((ent->spawnflags & BINARY_MOVER_SPAWNFLAG_NO_REACHED) == 0) {
        ent->moverReached = Reached_BinaryMover;
    }

    ent->moverState = (uint8_t)(MOVER_STATE_ROTATE_POS1);
    ent->svFlags = BINARY_MOVER_SVFLAGS;
    ent->s.eType = ET_MOVER;
    trap_LinkEntity(ent);

    ent->s.pos.trType = TR_STATIONARY;
    ent->s.pos.trBase[0] = ent->currentOrigin[0];
    ent->s.pos.trBase[1] = ent->currentOrigin[1];
    ent->s.pos.trBase[2] = ent->currentOrigin[2];

    if (ent->maxSpeed == 0.0f) {
        ent->maxSpeed =
            BINARY_MOVER_DEFAULT_SPEED;
    }

    ent->s.apos.trDuration = (int)ent->maxSpeed;
    if (ent->s.apos.trDuration <= 0) {
        ent->s.apos.trDuration = 1;
    }

    ent->moverAltDuration = ent->s.apos.trDuration;
    ent->moverDuration = ent->s.apos.trDuration;
}

/* ------------------------------------------------------------------ */
/*  0x633f9  Blocked_Door                                             */
/* ------------------------------------------------------------------ */

void Blocked_Door(gentity_t *ent, gentity_t *blocker)
{
    if (blocker != NULL) {
        if (blocker->client == NULL) {
            G_TempEntity(blocker->currentOrigin, DOOR_BLOCKED_TEMP_EVENT);
            G_FreeEntity(blocker);
            return;
        }

        if (ent->damage != 0) {
            G_Damage(blocker, ent, ent, NULL, NULL, ent->damage, 0, MOD_CRUSH,
                     HITLOC_NONE);
        }
    }

    if ((ent->spawnflags & DOOR_SPAWNFLAG_CRUSHER) == 0) {
        {
            gentity_t *current = ent;
            for (; current != NULL;
                 current = current->teamChain) {
                int reverseTime = (int32_t)(
                    (uint32_t)level.time * UINT32_C(2) -
                    (uint32_t)current->s.pos.trTime -
                    (uint32_t)current->s.pos.trDuration);

                if (current->moverState ==
                    MOVER_STATE_DOOR_MOVING_TO_POS2) {
                    SetMoverState(current, MOVER_STATE_DOOR_MOVING_TO_POS1,
                                  reverseTime);
                } else {
                    SetMoverState(current, MOVER_STATE_DOOR_MOVING_TO_POS2,
                                  reverseTime);
                }
                trap_LinkEntity(current);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x63562  Blocked_DoorRotate                                       */
/* ------------------------------------------------------------------ */

void Blocked_DoorRotate(gentity_t *ent, gentity_t *blocker)
{
    if (blocker != NULL) {
        if (blocker->client == NULL) {
            G_TempEntity(blocker->currentOrigin, DOOR_BLOCKED_TEMP_EVENT);
            G_FreeEntity(blocker);
            return;
        }

        if (blocker->health <= 0) {
            G_Damage(blocker, ent, ent, NULL, NULL,
                     DOOR_ROTATE_FALLBACK_DAMAGE, 0, MOD_CRUSH,
                     HITLOC_NONE);
        }
        if (ent->damage != 0) {
            G_Damage(blocker, ent, ent, NULL, NULL, ent->damage, 0, MOD_CRUSH,
                     HITLOC_NONE);
        }
    }

    {
        gentity_t *current = ent;
        for (; current != NULL;
             current = current->teamChain) {
            int reverseTime = (int32_t)(
                (uint32_t)level.time * UINT32_C(2) -
                (uint32_t)current->s.apos.trTime -
                (uint32_t)current->s.apos.trDuration);

            if (current->moverState ==
                MOVER_STATE_ROTATE_MOVING_TO_POS2) {
                SetMoverState(current, MOVER_STATE_ROTATE_MOVING_TO_POS1,
                              reverseTime);
            } else {
                SetMoverState(current, MOVER_STATE_ROTATE_MOVING_TO_POS2,
                              reverseTime);
            }
            trap_LinkEntity(current);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x6370b  Touch_DoorTrigger                                        */
/* ------------------------------------------------------------------ */

void Touch_DoorTrigger(gentity_t *trigger, gentity_t *other, int traceMode)
{
    gentity_t *door = trigger->entityRef;
    uint8_t state;

    (void)traceMode;

    if (door->doorLocked != 0) {
        return;
    }

    state = door->moverState;
    if (state == MOVER_STATE_DOOR_POS1 ||
        state == MOVER_STATE_ROTATE_POS1 ||
        state == MOVER_STATE_ROTATE_MOVING_TO_POS1) {
        Use_BinaryMover(door, trigger, other);
    }
}

/* ------------------------------------------------------------------ */
/*  0x6378c  Think_SpawnNewDoorTriggerInternal                         */
/* ------------------------------------------------------------------ */

static gentity_t *Think_SpawnNewDoorTriggerInternal(gentity_t *ent)
{
    gentity_t *trigger;
    vec3_t mins;
    vec3_t maxs;
    int narrowAxis;

    {
        gentity_t *current = ent;
        for (; current != NULL;
             current = current->teamChain) {
            current->takeDamage = 1;
        }
    }

    mins[0] = ent->absMin[0];
    mins[1] = ent->absMin[1];
    mins[2] = ent->absMin[2];
    maxs[0] = ent->absMax[0];
    maxs[1] = ent->absMax[1];
    maxs[2] = ent->absMax[2];

    {
        gentity_t *current = ent->teamChain;
        for (; current != NULL;
             current = current->teamChain) {
            AddPointToBounds(current->absMin, mins, maxs);
            AddPointToBounds(current->absMax, mins, maxs);
        }
    }

    narrowAxis = 0;
    {
        int axis = 1;
        for (; axis < 3; axis++) {
            if (maxs[axis] - mins[axis] < maxs[narrowAxis] - mins[narrowAxis]) {
                narrowAxis = axis;
            }
        }
    }

    maxs[narrowAxis] += DOOR_TRIGGER_EXPAND_DISTANCE;
    mins[narrowAxis] -= DOOR_TRIGGER_EXPAND_DISTANCE;

    trigger = G_Spawn();
    trigger->mins[0] = mins[0];
    trigger->mins[1] = mins[1];
    trigger->mins[2] = mins[2];
    trigger->maxs[0] = maxs[0];
    trigger->maxs[1] = maxs[1];
    trigger->maxs[2] = maxs[2];
    trigger->entityRef = ent;
    trigger->scriptContents = CONTENTS_TRIGGER_TOUCH_CLIENT;
    trigger->touch = Touch_DoorTrigger;
    trap_LinkEntity(trigger);

    MatchTeam(ent, ent->moverState, level.time);
    return trigger;
}

/* ------------------------------------------------------------------ */
/*  0x63993  Think_SpawnNewDoorTrigger                                */
/* ------------------------------------------------------------------ */

void Think_SpawnNewDoorTrigger(gentity_t *ent)
{
    Think_SpawnNewDoorTriggerInternal(ent);
}

/* ------------------------------------------------------------------ */
/*  0x639a6  DoorRotateStartOpen                                      */
/* ------------------------------------------------------------------ */

/* The owning Mac traceback table identifies this cross-platform body as
 * DoorRotateStartOpen; its PPC body has the same stores and call graph. */
static void DoorRotateStartOpen(gentity_t *ent)
{
    ent->think = ReturnToPos1Rotate;
    ent->currentAngles[1] +=
        ent->doorYawOffset;
    SetMoverState(ent, MOVER_STATE_ROTATE_POS2, level.time);

    if (ent->teamMaster == ent || ent->teamMaster == NULL) {
        trap_AdjustAreaPortalState(ent, qtrue);
    }
}

/* ------------------------------------------------------------------ */
/*  0x63a38  Think_SpawnNewAutoDoorTrigger                            */
/* ------------------------------------------------------------------ */

void Think_SpawnNewAutoDoorTrigger(gentity_t *ent)
{
    if ((ent->spawnflags & AUTO_DOOR_SPAWNFLAG_INIT_OPEN) != 0) {
        DoorRotateStartOpen(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x63a5b  Think_MatchTeam                                          */
/* ------------------------------------------------------------------ */

void Think_MatchTeam(gentity_t *ent)
{
    MatchTeam(ent, ent->moverState, level.time);
}

/* ------------------------------------------------------------------ */
/*  0x63a9c  finishSpawningKeyedMover                                 */
/* ------------------------------------------------------------------ */

void finishSpawningKeyedMover(gentity_t *ent)
{
    ent->nextthink = (int32_t)(
        (uint32_t)level.time + KEYED_MOVER_FINISH_DELAY_MS);

    if ((ent->flags &
         KEYED_MOVER_COMMAND_BLOCKED_FLAG) == 0) {
        if (ent->takeDamage == 0) {
            if (ent->scriptClassname ==
                scr_const_func_door_rotating) {
                ent->think = Think_SpawnNewAutoDoorTrigger;
            } else if ((ent->spawnflags & KEYED_MOVER_SPAWNFLAG_TRIGGER) == 0) {
                ent->think = Think_MatchTeam;
            } else {
                ent->think = Think_SpawnNewDoorTrigger;
            }
        } else {
            ent->think = Think_MatchTeam;
        }

        {
            gentity_t *current = ent;
            for (; current != NULL;
                 current = current->teamChain) {
                if (current != ent) {
                    current->doorLocked = ent->doorLocked;
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x63b8c  Door_reverse_sounds                                      */
/* ------------------------------------------------------------------ */

void Door_reverse_sounds(gentity_t *ent)
{
    int sound;

    sound = ent->doorSoundOpening;
    ent->doorSoundOpening = ent->doorSoundClosing;
    ent->doorSoundClosing = sound;
    sound = ent->doorSoundCloseEnd;
    ent->doorSoundCloseEnd = ent->doorSoundOpenEnd;
    ent->doorSoundOpenEnd = sound;
    sound = ent->doorSoundOpenLoop;
    ent->doorSoundOpenLoop = ent->doorSoundCloseLoop;
    ent->doorSoundCloseLoop = sound;
    sound = ent->doorSoundOpeningQuiet;
    ent->doorSoundOpeningQuiet = ent->doorSoundClosingQuiet;
    ent->doorSoundClosingQuiet = sound;
    sound = ent->doorSoundOpenQuietEnd;
    ent->doorSoundOpenQuietEnd = ent->doorSoundCloseQuietEnd;
    ent->doorSoundCloseQuietEnd = sound;
}

/* ------------------------------------------------------------------ */
/*  0x63c75  DoorSetSounds                                            */
/* ------------------------------------------------------------------ */

void DoorSetSounds(gentity_t *ent, int isRotating)
{
    (void)isRotating;

    ent->doorSoundOpening = G_SoundAliasIndex("door_opening");
    ent->doorSoundOpenEnd = G_SoundAliasIndex("door_open_end");
    ent->doorSoundClosing = G_SoundAliasIndex("door_closing");
    ent->doorSoundCloseEnd = G_SoundAliasIndex("door_close_end");
    ent->doorSoundOpenLoop = G_SoundAliasIndex("door_open_loop");
    ent->doorSoundCloseLoop = G_SoundAliasIndex("door_close_loop");
    ent->doorSoundLocked = G_SoundAliasIndex("door_locked");
    ent->doorSoundOpeningQuiet = G_SoundAliasIndex("door_opening_quiet");
    ent->doorSoundOpenQuietEnd = G_SoundAliasIndex("door_open_quiet_end");
    ent->doorSoundClosingQuiet = G_SoundAliasIndex("door_closing_quiet");
    ent->doorSoundCloseQuietEnd = G_SoundAliasIndex("door_close_quiet_end");
}

/* ------------------------------------------------------------------ */
/*  0x63d8c  G_TryDoor                                                */
/* ------------------------------------------------------------------ */

void G_TryDoor(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    uint32_t moverFlags =
        ent->flags & DOOR_MOVER_STICKY_FLAG;

    (void)other;

    if (ent->s.apos.trType != TR_STATIONARY ||
        ent->s.pos.trType != TR_STATIONARY ||
        ent->activeState != 0) {
        return;
    }

    if (ent->doorLocked != 0) {
        G_PlaySoundAlias(ent, ent->doorSoundLocked);
        return;
    }

    Scr_AddEntity(activator);
    Scr_Notify(ent, scr_const_trigger, 1);

    if (ent->teamMaster != NULL &&
        (uint16_t)ent->teamName != 0 &&
        ent != ent->teamMaster) {
        ent->teamMaster->activeState = 1;
        if (moverFlags != 0) {
            ent->teamMaster->flags |= DOOR_MOVER_STICKY_FLAG;
        }
        Use_BinaryMover(ent->teamMaster, activator, activator);
        return;
    }

    ent->activeState = 1;
    if (moverFlags != 0) {
        ent->flags |= DOOR_MOVER_STICKY_FLAG;
    }
    Use_BinaryMover(ent, activator, activator);
}

/* ------------------------------------------------------------------ */
/*  0x63f01  SP_func_door                                             */
/* ------------------------------------------------------------------ */

void SP_func_door(gentity_t *ent)
{
    int locked;
    int health;
    float lip = DOOR_DEFAULT_LIP;
    vec3_t absDirection;
    vec3_t size;
    float moveDistance;
    vec3_t temp;

    DoorSetSounds(ent, 0);
    ent->moverBlocked = Blocked_Door;

    if (ent->maxSpeed == 0.0f) {
        ent->maxSpeed =
            DOOR_DEFAULT_SPEED;
    }
    if (ent->itemWait == 0.0f) {
        ent->itemWait = DOOR_DEFAULT_WAIT_SECONDS;
    }
    ent->itemWait *= DOOR_WAIT_SCALE;

    if (G_SpawnInt("key", DOOR_LOCKED_DEFAULT, &locked) == 0) {
        ent->doorLocked = 0;
    } else {
        ent->doorLocked = 1;
    }

    G_SpawnFloat("lip", "8", &lip);
    G_SpawnInt("dmg", DOOR_DMG_DEFAULT, &ent->damage);

    ent->moverPos1[0] = ent->currentOrigin[0];
    ent->moverPos1[1] = ent->currentOrigin[1];
    ent->moverPos1[2] = ent->currentOrigin[2];

    trap_SetBrushModel(ent);
    G_SetMovedir(ent->currentAngles,
                 ent->moverDir);

    absDirection[0] = fabs(ent->moverDir[0]);
    absDirection[1] = fabs(ent->moverDir[1]);
    absDirection[2] = fabs(ent->moverDir[2]);
    size[0] = ent->maxs[0] - ent->mins[0];
    size[1] = ent->maxs[1] - ent->mins[1];
    size[2] = ent->maxs[2] - ent->mins[2];
    /* Windows 0x3497c..0x349c6 keeps all dimensions and the Z+Y+X dot live;
     * the distance rounds to float before the vector multiply-add. */
    moveDistance =
        absDirection[0] * size[0] +
        absDirection[1] * size[1] +
        absDirection[2] * size[2] -
        lip;

    /* Each endpoint uses a live multiply-add and one float result store. */
    {
        float x = moveDistance * ent->moverDir[0];
        ent->moverPos2[0] = x + ent->moverPos1[0];
        ent->moverPos2[1] = ent->moverPos1[1] + moveDistance * ent->moverDir[1];
        ent->moverPos2[2] = ent->moverPos1[2] + moveDistance * ent->moverDir[2];
    }

    if ((ent->spawnflags & DOOR_SPAWNFLAG_START_OPEN) != 0) {
        temp[0] = ent->moverPos2[0];
        temp[1] = ent->moverPos2[1];
        temp[2] = ent->moverPos2[2];
        ent->moverPos2[0] = ent->currentOrigin[0];
        ent->moverPos2[1] = ent->currentOrigin[1];
        ent->moverPos2[2] = ent->currentOrigin[2];
        ent->moverPos1[0] = temp[0];
        ent->moverPos1[1] = temp[1];
        ent->moverPos1[2] = temp[2];

        if (ent->doorAltSpeed != 0.0f) {
            float speed =
                ent->maxSpeed;

            ent->maxSpeed =
                ent->doorAltSpeed;
            ent->doorAltSpeed = speed;
        }
        Door_reverse_sounds(ent);
    }

    if ((ent->spawnflags & DOOR_SPAWNFLAG_TOGGLE) != 0) {
        ent->flags |=
            DOOR_MOVER_HINT_FLAG;
    }

    InitMover(ent);

    if ((ent->flags &
         KEYED_MOVER_COMMAND_BLOCKED_FLAG) == 0) {
        G_SpawnInt("health", DOOR_HEALTH_DEFAULT, &health);
        if (health != 0) {
            ent->takeDamage = 1;
        }
    }

    ent->nextthink = (int32_t)(
        (uint32_t)level.time + KEYED_MOVER_FINISH_DELAY_MS);
    ent->think = finishSpawningKeyedMover;
}

/* ------------------------------------------------------------------ */
/*  0x642e7  Use_Static                                               */
/* ------------------------------------------------------------------ */

void Use_Static(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)other;
    (void)activator;

    if (ent->linkedState != 0) {
        trap_UnlinkEntity(ent);
    } else {
        trap_LinkEntity(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x64323  Static_Pain                                              */
/* ------------------------------------------------------------------ */

void Static_Pain(gentity_t *ent, gentity_t *attacker, int damage,
                 const float *point, int mod, const float *dir,
                 int hitLocation)
{
    (void)attacker;
    (void)damage;
    (void)point;
    (void)mod;
    (void)dir;
    (void)hitLocation;

    /* Windows 0x34b41..0x34b54 hoists the clock from both comparisons and
     * stores it as float before rand. */

    /* Both branches retain rand + delay + itemWait + 500 through comparison;
     * the period compiler merges their arithmetic after the separate calls. */
    if ((ent->spawnflags & STATIC_PAIN_DAMAGE_POINT_FLAG) != 0) {
        if (level.time > coduo_server_randrange(0, STATIC_PAIN_RANDOM_MS) + ent->concussiveFxEndTime +
                ent->itemWait + STATIC_PAIN_BASE_DELAY_MS) {
            vec3_t savedOrigin;

            ent->itemWait = (float)level.time;
            /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
            savedOrigin[0] = ent->currentOrigin[0];
            savedOrigin[1] = ent->currentOrigin[1];
            savedOrigin[2] = ent->currentOrigin[2];
            ent->currentOrigin[0] = ent->damagePoint[0];
            ent->currentOrigin[1] = ent->damagePoint[1];
            ent->currentOrigin[2] = ent->damagePoint[2];
            ent->currentOrigin[0] = savedOrigin[0];
            ent->currentOrigin[1] = savedOrigin[1];
            ent->currentOrigin[2] = savedOrigin[2];
        }
    } else if (level.time > coduo_server_randrange(0, STATIC_PAIN_RANDOM_MS) + ent->concussiveFxEndTime +
                   ent->itemWait + STATIC_PAIN_BASE_DELAY_MS) {
        ent->itemWait = (float)level.time;
    }
}

/* ------------------------------------------------------------------ */
/*  0x644ce  SP_func_leaky                                            */
/* ------------------------------------------------------------------ */

void SP_func_leaky(gentity_t *ent)
{
    trap_SetBrushModel(ent);
    trap_LinkEntity(ent);
    ent->s.pos.trType = TR_STATIONARY;
    ent->s.pos.trBase[0] = ent->currentOrigin[0];
    ent->s.pos.trBase[1] = ent->currentOrigin[1];
    ent->s.pos.trBase[2] = ent->currentOrigin[2];
}

/* ------------------------------------------------------------------ */
/*  0x64533  SP_func_static                                           */
/* ------------------------------------------------------------------ */

void SP_func_static(gentity_t *ent)
{
    int health;

    trap_SetBrushModel(ent);
    InitMover(ent);
    ent->s.pos.trBase[0] = ent->currentOrigin[0];
    ent->s.pos.trBase[1] = ent->currentOrigin[1];
    ent->s.pos.trBase[2] = ent->currentOrigin[2];
    ent->use = Use_Static;

    if ((ent->spawnflags & STATIC_SPAWNFLAG_START_UNLINKED) != 0) {
        trap_UnlinkEntity(ent);
    }

    if ((ent->flags & KEYED_MOVER_COMMAND_BLOCKED_FLAG) == 0) {
        G_SpawnInt("health", STATIC_HEALTH_DEFAULT, &health);
        if (health != 0) {
            ent->takeDamage = 1;
        }
    }

    if ((ent->spawnflags &
         (STATIC_SPAWNFLAG_PAIN_TIMER |
          STATIC_PAIN_DAMAGE_POINT_FLAG)) != 0) {
        float *painDelay =
            &ent->concussiveFxEndTime;

        ent->pain = Static_Pain;
        if (*painDelay == 0.0f) {
            *painDelay = STATIC_DEFAULT_PAIN_DELAY_MS;
        } else {
            *painDelay *= 1000.0f;
        }

        ent->takeDamage = 1;
        ent->health = STATIC_DEFAULT_HEALTH;
        if (ent->itemCount == 0) {
            ent->itemCount = STATIC_DEFAULT_ITEM_COUNT;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x646a0  Use_Func_Rotate                                          */
/* ------------------------------------------------------------------ */

void Use_Func_Rotate(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)other;
    (void)activator;

    if ((ent->spawnflags & FUNC_ROTATING_SPAWNFLAG_Z_AXIS) != 0) {
        ent->s.apos.trDelta[2] = ent->maxSpeed;
    } else if ((ent->spawnflags & FUNC_ROTATING_SPAWNFLAG_X_AXIS) != 0) {
        ent->s.apos.trDelta[0] = ent->maxSpeed;
    } else {
        ent->s.apos.trDelta[1] = ent->maxSpeed;
    }

    if ((ent->spawnflags & FUNC_ROTATING_SPAWNFLAG_START_UNLINKED) != 0) {
        ent->flags &=
            ~FUNC_ROTATING_UNLINKED_FLAG;
    }
    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x64739  SP_func_rotating                                         */
/* ------------------------------------------------------------------ */

void SP_func_rotating(gentity_t *ent)
{
    if (ent->maxSpeed == 0.0f) {
        ent->maxSpeed =
            FUNC_ROTATING_DEFAULT_SPEED;
    }

    ent->s.apos.trType = TR_LINEAR;

    if ((ent->spawnflags & FUNC_ROTATING_SPAWNFLAG_START_ON) != 0) {
        if ((ent->spawnflags & FUNC_ROTATING_SPAWNFLAG_Z_AXIS) != 0) {
            ent->s.apos.trDelta[2] = ent->maxSpeed;
        } else if ((ent->spawnflags &
                    FUNC_ROTATING_SPAWNFLAG_X_AXIS) != 0) {
            ent->s.apos.trDelta[0] = ent->maxSpeed;
        } else {
            ent->s.apos.trDelta[1] = ent->maxSpeed;
        }
    }

    if (ent->damage == 0) {
        ent->damage = FUNC_ROTATING_DEFAULT_DAMAGE;
    }

    trap_SetBrushModel(ent);
    InitMover(ent);
    ent->s.pos.trBase[0] = ent->currentOrigin[0];
    ent->s.pos.trBase[1] = ent->currentOrigin[1];
    ent->s.pos.trBase[2] = ent->currentOrigin[2];

    if ((ent->spawnflags & FUNC_ROTATING_SPAWNFLAG_START_UNLINKED) != 0) {
        ent->flags |=
            FUNC_ROTATING_UNLINKED_FLAG;
        trap_UnlinkEntity(ent);
    } else {
        trap_LinkEntity(ent);
    }
}

/* ------------------------------------------------------------------ */
/*  0x6487e  SP_func_bobbing                                          */
/* ------------------------------------------------------------------ */

void SP_func_bobbing(gentity_t *ent)
{
    float height;
    float phase;

    G_SpawnFloat("speed", FUNC_BOBBING_DEFAULT_SPEED,
                 &ent->maxSpeed);
    G_SpawnFloat("height", FUNC_BOBBING_DEFAULT_HEIGHT, &height);
    G_SpawnInt("dmg", FUNC_BOBBING_DEFAULT_DAMAGE, &ent->damage);
    G_SpawnFloat("phase", FUNC_BOBBING_DEFAULT_PHASE, &phase);

    trap_SetBrushModel(ent);
    InitMover(ent);
    ent->s.pos.trBase[0] = ent->currentOrigin[0];
    ent->s.pos.trBase[1] = ent->currentOrigin[1];
    ent->s.pos.trBase[2] = ent->currentOrigin[2];

    /* Windows 0x34eb8..0x34ef3 converts each live product through _ftol2. */
    ent->s.pos.trDuration = (int)(ent->maxSpeed * 1000.0f);
    ent->s.pos.trTime = (int)(ent->s.pos.trDuration * phase);
    ent->s.pos.trType = TR_SINE;

    if ((ent->spawnflags & FUNC_BOBBING_SPAWNFLAG_X_AXIS) != 0) {
        ent->s.pos.trDelta[0] = height;
    } else if ((ent->spawnflags & FUNC_BOBBING_SPAWNFLAG_Y_AXIS) != 0) {
        ent->s.pos.trDelta[1] = height;
    } else {
        ent->s.pos.trDelta[2] = height;
    }
}

/* ------------------------------------------------------------------ */
/*  0x649e9  SP_func_pendulum                                         */
/* ------------------------------------------------------------------ */

void SP_func_pendulum(gentity_t *ent)
{
    float speed;
    float phase;
    float length;
    float frequency;

    G_SpawnFloat("speed", FUNC_PENDULUM_DEFAULT_SPEED, &speed);
    G_SpawnInt("dmg", FUNC_PENDULUM_DEFAULT_DAMAGE, &ent->damage);
    G_SpawnFloat("phase", FUNC_PENDULUM_DEFAULT_PHASE, &phase);

    trap_SetBrushModel(ent);

    length = fabs(ent->mins[2]);
    if (length < FUNC_PENDULUM_MIN_LENGTH) {
        length = FUNC_PENDULUM_MIN_LENGTH;
    }

    /* Windows 0x34fda..0x34ff6 keeps the ratio, FSQRT, float-constant scaling
     * and duration quotient live until _ftol2; no intermediate stores. */
    frequency = (float)sqrt(g_gravity.value / (length * FUNC_PENDULUM_GRAVITY_SCALE)) * FUNC_PENDULUM_FREQ_SCALE;

    ent->s.pos.trDuration = (int)(1000.0f / frequency);
    InitMover(ent);
    ent->s.pos.trBase[0] = ent->currentOrigin[0];
    ent->s.pos.trBase[1] = ent->currentOrigin[1];
    ent->s.pos.trBase[2] = ent->currentOrigin[2];
    ent->s.apos.trBase[0] = ent->currentAngles[0];
    ent->s.apos.trBase[1] = ent->currentAngles[1];
    ent->s.apos.trBase[2] = ent->currentAngles[2];

    /* Windows retains the integer duration across InitMover, then converts
     * its live product with phase through _ftol2. */
    ent->s.apos.trDuration = (int)(1000.0f / frequency);
    ent->s.apos.trTime = (int)(ent->s.apos.trDuration * phase);
    ent->s.apos.trType = TR_SINE;
    ent->s.apos.trDelta[2] = speed;
}

/* ------------------------------------------------------------------ */
/*  0x64b99  SP_func_door_rotating                                    */
/* ------------------------------------------------------------------ */

void SP_func_door_rotating(gentity_t *ent)
{
    int locked;
    int health;
    float axisLength;

    if ((ent->spawnflags & FUNC_DOOR_ROTATING_SPAWNFLAG_START_OPEN) != 0) {
        ent->spawnflags |= FUNC_DOOR_ROTATING_SPAWNFLAG_TOGGLE;
    }
    ent->spawnflags &= ~FUNC_DOOR_ROTATING_SPAWNFLAG_NO_REACHED;

    DoorSetSounds(ent, 1);

    if (ent->maxSpeed == 0.0f) {
        ent->maxSpeed =
            FUNC_DOOR_ROTATING_DEFAULT_SPEED;
    }
    if (ent->doorYawOffset == 0.0f) {
        ent->doorYawOffset =
            FUNC_DOOR_ROTATING_DEFAULT_YAW;
    }
    if ((ent->spawnflags & FUNC_DOOR_ROTATING_SPAWNFLAG_REVERSE) != 0) {
        ent->doorYawOffset *= -1.0f;
    }
    if ((ent->spawnflags & FUNC_DOOR_ROTATING_SPAWNFLAG_TOGGLE) != 0) {
        ent->flags |=
            DOOR_MOVER_HINT_FLAG;
    }

    if (G_SpawnInt("key", FUNC_DOOR_ROTATING_LOCKED_DEFAULT,
                   &locked) == 0) {
        ent->doorLocked = 0;
    } else {
        ent->doorLocked = 1;
    }

    ent->damageDir[0] = ent->damageDir[1] = ent->damageDir[2] = 0.0f;
    if ((ent->spawnflags & FUNC_DOOR_ROTATING_SPAWNFLAG_AXIS_MASK) ==
        FUNC_DOOR_ROTATING_SPAWNFLAG_AXIS_MASK) {
        ent->damageDir[1] = 1.0f;
    } else if ((ent->spawnflags & FUNC_DOOR_ROTATING_SPAWNFLAG_Z_AXIS) != 0) {
        ent->damageDir[2] = 1.0f;
    } else if ((ent->spawnflags & FUNC_DOOR_ROTATING_SPAWNFLAG_X_AXIS) != 0) {
        ent->damageDir[0] = 1.0f;
    } else {
        ent->damageDir[1] = 1.0f;
    }

    /* Windows 0x35189..0x351b3 retains the square sum and FSQRT through the
     * comparison. The selected axis has one unit component. */
    axisLength = (float)sqrt((double)ent->damageDir[0] * (double)ent->damageDir[0] +
                             (double)ent->damageDir[1] * (double)ent->damageDir[1] +
                             (double)ent->damageDir[2] * (double)ent->damageDir[2]);
    if (axisLength > 1.0f) {
        G_Error(FUNC_DOOR_ROTATING_AXIS_ERROR);
        ent->damageDir[0] = ent->damageDir[2] = 0.0f;
        ent->damageDir[1] = 1.0f;
    }

    if (ent->itemWait == 0.0f) {
        ent->itemWait = FUNC_DOOR_ROTATING_DEFAULT_WAIT;
    }
    ent->itemWait *= FUNC_DOOR_ROTATING_WAIT_SCALE;

    trap_SetBrushModel(ent);
    InitMoverRotate(ent);

    if ((ent->flags &
         KEYED_MOVER_COMMAND_BLOCKED_FLAG) == 0) {
        G_SpawnInt("health", FUNC_DOOR_ROTATING_HEALTH_DEFAULT, &health);
        if (health != 0) {
            ent->takeDamage = 1;
        }
    }

    ent->nextthink = level.time + KEYED_MOVER_FINISH_DELAY_MS;
    ent->think = finishSpawningKeyedMover;
    ent->moverBlocked = Blocked_DoorRotate;
}

/* ------------------------------------------------------------------ */
/*  0x64ed2  use_trigger_use                                          */
/* ------------------------------------------------------------------ */

void use_trigger_use(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)activator;

    /* Windows 0x35280..0x352a1 keeps the integer clock live through the
     * comparison and addition, then stores the next use time as float. */
    if (ent->itemWait < level.time) {
        ent->itemWait = level.time + ent->concussiveFxEndTime;
        if (other->client == NULL) {
            if ((ent->spawnflags & TRIGGER_USE_SPAWNFLAG_TOGGLE) != 0) {
                ent->spawnflags &= ~TRIGGER_USE_SPAWNFLAG_TOGGLE;
            } else {
                ent->spawnflags |= TRIGGER_USE_SPAWNFLAG_TOGGLE;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x64f76  trigger_use                                              */
/* ------------------------------------------------------------------ */

void trigger_use(gentity_t *ent)
{
    const char *value;
    char hintString[MAX_STRING_CHARS];
    int index;

    trap_SetBrushModel(ent);
    trap_LinkEntity(ent);

    ent->s.pos.trType = TR_STATIONARY;
    ent->s.pos.trBase[0] = ent->currentOrigin[0];
    ent->s.pos.trBase[1] = ent->currentOrigin[1];
    ent->s.pos.trBase[2] = ent->currentOrigin[2];
    ent->scriptContents = TRIGGER_USE_ACTIVATE_CONTENTS;
    ent->svFlags = TRIGGER_SVFLAGS;
    ent->concussiveFxEndTime *= 1000.0f;
    ent->use = use_trigger_use;
    ent->s.cursorHint = CURSOR_HINT_ACTIVATE;

    if (G_SpawnString("cursorhint", "", &value) != 0) {
        if (Q_strcasecmp(value, "HINT_INHERIT") == 0) {
            ent->s.cursorHint = CURSOR_HINT_INHERIT;
        } else {
            for (index = 1; index < TRIGGER_USE_HINT_TABLE_LIMIT; index++) {
                if (Q_strcasecmp(value, hintStrings[index]) == 0) {
                    ent->s.cursorHint = (cursorHint_t)index;
                    break;
                }
            }
        }
    }

    ent->s.hintStringIndex = TRIGGER_USE_HINTSTRING_INHERIT;
    if (G_SpawnString("hintstring", "", &value) != 0) {
        for (index = 0; index < TRIGGER_USE_HINTSTRING_LIMIT; index++) {
            trap_GetConfigstring(CS_HINTSTRINGS + (int)index,
                                 hintString,
                                 MAX_STRING_CHARS);
            if (hintString[0] == '\0') {
                trap_SetConfigstring(CS_HINTSTRINGS + (int)index,
                                     value);
                ent->s.hintStringIndex = (unsigned char)index;
                break;
            }
            if (strcmp(value, hintString) == 0) {
                ent->s.hintStringIndex = (unsigned char)index;
                break;
            }
        }
        if (index == TRIGGER_USE_HINTSTRING_LIMIT) {
            Com_Error(ERR_DROP, TRIGGER_USE_HINTSTRING_LIMIT_ERROR,
                      TRIGGER_USE_HINTSTRING_LIMIT);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x651ac G_Activate                                                */
/* ------------------------------------------------------------------ */

void G_Activate(gentity_t *ent, gentity_t *activator)
{
    if (ent->s.apos.trType != TR_STATIONARY ||
        ent->s.pos.trType != TR_STATIONARY ||
        ent->activeState != 0 ||
        ent->doorLocked != 0) {
        return;
    }

    if (ent->teamMaster != NULL &&
        (uint16_t)ent->teamName != 0 &&
        ent != ent->teamMaster) {
        ent->teamMaster->activeState = 1;
        Use_BinaryMover(ent->teamMaster, activator, activator);
        return;
    }

    ent->activeState = 1;
    Use_BinaryMover(ent, activator, activator);
}
