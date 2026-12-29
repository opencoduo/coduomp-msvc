/*
 * Retail game g_weapon translation unit (0x200556a0..0x20056a80): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <math.h>
#include "recovered_game.h"
#include "g_public.h"
#include "game_globals.h"
#include "level_locals.h"
#include "g_syscalls.h"
#include "game_functions.h"

/* ---- declarations of the former fire_weapon.c ---- */
#pragma intrinsic(tan)

#define MAX_BULLET_RECURSION 12
#define WEAPON_RANDOM_SCALE 0.000030517578125f
#define WEAPON_DEBUG_BOUNDS_LEVEL -2
#define WEAPON_PROJECTILE_SPREAD_DISTANCE 16.0f
#define BULLET_TRACE_DISTANCE 10000.0f
#define WEAPON_SPREAD_PI 3.1415927f        /* Win32 binary32 0x40490fdb */
#define WEAPON_SPREAD_INV_DEGREES 0.0055555557f /* Win32 binary32 0x3bb60b61 */
#define WEAPON_MELEE_RANGE 64.0f
#define DAMAGE_FLAG_RICOCHET 0x20
#define MUZZLE_ADS_FORWARD_DISTANCE 19.0f
#define MUZZLE_MIN_VIEW_HEIGHT 8.0f
#define MUZZLE_VEHICLE_VIEW_HEIGHT 28.0f
#define MUZZLE_BOB_CYCLE_MASK 255
#define MUZZLE_BOB_CYCLE_DIVISOR 255.0f
#define MUZZLE_BOB_PHASE_TWO_PI 6.2831855f
#define MUZZLE_LADDER_JUMP_SPEED_DELAY 500


/* Unreferenced. A C tentative definition, so it stays COMMON (the C++
 * g_vehicle_path unit has none); its COMMON group is the first project one,
 * at 0x20110128. */
int vehPathDebugDrawing;

/* Functions used before their definition in retail order. */
qboolean Bullet_Fire_Extended(gentity_t *hitEnt, gentity_t *attacker, float *start, const float *end, int damage, int recursionDepth, weapon_muzzle_t *muzzle, gentity_t *source);


vec3_t muzzleTraceMins = { -8.0f, -8.0f, -8.0f };

vec3_t muzzleTraceMaxs = { 8.0f, 8.0f, 8.0f };

/* ------------------------------------------------------------------ */
/*  0x7a524 Weapon_Melee                                              */
/* ------------------------------------------------------------------ */

void Weapon_Melee(gentity_t *ent, const float *muzzlePoints)
{
    trace_t trace;
    vec3_t end;
    int damage;
    gentity_t *event;
    gentity_t *hitEnt;

    end[0] = muzzlePoints[0] * WEAPON_MELEE_RANGE + muzzlePoints[9];
    end[1] = muzzlePoints[1] * WEAPON_MELEE_RANGE + muzzlePoints[10];
    end[2] = muzzlePoints[2] * WEAPON_MELEE_RANGE + muzzlePoints[11];
    trap_LocationalTrace(&trace, &muzzlePoints[9], end, ent->s.number,
                         MASK_BULLETTRACE, bulletPriorityMap);

    damage = ((const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon))->meleeDamage;
    G_CheckHitTriggerDamage(ent, &muzzlePoints[9], trace.endpos, damage, MOD_MELEE);

    if ((trace.surfaceFlags & 0x10) != 0 || trace.fraction == 1.0f) {
        return;
    }

    hitEnt = &g_entities[trace.entityNum];
    if (hitEnt->client) {
        event = G_TempEntity(trace.endpos, EV_MELEE_HIT);
    } else {
        event = G_TempEntity(trace.endpos, EV_MELEE_MISS);
    }
    event->s.vehicleEntityNum = trace.entityNum;
    event->s.tempEffectId = DirToByte(trace.normal);
    event->s.weapon = ent->s.weapon;

    if (trace.entityNum != ENTITYNUM_WORLD && hitEnt->takeDamage) {
        G_Damage(hitEnt, ent, ent, muzzlePoints, trace.endpos,
                 damage + coduo_server_randrange(0, 5), 0, MOD_MELEE, trace.partGroup);
    }
}

/* ------------------------------------------------------------------ */
/*  0x7a745 SnapVectorTowards                                         */
/* ------------------------------------------------------------------ */

void SnapVectorTowards(float *point, const float *towards)
{
    {
        int axis = 0;
        for (; axis < 3; axis++) {
            if (towards[axis] <= point[axis]) {
                point[axis] = (float)floor((double)point[axis]);
            } else {
                point[axis] = (float)ceil((double)point[axis]);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x7a7f8 Damage_Falloff                                            */
/* ------------------------------------------------------------------ */

float Damage_Falloff(float distance, float maxDamage, float minDamagePercent,
                     int minRange, int maxRange)
{
    float damage = maxDamage;

    /* Linux counterpart, 0x7a810/0x7a843: ranges are consumed via bare fild (no float32
     * rounding of the ints), the falloff fraction is stored through a
     * float32 local (0x7a865), and the tail multiplies group as
     * (percent * 0.01f) * maxDamage (0x7a877-0x7a882).
     * This Win32 reference instead matches RVA 0x55840: minRange is stored
     * as float, fraction and damage stay live in x87, and the interpolation
     * tail multiplies by maxDamage before 0.01f. The native float statements
     * below reproduce those instructions with the period MSVC settings. */
    if (distance > minRange) {
        if (maxRange < distance) {
            float scale = minDamagePercent * 0.01f;
            damage = scale * maxDamage;
        } else {
            float fraction = 1.0f - (distance - minRange) / (maxRange - minRange);
            damage = (100.0f - minDamagePercent) * fraction + minDamagePercent;
            damage *= maxDamage;
            damage *= 0.01f;
        }
    }

    if (damage < 0.0f) {
        damage = 0.0f;
    }
    return damage;
}

/* ------------------------------------------------------------------ */
/*  0x7a8af Bullet_Fire                                               */
/* ------------------------------------------------------------------ */

qboolean Bullet_Fire(gentity_t *ent, float spread, int damage,
                     weapon_muzzle_t *muzzle, gentity_t *attacker)
{
    vec3_t end;

    BG_Bullet_Endpos(spread, end, muzzle->forward);
    return Bullet_Fire_Extended(attacker, ent, muzzle->origin, end, damage, 0,
                                muzzle, attacker);
}

/* ------------------------------------------------------------------ */
/*  0x7a920 Bullet_Fire_Extended                                      */
/* ------------------------------------------------------------------ */

qboolean Bullet_Fire_Extended(gentity_t *hitEnt, gentity_t *attacker, float *start,
                              const float *end, int damage, int recursionDepth,
                              weapon_muzzle_t *muzzle, gentity_t *source)
{
    trace_t trace;
    gentity_t *traceEnt;
    gentity_t *damageInflictor;
    vec3_t dir;
    float reflectionScale;
    float damageFloat;
    int meansOfDeath;
    int damageFlags = 0;
    qboolean hit = qfalse;

    if (recursionDepth > MAX_BULLET_RECURSION) {
        Com_DPrintf("Bullet_Fire_Extended: Too many resursions, bullet aborted\n");
        return qfalse;
    }

    if (muzzle->weaponInfo->ricochet) {
        meansOfDeath = MOD_RIFLE_BULLET;
        damageFlags = DAMAGE_FLAG_RICOCHET;
    } else {
        meansOfDeath = MOD_PISTOL_BULLET;
    }

    trap_LocationalTrace(&trace, start, end, hitEnt->s.number,
                         MASK_BULLETTRACE,
                         muzzle->weaponInfo->ricochet ? riflePriorityMap : bulletPriorityMap);

    if ((g_debugBullets.integer & 1) != 0) {
        gentity_t *debug = G_TempEntity(start, EV_RAILTRAIL);

        debug->s.loopedFxForward[0] = trace.endpos[0];
        debug->s.loopedFxForward[1] = trace.endpos[1];
        debug->s.loopedFxForward[2] = trace.endpos[2];
        debug->s.vehicleSlot = attacker->s.number;
    }

    G_CheckHitTriggerDamage(attacker, start, trace.endpos, damage, meansOfDeath);
    traceEnt = &g_entities[trace.entityNum];

    if (trace.fraction < 1.0f) {
        if (g_debugBullets.integer <= WEAPON_DEBUG_BOUNDS_LEVEL) {
            vec3_t debugStart;
            vec3_t debugEnd;
            gentity_t *debug;

            debugStart[0] = traceEnt->currentOrigin[0];
            debugStart[1] = traceEnt->currentOrigin[1];
            debugStart[2] = traceEnt->currentOrigin[2];
            debugEnd[0] = traceEnt->currentOrigin[0];
            debugEnd[1] = traceEnt->currentOrigin[1];
            debugEnd[2] = traceEnt->currentOrigin[2];
            debugStart[0] += traceEnt->mins[0];
            debugStart[1] += traceEnt->mins[1];
            debugStart[2] += traceEnt->mins[2];
            debugEnd[0] += traceEnt->maxs[0];
            debugEnd[1] += traceEnt->maxs[1];
            debugEnd[2] += traceEnt->maxs[2];
            debug = G_TempEntity(debugStart, EV_RAILTRAIL);
            debug->s.loopedFxForward[0] = debugEnd[0];
            debug->s.loopedFxForward[1] = debugEnd[1];
            debug->s.loopedFxForward[2] = debugEnd[2];
            debug->s.cursorHint = CURSOR_HINT_ACTIVATE;
        }

        dir[0] = end[0] - start[0];
        dir[1] = end[1] - start[1];
        dir[2] = end[2] - start[2];
        VectorNormalize(dir);
        reflectionScale = (dir[0] * trace.normal[0] + dir[1] * trace.normal[1] + dir[2] * trace.normal[2]) * -2.0f;
        dir[0] += trace.normal[0] * reflectionScale;
        dir[1] += trace.normal[1] * reflectionScale;
        dir[2] += trace.normal[2] * reflectionScale;

        if ((trace.surfaceFlags & SURF_SKY) == 0 &&
            traceEnt->client == NULL) {
            if (hitEnt == attacker || trace.partGroup != 0) {
                gentity_t *event = G_TempEntity(trace.endpos, EV_BULLET_HIT);

                event->s.tempEffectId = DirToByte(trace.normal);
                event->s.hintStringIndex = DirToByte(dir);
                event->s.surfType =
                    (trace.surfaceFlags &
                     (SURFACE_TYPE_MASK << SURFACE_TYPE_SHIFT)) >>
                    SURFACE_TYPE_SHIFT;
                event->s.weapon = muzzle->weaponInfo->weaponIndex;
                event->s.vehicleEntityNum = source->s.number;
                if (attacker != NULL && attacker->client != NULL &&
                    (attacker->s.eFlags & EF_IN_VEHICLE) != 0) {
                    event->s.surfaceImpact.followClient = attacker->passEntityNum + 1;
                    event->s.surfaceImpact.weaponAnim =
                        attacker->s.vehicleAnimState;
                }
                hit = qtrue;
            }
        } else if (hitEnt == attacker || traceEnt->client != NULL) {
            float chance = g_tracerChance.value;
            const weaponInfo_t *sourceWeapon = BG_GetInfoForWeapon(source->s.weapon);
            if (sourceWeapon && (sourceWeapon->ammoType == WEAPON_AMMO_TYPE_LMG || sourceWeapon->ammoType == WEAPON_AMMO_TYPE_HMG || sourceWeapon->ammoType == WEAPON_AMMO_TYPE_UMG)) {
                chance = g_tracerChanceLMG.value;
            }
            if (rand() * WEAPON_RANDOM_SCALE < chance) {
                gentity_t *event = G_TempEntity(start, EV_BULLET_TRACER);
                event->s.loopedFxForward[0] = trace.endpos[0];
                event->s.loopedFxForward[1] = trace.endpos[1];
                event->s.loopedFxForward[2] = trace.endpos[2];
                event->s.tempEffectId = muzzle->weaponInfo->weaponIndex;
            }
            hit = qtrue;
        }
    } else if (hitEnt == attacker) {
        float chance = g_tracerChance.value;
        const weaponInfo_t *sourceWeapon = BG_GetInfoForWeapon(source->s.weapon);
        if (sourceWeapon && (sourceWeapon->ammoType == WEAPON_AMMO_TYPE_LMG || sourceWeapon->ammoType == WEAPON_AMMO_TYPE_HMG || sourceWeapon->ammoType == WEAPON_AMMO_TYPE_UMG)) {
            chance = g_tracerChanceLMG.value;
        }
        if (rand() * WEAPON_RANDOM_SCALE < chance) {
            gentity_t *event = G_TempEntity(start, EV_BULLET_TRACER);
            event->s.loopedFxForward[0] = end[0];
            event->s.loopedFxForward[1] = end[1];
            event->s.loopedFxForward[2] = end[2];
            event->s.tempEffectId = muzzle->weaponInfo->weaponIndex;
        }
        hit = qtrue;
    }

    if ((trace.contents & CONTENTS_GLASS) != 0) {
        float normalDot;
        float step;

        dir[0] = end[0] - start[0];
        dir[1] = end[1] - start[1];
        dir[2] = end[2] - start[2];
        VectorNormalize(dir);
        {
            double projection = dir[2];
            double y = dir[1];
            double x = dir[0];
            projection *= trace.normal[2];
            y *= trace.normal[1];
            projection += y;
            x *= trace.normal[0];
            projection += x;
            normalDot = -projection;
        }
        step = normalDot >= 0.125f ? 0.25f / normalDot : 0.0f;
        start[0] = trace.endpos[0] + dir[0] * step;
        start[1] = trace.endpos[1] + dir[1] * step;
        start[2] = trace.endpos[2] + dir[2] * step;

        hit = (qboolean)(hit | Bullet_Fire_Extended(hitEnt, attacker, start, end,
                                                    damage,
                                                    recursionDepth + 1,
                                                    muzzle, source));
        return hit;
    }

    if (traceEnt->takeDamage == 0) {
        return hit;
    }

    damage = (int)(
        Damage_Falloff(VectorDistance(start, trace.endpos),
                       (float)damage,
                       (float)muzzle->weaponInfo->damageFalloffMinDamagePercent,
                       muzzle->weaponInfo->damageFalloffMinRange,
                       muzzle->weaponInfo->damageFalloffMaxRange));
    /* 0x7b125: bare fild of damage, no float32 rounding of the int. */
    damageFloat = (float)damage;
    if (!(damageFloat > 0.0f)) {
        return hit;
    }

    damageInflictor = source;
    if (damageInflictor == NULL) {
        damageInflictor = attacker;
    }
    if (damageInflictor == attacker && attacker != NULL && attacker->client != NULL &&
        (attacker->s.eFlags & EF_IN_VEHICLE) != 0 &&
        attacker->client->ps.vehiclePosition != 3) {
        damageInflictor = &g_entities[attacker->passEntityNum];
    }

    G_Damage(traceEnt, damageInflictor, attacker, muzzle->forward, trace.endpos, damage,
             damageFlags, meansOfDeath, trace.partGroup);

    /* Windows stores the integer damage as binary32 before the damage call;
     * the retained float is then halved for penetration. */
    if (traceEnt->client != NULL &&
        (damageFlags & DAMAGE_FLAG_RICOCHET) != 0 &&
        damageFloat * 0.5f > 0.0f) {
        hit = (qboolean)(hit | Bullet_Fire_Extended(traceEnt, attacker, trace.endpos, end,
                                                    (int32_t)(damageFloat * 0.5f),
                                                    recursionDepth + 1,
                                                    muzzle,
                                                    source));
    }

    return hit;
}

/* ------------------------------------------------------------------ */
/*  0x7b2c4 weapon_grenadelauncher_fire                               */
/* ------------------------------------------------------------------ */

gentity_t *weapon_grenadelauncher_fire(gentity_t *ent, int weapon,
                                       weapon_muzzle_t *muzzle)
{
    const weaponInfo_t *weaponInfo = muzzle->weaponInfo;
    vec3_t dir;
    gentity_t *grenade;
    float push;

    /* Windows consumes the integer speeds through FILD and retains the Z
     * product through the upward boost. These plain float assignments with
     * the period compiler do not add an intermediate binary32 store. */
    dir[0] = muzzle->forward[0] * weaponInfo->missileSpeed;
    dir[1] = muzzle->forward[1] * weaponInfo->missileSpeed;
    dir[2] = muzzle->forward[2] * weaponInfo->missileSpeed;
    dir[2] += weaponInfo->missileVerticalSpeed;

    grenade = fire_grenade(ent, muzzle->origin, dir, weapon);
    VectorNormalize(dir);
    push = ent->client->ps.velocity[0] * dir[0] + ent->client->ps.velocity[1] * dir[1] + ent->client->ps.velocity[2] * dir[2];
    grenade->s.pos.trDelta[0] += dir[0] * push;
    grenade->s.pos.trDelta[1] += dir[1] * push;
    grenade->s.pos.trDelta[2] += dir[2] * push;
    return grenade;
}

/* ------------------------------------------------------------------ */
/*  0x7b3da Weapon_RocketLauncher_Fire                                */
/* ------------------------------------------------------------------ */

void Weapon_RocketLauncher_Fire(gentity_t *ent, float spread,
                                weapon_muzzle_t *muzzle)
{
    vec3_t dir;
    vec3_t start;
    float x, y, radians, radius;

    radians = spread * WEAPON_SPREAD_PI;
    radians *= WEAPON_SPREAD_INV_DEGREES;
    radius = (float)tan((double)radians);
    radius *= WEAPON_PROJECTILE_SPREAD_DISTANCE;
    gunrandom(&x, &y);
    x *= radius;
    y *= radius;

    /* Win32 keeps scaled random values, forward X/Y and the right-stage Y
     * sum live. Plain float C with the original compiler retains those values
     * and the other component assignments' binary32 stores. */
    dir[0] = muzzle->forward[0] * WEAPON_PROJECTILE_SPREAD_DISTANCE;
    dir[1] = muzzle->forward[1] * WEAPON_PROJECTILE_SPREAD_DISTANCE;
    dir[2] = muzzle->forward[2] * WEAPON_PROJECTILE_SPREAD_DISTANCE;
    dir[0] += muzzle->right[0] * x;
    dir[1] += muzzle->right[1] * x;
    dir[2] += muzzle->right[2] * x;
    dir[0] += muzzle->up[0] * y;
    dir[1] += muzzle->up[1] * y;
    dir[2] += muzzle->up[2] * y;
    VectorNormalize(dir);
    start[0] = muzzle->origin[0];
    start[1] = muzzle->origin[1];
    start[2] = muzzle->origin[2];
    fire_rocket(ent, start, dir);

    if (ent->client != NULL) {
        /* NO shim: -64.0f is a power of two so forward*-64 is exact in float
         * (exponent shift + sign); velocity + that exact value is a single add,
         * native-identical (rule 1/6). Same for the artillery copy below. */
        ent->client->ps.velocity[0] += muzzle->forward[0] * -64.0f;
        ent->client->ps.velocity[1] += muzzle->forward[1] * -64.0f;
        ent->client->ps.velocity[2] += muzzle->forward[2] * -64.0f;
    }
}

/* ------------------------------------------------------------------ */
/*  0x7b594 Weapon_Artillery_Fire                                     */
/* ------------------------------------------------------------------ */

void Weapon_Artillery_Fire(gentity_t *ent, float spread,
                           weapon_muzzle_t *muzzle)
{
    vec3_t dir;
    vec3_t start;
    gentity_t *rocket;
    float x, y, radians, radius;

    radians = spread * WEAPON_SPREAD_PI;
    radians *= WEAPON_SPREAD_INV_DEGREES;
    radius = (float)tan((double)radians);
    radius *= WEAPON_PROJECTILE_SPREAD_DISTANCE;
    gunrandom(&x, &y);
    x *= radius;
    y *= radius;
    dir[0] = muzzle->forward[0] * WEAPON_PROJECTILE_SPREAD_DISTANCE;
    dir[1] = muzzle->forward[1] * WEAPON_PROJECTILE_SPREAD_DISTANCE;
    dir[2] = muzzle->forward[2] * WEAPON_PROJECTILE_SPREAD_DISTANCE;
    dir[0] += muzzle->right[0] * x;
    dir[1] += muzzle->right[1] * x;
    dir[2] += muzzle->right[2] * x;
    dir[0] += muzzle->up[0] * y;
    dir[1] += muzzle->up[1] * y;
    dir[2] += muzzle->up[2] * y;
    VectorNormalize(dir);
    start[0] = muzzle->origin[0];
    start[1] = muzzle->origin[1];
    start[2] = muzzle->origin[2];
    rocket = fire_rocket(ent, start, dir);
    rocket->s.pos.trType = TR_GRAVITY;

    if (ent->client != NULL) {
        ent->client->ps.velocity[0] += muzzle->forward[0] * -64.0f;
        ent->client->ps.velocity[1] += muzzle->forward[1] * -64.0f;
        ent->client->ps.velocity[2] += muzzle->forward[2] * -64.0f;
    }
}

/* ------------------------------------------------------------------ */
/*  0x7b758 Weapon_ArtilleryStrike_Fire                               */
/* ------------------------------------------------------------------ */

void Weapon_ArtilleryStrike_Fire(gentity_t *ent, float spread,
                                 weapon_muzzle_t *muzzle)
{
    trace_t trace;
    vec3_t end;

    BG_Bullet_Endpos(spread, end, muzzle->forward);
    trap_LocationalTrace(&trace, muzzle->origin, end, ent->s.number,
                         MASK_BULLETTRACE, bulletPriorityMap);

    if (!(trace.fraction < 1.0f) ||
        (trace.surfaceFlags & SURF_SKY) != 0) {
        int weapon = BG_GetWeaponForInfo(muzzle->weaponInfo);
        Add_Ammo(ent, weapon, 1, qfalse);
        return;
    }

    end[0] = trace.endpos[0];
    end[1] = trace.endpos[1];
    end[2] = trace.endpos[2];
    fire_artillery_barrage(ent, end,
                           BG_GetWeaponForInfo(muzzle->weaponInfo));
}

/* ------------------------------------------------------------------ */
/*  0x7b841 LogAccuracyHit                                            */
/* ------------------------------------------------------------------ */

int LogAccuracyHit(gentity_t *target, gentity_t *attacker)
{
    if (!target->takeDamage) {
        return qfalse;
    }
    if (target == attacker) {
        return qfalse;
    }
    if (target->client == NULL) {
        return qfalse;
    }
    if (attacker->client == NULL) {
        return qfalse;
    }
    if (target->client->ps.pmType >= PM_TYPE_DEAD) {
        return qfalse;
    }
    if (OnSameTeam(target, attacker)) {
        return qfalse;
    }
    return qtrue;
}

/* ------------------------------------------------------------------ */
/*  0x7b8ea CalcMuzzlePoint                                           */
/* ------------------------------------------------------------------ */

void CalcMuzzlePoint(gentity_t *ent, float *muzzlePoint)
{
    muzzlePoint[0] = ent->client->ps.psOrigin[0];
    muzzlePoint[1] = ent->client->ps.psOrigin[1];
    muzzlePoint[2] = ent->client->ps.psOrigin[2];

    if (ent->client != NULL && (ent->client->ps.entityStateFlags & EF_IN_VEHICLE) != 0) {
        muzzlePoint[2] += MUZZLE_VEHICLE_VIEW_HEIGHT;
    } else {
        muzzlePoint[2] += ent->client->ps.viewHeightCurrent;
    }

    if ((ent->client->ps.entityStateFlags & EF_FORCED_STANCE_MASK) == 0) {
    float verticalBob;
    float minimumViewZ;

        const weaponInfo_t *weaponInfo =
            (const weaponInfo_t *)BG_GetInfoForWeapon(ent->s.weapon);
        float bobCycle;
        float speed;

        if (weaponInfo->weaponClass == WEAPCLASS_LMG &&
            (ent->client->ps.playerStateFlags & PMF_ADS) != 0) {
            vec3_t angles = { 0.0f, ent->client->ps.proneDirection, 0.0f };
            vec3_t forward;
            vec3_t end;
            trace_t trace;

            AngleVectors(angles, forward, NULL, NULL);
            /* Keep the forward offset wide until each endpoint store. */
            end[0] = forward[0] * MUZZLE_ADS_FORWARD_DISTANCE + muzzlePoint[0];
            end[1] = forward[1] * MUZZLE_ADS_FORWARD_DISTANCE + muzzlePoint[1];
            end[2] = forward[2] * MUZZLE_ADS_FORWARD_DISTANCE + muzzlePoint[2];
            trap_Trace(&trace, muzzlePoint, muzzleTraceMins, muzzleTraceMaxs, end, ent->s.number,
                       MASK_GRENADE_TRACE);
            /* A trace that exits solid still supplies a usable endpoint. */
            if (trace.allsolid == 0) {
                muzzlePoint[0] = trace.endpos[0];
                muzzlePoint[1] = trace.endpos[1];
                muzzlePoint[2] = trace.endpos[2];
            }
        }

        /* This caller inlines division by 255 before scaling the phase;
         * the out-of-line BG_GetBobCycle uses a rounded reciprocal instead.
         * The (float) on the product keeps `fmul 2pi; fadd 2pi`: without it
         * LTCG factors the sum into (x + 1) * 2pi. */
        bobCycle = (float)((float)(ent->client->ps.bobCycle & MUZZLE_BOB_CYCLE_MASK) / MUZZLE_BOB_CYCLE_DIVISOR * MUZZLE_BOB_PHASE_TWO_PI) + MUZZLE_BOB_PHASE_TWO_PI;
        if ((ent->client->ps.playerStateFlags & PMF_LADDER) != 0) {
            if (level.time - ent->client->ps.lastJumpCommandTime < MUZZLE_LADDER_JUMP_SPEED_DELAY) {
                speed = 0.0f;
            } else {
                speed = ent->client->ps.velocity[2];
            }
        } else {
            /* This inlined root returns through float storage; the standalone
             * BG_GetSpeed body returns its root live in ST0. */
            float velocityY = ent->client->ps.velocity[1];
            float velocityX = ent->client->ps.velocity[0];
            volatile float length = (float)sqrt((double)(velocityX * velocityX + velocityY * velocityY));
            speed = length;
        }

        /* Both original callers store the vertical bob as binary32 before
         * adding it to the muzzle height. */
        verticalBob = BG_GetVerticalBobFactor(&ent->client->ps, bobCycle, speed, bg_bobMax.value);
        muzzlePoint[2] += verticalBob;
        {
            vec3_t right;
            /* The inlined Windows path rounds both the scaled amplitude and
             * sine before multiplying them, unlike the out-of-line helper. */
            float bob = BG_GetHorizontalBobFactor(&ent->client->ps, bobCycle, speed, bg_bobMax.value);

            AngleVectors(ent->client->ps.viewAngles, NULL, right, NULL);
            muzzlePoint[0] = right[0] * bob + muzzlePoint[0];
            muzzlePoint[1] = right[1] * bob + muzzlePoint[1];
            muzzlePoint[2] = right[2] * bob + muzzlePoint[2];
        }

        G_AddLean(ent, muzzlePoint);

        /* Windows stores origin.z + 8 as binary32 before comparing it.
         * Linux keeps the sum wide through the comparison and only narrows
         * the replacement height. */
        minimumViewZ = ent->client->ps.psOrigin[2] + MUZZLE_MIN_VIEW_HEIGHT;
        if (muzzlePoint[2] < minimumViewZ) {
            muzzlePoint[2] = minimumViewZ;
        }
    }
}


/* ------------------------------------------------------------------ */
/*  0x7bc58 CalcMuzzlePoints                                          */
/* ------------------------------------------------------------------ */

void CalcMuzzlePoints(gentity_t *ent, weapon_muzzle_t *muzzle)
{
    vec3_t angles;

    angles[0] = ent->client->ps.viewAngles[0];
    angles[1] = ent->client->ps.viewAngles[1];
    angles[2] = ent->client->ps.viewAngles[2];
    angles[0] = ent->client->spectatorSnapshotAngle0;
    angles[1] = ent->client->spectatorSnapshotAngle1;

    AngleVectors(angles, muzzle->forward, muzzle->right, muzzle->up);
    CalcMuzzlePoint(ent, muzzle->origin);
}

/* ------------------------------------------------------------------ */
/*  0x7bd05  FireWeapon                                               */
/* ------------------------------------------------------------------ */

/*
 * Fire the player's current weapon.
 *
 * This function handles weapon firing for all weapon types:
 *  1. Checks if weapon can be fired (vehicle position, etc.)
 *  2. Gets weapon info and calculates muzzle points
 *  3. Calculates spread based on weapon and player state
 *  4. Dispatches to appropriate firing function based on weapon type:
 *     - Type 0: Bullet_Fire (hitscan weapons)
 *     - Type 1: weapon_grenadelauncher_fire (grenades)
 *     - Type 2: Weapon_RocketLauncher_Fire (projectiles)
 *     - Type 3: Weapon_ArtilleryStrike_Fire (spotter/artillery)
 */
void FireWeapon(gentity_t *ent)
{
    weapon_muzzle_t muzzlePoints;
    float minSpread;
    float maxSpread;
    float spread;
    float spreadFraction;
    int weaponType;
    int weapon;

    /* Check if weapon can be fired. */
    if (((ent->client->ps.entityStateFlags & EF_RESTRICTED_MASK) == 0) ||
        (ent->activeState == 0) ||
        (BG_AllowPlayerWeaponAtVehiclePos(ent->client->ps.vehicleType,
                                          ent->client->ps.vehiclePosition) != 0)) {

        /* Get weapon info */
        weapon = ent->s.weapon;
        muzzlePoints.weaponInfo = BG_GetInfoForWeapon(weapon);

        /* Calculate muzzle points */
        CalcMuzzlePoints(ent, &muzzlePoints);

        /* Get the normalized spread accumulator for the shot calculation. */
        spreadFraction = ent->client->damageAlphaFraction;

        /* Calculate spread */
        minSpread = BG_GetMinSpreadForWeapon(&ent->client->ps, ent->s.weapon,
                                             level.time,
                                             ent->client->ps.adsFraction == 1.0f);

        maxSpread = muzzlePoints.weaponInfo->maxSpread;

        /* Interpolate from the stance minimum using the spread accumulator.
         * Windows retains the minimum's live return through this expression;
         * Linux first stores the minimum as binary32. */
        spread = (maxSpread - minSpread) * spreadFraction + minSpread;

        /* Get weapon type */
        weaponType = muzzlePoints.weaponInfo->weaponType;

        /* Dispatch to appropriate firing function */
        if (weaponType == WEAPTYPE_BULLET) {
            Bullet_Fire(ent, spread, muzzlePoints.weaponInfo->flameDamage,
                       &muzzlePoints, ent);
        } else if (weaponType == WEAPTYPE_GRENADE) {
            weapon_grenadelauncher_fire(ent, ent->s.weapon,
                                        &muzzlePoints);
        } else if (weaponType == WEAPTYPE_PROJECTILE) {
            Weapon_RocketLauncher_Fire(ent, spread, &muzzlePoints);
        } else if (weaponType == WEAPTYPE_SPOTTER) {
            Weapon_ArtilleryStrike_Fire(ent, spread, &muzzlePoints);
        } else if (weaponType != WEAPTYPE_GAS) {
            G_Error("Unknown weapon type %i for %s\n", weaponType,
                   muzzlePoints.weaponInfo->pickupName);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  0x7bef7  FireWeaponMelee                                          */
/* ------------------------------------------------------------------ */

/*
 * Fire melee weapon attack.
 *
 * This function handles melee weapon attacks:
 *  1. Checks whether the fire position permits melee.
 *  2. Gets weapon info for the event weapon.
 *  3. Calculates forward/right/up from view angles.
 *  4. Calculates the muzzle point.
 *  5. Calls Weapon_Melee to perform the melee trace and damage.
 */
void FireWeaponMelee(gentity_t *ent)
{
    gclient_t *client = ent->client;
    weapon_muzzle_t muzzlePoints;

    if (((client->ps.entityStateFlags & EF_RESTRICTED_MASK) == 0) ||
        (ent->activeState == 0)) {

        muzzlePoints.weaponInfo = BG_GetInfoForWeapon(ent->s.weapon);

        AngleVectors(client->ps.viewAngles, muzzlePoints.forward, muzzlePoints.right, muzzlePoints.up);
        CalcMuzzlePoint(ent, muzzlePoints.origin);
        Weapon_Melee(ent, muzzlePoints.forward);
    }
}
