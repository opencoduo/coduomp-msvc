/*
 * Retail game g_missile translation unit (0x2002fa80..0x20031b30): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "math/vector_macros.h"
#include "recovered_game.h"
#include "g_public.h"
#include "game_globals.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "level_locals.h"
#include "scr_vm.h"
#include "reference_crt.h"

/* ---- declarations of the former missile.c ---- */
#pragma intrinsic(fabs)

void G_MissileLandAngles(gentity_t *ent, trace_t *trace, float *angles,
                         int forceAngles);
int G_BounceMissile(gentity_t *ent, trace_t *trace);
void G_MissileImpact(gentity_t *ent, trace_t *trace, float *dir);

#define MISSILE_WATER_CONTENTS CONTENTS_WATER
#define MISSILE_OWNER_TRACE_CONTENTS CONTENTS_BODY
#define MISSILE_CLIPMASK 0x02802091u
#define MISSILE_BOUNCE_FLAGS 0x03000000u
#define MISSILE_NORMAL_BOUNCE_FLAG 0x01000000u
#define MISSILE_LOW_BOUNCE_FLAG 0x02000000u
#define MISSILE_OWNER_LEAVE_BOUNDS_FLAG 0x00002000u
#define MISSILE_VEHICLE_HIT_S_FLAG 0x00100000u
#define GRENADE_BOUNCE_FLAGS 0x03000000u
#define MISSILE_STOP_SPEED 20.0f
#define MISSILE_MIN_MOVE_DISTANCE 0.001f
#define MISSILE_WATER_TRACE_VERTICAL_SPEED 30.0 /* original float64 0x403e000000000000 */
#define MISSILE_GROUND_TRACE_DEPTH 16.0f
#define MISSILE_WATER_SURFACE_TRACE_HEIGHT 500.0f
#define MISSILE_SPLASH_TRACE_OFFSET 10.0f
#define MISSILE_IMPACT_TRACE_OFFSET 4.0f
#define MISSILE_BOUNCE_EVENT_SPEED_DELTA 100.0f
#define GENTITY_OVERLAP_LINKED_ENTITY_FLAG 0x10000u
#define GRENADE_DEFAULT_FUSE_MS 2500
#define GRENADE_OWNER_LEAVE_DELAY_MS 500
#define GRENADE_OWNER_LEAVE_RECHECK_MS 100
#define GRENADE_OWNER_LEAVE_SVFLAGS_MASK 0xfffffff9u
#define MISSILE_EXPLODED_LIFETIME_MS 15000
#define MISSILE_TRAJECTORY_BACKDATE_MS 50
#define MISSILE_DIE_DELAY_MS 10
#define ROCKET_LIFETIME_MS 15000
#define CONCUSSIVE_THINK_INTERVAL_MS 100
#define CONCUSSIVE_LIFETIME_MS 500.0f
#define DYNA_SINK_FREE_INTERVAL_MS 100
#define DYNA_SINK_INTERVAL_MS 50
#define GRENADE_DIE_THINK_MS 100
#define ARTILLERY_DROP_SVFLAGS 0x88u
#define ARTILLERY_PENDING_SVFLAGS 1u
#define ARTILLERY_DROP_LIFETIME_MS 15000
#define ARTILLERY_BARRAGE_THINK_MS 50
#define ARTILLERY_BARRAGE_WARNING_DELAY_MS 250
#define ARTILLERY_BARRAGE_FIRE_DELAY_MS 1750
#define ARTILLERY_FALL_HEIGHT 1000.0f
#define MISSILE_LAUNCH_S_FLAG 0x00008000u
#define PROJECTILE_EXPLOSION_TYPE_SMOKE 1


/* ------------------------------------------------------------------ */
/*  0x5db67  G_MissileImpact                                          */
/* ------------------------------------------------------------------ */

/*
 * Handle missile collision with world or entity.
 *
 * Processes missile impact including:
 *  - Bounce logic for non-damage missiles
 *  - Damage calculation with falloff
 *  - Radius damage for explosive missiles
 *  - Impact events and effects
 *  - Hit tracking for accuracy
 *
 * RECOVERED(UO-GAME-UNK-0157): The trace result structure layout is
 * recovered. Field names/types are inferred from missile usage patterns.
 */
void G_Damage(gentity_t *target, gentity_t *inflictor, gentity_t *attacker,
                     const float *dir, const float *point, int damage, int flags,
                     int meansOfDeath, int hitLocation);
void G_CheckHitTriggerDamage(gentity_t *trigger, const float *start,
                                    const float *end, int damage, int mod);

/* Functions used before their definition in retail order. */
gentity_t *fire_artillery(gentity_t *self, float *origin, int delay);


/* ------------------------------------------------------------------ */
/*  0x5d444  G_MissileLandAngles                                      */
/* ------------------------------------------------------------------ */

void G_MissileLandAngles(gentity_t *ent, trace_t *trace, float *angles,
                         int forceAngles)
{
    int impactTime;

    impactTime = level.previousTime + (int)((level.time - level.previousTime) * trace->fraction);
    BG_EvaluateTrajectory(&ent->s.apos, impactTime, angles);

    if (trace->normal[2] > 0.1f) {
        float landPitch;
        float pitchDelta;
        float pitchDeltaAbs;

        landPitch = PitchForYawOnNormal(angles[1], trace->normal);
        pitchDelta = AngleSubtract(landPitch, angles[0]);
        pitchDeltaAbs = fabs((double)pitchDelta);

        if (forceAngles == 0) {
            ent->s.apos.trBase[0] = angles[0];
            ent->s.apos.trBase[1] = angles[1];
            ent->s.apos.trBase[2] = angles[2];
            ent->s.apos.trTime = impactTime;
            /* 0x5d5a3/0x5d5de: the 0.3/0.85 constants are DWORD float
             * loads (.rodata 0xa1778 = 0.3f, 0xa177c = 0.85f), not long
             * double literals; the arithmetic itself stays 80-bit. */
            if (pitchDeltaAbs < 80.0f) {
                ent->s.apos.trDelta[0] =
                    ((float)rand() / 32768.0f * 0.3f + 0.85f) * ent->s.apos.trDelta[0] * -1.0f;
            } else {
                ent->s.apos.trDelta[0] =
                    ((float)rand() / 32768.0f * 0.3f + 0.85f) * ent->s.apos.trDelta[0];
            }
        }

        angles[0] = AngleNormalize180(angles[0]);
        if (forceAngles != 0 || pitchDeltaAbs < 45.0f) {
            if (fabs((double)angles[0]) > 90.0) {
                angles[0] = AngleNormalize360(landPitch + 180.0f);
            } else {
                angles[0] = AngleNormalize360(landPitch);
            }
        } else if (pitchDeltaAbs < 80.0f) {
            angles[0] = AngleNormalize360(angles[0] + pitchDelta * 0.25f);
        } else {
            angles[0] = AngleNormalize360(angles[0]);
        }
    } else if (forceAngles == 0) {
        /* 0x5d6c8: fild feeds the add directly; the only rounding is the
         * float argument store (value-identical either way: the int is
         * 7-bit, but keep the structure faithful). */
        ent->s.apos.trDelta[0] =
            AngleNormalize360((float)((rand() & 0x7f) - 0x3f) +
                              ent->s.apos.trDelta[0]);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5d6e5  G_BounceMissile                                          */
/* ------------------------------------------------------------------ */

int G_BounceMissile(gentity_t *ent, trace_t *trace)
{
    vec3_t velocity;
    vec3_t delta;
    float dot;
    vec3_t nudge;
    int pointContents;
    int impactTime;

    pointContents = trap_PointContents(ent->currentOrigin, PASS_ENTITY_NONE,
                                       MISSILE_WATER_CONTENTS);
    impactTime = level.previousTime + (int)((level.time - level.previousTime) * trace->fraction);
    BG_EvaluateTrajectoryDelta(&ent->s.pos, impactTime, velocity);

    dot = -2.0f * (velocity[0] * trace->normal[0] +
                   velocity[1] * trace->normal[1] +
                   velocity[2] * trace->normal[2]);

    ent->s.pos.trDelta[0] = velocity[0] + dot * trace->normal[0];
    ent->s.pos.trDelta[1] = velocity[1] + dot * trace->normal[1];
    ent->s.pos.trDelta[2] = velocity[2] + dot * trace->normal[2];

    if (trace->normal[2] > 0.7f) {
        ent->s.groundEntityNum = trace->entityNum;
    }

    if ((ent->s.eFlags & MISSILE_LOW_BOUNCE_FLAG) != 0) {
        if (pointContents != 0 || (trace->contents & CONTENTS_BODY) != 0) {
            ent->s.pos.trDelta[0] *= 0.1f;
            ent->s.pos.trDelta[1] *= 0.1f;
            ent->s.pos.trDelta[2] *= 0.1f;
        } else if ((ent->s.eFlags & MISSILE_NORMAL_BOUNCE_FLAG) != 0) {
            ent->s.pos.trDelta[0] *= 0.4f;
            ent->s.pos.trDelta[1] *= 0.4f;
            ent->s.pos.trDelta[2] *= 0.4f;
        } else {
            ent->s.pos.trDelta[0] *= 0.4f;
            ent->s.pos.trDelta[1] *= 0.4f;
            ent->s.pos.trDelta[2] *= 0.4f;
        }

        /* 0x5d91c: this second compare loads a QWORD double 0.7 (.rodata
         * 0xa17a8), unlike the float 0.7f compare at 0x5d804 above. */
        if (trace->normal[2] > 0.7) {
            float speed;

            speed = (float)sqrt((double)(ent->s.pos.trDelta[0] *
                                         ent->s.pos.trDelta[0] +
                                         ent->s.pos.trDelta[1] *
                                         ent->s.pos.trDelta[1] +
                                         ent->s.pos.trDelta[2] *
                                         ent->s.pos.trDelta[2]));
            if (speed < MISSILE_STOP_SPEED) {
                vec3_t angles;

                G_SetOrigin(ent, ent->currentOrigin);
                G_MissileLandAngles(ent, trace, angles, qtrue);
                G_SetAngle(ent, angles);
                return qfalse;
            }
        }
    }

    nudge[0] = trace->normal[0] * 0.1f;
    nudge[1] = trace->normal[1] * 0.1f;
    nudge[2] = trace->normal[2] * 0.1f;
    if (nudge[2] > 0.0f) {
        nudge[2] = 0.0f;
    }

    ent->currentOrigin[0] += nudge[0];
    ent->currentOrigin[1] += nudge[1];
    ent->currentOrigin[2] += nudge[2];
    ent->s.pos.trBase[0] = ent->currentOrigin[0];
    ent->s.pos.trBase[1] = ent->currentOrigin[1];
    ent->s.pos.trBase[2] = ent->currentOrigin[2];
    ent->s.pos.trTime = level.time;

    {
        vec3_t landAngles;

        G_MissileLandAngles(ent, trace, landAngles, qfalse);
        ent->s.apos.trBase[0] = landAngles[0];
        ent->s.apos.trBase[1] = landAngles[1];
        ent->s.apos.trBase[2] = landAngles[2];
    }
    ent->s.apos.trTime = level.time;

    if (pointContents == 0) {
        delta[0] = ent->s.pos.trDelta[0] - velocity[0];
        delta[1] = ent->s.pos.trDelta[1] - velocity[1];
        delta[2] = ent->s.pos.trDelta[2] - velocity[2];
        if ((float)sqrt((double)(delta[0] * delta[0] +
                                 delta[1] * delta[1] +
                                 delta[2] * delta[2])) >
            MISSILE_BOUNCE_EVENT_SPEED_DELTA) {
            return qtrue;
        }
    }

    return qfalse;
}

void G_MissileImpact(gentity_t *ent, trace_t *trace, float *dir)
{
    weaponInfo_t *weaponInfo;
    gentity_t *other;
    gentity_t *attacker;
    gentity_t *inflictor;
    float distance;
    float damage;
    vec3_t velocity;
    float speed;
    int hitLogged;
    int surfaceType;
    int isVehicle;

    (void)dir;  /* Parameter not used in original code */













    hitLogged = 0;
    weaponInfo = (weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);
    other = &g_entities[trace->entityNum];
    attacker = NULL;
    inflictor = NULL;

    /* Handle non-damage missile (bounce only) */
    if (!other->takeDamage &&
        (ent->s.eFlags & MISSILE_BOUNCE_FLAGS) != 0) {
        if (G_BounceMissile(ent, trace) != qfalse &&
            trace->startsolid == 0 &&
            ent->scriptClassname != scr_const_no_bounce_missile) {
            if (ent->scriptClassname == scr_const_flamebarrel) {
                G_AddEvent(ent, EV_FLAMEBARREL_BOUNCE, 0);
            } else {
                G_AddEvent(ent, EV_GRENADE_BOUNCE,
                           (trace->surfaceFlags &
                            (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >>
                               SURFACE_TYPE_SHIFT);
            }
        }
        return;
    }

    /* Determine inflictor and attacker entities */
    if (ent->passEntityNum != ENTITYNUM_NONE) {
        attacker = &g_entities[ent->passEntityNum];
        inflictor = ent;
        if (attacker->s.eType == ET_TURRET &&
            attacker->passEntityNum != ENTITYNUM_NONE) {
            inflictor = attacker;
            attacker = &g_entities[attacker->passEntityNum];
        } else if (attacker->s.eType == ET_VEHICLE &&
                   ent->parentEntityNum != ENTITYNUM_NONE) {
            inflictor = attacker;
            attacker = &g_entities[ent->parentEntityNum];
        }
    }

    /* Calculate damage with falloff */
    if (other->takeDamage) {
        if (ent->damage != 0) {
            distance = VectorDistance(ent->s.pos.trBase, ent->currentOrigin);
            if (weaponInfo != NULL) {
                damage = Damage_Falloff(distance, (float)ent->damage,
                                       (float)weaponInfo->damageFalloffMinDamagePercent,
                                       weaponInfo->damageFalloffMinRange,
                                       weaponInfo->damageFalloffMaxRange);
            } else {
                damage = (float)ent->damage;
            }
            if (damage > 0.0f) {
                if (LogAccuracyHit(other, &g_entities[ent->passEntityNum]) != 0) {
                    hitLogged = 1;
                }
                BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, velocity);
                speed = (float)sqrt((double)(velocity[0] * velocity[0] +
                                            velocity[1] * velocity[1] +
                                            velocity[2] * velocity[2]));
                if (speed == 0.0f) {
                    velocity[2] = 1.0f;
                }
                G_Damage(other, inflictor, attacker, velocity, ent->currentOrigin,
                         (int)damage, 0, ent->methodOfDeath, 0);
            }
        } else {
            G_BounceMissile(ent, trace);
            return;
        }
    }

    /* Check for trigger damage */
    if (ent->damage != 0) {
        G_CheckHitTriggerDamage(attacker ? attacker : &g_entities[ENTITYNUM_WORLD], ent->currentOrigin, trace->endpos,
                               ent->damage, ent->methodOfDeath);
    }

    /* Determine impact event type */
    isVehicle = (hitLogged != 0 || trace->partName != 0) ? 1 : 0;
    G_AddEvent(ent, isVehicle ? EV_PROJECTILE_EXPLODE_NOMARKS : EV_PROJECTILE_EXPLODE, DirToByte(trace->normal));
    ent->skipTypeDispatch = 1;

    /* Determine surface type */
    surfaceType = trap_PointContents(ent->currentOrigin, PASS_ENTITY_NONE,
                                     MISSILE_WATER_CONTENTS);
    if (surfaceType != 0) {
        ent->s.surfType = SURFACE_TYPE_WATER;
    } else {
        ent->s.surfType =
            (trace->surfaceFlags &
             (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >>
            SURFACE_TYPE_SHIFT;
    }

    /* Store weapon-specific data */
    weaponInfo = (weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);
    ent->s.hintStringIndex = weaponInfo->projectileExplosionType;

    /* Mark if hit a vehicle */
    if (other != NULL && other->s.eType == ET_VEHICLE) {
        ent->s.eFlags |= MISSILE_VEHICLE_HIT_S_FLAG;
    }

    /* Update position and handle radius damage */
    ent->s.eType = ET_GENERAL;
    SnapVectorTowards(trace->endpos, ent->s.pos.trBase);
    G_SetOrigin(ent, trace->endpos);

    if (ent->splashDamage != 0) {
        vec3_t splashOrigin;
        vec3_t splashEnd;

        VectorCopy(trace->endpos, splashOrigin);
        splashEnd[0] = splashOrigin[0] + trace->normal[0] * MISSILE_IMPACT_TRACE_OFFSET;
        splashEnd[1] = splashOrigin[1] + trace->normal[1] * MISSILE_IMPACT_TRACE_OFFSET;
        splashEnd[2] = splashOrigin[2] + trace->normal[2] * MISSILE_IMPACT_TRACE_OFFSET;

        trap_Trace(trace, splashOrigin, vec3_origin, vec3_origin,
                   splashEnd, ent->s.number,
                   MASK_GRENADE_TRACE);

        G_RadiusDamage(trace->endpos, inflictor ? inflictor : ent, attacker,
                       (float)ent->splashDamage, (float)ent->splashMinDamage,
                       (float)ent->splashRadius, other,
                       ent->splashMethodOfDeath);
    }

    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5e1c8  Concussive_think                                         */
/* ------------------------------------------------------------------ */

void Concussive_think(gentity_t *ent)
{
    /* 0x5e1dd: level.time is fild'd straight into the compare with no
     * float-rounding store, so no (float) cast of level.time here. */
    if (ent->concussiveFxEndTime < level.time) {
        ent->think = G_FreeEntity;
    }
    ent->nextthink = level.time + CONCUSSIVE_THINK_INTERVAL_MS;
}

/* ------------------------------------------------------------------ */
/*  0x5e221  Concussive_fx                                            */
/* ------------------------------------------------------------------ */

void Concussive_fx(float *origin)
{
    gentity_t *ent;

    ent = G_Spawn();
    ent->currentOrigin[0] = origin[0];
    ent->currentOrigin[1] = origin[1];
    ent->currentOrigin[2] = origin[2];
    ent->think = Concussive_think;
    ent->nextthink = level.time + CONCUSSIVE_THINK_INTERVAL_MS;
    /* 0x5e29b: fild level.time feeds the add directly (one rounding at
     * the final store), so level.time is not rounded to float first. */
    ent->concussiveFxEndTime = level.time + CONCUSSIVE_LIFETIME_MS;
}

/* ------------------------------------------------------------------ */
/*  0x5e2b5  G_ExplodeMissile                                         */
/* ------------------------------------------------------------------ */

void G_ExplodeMissile(gentity_t *ent)
{
    gentity_t *attacker;
    trace_t trace;
    vec3_t origin;
    vec3_t end;
    int byteDir;
    const weaponInfo_t *weaponInfo;

    attacker = NULL;
    if (ent->passEntityNum == ENTITYNUM_NONE) {
        ent->passEntityNum = ent->parentEntityNum;
    }
    if (ent->entityRef != NULL) {
        attacker = ent->entityRef;
        if (attacker->s.eType == ET_TURRET && attacker->passEntityNum != ENTITYNUM_NONE) {
            attacker = &g_entities[attacker->passEntityNum];
        }
    }

    BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
    origin[0] = (int)origin[0];
    origin[1] = (int)origin[1];
    origin[2] = (int)origin[2];
    G_SetOrigin(ent, origin);

    ent->s.eType = ET_GENERAL;
    ent->s.eFlags |= EF_NODRAW;
    ent->flags |= FL_NOCLIENT;
    ent->svFlags |= SVF_LOOPED_FX;
    ent->scriptContents = 0;

    if (ent->scriptClassname == scr_const_flamebarrel) {
        ent->skipTypeDispatch = 1;
        trap_LinkEntity(ent);
        return;
    }

    end[0] = ent->currentOrigin[0];
    end[1] = ent->currentOrigin[1];
    end[2] = ent->currentOrigin[2] - MISSILE_GROUND_TRACE_DEPTH;
    trap_Trace(&trace, ent->currentOrigin, vec3_origin, vec3_origin, end,
               ent->s.number, MASK_GRENADE_TRACE);

    byteDir = DirToByte(trace.normal);
    G_AddEvent(ent, EV_PROJECTILE_EXPLODE, byteDir);

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);
    ent->s.hintStringIndex = weaponInfo->projectileExplosionType;

    if (trap_PointContents(ent->currentOrigin, PASS_ENTITY_NONE,
                           MISSILE_WATER_CONTENTS) != 0) {
        vec3_t waterStart;
        waterStart[0] = ent->currentOrigin[0];
        waterStart[1] = ent->currentOrigin[1];
        waterStart[2] = ent->currentOrigin[2] +
                       MISSILE_WATER_SURFACE_TRACE_HEIGHT;
        trap_Trace(&trace, waterStart, vec3_origin, vec3_origin, end,
                   ent->s.number, MISSILE_WATER_CONTENTS);
        if (trace.fraction < 1.0f) {
            G_SetOrigin(ent, trace.endpos);
        }
        ent->s.surfType = SURFACE_TYPE_WATER;
    } else {
        ent->s.surfType =
            (trace.surfaceFlags &
             (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >>
            SURFACE_TYPE_SHIFT;
    }

    ent->skipTypeDispatch = 1;
    if (ent->splashDamage != 0) {
        vec3_t splashOrigin;
        vec3_t splashEnd;
        splashOrigin[0] = ent->currentOrigin[0];
        splashOrigin[1] = ent->currentOrigin[1];
        splashOrigin[2] = ent->currentOrigin[2];
        /* Win32 0x30679..0x306c9 copies X/Y unchanged and adds only to Z.
         * The period compiler folds these two zero additions, preserving
         * the input signs rather than evaluating an FADD with zero. */
        splashEnd[0] = splashOrigin[0] + 0.0f;
        splashEnd[1] = splashOrigin[1] + 0.0f;
        splashEnd[2] = splashOrigin[2] + MISSILE_SPLASH_TRACE_OFFSET;
        trap_Trace(&trace, splashOrigin, vec3_origin, vec3_origin,
                   splashEnd, ent->s.number,
                   MASK_GRENADE_TRACE);
        G_RadiusDamage(trace.endpos, ent, attacker, (float)ent->splashDamage,
                       (float)ent->splashMinDamage, (float)ent->splashRadius,
                       ent, ent->splashMethodOfDeath);
    }

    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5e7b5  G_BarrageThink                                           */
/* ------------------------------------------------------------------ */

void G_BarrageThink(gentity_t *ent)
{
    const weaponInfo_t *weaponInfo;
    gentity_t *tempEnt;
    vec3_t angles;
    vec3_t forward;
    vec3_t origin;
    int delay;

    angles[0] = 0.0f;
    angles[1] = 0.0f;
    angles[2] = 0.0f;

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);
    ent->nextthink += ARTILLERY_BARRAGE_THINK_MS;

    if (ent->itemCount < weaponInfo->artilleryBarrageCount &&
        ent->splashDamage < level.time) {
        ++ent->itemCount;
        delay = irand(weaponInfo->artilleryBarrageDelayMin,
                      weaponInfo->artilleryBarrageDelayMax);
        /* Win32 0x307aa..0x307c4 stores both signed inputs as float before
         * the half-delay multiplication and addition; the sum stays live
         * until the native integer conversion. */
        ent->splashDamage = (int)((float)delay * 0.5f + (float)ent->splashDamage);
        tempEnt = G_TempEntity(ent->currentOrigin,
                               EV_PROJECTILE_LAUNCH);
        tempEnt->s.tempEffectId = weaponInfo->projectileExplosionType;
    }

    if (ent->droppedClipCount < weaponInfo->artilleryBarrageCount &&
        ent->splashMinDamage < level.time) {
        ++ent->droppedClipCount;
        delay = irand(weaponInfo->artilleryBarrageDelayMin,
                      weaponInfo->artilleryBarrageDelayMax);
        ent->splashMinDamage += delay;

        angles[1] = (float)irand(0, 360);
        AngleVectors(angles, forward, NULL, NULL);

        origin[0] = ent->currentOrigin[0] + (float)weaponInfo->artilleryBarrageSpread * ((float)rand() / 32768.0f * 2.0f - 1.0f) * forward[0];
        origin[1] = ent->currentOrigin[1] + (float)weaponInfo->artilleryBarrageSpread * ((float)rand() / 32768.0f * 2.0f - 1.0f) * forward[1];
        origin[2] = ent->currentOrigin[2] + (float)weaponInfo->artilleryBarrageSpread * ((float)rand() / 32768.0f * 2.0f - 1.0f) * forward[2];

        tempEnt = G_TempEntity(origin, EV_PROJECTILE_INCOMING);
        tempEnt->s.tempEffectId = weaponInfo->projectileExplosionType;

        origin[2] += ARTILLERY_FALL_HEIGHT;
        fire_artillery(ent, origin, ARTILLERY_BARRAGE_FIRE_DELAY_MS);
    }

    if (ent->itemCount >= weaponInfo->artilleryBarrageCount &&
        ent->droppedClipCount >= weaponInfo->artilleryBarrageCount) {
        ent->think = G_FreeEntity;
    }
}

/* ------------------------------------------------------------------ */
/*  0x5eabe  G_DropArtillery                                          */
/* ------------------------------------------------------------------ */

void G_DropArtillery(gentity_t *ent)
{
    ent->nextthink = level.time + ARTILLERY_DROP_LIFETIME_MS;
    ent->think = G_ExplodeMissile;
    ent->svFlags = ARTILLERY_DROP_SVFLAGS;
    ent->s.pos.trType = TR_GRAVITY;
    ent->s.pos.trTime = level.time - MISSILE_TRAJECTORY_BACKDATE_MS;
}

/* ------------------------------------------------------------------ */
/*  0x5eb25  G_MissileDie                                             */
/* ------------------------------------------------------------------ */

void G_MissileDie(gentity_t *ent, gentity_t *inflictor, gentity_t *attacker,
                  int damage, int mod, int weapon, const float *dir,
                  int hitLocation)
{
    (void)attacker;
    (void)damage;
    (void)mod;
    (void)weapon;
    (void)dir;
    (void)hitLocation;

    if (inflictor != ent) {
        ent->takeDamage = 0;
        ent->think = G_ExplodeMissile;
        ent->nextthink = (int32_t)(
            (uint32_t)level.time + (uint32_t)MISSILE_DIE_DELAY_MS);
    }
}

/* ------------------------------------------------------------------ */
/*  0x5eb72  G_ExplodeSmokeGrenade                                    */
/* ------------------------------------------------------------------ */

void G_ExplodeSmokeGrenade(gentity_t *ent)
{
    trace_t trace;
    vec3_t origin;
    vec3_t end;
    int byteDir;
    const weaponInfo_t *weaponInfo;

    if (ent->passEntityNum == ENTITYNUM_NONE) {
        ent->passEntityNum = ent->parentEntityNum;
    }

    BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
    origin[0] = (int)origin[0];
    origin[1] = (int)origin[1];
    origin[2] = (int)origin[2];

    ent->nextthink = level.time + MISSILE_EXPLODED_LIFETIME_MS;
    ent->think = G_FreeEntity;

    end[0] = ent->currentOrigin[0];
    end[1] = ent->currentOrigin[1];
    end[2] = ent->currentOrigin[2] - MISSILE_GROUND_TRACE_DEPTH;
    trap_Trace(&trace, ent->currentOrigin, vec3_origin, vec3_origin, end,
               ent->s.number, MASK_GRENADE_TRACE);

    byteDir = DirToByte(trace.normal);
    G_AddEvent(ent, EV_PROJECTILE_EXPLODE, byteDir);

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);
    ent->s.hintStringIndex = weaponInfo->projectileExplosionType;

    if (trap_PointContents(ent->currentOrigin, PASS_ENTITY_NONE,
                           MISSILE_WATER_CONTENTS) != 0) {
        ent->s.surfType = SURFACE_TYPE_WATER;
    } else {
        ent->s.surfType =
            (trace.surfaceFlags &
             (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >>
            SURFACE_TYPE_SHIFT;
    }

    trap_LinkEntity(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5edae  G_MissileTrace                                           */
/* ------------------------------------------------------------------ */

/*
 * Perform a trace for missile movement.
 *
 * Wrapper around trap_LocationalTrace that handles special cases:
 * - If startsolid and trace hit something, reset fraction to 0 and
 *   compute normalized direction from start to end
 * - If startsolid but trace didn't hit anything, set fraction to 1.0
 *
 * RECOVERED(UO-GAME-UNK-0151): The trace result structure layout is
 * recovered. Field names/types are inferred from usage patterns.
 */
void G_MissileTrace(trace_t *trace, float *start, float *end,
                    int passEntityNum, int contentMask)
{
    vec3_t dir;

    trap_LocationalTrace(trace, start, end, passEntityNum, contentMask, bulletPriorityMap);

    if (trace->startsolid == 0 ||
        (trace->contents & CONTENTS_SKY) == 0) {
        if (trace->startsolid != 0) {
            trace->fraction = 0.0f;
            dir[0] = start[0] - end[0];
            dir[1] = start[1] - end[1];
            dir[2] = start[2] - end[2];
            VectorNormalize2(dir, trace->normal);
        }
    } else {
        trace->startsolid = 0;
        trace->fraction = 1.0f;
    }
}

/* ------------------------------------------------------------------ */
/*  0x5ee7d  G_RunMissile                                             */
/* ------------------------------------------------------------------ */

/*
 * Per-frame update for missile entities (type 4).
 *
 * Simulates missile movement by:
 *  1. Pre-trace: adjust Z by -1.5 and trace to detect immediate collision
 *  2. Evaluate trajectory to get new position
 *  3. Compute movement direction and normalize
 *  4. Perform main trace (with water splash check if needed)
 *  5. Handle surface effects (splashes, temp entities)
 *  6. Adjust trace normal for bounce flag
 *  7. Special grenade-vs-linked-entity handling
 *  8. Update position and link entity
 *  9. Handle impact or ground touch
 * 10. Call G_RunThink for think function execution
 *
 * RECOVERED(UO-GAME-UNK-0152): Many field offsets in the entity struct
 * are used without clear semantic names. The trajectory data is at
 * ent+0x0c (12 bytes), currentOrigin at +0x13c, and various missile-
 * specific fields are scattered throughout the entity struct.
 */
void G_RunMissile(gentity_t *ent)
{
    trace_t trace;
    vec3_t startOrigin;
    vec3_t endOrigin;
    vec3_t dir;
    float magnitude;
    weaponInfo_t *weaponInfo;
    gentity_t *tempEnt;
    int byteDir;

    /* Pre-trace: adjust Z down by 1.5 and check for immediate collision */
    if (ent->s.pos.trType == TR_STATIONARY &&
        ent->s.groundEntityNum != ENTITYNUM_WORLD) {
        endOrigin[0] = ent->currentOrigin[0];
        endOrigin[1] = ent->currentOrigin[1];
        endOrigin[2] = ent->currentOrigin[2] - 1.5f;
        G_MissileTrace(&trace, ent->currentOrigin, endOrigin,
                       ent->passEntityNum, ent->clipmask);
        if (trace.fraction == 1.0f) {
            ent->s.pos.trType = TR_GRAVITY;
            ent->s.pos.trTime = level.time;
            ent->s.pos.trDuration = 0;
            ent->s.pos.trBase[0] = ent->currentOrigin[0];
            ent->s.pos.trBase[1] = ent->currentOrigin[1];
            ent->s.pos.trBase[2] = ent->currentOrigin[2];
            ent->s.pos.trDelta[0] = ent->s.pos.trDelta[1] = ent->s.pos.trDelta[2] = 0.0f;
        }
    }

    /* Save pre-trajectory origin */
    startOrigin[0] = ent->currentOrigin[0];
    startOrigin[1] = ent->currentOrigin[1];
    startOrigin[2] = ent->currentOrigin[2];

    /* Evaluate trajectory to get new position */
    BG_EvaluateTrajectory(&ent->s.pos, level.time, endOrigin);

    /* Compute movement direction */
    dir[0] = endOrigin[0] - ent->currentOrigin[0];
    dir[1] = endOrigin[1] - ent->currentOrigin[1];
    dir[2] = endOrigin[2] - ent->currentOrigin[2];
    magnitude = VectorNormalize(dir);

    /* Early exit if no movement */
    if (magnitude < MISSILE_MIN_MOVE_DISTANCE) {
        G_RunThink(ent);
        return;
    }

    /* Main trace: check for water splash if velocity is low */
    if (!(fabs((double)ent->s.pos.trDelta[2]) >
          MISSILE_WATER_TRACE_VERTICAL_SPEED) ||
        trap_PointContents(ent->currentOrigin, PASS_ENTITY_NONE,
                           MISSILE_WATER_CONTENTS) != 0) {
        G_MissileTrace(&trace, ent->currentOrigin, endOrigin,
                       ent->passEntityNum, ent->clipmask);
    } else {
        G_MissileTrace(&trace, ent->currentOrigin, endOrigin,
                       ent->passEntityNum, ent->clipmask | MISSILE_WATER_CONTENTS);
    }

    /* Surface effects: create splash temp entity if hit surface */
    if ((trace.surfaceFlags &
         (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) ==
        (SURFACE_TYPE_WATER << SURFACE_TYPE_SHIFT)) {
        vec3_t normal;

        VectorNormalize2(ent->s.pos.trDelta, normal);
        if (normal[2] < 0.0f) {
            normal[2] *= -1.0f;
        }

        tempEnt = G_TempEntity(ent->currentOrigin, EV_BULLET_HIT);
        byteDir = DirToByte(trace.normal);
        tempEnt->s.tempEffectId = byteDir & 0xff;
        byteDir = DirToByte(normal);
        tempEnt->s.hintStringIndex = byteDir & 0xff;
        tempEnt->s.surfType =
            (trace.surfaceFlags &
             (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >>
            SURFACE_TYPE_SHIFT;
        tempEnt->s.weapon = ent->s.weapon;
        tempEnt->s.vehicleEntityNum = ent->s.number;

        weaponInfo = (weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);
        if (weaponInfo->projectileExplosionType ==
            PROJECTILE_EXPLOSION_TYPE_SMOKE) {
            G_FreeEntity(ent);
            return;
        }

        G_MissileTrace(&trace, ent->currentOrigin, endOrigin,
                       ent->passEntityNum, ent->clipmask);
    }

    /* Original G_RunMissile 0x5f24e..0x5f284 nudges sky-surface hits by
     * adding trace.normal * -2.0 to trace.endpos before currentOrigin is
     * copied. This lets falling artillery continue below sky brush faces. */
    if ((trace.surfaceFlags & SURF_SKY) != 0) {
        trace.endpos[0] = trace.endpos[0] + trace.normal[0] * -2.0f;
        trace.endpos[1] = trace.endpos[1] + trace.normal[1] * -2.0f;
        trace.endpos[2] = trace.endpos[2] + trace.normal[2] * -2.0f;
    }

    /* Special grenade-vs-linked-entity handling */
    if (ent->methodOfDeath == MOD_GRENADE) {
        int hitEntityNum = trace.entityNum;
        if ((g_entities[hitEntityNum].flags & GENTITY_OVERLAP_LINKED_ENTITY_FLAG) != 0) {
            int savedContents = g_entities[hitEntityNum].scriptContents;
            g_entities[hitEntityNum].scriptContents = 0;
            G_MissileTrace(&trace, ent->currentOrigin, endOrigin,
                           ent->passEntityNum, ent->clipmask);
            g_entities[hitEntityNum].scriptContents = savedContents;
        }
    }

    /* Update position */
    ent->currentOrigin[0] = trace.endpos[0];
    ent->currentOrigin[1] = trace.endpos[1];
    ent->currentOrigin[2] = trace.endpos[2];

    if (trace.startsolid != 0) {
        trace.fraction = 0.0f;
    }

    /* Special handling for certain entity flags */
    if (((ent->s.eFlags & MISSILE_BOUNCE_FLAGS) != 0) &&
        (trace.fraction == 1.0f || (trace.fraction < 1.0f && trace.normal[2] > 0.7f))) {
        trace_t trace2;
        endOrigin[0] = ent->currentOrigin[0];
        endOrigin[1] = ent->currentOrigin[1];
        endOrigin[2] = ent->currentOrigin[2] - 1.5f;
        G_MissileTrace(&trace2, ent->currentOrigin, endOrigin,
                       ent->passEntityNum, ent->clipmask);
        if (trace2.fraction != 1.0f && trace2.entityNum == ENTITYNUM_WORLD) {
        float adjustedZ;
        float deltaZ;

            trace = trace2;
            /* Adjust entity position based on trace result */
            /* Keep both height expressions live while copying the horizontal lanes. */
            adjustedZ = trace.endpos[2] + 1.5f;
            deltaZ = adjustedZ - ent->currentOrigin[2];
            ent->currentOrigin[0] = trace.endpos[0];
            ent->currentOrigin[1] = trace.endpos[1];
            ent->s.pos.trBase[2] += deltaZ;
            ent->currentOrigin[2] = adjustedZ;
        }
    }

    trap_LinkEntity(ent);

    /* Grenade trigger damage */
    if (ent->methodOfDeath == MOD_GRENADE) {
        G_GrenadeTouchTriggerDamage(ent, startOrigin, ent->currentOrigin,
                                    ent->splashDamage, ent->methodOfDeath);
    }

    /* Impact handling */
    if (trace.fraction != 1.0f) {
        if ((trace.surfaceFlags & SURF_SKY) == 0) {
            if ((trace.surfaceFlags & SURF_NOIMPACT) != 0) {
                G_FreeEntity(ent);
                return;
            }
            G_MissileImpact(ent, &trace, dir);
            if (ent->s.eType != ET_MISSILE) {
                return;
            }
        }
    } else {
        float velocityMag;
        velocityMag = (float)sqrt((double)(ent->s.pos.trDelta[0] *
                                           ent->s.pos.trDelta[0] +
                                           ent->s.pos.trDelta[1] *
                                           ent->s.pos.trDelta[1] +
                                           ent->s.pos.trDelta[2] *
                                           ent->s.pos.trDelta[2]));
        if (velocityMag != 0.0f) {
            ent->s.groundEntityNum = ENTITYNUM_NONE;
        }
    }

    G_RunThink(ent);
}

/* ------------------------------------------------------------------ */
/*  0x5f5eb  DynaSink                                                 */
/* ------------------------------------------------------------------ */

void DynaSink(gentity_t *ent)
{
    ent->clipmask = 0;
    ent->scriptContents = 0;
    if (ent->dynaSinkEndTime < level.time) {
        ent->think = G_FreeEntity;
        ent->nextthink = level.time + DYNA_SINK_FREE_INTERVAL_MS;
    } else {
        ent->s.pos.trBase[2] -= 0.5f;
        ent->nextthink = level.time + DYNA_SINK_INTERVAL_MS;
    }
}

/* ------------------------------------------------------------------ */
/*  0x5f683  G_GrenadeDie                                             */
/* ------------------------------------------------------------------ */

void G_GrenadeDie(gentity_t *ent, gentity_t *inflictor, gentity_t *attacker,
                  int damage, int mod, int weapon, const float *dir,
                  int hitLocation)
{
    (void)inflictor;
    (void)attacker;
    (void)damage;
    (void)mod;
    (void)weapon;
    (void)dir;
    (void)hitLocation;

    ent->nextthink = level.time + GRENADE_DIE_THINK_MS;
    ent->takeDamage = 0;
}

/* ------------------------------------------------------------------ */
/*  0x5f6b7  G_GrenadeLeaveOwnerThink                                 */
/* ------------------------------------------------------------------ */

void G_GrenadeLeaveOwnerThink(gentity_t *ent)
{
    trace_t trace;
    const weaponInfo_t *weaponInfo;

    G_MissileTrace(&trace, ent->currentOrigin, ent->currentOrigin,
                   ENTITYNUM_NONE, MISSILE_OWNER_TRACE_CONTENTS);
    if (level.time < ent->missileFuseTime - GRENADE_OWNER_LEAVE_RECHECK_MS &&
        (trace.allsolid != 0 || trace.startsolid != 0)) {
        ent->nextthink = level.time + GRENADE_OWNER_LEAVE_RECHECK_MS;
        return;
    }

    ent->nextthink = ent->missileFuseTime;
    ent->passEntityNum = ent->s.number;
    trap_LinkEntity(ent);

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);
    if (weaponInfo->projectileExplosionType ==
        PROJECTILE_EXPLOSION_TYPE_SMOKE) {
        ent->think = G_ExplodeSmokeGrenade;
    } else {
        ent->think = G_ExplodeMissile;
    }
}

/* ------------------------------------------------------------------ */
/*  0x5f7ad  fire_grenade                                             */
/* ------------------------------------------------------------------ */

gentity_t *fire_grenade(gentity_t *self, float *start, float *dir, int weapon)
{
    const weaponInfo_t *weaponInfo;
    gentity_t *grenade;

    grenade = G_Spawn();
    if (self->client == NULL || self->client->ps.grenadeTimeLeft == 0) {
        grenade->nextthink = level.time + GRENADE_DEFAULT_FUSE_MS;
    } else {
        grenade->nextthink = level.time + self->client->ps.grenadeTimeLeft;
    }
    grenade->missileFuseTime = grenade->nextthink;
    if (self->client != NULL) {
        self->client->ps.grenadeTimeLeft = 0;
    }

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(weapon);
    if (weaponInfo->projectileExplosionType ==
        PROJECTILE_EXPLOSION_TYPE_SMOKE) {
        grenade->think = G_ExplodeSmokeGrenade;
    } else {
        grenade->think = G_ExplodeMissile;
    }

    grenade->s.weapon = weapon;
    grenade->s.eType = ET_MISSILE;
    grenade->svFlags = ARTILLERY_DROP_SVFLAGS;
    grenade->passEntityNum = self->s.number;
    grenade->entityRef = self;
    Scr_SetString(&grenade->scriptClassname, scr_const_grenade_projectile);

    grenade->damage = weaponInfo->flameDamage;
    grenade->splashDamage = weaponInfo->missileSplashDamage;
    grenade->splashMinDamage = weaponInfo->missileSplashMinDamage;
    grenade->splashRadius = weaponInfo->missileSplashRadius;
    grenade->methodOfDeath = MOD_GRENADE;
    grenade->splashMethodOfDeath = MOD_GRENADE_SPLASH;
    grenade->s.eFlags = GRENADE_BOUNCE_FLAGS;
    grenade->clipmask = MISSILE_CLIPMASK;

    grenade->s.pos.trType = TR_GRAVITY;
    grenade->s.pos.trTime = level.time;
    grenade->s.pos.trBase[0] = start[0];
    grenade->s.pos.trBase[1] = start[1];
    grenade->s.pos.trBase[2] = start[2];
    grenade->s.pos.trDelta[0] = dir[0];
    grenade->s.pos.trDelta[1] = dir[1];
    grenade->s.pos.trDelta[2] = dir[2];
    grenade->s.pos.trDelta[0] = (int)grenade->s.pos.trDelta[0];
    grenade->s.pos.trDelta[1] = (int)grenade->s.pos.trDelta[1];
    grenade->s.pos.trDelta[2] = (int)grenade->s.pos.trDelta[2];

    grenade->s.apos.trType = TR_LINEAR;
    grenade->s.apos.trTime = level.time;
    vectoangles(dir, grenade->s.apos.trBase);
    grenade->s.apos.trBase[0] = AngleNormalize360(grenade->s.apos.trBase[0] - 120.0f);
    grenade->s.apos.trDelta[0] = 720.0f + flrand(-45.0f, 45.0f);
    grenade->s.apos.trDelta[1] = 0.0f;
    grenade->s.apos.trDelta[2] = 360.0f + flrand(-45.0f, 45.0f);

    grenade->currentOrigin[0] = start[0];
    grenade->currentOrigin[1] = start[1];
    grenade->currentOrigin[2] = start[2];
    grenade->currentAngles[0] = grenade->s.apos.trBase[0];
    grenade->currentAngles[1] = grenade->s.apos.trBase[1];
    grenade->currentAngles[2] = grenade->s.apos.trBase[2];

    grenade->takeDamage = (uint8_t)weaponInfo->grenadeTouchDamageEnabled;
    if (grenade->takeDamage != 0 && grenade->missileFuseTime > level.time + GRENADE_OWNER_LEAVE_DELAY_MS) {
        grenade->mins[0] = -6.0f;
        grenade->mins[1] = -6.0f;
        grenade->mins[2] = 0.0f;
        grenade->maxs[0] = 6.0f;
        grenade->maxs[1] = 6.0f;
        grenade->maxs[2] = 6.0f;
        grenade->scriptContents = MISSILE_OWNER_LEAVE_BOUNDS_FLAG;
        grenade->svFlags |= SVF_CAPSULE;
        grenade->svFlags &= GRENADE_OWNER_LEAVE_SVFLAGS_MASK;
        grenade->s.eFlags |= EF_CAPSULE;
        grenade->health = 1;
        grenade->die = G_GrenadeDie;
        grenade->parentEntityNum = grenade->passEntityNum;
        grenade->think = G_GrenadeLeaveOwnerThink;
        grenade->nextthink = level.time + GRENADE_OWNER_LEAVE_DELAY_MS;
        trap_LinkEntity(grenade);
    }

    return grenade;
}

/* ------------------------------------------------------------------ */
/*  0x5fc74  fire_rocket                                              */
/* ------------------------------------------------------------------ */

gentity_t *fire_rocket(gentity_t *self, float *start, float *dir)
{
    const weaponInfo_t *weaponInfo;
    gentity_t *rocket;

    VectorNormalize(dir);
    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(self->s.weapon);
    rocket = G_Spawn();

    Scr_SetString(&rocket->scriptClassname, scr_const_rocket_projectile);
    rocket->nextthink = level.time + ROCKET_LIFETIME_MS;
    rocket->think = G_ExplodeMissile;
    rocket->s.eType = ET_MISSILE;
    rocket->s.eFlags |= MISSILE_LAUNCH_S_FLAG;
    rocket->svFlags = ARTILLERY_DROP_SVFLAGS;
    rocket->s.weapon = self->s.weapon;
    if (self->s.eType == ET_VEHICLE) {
        rocket->parentEntityNum = self->passEntityNum;
    } else {
        rocket->parentEntityNum = ENTITYNUM_NONE;
    }
    rocket->passEntityNum = self->s.number;
    rocket->entityRef = self;
    rocket->damage = weaponInfo->flameDamage;
    rocket->splashDamage = weaponInfo->missileSplashDamage;
    rocket->splashMinDamage = weaponInfo->missileSplashMinDamage;
    rocket->splashRadius = weaponInfo->missileSplashRadius;
    rocket->methodOfDeath = MOD_PROJECTILE;
    rocket->splashMethodOfDeath = MOD_PROJECTILE_SPLASH;
    rocket->clipmask = MISSILE_CLIPMASK;

    rocket->s.pos.trType = TR_LINEAR;
    rocket->s.pos.trTime = level.time - MISSILE_TRAJECTORY_BACKDATE_MS;
    rocket->s.pos.trBase[0] = start[0];
    rocket->s.pos.trBase[1] = start[1];
    rocket->s.pos.trBase[2] = start[2];
    /* 0x5fe32: fild missileSpeed feeds the multiply directly; the integer
     * is never rounded to float, only the final store rounds. */
    rocket->s.pos.trDelta[0] = weaponInfo->missileSpeed * dir[0];
    rocket->s.pos.trDelta[1] = weaponInfo->missileSpeed * dir[1];
    rocket->s.pos.trDelta[2] = weaponInfo->missileSpeed * dir[2];
    rocket->s.pos.trDelta[0] = (int)rocket->s.pos.trDelta[0];
    rocket->s.pos.trDelta[1] = (int)rocket->s.pos.trDelta[1];
    rocket->s.pos.trDelta[2] = (int)rocket->s.pos.trDelta[2];

    rocket->currentOrigin[0] = start[0];
    rocket->currentOrigin[1] = start[1];
    rocket->currentOrigin[2] = start[2];
    vectoangles(rocket->s.pos.trDelta, rocket->currentAngles);
    G_SetAngle(rocket, rocket->currentAngles);
    return rocket;
}

/* ------------------------------------------------------------------ */
/*  0x5ff4a  fire_artillery                                           */
/* ------------------------------------------------------------------ */

gentity_t *fire_artillery(gentity_t *self, float *origin, int delay)
{
    const weaponInfo_t *weaponInfo;
    gentity_t *artillery;
    vec3_t down;
    vec3_t start;

    down[0] = 0.0f;
    down[1] = 0.0f;
    down[2] = -1.0f;

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(self->s.weapon);
    artillery = G_Spawn();
    Scr_SetString(&artillery->scriptClassname, scr_const_rocket_projectile);
    artillery->nextthink = level.time + delay;
    artillery->think = G_DropArtillery;
    artillery->s.eType = ET_MISSILE;
    artillery->s.eFlags |= MISSILE_LAUNCH_S_FLAG;
    artillery->svFlags = ARTILLERY_PENDING_SVFLAGS;
    artillery->s.weapon = self->s.weapon;

    if (g_entities[self->s.number].s.eType == ET_GENERAL) {
        artillery->passEntityNum = self->passEntityNum;
        artillery->entityRef =
            &g_entities[self->passEntityNum];
    } else {
        artillery->passEntityNum = self->s.number;
        artillery->entityRef = self;
    }

    artillery->damage = weaponInfo->flameDamage;
    artillery->splashDamage = weaponInfo->missileSplashDamage;
    artillery->splashMinDamage = weaponInfo->missileSplashMinDamage;
    artillery->splashRadius = weaponInfo->missileSplashRadius;
    artillery->methodOfDeath = MOD_ARTILLERY;
    artillery->splashMethodOfDeath = MOD_ARTILLERY_SPLASH;
    artillery->clipmask = MISSILE_CLIPMASK;
    artillery->s.groundEntityNum = ENTITYNUM_WORLD;

    artillery->s.pos.trType = TR_STATIONARY;
    start[0] = origin[0];
    start[1] = origin[1];
    start[2] = origin[2] + ARTILLERY_FALL_HEIGHT;
    artillery->s.pos.trBase[0] = start[0];
    artillery->s.pos.trBase[1] = start[1];
    artillery->s.pos.trBase[2] = start[2];
    /* 0x60147: fild missileSpeed feeds the multiply directly; the integer
     * is never rounded to float, only the final store rounds. */
    artillery->s.pos.trDelta[0] = down[0] * weaponInfo->missileSpeed;
    artillery->s.pos.trDelta[1] = down[1] * weaponInfo->missileSpeed;
    artillery->s.pos.trDelta[2] = down[2] * weaponInfo->missileSpeed;

    artillery->currentOrigin[0] = start[0];
    artillery->currentOrigin[1] = start[1];
    artillery->currentOrigin[2] = start[2];
    vectoangles(down, artillery->currentAngles);
    G_SetAngle(artillery, artillery->currentAngles);
    G_SetModel(artillery, weaponInfo->clipModel);
    G_DObjUpdate(artillery);
    return artillery;
}

/* ------------------------------------------------------------------ */
/*  0x601fb  fire_artillery_barrage                                   */
/* ------------------------------------------------------------------ */

gentity_t *fire_artillery_barrage(gentity_t *self, float *origin, int weapon)
{
    const weaponInfo_t *weaponInfo;
    gentity_t *barrage;
    vec3_t position;

    weaponInfo = (const weaponInfo_t *)BG_GetInfoForWeapon(weapon);
    barrage = G_Spawn();
    Scr_SetString(&barrage->scriptClassname, scr_const_rocket_projectile);
    barrage->nextthink = level.time + ARTILLERY_BARRAGE_THINK_MS;
    barrage->think = G_BarrageThink;
    barrage->s.eType = ET_GENERAL;
    barrage->svFlags = ARTILLERY_PENDING_SVFLAGS;
    barrage->s.weapon = weapon;
    barrage->passEntityNum = self->s.number;
    barrage->entityRef = self;
    position[0] = origin[0];
    position[1] = origin[1];
    position[2] = origin[2];
    barrage->currentOrigin[0] = position[0];
    barrage->currentOrigin[1] = position[1];
    barrage->currentOrigin[2] = position[2];
    barrage->itemCount = 0;
    barrage->droppedClipCount = 0;
    barrage->splashDamage = level.time + ARTILLERY_BARRAGE_WARNING_DELAY_MS;
    barrage->splashMinDamage = level.time + weaponInfo->artilleryBarrageFirstDelay;

    Scr_AddVector(origin);
    Scr_Notify(self, scr_const_artillery_impact, 1);
    return barrage;
}
