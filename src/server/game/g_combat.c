/*
 * Retail game g_combat translation unit (0x20025620..0x200269a0): functions in
 * retail address order.
 */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include "recovered_game.h"
#include "qcommon/info.h"
#include "game_globals.h"
#include "scr_vm.h"
#include "qcommon/q_string.h"
#include "g_public.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "reference_crt.h"

/* ---- declarations of the former damage.c ---- */
#define HITLOC_TABLE_MAX_INFO_SIZE 8192
void Com_Error(errorParm_t code, const char *format, ...);
void Com_Printf(const char *format, ...);
void G_Error(const char *format, ...);
int trap_FS_FOpenFile(const char *path, int *handle, fsMode_t mode);
void trap_FS_FCloseFile(int handle);
void trap_FS_Read(void *buffer, int length, int handle);

/* ---- declarations of the former player_die.c ---- */
#define PLAYER_DIE_STUCK_CONTENTS 0x04000000u
#define PLAYER_DIE_TURRET_PS_FLAGS 0x00006000u
#define PLAYER_DIE_RANDOM_RANGE 32768.0f
#define PLAYER_DIE_GRENADE_SPEED 160.0f
#define PLAYER_DIE_GRENADE_HEIGHT 40.0f


/* ---- declarations of the former damage_system.c ---- */
#pragma intrinsic(sqrt)

/* ------------------------------------------------------------------ */
/*  Constants                                                          */
/* ------------------------------------------------------------------ */

/* MOD enum and damage flags are defined in recovered_game.h */
#define DAMAGE_VISIBILITY_TRACE_MASK 0x00802091u
#define DAMAGE_VISIBILITY_SAMPLE_RADIUS 15.0f
#define DAMAGE_VISIBILITY_EPSILON 0.00001f /* original float32 0x3727c5ac */
#define RADIUS_DAMAGE_VERTICAL_OFFSET 24.0f /* original float32 0x41c00000 */
#define RADIUS_DAMAGE_BOUNDS_EXPANSION 1.4142135f /* sqrt(2), binary32 0x3fb504f3 */
#define RADIUS_DAMAGE_VEHICLE_BOUNDS_SCALE 0.75f /* original float32 0x3f400000 */
#define RADIUS_DAMAGE_PARTIAL_TRACE_MASK MASK_GRENADE_TRACE
#define RADIUS_DAMAGE_PARTIAL_RADIUS_SCALE 0.2f
#define RADIUS_DAMAGE_PARTIAL_DAMAGE_SCALE 0.1f
#define DAMAGECLIENT_VEHICLE_OCCUPANT_PSF 0x00100000u



static uint16_t hitLocationConstStrings[HITLOC_COUNT]; /* DAT_000d1300 */

float g_fHitLocDamageMult[HITLOC_COUNT];

static const char *hitLocationNames[HITLOC_COUNT] = {
    "none",
    "helmet",
    "head",
    "neck",
    "torso_upper",
    "torso_lower",
    "right_arm_upper",
    "left_arm_upper",
    "right_arm_lower",
    "left_arm_lower",
    "right_hand",
    "left_hand",
    "right_leg_upper",
    "left_leg_upper",
    "right_leg_lower",
    "left_leg_lower",
    "right_foot",
    "left_foot",
    "gun",
};

/* ---- data of this retail unit (former game_globals.c) ---- */
uint8_t bulletPriorityMap[] = {
    1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0
};
uint8_t riflePriorityMap[] = {
    1, 9, 9, 9, 8, 7, 6, 6, 6, 6, 5, 5, 4, 4, 4, 4, 3, 3, 0
};


/* 0x4f4c0 G_HitLocStrcpy: exact original identity supplied by the UO Mac symbol. */
static void G_HitLocStrcpy(char *dest, const char *src)
{
    strcpy(dest, src);
}

/* 0x4f4ea G_ParseHitLocDmgTable */
void G_ParseHitLocDmgTable(void)
{
    parseField_t fields[HITLOC_COUNT];
    char buffer[HITLOC_TABLE_MAX_INFO_SIZE];
    const char *path = "info/mp_lochit_dmgtable";
    const char *magic = "LOCDMGTABLE";
    int handle;
    int fileLength;
    int magicLength = (int)strlen(magic);
    int payloadLength;

    {
        int index = 0;
        for (; index < HITLOC_COUNT; index++) {
            g_fHitLocDamageMult[index] = 1.0f;
            fields[index].key = hitLocationNames[index];
            fields[index].offset = index * (int32_t)sizeof(float);
            fields[index].type = PARSE_FIELD_FLOAT;
            hitLocationConstStrings[index] = Scr_AllocString(hitLocationNames[index], 1);
        }
    }

    g_fHitLocDamageMult[HITLOC_GUN] = 0.0f;

    fileLength = trap_FS_FOpenFile(path, &handle, FS_READ);
    if (fileLength <= 0) {
        Com_Error(ERR_DROP, COM_ERROR_MARKER "Could not load hitloc damage table %s\n",
                  path);
        return;
    }

    trap_FS_Read(buffer, magicLength, handle);
    buffer[magicLength] = '\0';
    if (strncmp(buffer, magic, (size_t)magicLength) != 0) {
        Com_Error(ERR_DROP,
                  COM_ERROR_MARKER
                  "\"%s\" does not appear to be a hitloc damage table\n",
                  path);
        return;
    }

    payloadLength = fileLength - magicLength;
    if (payloadLength >= HITLOC_TABLE_MAX_INFO_SIZE) {
        Com_Error(ERR_DROP,
                  COM_ERROR_MARKER
                  "\"%s\" Is too long of a hitloc damage table to parse\n",
                  path);
        return;
    }

    trap_FS_Read(buffer, payloadLength, handle);
    buffer[payloadLength] = '\0';
    trap_FS_FCloseFile(handle);

    if (Info_Validate(buffer) == 0) {
        Com_Error(ERR_DROP,
                  COM_ERROR_MARKER
                  "\"%s\" is not a valid hitloc damage table\n",
                  path);
        return;
    }

    if (ParseConfigStringToStruct(g_fHitLocDamageMult, fields,
                                  HITLOC_COUNT, buffer, 0, 0,
                                  G_HitLocStrcpy) == 0) {
        G_Error("Error parsing hitloc damage table %s\n", path);
    }
}

/* 0x4f7c7 AddScore */
void AddScore(void)
{
}

/* Win32 RVA 0x25830: attacker-first direction, inflictor fallback, current-yaw
 * fallback, and one vectoyaw call followed directly by integer conversion. */
/* 0x4f7cc LookAtKiller */
void LookAtKiller(gentity_t *self, gentity_t *inflictor, gentity_t *attacker)
{
    vec3_t dir;

    if (attacker != 0 && attacker != self) {
        dir[0] = attacker->currentOrigin[0] - self->currentOrigin[0];
        dir[1] = attacker->currentOrigin[1] - self->currentOrigin[1];
        dir[2] = attacker->currentOrigin[2] - self->currentOrigin[2];
    } else if (inflictor != 0 && inflictor != self) {
        dir[0] = inflictor->currentOrigin[0] - self->currentOrigin[0];
        dir[1] = inflictor->currentOrigin[1] - self->currentOrigin[1];
        dir[2] = inflictor->currentOrigin[2] - self->currentOrigin[2];
    } else {
        self->client->ps.stats[STAT_DEAD_YAW] =
            (int32_t)self->currentAngles[1];
        return;
    }

    self->client->ps.stats[STAT_DEAD_YAW] = (int32_t)vectoyaw(dir);
}

/* Quake 3 modNames: defined after G_ParseHitLocDmgTable, so its strings
 * precede that function's in retail .rdata (0x200762a4..). No initialized
 * object is defined in between, so .data keeps its order. */
const char *modNames[] = {
    "MOD_UNKNOWN",
    "MOD_PISTOL_BULLET",
    "MOD_RIFLE_BULLET",
    "MOD_GRENADE",
    "MOD_GRENADE_SPLASH",
    "MOD_PROJECTILE",
    "MOD_PROJECTILE_SPLASH",
    "MOD_MELEE",
    "MOD_HEAD_SHOT",
    "MOD_MORTAR",
    "MOD_MORTAR_SPLASH",
    "MOD_DYNAMITE",
    "MOD_DYNAMITE_SPLASH",
    "MOD_ARTILLERY",
    "MOD_ARTILLERY_SPLASH",
    "MOD_WATER",
    "MOD_CRUSH",
    "MOD_CRUSH_TANK",
    "MOD_CRUSH_JEEP",
    "MOD_TELEFRAG",
    "MOD_FALLING",
    "MOD_SUICIDE",
    "MOD_TRIGGER_HURT",
    "MOD_EXPLOSIVE",
    "MOD_COLLISION",
    "MOD_FLAME",
    "MOD_MELEE_BINOCULARS"
};

/* 0x4f8fe G_IndexForMeansOfDeath */
int G_IndexForMeansOfDeath(const char *name)
{
    {
        int index = 0;
        for (; index < MOD_COUNT; index++) {
            if (Q_stricmp(name, modNames[index]) == 0) {
                return index;
            }
        }
    }

    Com_Printf("Unknown means of death string '%s'\n", name);
    return 0;
}

/* ------------------------------------------------------------------ */
/*  0x4f972  player_die                                               */
/* ------------------------------------------------------------------ */

void player_die(gentity_t *self, gentity_t *inflictor, gentity_t *attacker,
                int damage, int mod, int weapon, const float *dir, int hitLocation)
{
    gclient_t *client = self->client;
    int i;
    vec3_t grenadeDir;
    vec3_t grenadeStart;

    /* Check if player is in a valid state to die */
    if (client->ps.pmType < PM_TYPE_DEAD) {
        /* Resolve turret/vehicle attackers to their controlling player. */
        if ((attacker->s.eType == ET_TURRET ||
             attacker->s.eType == ET_VEHICLE) &&
            attacker->passEntityNum != ENTITYNUM_NONE) {
            attacker = &g_entities[attacker->passEntityNum];
        }

        /* Notify script system of death */
        Scr_AddEntity(attacker);
        Scr_Notify(self, scr_const_death, 1);

        /* Reset the spectator inactivity timer after the death notification. */
        self->client->spectatorInactivityTime = -1;

        if (weapon != 0 && attacker->client != NULL) {
            if ((attacker->client->ps.entityStateFlags & PLAYER_DIE_TURRET_PS_FLAGS) != 0) {
                gentity_t *turret =
                    &g_entities[attacker->s.vehicleEntityNum];

                if (turret->s.eType == ET_TURRET) {
                    weapon = turret->s.weapon;
                }
            }
        }

        /* Store attacker in entity */
        self->attacker = attacker;

        /* Launch grenade if player had grenade launcher */
        if (self->client->ps.grenadeTimeLeft != 0) {
            float draw;
            const float scale = 1.0f / PLAYER_DIE_RANDOM_RANGE;
            /* Generate random grenade direction */
            draw = (float)rand();
            grenadeDir[0] = (draw * scale) * 2.0f - 1.0f;
            draw = (float)rand();
            grenadeDir[1] = (draw * scale) * 2.0f - 1.0f;
            draw = (float)rand();
            grenadeDir[2] = (float)(draw * scale);
            grenadeDir[0] *= PLAYER_DIE_GRENADE_SPEED;
            grenadeDir[1] *= PLAYER_DIE_GRENADE_SPEED;
            grenadeDir[2] *= PLAYER_DIE_GRENADE_SPEED;

            /* Set grenade start position from entity currentOrigin */
            _VectorCopy(self->currentOrigin, grenadeStart);
            grenadeStart[2] += PLAYER_DIE_GRENADE_HEIGHT;

            /* Grenade damage uses the entity-state weapon slot. */
            fire_grenade(self, grenadeStart, grenadeDir, self->s.weapon);
        }

        /* Play death animation */
        BG_AnimScriptEvent(&self->client->ps, ANIM_EVENT_DEATH,
                           qfalse, qtrue);

        /* Add death event */
        G_AddEvent(self, EV_DEATH, 0);

        /* Notify script system of kill */
        Scr_PlayerKilled(self, inflictor, attacker, damage, mod, weapon, dir, hitLocation);

        /* Update score for spectators watching this player */
        for (i = 0; i < level.maxclients; i++) {
            gclient_t *otherClient = &level.clients[i];
            if (otherClient->connectedState == 2 &&
                otherClient->sessionState == 2 &&
                otherClient->archiveClient == self->s.number) {
                Cmd_Score_f(&g_entities[i]);
            }
        }

        self->takeDamage = 1;

        /* Set death collision contents and clear roll before looking at the killer. */
        self->scriptContents = PLAYER_DIE_STUCK_CONTENTS;
        self->currentAngles[2] = 0.0f;

        /* Look at killer */
        LookAtKiller(self, inflictor, attacker);

        /* Copy death angles from entity to client */
        self->client->ps.viewAngles[0] = self->currentAngles[0];
        self->client->ps.viewAngles[1] = self->currentAngles[1];
        self->client->ps.viewAngles[2] = self->currentAngles[2];

        /* Clear client sound field */
        self->s.clientSound = 0;

        /* Unlink entity */
        trap_UnlinkEntity(self);

        /* Set death-related bounding box adjustment */
        self->maxs[2] = 30.0f;

        /* Relink entity */
        trap_LinkEntity(self);

        /* Clear health */
        self->health = 0;

        /* Clear die callback */
        self->die = NULL;

        /* Relink entity again */
        trap_LinkEntity(self);
    }
}

/* ------------------------------------------------------------------ */
/*  0x4fd4b  G_DamageClient                                           */
/* ------------------------------------------------------------------ */

/*
 * Apply damage to a client entity with hit location multipliers.
 *
 * RECOVERED(UO-GAME-UNK-0177): Client damage checks vehicle occupancy,
 * invulnerability, and applies hit location damage multipliers from
 * g_fHitLocDamageMult table.
 */
void G_DamageClient(gentity_t *target, gentity_t *inflictor, gentity_t *attacker,
                    const float *dir, const float *point, int damage, int flags,
                    int mod, int hitLocation)
{
    int scaledDamage;

    int weapon;

    /* Check if client can take damage */
    if (!target->takeDamage ||
        target->client->noclip != 0 ||
        target->client->ufo != 0 ||
        target->client->connectedState != 2) {  /* Not connected/active */
        return;
    }

    /* Handle vehicle occupant damage */
    if (target->client != NULL &&
        (target->client->ps.entityStateFlags & DAMAGECLIENT_VEHICLE_OCCUPANT_PSF) != 0) {
        /* Scale radius damage for vehicle occupants */
        if ((flags & DAMAGE_RADIUS) != 0) {
            float scale = G_VehicleOccupantRadiusDamageScale(target);
            damage = (int)(damage * scale);
        }

        /* Check vehicle occupant invulnerability */
        if (G_IsVehicleOccupantInvulnerable(target) != 0) {
            /* Allow damage from vehicle itself */
            if (inflictor != NULL && target->passEntityNum != inflictor->s.number) {
                return;
            }
        }
    }

    /* Apply hit location damage multiplier */
    scaledDamage = (int)(damage * g_fHitLocDamageMult[hitLocation]);

    /* Determine hit location type from inflictor */
    if (inflictor != NULL) {
        weapon = inflictor->s.weapon;
    } else if (attacker != NULL) {
        weapon = attacker->s.weapon;
    } else {
        weapon = 0;
    }

    /* Call script damage handler */
    Scr_PlayerDamage(target, inflictor, attacker, scaledDamage, flags, mod,
                     weapon, point, dir, hitLocation);
}

/* ------------------------------------------------------------------ */
/*  0x4fedb  G_Damage                                                 */
/* ------------------------------------------------------------------ */

/*
 * Apply damage to an entity.
 *
 * This is the core damage application function. It handles:
 *  - Client vs non-client entity routing
 *  - Vehicle damage scaling
 *  - Script damage callbacks
 *  - Health reduction and death detection
 *  - Pain and death callbacks
 *
 * RECOVERED(UO-GAME-UNK-0171): Entity damage callback is at offset +0x220,
 * pain callback at +0x224, death callback at +0x228. Entities with a
 * vehicle state pointer use Scr_Vehicle_DamageScale for damage modification.
 */
void G_Damage(gentity_t *target, gentity_t *inflictor, gentity_t *attacker,
              const float *dir, const float *point, int damage, int flags,
              int mod, int hitLocation)
{
    vec3_t normalizedDir;

    /* Client entity - delegate to G_DamageClient */
    if (target->client != NULL) {
        G_DamageClient(target, inflictor, attacker, dir, point, damage, flags, mod, hitLocation);
        return;
    }

    /* Check if non-client target takes damage */
    if (!target->takeDamage) {
        return;
    }

    /* Non-client entity damage path */

    /* Vehicle damage scaling */
    if (target->vehicle != NULL) {
    float scale;

        /* Check vehicle immunity */
        if (G_IsVehicleImmune(target, mod)) {
            return;
        }

        /* Radius damage with less than 100 damage is ignored for vehicles */
        if ((flags & DAMAGE_RADIUS) != 0 && damage < 100) {
            return;
        }

        /* Scale damage based on vehicle type */
        scale = Scr_Vehicle_DamageScale(target, attacker, inflictor, point, mod);
        /* Win32 RVA 0x25dbc multiplies the live scale by integer damage. */
        damage = (int)(damage * scale);
    }

    /* Default inflictor/attacker to world if NULL */
    if (inflictor == NULL) {
        inflictor = &g_entities[ENTITYNUM_WORLD];
    }
    if (attacker == NULL) {
        attacker = &g_entities[ENTITYNUM_WORLD];
    }

    /* Handle mover entities (type 5) */
    if (target->s.eType == ET_MOVER) {
        if (target->use != NULL && target->moverState == 0) {
            Scr_AddEntity(attacker);
            Scr_Notify(target, scr_const_trigger, 1);
            target->use(target, inflictor, attacker);
        }
        return;
    }

    VectorNormalize2(dir, normalizedDir);

    /* Handle mover_alt entities (type 8) - script notify with 6 params */
    if (target->s.eType == ET_SCRIPTMOVER) {
        Scr_AddEntity(inflictor);
        Scr_AddString(modNames[mod]);
        if (point != NULL) {
            Scr_AddVector(point);
        } else {
            Scr_AddVector(target->currentOrigin);
        }
        Scr_AddVector(normalizedDir);
        Scr_AddEntity(attacker);
        Scr_AddInt(damage);
        Scr_Notify(target, scr_const_damage, 6);
        return;
    }

    /* General entity damage */

    /* Check invulnerability flag */
    if ((target->flags & 1) != 0) {
        return;
    }

    /* Clamp minimum damage to 1 */
    if (damage < 1) {
        damage = 1;
    }

    /* Debug damage output */
    if (g_debugDamage.integer != 0) {
        G_Printf("target:%i health:%i damage:%i\n", target->s.number, target->health, damage);
    }

    /* Check for special classname immunity */
    if (target->scriptClassname != scr_const_misc_mg42 && target->scriptClassname != scr_const_misc_turret) {
        /* Apply damage */
        target->health -= damage;
    }

    /* Send script damage notify with 6 parameters */
    Scr_AddEntity(inflictor);
    Scr_AddString(modNames[mod]);
    if (point != NULL) {
        Scr_AddVector(point);
    } else {
        Scr_AddVector(target->currentOrigin);
    }
    Scr_AddVector(normalizedDir);
    Scr_AddEntity(attacker);
    Scr_AddInt(damage);
    Scr_Notify(target, scr_const_damage, 6);

    /* Check for death */
    if (target->health <= 0) {
        /* Clamp health to minimum -999 */
        if (target->health < -999) {
            target->health = -999;
        }

        /* Send death notify */
        Scr_AddEntity(attacker);
        Scr_Notify(target, scr_const_death, 1);

        /* Store attacker reference */
        target->attacker = attacker;

        /* Call death callback if present */
        if (target->die != NULL) {
            target->die(target, inflictor, attacker, damage, mod,
                       inflictor->s.weapon, normalizedDir, hitLocation);
        }
    } else {
        /* Call pain callback if present and health still positive */
        if (target->pain != NULL) {
            if (dir != NULL) {
                /* Store damage direction and point */
                target->damageDir[0] = normalizedDir[0];
                target->damageDir[1] = normalizedDir[1];
                target->damageDir[2] = normalizedDir[2];
                target->damagePoint[0] = point[0];
                target->damagePoint[1] = point[1];
                target->damagePoint[2] = point[2];
            } else {
                /* Clear damage direction fields */
                target->damageDir[0] = target->damageDir[1] = target->damageDir[2] = 0.0f;
                target->damagePoint[0] = target->damagePoint[1] = target->damagePoint[2] = 0.0f;
            }
            target->pain(target, attacker, damage, point, mod, normalizedDir, hitLocation);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Win32 RVA 0x260d0  CanDamage                                       */
/* ------------------------------------------------------------------ */

/*
 * Check if a target entity can be damaged from a given origin.
 * Returns a fractional visibility scale used by radius damage.
 *
 * RECOVERED(UO-GAME-UNK-0178): Uses multiple locational traces from
 * different points on the target to check line of sight. Uses trace
 * mask 0x802091 for damage visibility checks.
 */
float CanDamage(gentity_t *target, const float *origin)
{
    /* Win32 RVA 0x260d0: client samples precede the non-client path; both
     * paths use one trace record and store the center in the first sample. */
    float tracePoints[5][3];
    trace_t trace;
    int hitCount;
    vec3_t viewOrigin;
    vec3_t toOrigin;
    vec3_t side;
    float halfHeight;
    const float sampleRadius = DAMAGE_VISIBILITY_SAMPLE_RADIUS;

    if (target->client != NULL) {
        viewOrigin[0] = target->currentOrigin[0];
        viewOrigin[1] = target->currentOrigin[1];
        viewOrigin[2] = target->currentOrigin[2];
        viewOrigin[2] += target->client->ps.viewHeightCurrent;
        G_AddLean(target, viewOrigin);

        halfHeight = (viewOrigin[2] - target->currentOrigin[2]) * 0.5f;

        toOrigin[0] = origin[0] - target->currentOrigin[0];
        toOrigin[1] = origin[1] - target->currentOrigin[1];
        toOrigin[2] = 0.0f;
        VectorNormalize(toOrigin);

        side[0] = -toOrigin[1];
        side[1] = toOrigin[0];
        side[2] = toOrigin[2];

        /* Win32 RVAs 0x26181..0x261d1 round each viewOrigin+currentOrigin
         * sum to float, then scale by 0.5f in a second rounding. */
        tracePoints[0][0] = viewOrigin[0] + target->currentOrigin[0];
        tracePoints[0][1] = viewOrigin[1] + target->currentOrigin[1];
        tracePoints[0][2] = viewOrigin[2] + target->currentOrigin[2];
        tracePoints[0][0] *= 0.5f;
        tracePoints[0][1] *= 0.5f;
        tracePoints[0][2] *= 0.5f;

        /* Win32 RVAs 0x261d5..0x262c2 store each center+side*radius
         * coordinate before the separate half-height adjustment. */
        tracePoints[1][0] = tracePoints[0][0] + sampleRadius * side[0];
        tracePoints[1][1] = tracePoints[0][1] + sampleRadius * side[1];
        tracePoints[1][2] = tracePoints[0][2] + sampleRadius * side[2];
        tracePoints[1][2] += halfHeight;
        tracePoints[2][0] = tracePoints[0][0] + sampleRadius * side[0];
        tracePoints[2][1] = tracePoints[0][1] + sampleRadius * side[1];
        tracePoints[2][2] = tracePoints[0][2] + sampleRadius * side[2];
        tracePoints[2][2] -= halfHeight;
        tracePoints[3][0] = tracePoints[0][0] + (-sampleRadius) * side[0];
        tracePoints[3][1] = tracePoints[0][1] + (-sampleRadius) * side[1];
        tracePoints[3][2] = tracePoints[0][2] + (-sampleRadius) * side[2];
        tracePoints[3][2] += halfHeight;
        tracePoints[4][0] = tracePoints[0][0] + (-sampleRadius) * side[0];
        tracePoints[4][1] = tracePoints[0][1] + (-sampleRadius) * side[1];
        tracePoints[4][2] = tracePoints[0][2] + (-sampleRadius) * side[2];
        tracePoints[4][2] -= halfHeight;

        hitCount = 0;
        {
            int index = 0;
            for (; index < 5; index++) {
                trap_LocationalTrace(&trace, tracePoints[index], origin, target->s.number,
                                     DAMAGE_VISIBILITY_TRACE_MASK, bulletPriorityMap);
                if (trace.fraction == 1.0) {
                    hitCount++;
                }
            }
        }

        if (hitCount == 0) {
            goto invisible;
        }
        if (hitCount > 3) {
            goto visible;
        }
        return (float)hitCount / 3.0f;
    } else {
        /* Win32 RVAs 0x26340..0x26396 round each absMax+absMin sum to float,
         * then scale by 0.5f in a second rounding (VectorAdd/VectorScale
         * two-step) -- keep the intermediate float rounding. */
        tracePoints[0][0] = target->absMax[0] + target->absMin[0];
        tracePoints[0][1] = target->absMax[1] + target->absMin[1];
        tracePoints[0][2] = target->absMax[2] + target->absMin[2];
        tracePoints[0][0] *= 0.5f;
        tracePoints[0][1] *= 0.5f;
        tracePoints[0][2] *= 0.5f;

        tracePoints[1][0] = tracePoints[0][0] + DAMAGE_VISIBILITY_SAMPLE_RADIUS;
        tracePoints[1][1] = tracePoints[0][1] + DAMAGE_VISIBILITY_SAMPLE_RADIUS;
        tracePoints[1][2] = tracePoints[0][2];
        tracePoints[2][0] = tracePoints[0][0] + DAMAGE_VISIBILITY_SAMPLE_RADIUS;
        tracePoints[2][1] = tracePoints[0][1] - DAMAGE_VISIBILITY_SAMPLE_RADIUS;
        tracePoints[2][2] = tracePoints[0][2];
        tracePoints[3][0] = tracePoints[0][0] - DAMAGE_VISIBILITY_SAMPLE_RADIUS;
        tracePoints[3][1] = tracePoints[0][1] + DAMAGE_VISIBILITY_SAMPLE_RADIUS;
        tracePoints[3][2] = tracePoints[0][2];
        tracePoints[4][0] = tracePoints[0][0] - DAMAGE_VISIBILITY_SAMPLE_RADIUS;
        tracePoints[4][1] = tracePoints[0][1] - DAMAGE_VISIBILITY_SAMPLE_RADIUS;
        tracePoints[4][2] = tracePoints[0][2];

        if (VectorDistanceSquared(tracePoints[0], origin) < DAMAGE_VISIBILITY_EPSILON) {
            goto visible;
        }

        {
            int index = 0;
            for (; index < 5; index++) {
                trap_LocationalTrace(&trace, tracePoints[index], origin, target->s.number,
                                     DAMAGE_VISIBILITY_TRACE_MASK, bulletPriorityMap);
                if (trace.fraction == 1.0) {
                    goto visible;
                }
            }
        }

        goto invisible;
    }
invisible:
    return 0.0f;
visible:
    return 1.0f;
}

/* ------------------------------------------------------------------ */
/*  Win32 RVA 0x264d0  G_RadiusDamage                                  */
/* ------------------------------------------------------------------ */

/*
 * Apply radius damage to all entities within blast radius.
 *
 * Calculates damage falloff based on distance from explosion origin,
 * checks line of sight, and applies damage to affected entities.
 *
 * Win32 RVAs 0x264d0..0x26961 define entity selection, distance falloff,
 * visibility, partial trace and the accuracy-hit return value.
 *
 * RECOVERED(UO-GAME-UNK-0172): Uses trap_EntitiesInBox with bounding box
 * expanded by radius * sqrt(2). Damage scales linearly from maxDamage
 * at origin to minDamage at radius distance.
 */
int G_RadiusDamage(const float *origin, gentity_t *inflictor, gentity_t *attacker,
                   float maxDamage, float minDamage, float radius, gentity_t *ignore,
                   int mod)
{
    float expandRadius;

    vec3_t mins, maxs;
    int entityList[1024];
    int numEntities;
    int i;
    gentity_t *ent;
    vec3_t delta;
    float distance;
    float damage;
    vec3_t dir;
    int hitAny = 0;

    /* Validate parameters */
    if (attacker == NULL) {
        return 0;
    }

    /* Clamp minimum radius */
    if (radius < 1.0f) {
        radius = 1.0f;
    }

    /* Calculate bounding box (expanded by sqrt(2) for diagonal coverage). */
    expandRadius = radius * RADIUS_DAMAGE_BOUNDS_EXPANSION;
    for (i = 0; i < 3; i++) {
        mins[i] = origin[i] - expandRadius;
        maxs[i] = origin[i] + expandRadius;
    }

    /* Find all entities in bounding box */
    numEntities = trap_EntitiesInBox(mins, maxs, entityList, 1024,
                                     MASK_ALL);

    /* Process each entity */
    for (i = 0; i < numEntities; i++) {
    float damageScale;

        ent = &g_entities[entityList[i]];

        /* Skip ignored entity */
        if (ent == ignore) {
            continue;
        }

        /* Skip entities that don't take damage */
        if (!ent->takeDamage) {
            continue;
        }

        if (ent->contents == 0) {
            delta[0] = ent->currentOrigin[0] - origin[0];
            delta[1] = ent->currentOrigin[1] - origin[1];
            delta[2] = ent->currentOrigin[2] - origin[2];
        } else if (ent->vehicle != NULL) {
            {
                int axis = 0;
                for (; axis < 3; axis++) {
                    /* Win32 RVAs 0x26614..0x26656 retain each adjusted bound
                     * through its comparison and subtraction; only delta rounds
                     * to float. Do not introduce a rounded bound temporary. */
                    if (origin[axis] <
                        ent->absMin[axis] -
                            ent->mins[axis] * RADIUS_DAMAGE_VEHICLE_BOUNDS_SCALE) {
                        delta[axis] = (ent->absMin[axis] -
                                       ent->mins[axis] *
                                           RADIUS_DAMAGE_VEHICLE_BOUNDS_SCALE) -
                                      origin[axis];
                    } else if (ent->absMax[axis] -
                                   ent->maxs[axis] *
                                       RADIUS_DAMAGE_VEHICLE_BOUNDS_SCALE <
                               origin[axis]) {
                        delta[axis] = origin[axis] -
                                      (ent->absMax[axis] -
                                       ent->maxs[axis] *
                                           RADIUS_DAMAGE_VEHICLE_BOUNDS_SCALE);
                    } else {
                        delta[axis] = 0.0f;
                    }
                }
            }
        } else {
            {
                int axis = 0;
                for (; axis < 3; axis++) {
                    if (origin[axis] < ent->absMin[axis]) {
                        delta[axis] = ent->absMin[axis] - origin[axis];
                    } else if (origin[axis] > ent->absMax[axis]) {
                        delta[axis] = origin[axis] - ent->absMax[axis];
                    } else {
                        delta[axis] = 0.0f;
                    }
                }
            }
        }

        distance = sqrt((double)(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]));

        /* Skip entities outside radius */
        if (distance >= radius) {
            continue;
        }
        if (ent->client != NULL && level.radiusDamageIgnorePlayersActive != 0) {
            continue;
        }

        /* Calculate damage with linear falloff */
        damage = (maxDamage - minDamage) * (1.0f - distance / radius) + minDamage;

        /* Check line of sight */
        damageScale = CanDamage(ent, origin);
        if (damageScale > 0.0f) {
            if (LogAccuracyHit(ent, attacker)) {
                hitAny = 1;
            }

            dir[0] = ent->currentOrigin[0] - origin[0];
            dir[1] = ent->currentOrigin[1] - origin[1];
            /* Win32 RVAs 0x26790..0x2679f retain the Z difference through
             * the offset addition and store the final coordinate as float. */
            dir[2] = ent->currentOrigin[2] - origin[2];
            dir[2] += RADIUS_DAMAGE_VERTICAL_OFFSET;
            /* Direct line of sight - apply full damage */
            G_Damage(ent, inflictor, attacker, dir, origin,
                    (int32_t)(damage * damageScale),
                    DAMAGE_RADIUS, mod, 0);
        } else {
            /* No direct line of sight - check for partial damage through geometry */
            /* Trace to entity midpoint */
            trace_t trace;
            vec3_t midpoint;
            vec3_t midpointSum;
            float midpointDistance;

            /* Win32 RVAs 0x267b0..0x26827 retain the X sum, store Y/Z
             * sums as float, then multiply by the double constant 0.5. */
            midpointSum[0] = ent->absMax[0] + ent->absMin[0];
            midpointSum[1] = ent->absMax[1] + ent->absMin[1];
            midpointSum[2] = ent->absMax[2] + ent->absMin[2];
            midpointSum[0] *= 0.5;
            midpointSum[1] *= 0.5;
            midpointSum[2] *= 0.5;
            midpoint[0] = midpointSum[0];
            midpoint[1] = midpointSum[1];
            midpoint[2] = midpointSum[2];
            trap_Trace(&trace, origin, vec3_origin, vec3_origin, midpoint,
                       ENTITYNUM_NONE, RADIUS_DAMAGE_PARTIAL_TRACE_MASK);

            if (trace.fraction < 1.0) {
                midpoint[0] -= origin[0];
                midpoint[1] -= origin[1];
                midpoint[2] -= origin[2];
                /* Win32 RVAs 0x26861..0x26884 retain the Z difference
                 * while also storing it, then accumulate Z, Y, X. */
                midpointDistance = sqrt((double)(midpoint[0] * midpoint[0] + midpoint[1] * midpoint[1] + midpoint[2] * midpoint[2]));

                /* Apply 10% damage if the blocked midpoint is within 20% of
                 * radius. Win32 RVAs 0x26884..0x26893 compare the live root
                 * with radius*0.2 without an intermediate float store. */
                if (midpointDistance < radius * RADIUS_DAMAGE_PARTIAL_RADIUS_SCALE) {
                    /* Win32 RVAs 0x268dd..0x26905 recompute the raised direction. */
                    if (LogAccuracyHit(ent, attacker)) {
                        hitAny = 1;
                    }

                    dir[0] = ent->currentOrigin[0] - origin[0];
                    dir[1] = ent->currentOrigin[1] - origin[1];
                    /* Same live Z difference through the offset as above. */
                    dir[2] = ent->currentOrigin[2] - origin[2];
                    dir[2] += RADIUS_DAMAGE_VERTICAL_OFFSET;
                    G_Damage(ent, inflictor, attacker, dir, origin,
                            (int32_t)(damage * RADIUS_DAMAGE_PARTIAL_DAMAGE_SCALE),
                            DAMAGE_RADIUS, mod, 0);
                }
            }
        }
    }

    return hitAny;
}

/* 0x511dc G_GetHitLocationString */
uint16_t G_GetHitLocationString(int hitLocation)
{
    return hitLocationConstStrings[hitLocation];
}

/* 0x511f9 G_GetHitLocationIndexFromString */
int G_GetHitLocationIndexFromString(uint16_t hitLocationName)
{
    {
        int index = 0;
        for (; index < HITLOC_COUNT; index++) {
            if (hitLocationConstStrings[index] == hitLocationName) {
                return index;
            }
        }
    }

    return 0;
}
