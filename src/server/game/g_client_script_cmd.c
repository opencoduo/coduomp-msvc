/*
 * Retail game g_client_script_cmd translation unit (0x2001e6c0..0x200217e0): functions in
 * retail address order.
 */
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "recovered_game.h"
#include "game_globals.h"
#include "scr_vm.h"
#include "g_syscalls.h"
#include "game_functions.h"

/* ---- declarations of the former script_player.c ---- */
#define RELIABLE_SERVER_COMMAND 1
#define PLAYER_CVAR_CLEAN_LIMIT 8192
#define PLAYER_SAY_TEXT_SIZE 1023
#define PLAYER_SAY_PREFIX 20
#define PLAYER_SAY_ALL 0
#define PLAYER_SAY_TEAM 1
#define PLAYER_SAY_SQUAD 3
#define PLAYER_SPECTATE_DENY_MASK_AXIS 0x02u
#define PLAYER_SPECTATE_DENY_MASK_ALLIES 0x04u
#define PLAYER_SPECTATE_DENY_MASK_NONE 0x01u
#define PLAYER_SPECTATE_DENY_MASK_FREELOOK 0x10u
#define PLAYER_FATIGUE_MIN 0.0f
#define PLAYER_FATIGUE_MAX 1.0f
#define AUTODEMO_START_COMMAND "C"
#define AUTODEMO_STOP_COMMAND "D"
#define AUTOSCREENSHOT_COMMAND "E"
#define PLAYER_SWITCH_WEAPON_COMMAND "a %i"
#define GIVEWEAPON_NO_SLOT_ERROR      "Can not give player weapon without having an empty weapon slot\n"
#define PLAYER_NO_WEAPON_NAME "none"
#define PLAYER_PS_FLAG_PING 0x00040000u
#define PLAYER_PING_DURATION_MS 4000
#define PLAYER_ORIGIN_Z_SNAP_OFFSET 1.0f
#define PLAYER_ORIGIN_TELEPORT_BIT 0x00000008u
#define PLAYER_COMPLAINT_DISABLED_COMMAND "m -4"
#define PLAYER_COMPLAINT_PROMPT_COMMAND "m %i"
#define PLAYER_DROP_WEAPON_DEFAULT_TAG "tag_weapon_right"
#define ENTITY_FLAG_VEHICLE_OCCUPANT 0x00100000u
#define ENTITY_FLAG_NO_KNOCKBACK 0x00000008u
#define ENTITY_FLAG_GODMODE 0x00000001u
#define DAMAGE_FLAG_NO_KNOCKBACK 0x04
#define PLAYER_DAMAGE_KNOCKBACK_NORMAL 0.3f
#define PLAYER_DAMAGE_KNOCKBACK_CROUCH 0.15f
#define PLAYER_DAMAGE_KNOCKBACK_PRONE 0.02f
#define PLAYER_DAMAGE_KNOCKBACK_MAX 60
#define PLAYER_DAMAGE_KNOCKBACK_PM_TIME_MIN 50
#define PLAYER_DAMAGE_KNOCKBACK_PM_TIME_MAX 200
#define PLAYER_DAMAGE_KNOCKBACK_DIVISOR 250.0f
#define PLAYER_DAMAGE_SURFACE_TYPE_FLESH 7
#define PLAYER_DAMAGE_IMPACT_EVENT_FLAG 0x00002000u
#define PLAYER_DAMAGE_BULLET_EVENT_FLAGS 0x00000800u
#define PLAYER_DAMAGE_MIN_HEALTH -999
#define PLAYER_SUICIDE_DAMAGE 100000
#define PLAYER_OPENMENU_COMMAND "t %i"
#define PLAYER_OPENMENU_NOMOUSE_COMMAND "t %i 1"
#define PLAYER_CLOSEMENU_COMMAND "u"
#define PLAYER_IPRINTLN_COMMAND "f"
#define PLAYER_IPRINTLN_BOLD_COMMAND "g"
#define UNKNOWN_WEAPON_SLOT_ERROR      "Unknown weaponslot name %s. Valid weaponslots are \"primary\", \"primaryb\", \"pistol\", \"grenade\", and \"smokegrenade\""
#define PLAYER_CLONE_KEEP_S_FLAG 0x00000008u
#define PLAYER_CLONE_PS_FLAGS_MASK 0xffeffff7u
#define PLAYER_CLONE_TEMP_S_FLAG 0x00000400u
#define PLAYER_CLONE_CONTENTS 0x04000000
#define PLAYER_CLONE_CLIPMASK 0x00010001
#define PLAYER_CLONE_LIFETIME_MS 250
uint8_t G_SoundAliasIndex(const char *name);
void G_Say(gentity_t *ent, gentity_t *target, int mode,
                  const char *message);
int G_ModelIndex(const char *modelName);
gentity_t *G_TempEntity(const float *origin, int event);
gentity_t *G_SpawnPlayerClone(void);
void G_SetOrigin(gentity_t *ent, const float *origin);
void G_SetAngle(gentity_t *ent, const float *angles);
int trap_Cvar_VariableIntegerValue(const char *name);


/* Win32 RVA 0x1e6c0: player validation, empty/stack slot checks, weapon grant and start-ammo delta. */
void PlayerCmd_giveWeapon(uint32_t entityNum)
{
    const weaponInfo_t *weaponInfo;
    const char *weaponName;
    int weapon;
    int ammoNeeded;
    int alreadyOwned = 0;
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weaponName = Scr_GetString(0);
    weapon = BG_GetWeaponIndexForName(weaponName) & 0xff;
    alreadyOwned = Com_BitCheck(ent->client->ps.weaponBits, weapon);

    if (BG_GetEmptySlotForWeapon(&ent->client->ps, weapon) == 0 &&
        BG_GetStackSlotForWeapon(&ent->client->ps, weapon, 0) == 0) {
        Scr_ParamError(0, GIVEWEAPON_NO_SLOT_ERROR);
    }

    BG_GivePlayerWeapon(&ent->client->ps, weapon);

    weaponInfo = BG_GetInfoForWeapon(weapon);
    ammoNeeded = weaponInfo->startAmmo - ent->client->ps.ammo[weaponInfo->ammoIndex];

    if (ammoNeeded > 0) {
        Add_Ammo(ent, weapon, ammoNeeded, alreadyOwned == 0);
    }
}

/* Win32 RVA 0x1e7d0: weapon lookup, reserve/clip clears and BG_TakePlayerWeapon. */
void PlayerCmd_takeWeapon(uint32_t entityNum)
{
    int weapon;
    gclient_t *client;
    int ammoIndex;
    int clipIndex;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weapon = BG_GetWeaponIndexForName(Scr_GetString(0)) & 0xff;
    client = ent->client;
    ammoIndex = BG_AmmoForWeapon(weapon);

    client->ps.ammo[ammoIndex] = 0;
    client = ent->client;
    clipIndex = BG_ClipForWeapon(weapon);
    client->ps.clips[clipIndex] = 0;
    BG_TakePlayerWeapon(&ent->client->ps, weapon);
}

/* Win32 RVA 0x1e880: clear currentWeapon, then reserve/clip counts and ownership for weapons 1 through BG_GetNumWeapons(). */
void PlayerCmd_takeAllWeapons(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    ent->client->ps.currentWeapon = 0;

    {
        int weapon = 1;
        for (; weapon <= BG_GetNumWeapons(); weapon++) {
        int clipIndex;

            gclient_t *client = ent->client;
            int ammoIndex = BG_AmmoForWeapon(weapon);

            client->ps.ammo[ammoIndex] = 0;
            client = ent->client;
            clipIndex = BG_ClipForWeapon(weapon);
            client->ps.clips[clipIndex] = 0;
            BG_TakePlayerWeapon(&ent->client->ps, weapon);
        }
    }
}

/* Win32 RVA 0x1e950: publish the current weapon's pickupName, or "none" for a nonpositive index. */
void PlayerCmd_getCurrentWeapon(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    if (ent->client->ps.currentWeapon > 0) {
        Scr_AddString(BG_GetInfoForWeapon(ent->client->ps.currentWeapon)->pickupName);
    } else {
        Scr_AddString(PLAYER_NO_WEAPON_NAME);
    }
}

/* Win32 RVA 0x1e9e0: weapon lookup and the weaponBits ownership result. */
void PlayerCmd_hasWeapon(uint32_t entityNum)
{
    int weapon;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weapon = BG_GetWeaponIndexForName(Scr_GetString(0)) & 0xff;

    if (Com_BitCheck(ent->client->ps.weaponBits, weapon)) {
        Scr_AddBool(1);
    } else {
        Scr_AddBool(0);
    }
}

/* Win32 RVA 0x1ea90: require ownership, send the reliable switch command and publish success. */
void PlayerCmd_switchToWeapon(uint32_t entityNum)
{
    int weapon;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weapon = BG_GetWeaponIndexForName(Scr_GetString(0)) & 0xff;

    if (Com_BitCheck(ent->client->ps.weaponBits, weapon)) {
        trap_SendServerCommand((int)(ent - g_entities), RELIABLE_SERVER_COMMAND,
                               va(PLAYER_SWITCH_WEAPON_COMMAND, weapon));
        Scr_AddBool(1);
    } else {
        Scr_AddBool(0);
    }
}

/* Win32 RVA 0x1eb70: owned-weapon gate, clipSize * count reserve delta and Add_Ammo with clip filling. */
void PlayerCmd_giveClipAmmo(uint32_t entityNum)
{
    const char *weaponName;
    int clipCount;
    int weapon;
    const weaponInfo_t *weaponInfo;
    int ammoIndex;
    int clipSize;
    int ammoNeeded;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weaponName = Scr_GetString(0);
    clipCount = Scr_GetInt(1);
    weapon = BG_GetWeaponIndexForName(weaponName) & 0xff;

    if (Com_BitCheck(ent->client->ps.weaponBits, weapon) == 0) {
        return;
    }

    weaponInfo = BG_GetInfoForWeapon(weapon);
    ammoIndex = weaponInfo->ammoIndex;
    clipSize = weaponInfo->clipSize;
    ammoNeeded =
        clipSize * clipCount - ent->client->ps.ammo[ammoIndex];

    if (ammoNeeded > 0) {
        Add_Ammo(ent, weapon, ammoNeeded, 1);
    }
}

/* Win32 RVA 0x1ec40: owned-weapon gate and startAmmo reserve delta without clip filling. */
void PlayerCmd_giveStartAmmo(uint32_t entityNum)
{
    int weapon;
    const weaponInfo_t *weaponInfo;
    int ammoIndex;
    int startAmmo;
    int ammoNeeded;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weapon = BG_GetWeaponIndexForName(Scr_GetString(0)) & 0xff;

    if (Com_BitCheck(ent->client->ps.weaponBits, weapon) == 0) {
        return;
    }

    weaponInfo = BG_GetInfoForWeapon(weapon);
    ammoIndex = weaponInfo->ammoIndex;
    startAmmo = weaponInfo->startAmmo;
    ammoNeeded = startAmmo - ent->client->ps.ammo[ammoIndex];

    if (ammoNeeded > 0) {
        Add_Ammo(ent, weapon, ammoNeeded, 0);
    }
}

/* Win32 RVA 0x1ed00: owned-weapon gate and maximum reserve delta without clip filling. */
void PlayerCmd_giveMaxAmmo(uint32_t entityNum)
{
    int weapon;
    const weaponInfo_t *weaponInfo;
    int ammoIndex;
    int maxAmmo;
    int ammoNeeded;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weapon = BG_GetWeaponIndexForName(Scr_GetString(0)) & 0xff;

    if (Com_BitCheck(ent->client->ps.weaponBits, weapon) == 0) {
        return;
    }

    weaponInfo = BG_GetInfoForWeapon(weapon);
    ammoIndex = weaponInfo->ammoIndex;
    maxAmmo = BG_GetAmmoTypeMax(ammoIndex);
    ammoNeeded =
        maxAmmo - ent->client->ps.ammo[weaponInfo->ammoIndex];

    if (ammoNeeded > 0) {
        Add_Ammo(ent, weapon, ammoNeeded, 0);
    }
}

/* Win32 RVA 0x1edc0: unowned/nonpositive start-ammo fallback, empty reserve and reserve/start ratio. */
void PlayerCmd_getFractionStartAmmo(uint32_t entityNum)
{
    int weapon;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weapon = BG_GetWeaponIndexForName(Scr_GetString(0)) & 0xff;

    if (Com_BitCheck(ent->client->ps.weaponBits, weapon)) {
    int reserveAmmo;

        const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(weapon);
        int startAmmo = weaponInfo->startAmmo;

        if (startAmmo < 1) {
            Scr_AddFloat(1.0f);
            return;
        }

        reserveAmmo = ent->client->ps.ammo[weaponInfo->ammoIndex];

        if (reserveAmmo < 1) {
            Scr_AddFloat(0.0f);
            return;
        }

        /* Win32 RVA 0x1ee9c..0x1eea5: integer dividend/divisor and one float
         * rounding at the argument store. Linux RVA 0x465f6 agrees. */
        Scr_AddFloat((float)reserveAmmo / startAmmo);
    } else {
        Scr_AddFloat(1.0f);
    }
}

/* Win32 RVA 0x1eed0: unowned/nonpositive maximum fallback, empty reserve and reserve/max ratio. */
void PlayerCmd_getFractionMaxAmmo(uint32_t entityNum)
{
    int weapon;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weapon = BG_GetWeaponIndexForName(Scr_GetString(0)) & 0xff;

    if (Com_BitCheck(ent->client->ps.weaponBits, weapon)) {
    int reserveAmmo;

        const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(weapon);
        int ammoIndex = weaponInfo->ammoIndex;

        if (BG_GetAmmoTypeMax(ammoIndex) < 1) {
            Scr_AddFloat(1.0f);
            return;
        }

        reserveAmmo = ent->client->ps.ammo[weaponInfo->ammoIndex];

        if (reserveAmmo < 1) {
            Scr_AddFloat(0.0f);
            return;
        }

        /* Win32 RVA 0x1ef9b: both integer operands feed the x87 divide directly.
         * Linux RVA 0x4675c instead stores the converted reserve as binary32 first. */
        Scr_AddFloat((float)ent->client->ps.ammo[weaponInfo->ammoIndex] /
                     BG_GetAmmoTypeMax(weaponInfo->ammoIndex));
    } else {
        Scr_AddFloat(1.0f);
    }
}

/* Win32 RVA 0x1efd0: validate the player, read vector 0, unlink, update the
 * player origin and teleport bit, export state, mirror the origin, then relink. */
void PlayerCmd_setOrigin(uint32_t entityNum)
{
    vec3_t origin;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }


    Scr_GetVector(0, origin);
    trap_UnlinkEntity(ent);
    ent->client->ps.psOrigin[0] = origin[0];
    ent->client->ps.psOrigin[1] = origin[1];
    ent->client->ps.psOrigin[2] = origin[2];
    ent->client->ps.psOrigin[2] += PLAYER_ORIGIN_Z_SNAP_OFFSET;
    ent->client->ps.entityStateFlags ^= PLAYER_ORIGIN_TELEPORT_BIT;
    BG_PlayerStateToEntityState(&ent->client->ps, &ent->s, qtrue);
    ent->currentOrigin[0] = ent->client->ps.psOrigin[0];
    ent->currentOrigin[1] = ent->client->ps.psOrigin[1];
    ent->currentOrigin[2] = ent->client->ps.psOrigin[2];
    trap_LinkEntity(ent);
}

void PlayerCmd_setAngles(uint32_t entityNum)
{
    vec3_t angles;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }


    Scr_GetVector(0, angles);
    SetClientViewAngle(ent, angles);
}

void PlayerCmd_useButtonPressed(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (ent->client->currentButtons & PM_BUTTON_ACTIVATE) {
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void PlayerCmd_attackButtonPressed(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (ent->client->currentButtons & PM_BUTTON_FIRE) {
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void PlayerCmd_meleeButtonPressed(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (ent->client->currentButtons & PM_BUTTON_MELEE) {
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void PlayerCmd_isAds(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (ent->client->ps.playerStateFlags & PMF_ADS) {
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void PlayerCmd_isInVehicle(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (ent->s.eFlags & ENTITY_FLAG_VEHICLE_OCCUPANT) {
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void PlayerCmd_isOnGround(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE) {
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void PlayerCmd_pingPlayer(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    ent->client->ps.entityStateFlags |= PLAYER_PS_FLAG_PING;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    ent->client->pingEndTime = level.time + PLAYER_PING_DURATION_MS;
}

void PlayerCmd_SetViewmodel(uint32_t entityNum)
{
    int modelIndex;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    modelIndex = G_ModelIndex(Scr_GetString(0));

    ent->client->viewModelIndex = modelIndex;
}

void PlayerCmd_GetViewmodel(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    Scr_AddString(G_ModelName(ent->client->viewModelIndex));
}

void PlayerCmd_allowComplaint(uint32_t entityNum)
{
    gentity_t *target;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    target = Scr_GetEntity(0);

    if (ent == target) {
        return;
    }

    if (target->client->complaintDisabled != 0) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                               RELIABLE_SERVER_COMMAND,
                               PLAYER_COMPLAINT_DISABLED_COMMAND);
        return;
    }

    trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                           RELIABLE_SERVER_COMMAND,
                           va(PLAYER_COMPLAINT_PROMPT_COMMAND,
                              target->s.number));
    ent->client->pendingComplaintClient = target->s.clientNum;
    ent->client->pendingComplaintTime = level.time + GAME_COMPLAINT_WINDOW_MSEC;
}

void PlayerCmd_showScoreboard(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    Cmd_Score_f(ent);
}

void PlayerCmd_setSpawnWeapon(uint32_t entityNum)
{
    int weapon;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    weapon = BG_GetWeaponIndexForName(Scr_GetString(0)) & 0xff;

    if (Com_BitCheck(ent->client->ps.weaponBits, weapon) != 0) {
        ent->client->ps.currentWeapon = weapon;
        ent->client->ps.weaponState = WEAPON_STATE_IDLE;
    }
}

void PlayerCmd_dropItem(uint32_t entityNum)
{
    const char *itemName;
    int weapon;
    gentity_t *dropped;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    itemName = Scr_GetString(0);
    weapon = BG_GetWeaponIndexForName(itemName) & 0xff;


    if (weapon != 0) {
        const char *tagName;

        if (Scr_GetNumParam() > 1) {
            tagName = Scr_GetString(1);
        } else {
            tagName = PLAYER_DROP_WEAPON_DEFAULT_TAG;
        }

        dropped = Drop_Weapon(ent, weapon, tagName);
    } else {
        gitem_t *item = BG_FindItem(itemName);

        if (item == 0) {
            dropped = 0;
        } else {
            dropped = Drop_Item(ent, item, 0.0f, 0);
        }
    }

    GScr_AddEntity(dropped);
}

void PlayerCmd_finishPlayerDamage(uint32_t entityNum)
{
    int damageFlags;
    int meansOfDeath;
    int weapon;
    int hitLocation;
    int knockback;

    gentity_t *ent;
    gentity_t *inflictor = &g_entities[ENTITYNUM_WORLD];
    gentity_t *attacker = &g_entities[ENTITYNUM_WORLD];
    /* Win32 0x1fa2c: the point vector is populated only when argument 6 is present. */
    vec3_t point;
    vec3_t rawDir;
    vec3_t dir;
    const float *rawDirPtr = 0;
    const float *pointPtr = 0;
    int damage;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    damage = Scr_GetInt(2);

    if (damage <= 0) {
        return;
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (Scr_GetType(0) != 0 &&
        Scr_GetPointerType(0) == SCRIPT_VAR_ENTITY) {
        inflictor = Scr_GetEntity(1);
    }
    if (Scr_GetType(1) != 0 &&
        Scr_GetPointerType(1) == SCRIPT_VAR_ENTITY) {
        attacker = Scr_GetEntity(1);
    }

    damageFlags = Scr_GetInt(3);
    meansOfDeath = G_IndexForMeansOfDeath(Scr_GetString(4));
    weapon = BG_GetWeaponIndexForName(Scr_GetString(5)) & 0xff;

    if (Scr_GetType(6) != 0) {
        Scr_GetVector(6, point);
        pointPtr = point;
    }
    if (Scr_GetType(7) != 0) {
        Scr_GetVector(7, rawDir);
        rawDirPtr = rawDir;
    }

    hitLocation =
        G_GetHitLocationIndexFromString(Scr_GetConstString(8));

    if (rawDirPtr != 0) {
        VectorNormalize2(rawDirPtr, dir);
    } else {
        dir[0] = dir[1] = dir[2] = 0.0f;
    }


    if ((ent->flags & ENTITY_FLAG_NO_KNOCKBACK) == 0 &&
        (damageFlags & DAMAGE_FLAG_NO_KNOCKBACK) == 0) {
        float knockbackScale = PLAYER_DAMAGE_KNOCKBACK_NORMAL;

        if ((ent->client->ps.playerStateFlags &
             PMF_PRONE) != 0) {
            knockbackScale = PLAYER_DAMAGE_KNOCKBACK_PRONE;
        } else if ((ent->client->ps.playerStateFlags &
                    PMF_DUCKED) != 0) {
            knockbackScale = PLAYER_DAMAGE_KNOCKBACK_CROUCH;
        }

        /* Win32 0x1fb12..0x1fb1d converts the live product through _ftol2. */
        knockback = (int)(damage * knockbackScale);
        if (knockback > PLAYER_DAMAGE_KNOCKBACK_MAX) {
            knockback = PLAYER_DAMAGE_KNOCKBACK_MAX;
        }

        if (knockback != 0) {
            vec3_t impulseDelta;

            /* Win32 0x1fb3b..0x1fb88 reuses the reciprocal-scaled base,
             * stores Y/Z impulses as floats and keeps X live through its sum. */
            impulseDelta[0] = dir[0] * ((knockback * g_knockback.value) / PLAYER_DAMAGE_KNOCKBACK_DIVISOR);
            impulseDelta[1] = dir[1] * ((knockback * g_knockback.value) / PLAYER_DAMAGE_KNOCKBACK_DIVISOR);
            impulseDelta[2] = dir[2] * ((knockback * g_knockback.value) / PLAYER_DAMAGE_KNOCKBACK_DIVISOR);

            ent->client->ps.velocity[0] += impulseDelta[0];
            ent->client->ps.velocity[1] += impulseDelta[1];
            ent->client->ps.velocity[2] += impulseDelta[2];

            if (ent->client->ps.pmTime == 0) {
                int pmTime = knockback * 2;

                if (pmTime < PLAYER_DAMAGE_KNOCKBACK_PM_TIME_MIN) {
                    pmTime = PLAYER_DAMAGE_KNOCKBACK_PM_TIME_MIN;
                } else if (pmTime > PLAYER_DAMAGE_KNOCKBACK_PM_TIME_MAX) {
                    pmTime = PLAYER_DAMAGE_KNOCKBACK_PM_TIME_MAX;
                }

                ent->client->ps.pmTime =
                    pmTime;
                ent->client->ps.playerStateFlags |=
                    PMF_NO_GROUNDFRICTION;
            }
        }
    }

    if ((ent->flags & ENTITY_FLAG_GODMODE) != 0) {
        return;
    }

    if (weapon != 0) {
        const weaponInfo_t *weaponInfo =
            (const weaponInfo_t *)BG_GetInfoForWeapon(weapon);

        if (weaponInfo->weaponType == WEAPTYPE_BULLET) {
            gentity_t *temp = G_TempEntity(point, EV_BULLET_HIT);

            temp->s.tempEffectId = DirToByte(dir) & 0xff;
            temp->s.hintStringIndex = DirToByte(dir) & 0xff;
            temp->s.surfType = PLAYER_DAMAGE_SURFACE_TYPE_FLESH;
            temp->s.weapon = attacker->s.weapon;
            temp->s.vehicleEntityNum = attacker->s.number;
            temp->svFlags |= PLAYER_DAMAGE_IMPACT_EVENT_FLAG;
            temp->tempClientNumFc = ent->client->ps.psClientNum;

            weaponInfo = BG_GetInfoForWeapon(weapon);
            temp = G_TempEntity(point, weaponInfo->ricochet == 0 ? EV_BULLET_HIT_CLIENT_SMALL : EV_BULLET_HIT_CLIENT_LARGE);
            temp->s.surfType = PLAYER_DAMAGE_SURFACE_TYPE_FLESH;
            temp->s.weapon = attacker->s.weapon;
            temp->s.vehicleEntityNum = attacker->s.number;
            temp->s.clientNum = ent->client->ps.psClientNum;
            temp->svFlags = PLAYER_DAMAGE_BULLET_EVENT_FLAGS;
            temp->tempClientNumFc = ent->client->ps.psClientNum;
        }
    }

    ent->client->damageTaken += damage;

    if (rawDirPtr != 0) {
        ent->client->damageFrom[0] = dir[0];
        ent->client->damageFrom[1] = dir[1];
        ent->client->damageFrom[2] = dir[2];
        ent->client->damageFromWorld = 0;
    } else {
        ent->client->damageFrom[0] = ent->currentOrigin[0];
        ent->client->damageFrom[1] = ent->currentOrigin[1];
        ent->client->damageFrom[2] = ent->currentOrigin[2];
        ent->client->damageFromWorld = 1;
    }

    ent->health -= damage;
    Scr_AddEntity(attacker);
    Scr_AddInt(damage);
    Scr_Notify(ent, scr_const_damage, 2);

    if (ent->health <= 0) {
    gentity_die_t die;

        if (ent->health < PLAYER_DAMAGE_MIN_HEALTH) {
            ent->health = PLAYER_DAMAGE_MIN_HEALTH;
        }

        ent->attacker = attacker;

        die = ent->die;
        if (die != 0) {
            die(ent, inflictor, attacker, damage, meansOfDeath, weapon, dir,
                hitLocation);
        }
        if (ent->linked == 0) {
            return;
        }
    } else {
        gentity_pain_t pain = ent->pain;
        if (pain != 0) {
            pain(ent, attacker, damage, pointPtr, meansOfDeath, dir, hitLocation);
        }
    }

    ent->client->ps.stats[STAT_HEALTH] = ent->health;
}

void PlayerCmd_Suicide(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    ent->flags &= ~ENTITY_FLAG_GODMODE;
    ent->health = 0;
    ent->client->ps.stats[STAT_HEALTH] = 0;
    player_die(ent, ent, ent, PLAYER_SUICIDE_DAMAGE, MOD_SUICIDE,
               0, 0, 0);
}

void PlayerCmd_OpenMenu(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (ent->client->connectedState == CON_CONNECTED) {
        int menuIndex = GScr_GetScriptMenuIndex(Scr_GetString(0));

        trap_SendServerCommand(entityNum, RELIABLE_SERVER_COMMAND, va(PLAYER_OPENMENU_COMMAND, menuIndex));
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void PlayerCmd_OpenMenuNoMouse(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (ent->client->connectedState == CON_CONNECTED) {
        int menuIndex = GScr_GetScriptMenuIndex(Scr_GetString(0));

        trap_SendServerCommand(entityNum, RELIABLE_SERVER_COMMAND, va(PLAYER_OPENMENU_NOMOUSE_COMMAND, menuIndex));
        Scr_AddInt(1);
    } else {
        Scr_AddInt(0);
    }
}

void PlayerCmd_CloseMenu(uint32_t entityNum)
{
    trap_SendServerCommand(entityNum, RELIABLE_SERVER_COMMAND,
                           PLAYER_CLOSEMENU_COMMAND);
}

int WeaponSlotsNotValid(gentity_t *ent)
{
    return ent->client->sessionState != SESS_STATE_PLAYING;
}

void PlayerCmd_GetWeaponSlotWeapon(uint32_t entityNum)
{
    uint16_t slotName;
    int slot;
    int weapon;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    if (WeaponSlotsNotValid(ent) != 0) {
        Scr_AddConstString(scr_const_none);
        return;
    }

    slotName = Scr_GetConstString(0);
    slot = BG_GetWeaponSlotForName(SL_ConvertToString(slotName));
    if (slot == 0) {
        Scr_ParamError(0, va(UNKNOWN_WEAPON_SLOT_ERROR, SL_ConvertToString(slotName)));
    }
    weapon = (int)(int8_t)ent->client->ps.weaponSlots[slot];

    if (weapon == 0) {
        Scr_AddConstString(scr_const_none);
        return;
    }

    Scr_AddString(((weaponInfo_t*)BG_GetInfoForWeapon(weapon))->pickupName);
}

void PlayerCmd_SetWeaponSlotWeapon(uint32_t entityNum)
{
    uint16_t slotName;
    int slot;
    int oldWeapon;
    int weapon;
    const char *weaponName;
    const weaponInfo_t *weaponInfo;
    int movePrimaryToPrimaryB = 0;
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    slotName = Scr_GetConstString(0);
    slot = BG_GetWeaponSlotForName(SL_ConvertToString(slotName));
    if (slot == 0) {
        Scr_ParamError(0, va(UNKNOWN_WEAPON_SLOT_ERROR, SL_ConvertToString(slotName)));
    }
    weaponName = Scr_GetString(1);

    if (Q_stricmp(weaponName, PLAYER_NO_WEAPON_NAME) == 0) {
        weapon = 0;
    } else {
        weapon = BG_GetWeaponIndexForName(weaponName) & 0xff;
        if (weapon == 0) {
            Scr_ParamError(1, va("Unknown weapon %s.", weaponName));
        }

        weaponInfo = BG_GetInfoForWeapon(weapon);

        if (weaponInfo->slot != slot &&
            !((weaponInfo->slot == WEAPSLOT_PRIMARY ||
               weaponInfo->slot == WEAPSLOT_PRIMARYB) &&
              (slot == WEAPSLOT_PRIMARY ||
               slot == WEAPSLOT_PRIMARYB))) {
            const char *requestedSlotName =
                BG_GetWeaponSlotNameForIndex(slot);
            const char *weaponSlotName =
                BG_GetWeaponSlotNameForIndex(weaponInfo->slot);

            Scr_ParamError(
                1,
                va("Weapon %s goes in the %s weaponslot, not the %s weaponslot.",
                   weaponName, weaponSlotName, requestedSlotName));
        }
    }

    oldWeapon =
        (int)(int8_t)ent->client->ps.weaponSlots[slot];
    if (oldWeapon != 0) {
        BG_TakePlayerWeapon(&ent->client->ps, oldWeapon);
    }

    if (weapon != 0) {
        if (slot == WEAPSLOT_PRIMARYB &&
            ent->client->ps.weaponSlots[WEAPSLOT_PRIMARY] == 0) {
            movePrimaryToPrimaryB = 1;
        }

        BG_GivePlayerWeapon(&ent->client->ps, weapon);

        if (movePrimaryToPrimaryB != 0) {
            ent->client->ps.weaponSlots[WEAPSLOT_PRIMARYB] =
                ent->client->ps.weaponSlots[WEAPSLOT_PRIMARY];
            ent->client->ps.weaponSlots[WEAPSLOT_PRIMARY] = 0;
        }
    }
}

void PlayerCmd_GetWeaponSlotAmmo(uint32_t entityNum)
{
    uint16_t slotName;
    int slot;
    int weapon;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    if (WeaponSlotsNotValid(ent) != 0) {
        Scr_AddInt(0);
        return;
    }

    slotName = Scr_GetConstString(0);
    slot = BG_GetWeaponSlotForName(SL_ConvertToString(slotName));
    if (slot == 0) {
        Scr_ParamError(0, va(UNKNOWN_WEAPON_SLOT_ERROR, SL_ConvertToString(slotName)));
    }
    weapon = (int)(int8_t)ent->client->ps.weaponSlots[slot];

    if (weapon == 0) {
        Scr_AddInt(0);
        return;
    }

    if (BG_WeaponIsClipOnly(weapon) != 0) {
        int clipIndex = BG_ClipForWeapon(weapon);

        Scr_AddInt(ent->client->ps.clips[clipIndex]);
    } else {
        int ammoIndex = BG_AmmoForWeapon(weapon);

        Scr_AddInt(ent->client->ps.ammo[ammoIndex]);
    }
}

void PlayerCmd_SetWeaponSlotAmmo(uint32_t entityNum)
{
    uint16_t slotName;
    int slot;
    int amount;
    int weapon;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    slotName = Scr_GetConstString(0);
    slot = BG_GetWeaponSlotForName(SL_ConvertToString(slotName));
    if (slot == 0) {
        Scr_ParamError(0, va(UNKNOWN_WEAPON_SLOT_ERROR, SL_ConvertToString(slotName)));
    }
    amount = Scr_GetInt(1);
    weapon = (int)(int8_t)ent->client->ps.weaponSlots[slot];

    if (weapon == 0) {
        return;
    }

    if (BG_WeaponIsClipOnly(weapon) != 0) {
        int clipIndex = BG_ClipForWeapon(weapon);

        if (clipIndex != 0) {
            if (amount < 0) {
                amount = 0;
            } else if (amount > BG_GetAmmoClipSize(clipIndex)) {
                amount = BG_GetAmmoClipSize(clipIndex);
            }
            ent->client->ps.clips[clipIndex] = amount;
        }
    } else {
        int ammoIndex = BG_AmmoForWeapon(weapon);

        if (ammoIndex != 0) {
            if (amount < 0) {
                amount = 0;
            } else if (amount > BG_GetAmmoTypeMax(ammoIndex)) {
                amount = BG_GetAmmoTypeMax(ammoIndex);
            }
            ent->client->ps.ammo[ammoIndex] = amount;
        }
    }
}

void PlayerCmd_GetWeaponSlotClipAmmo(uint32_t entityNum)
{
    uint16_t slotName;
    int slot;
    int weapon;
    int clipIndex;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    if (WeaponSlotsNotValid(ent) != 0) {
        Scr_AddInt(0);
        return;
    }

    slotName = Scr_GetConstString(0);
    slot = BG_GetWeaponSlotForName(SL_ConvertToString(slotName));
    if (slot == 0) {
        Scr_ParamError(0, va(UNKNOWN_WEAPON_SLOT_ERROR, SL_ConvertToString(slotName)));
    }
    weapon = (int)(int8_t)ent->client->ps.weaponSlots[slot];

    if (weapon == 0) {
        Scr_AddInt(0);
        return;
    }

    clipIndex = BG_ClipForWeapon(weapon);
    if (clipIndex == 0) {
        Scr_AddInt(0);
        return;
    }

    Scr_AddInt(ent->client->ps.clips[clipIndex]);
}

void PlayerCmd_SetWeaponSlotClipAmmo(uint32_t entityNum)
{
    uint16_t slotName;
    int slot;
    int amount;
    int weapon;
    int clipIndex;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    slotName = Scr_GetConstString(0);
    slot = BG_GetWeaponSlotForName(SL_ConvertToString(slotName));
    if (slot == 0) {
        Scr_ParamError(0, va(UNKNOWN_WEAPON_SLOT_ERROR, SL_ConvertToString(slotName)));
    }
    amount = Scr_GetInt(1);
    weapon = (int)(int8_t)ent->client->ps.weaponSlots[slot];

    if (weapon == 0) {
        Scr_AddInt(0);
        return;
    }

    clipIndex = BG_ClipForWeapon(weapon);
    if (clipIndex != 0) {
        if (amount < 0) {
            amount = 0;
        }
        if (amount > BG_GetAmmoClipSize(clipIndex)) {
            amount = BG_GetAmmoClipSize(clipIndex);
        }
        ent->client->ps.clips[clipIndex] = amount;
    }
}

void iclientprintln(uint32_t entityNum)
{
    Scr_MakeGameMessage(entityNum, PLAYER_IPRINTLN_COMMAND);
}

void iclientprintlnbold(uint32_t entityNum)
{
    Scr_MakeGameMessage(entityNum, PLAYER_IPRINTLN_BOLD_COMMAND);
}

void PlayerCmd_spawn(uint32_t entityNum)
{
    vec3_t origin;
    vec3_t angles;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }



    Scr_GetVector(0, origin);
    Scr_GetVector(1, angles);
    ClientSpawn(ent, origin, angles);
}

void PlayerCmd_setEnterTime(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    ent->client->enterTime = Scr_GetInt(0);
}

void BodyEnd(gentity_t *clone)
{
    clone->s.eFlags &= ~PLAYER_CLONE_TEMP_S_FLAG;
}

void PlayerCmd_ClonePlayer(uint32_t entityNum)
{
    gentity_t *ent;
    gclient_t *client;
    gentity_t *clone;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    client = ent->client;
    clone = G_SpawnPlayerClone();

    clone->s.clientNum = client->ps.psClientNum;
    clone->s.eFlags =
        (clone->s.eFlags & PLAYER_CLONE_KEEP_S_FLAG) |
        (client->ps.entityStateFlags & PLAYER_CLONE_PS_FLAGS_MASK) |
        PLAYER_CLONE_TEMP_S_FLAG;

    G_SetOrigin(clone, ent->currentOrigin);
    G_SetAngle(clone, ent->currentAngles);
    clone->currentOrigin[2] += 1.0f;
    clone->s.pos.trBase[2] +=
        1.0f;

    clone->s.pos.trType =
        TR_GRAVITY;
    clone->s.pos.trTime =
        level.time;
    clone->s.pos.trDelta[0] =
        client->ps.velocity[0];
    clone->s.pos.trDelta[1] =
        client->ps.velocity[1];
    clone->s.pos.trDelta[2] =
        client->ps.velocity[2];

    clone->s.eType = ET_PLAYER_CORPSE;
    clone->scriptContents =
        PLAYER_CLONE_CONTENTS;
    clone->linkedByte16d = 1;
    clone->s.groundEntityNum =
        ENTITYNUM_NONE;
    /* 0x48d3e writes 0x200 to gentity +0x0f8, the server svFlags slot. */
    clone->svFlags =
        SVF_CAPSULE;

    clone->mins[0] = ent->mins[0];
    clone->mins[1] = ent->mins[1];
    clone->mins[2] = ent->mins[2];
    clone->maxs[0] = ent->maxs[0];
    clone->maxs[1] = ent->maxs[1];
    clone->maxs[2] = ent->maxs[2];
    clone->absMin[0] = ent->absMin[0];
    clone->absMin[1] = ent->absMin[1];
    clone->absMin[2] = ent->absMin[2];
    clone->absMax[0] = ent->absMax[0];
    clone->absMax[1] = ent->absMax[1];
    clone->absMax[2] = ent->absMax[2];

    clone->s.legsAnim =
        client->ps.legsAnim;
    clone->s.torsoAnim =
        client->ps.torsoAnim;
    clone->clipmask =
        PLAYER_CLONE_CLIPMASK;

    trap_LinkEntity(clone);

    clone->nextthink =
        level.time + PLAYER_CLONE_LIFETIME_MS;
    clone->think = BodyEnd;

    Scr_AddEntity(clone);
}

void PlayerCmd_SetClientCvar(uint32_t entityNum)
{
    const char *name;
    char messageValue[MAX_STRING_CHARS];
    char cleaned[MAX_STRING_CHARS];
    const char *value;
    int index;

    if (entityNum < MAX_GENTITIES) {
        if (g_entities[entityNum].client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
    }

    name = Scr_GetString(0);
    if (Scr_GetType(1) == SCRIPT_VAR_LOCALIZED_STRING) {
        Scr_ConstructMessageString(1, messageValue, MAX_STRING_CHARS, SCRIPT_MESSAGE_MODE_CLIENT_CVAR_VALUE);
        value = messageValue;
    } else {
        value = Scr_GetString(1);
    }

    (void)strlen(value);
    memset(cleaned, 0, sizeof(cleaned));
    for (index = 0; index < PLAYER_CVAR_CLEAN_LIMIT && value[index]; index++) {
        cleaned[index] = Q_CleanCharacter(value[index]);
        if (cleaned[index] == '"') {
            cleaned[index] = '\'';
        }
    }

    trap_SendServerCommand(
        entityNum,
        RELIABLE_SERVER_COMMAND,
        va("v %s \"%s\"", name, cleaned));
}

void PlayerCmd_FreezeControls(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    ent->client->controlsFrozen = Scr_GetBool(0);
}

void PlayerCmd_DisableWeapon(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    ent->client->ps.playerStateFlags |= PMF_WEAPON_DISABLED;
}

void PlayerCmd_EnableWeapon(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    ent->client->ps.playerStateFlags &= ~PMF_WEAPON_DISABLED;
}

void PlayerCmd_SetReverb(uint32_t entityNum)
{
    float wetLevel;
    float fadeTime;
    const char *roomType;

    if (entityNum < MAX_GENTITIES) {
        if (g_entities[entityNum].client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
    }

    fadeTime = 0.0f;
    wetLevel = 0.5f;
    switch (Scr_GetNumParam()) {
    case 3:
        fadeTime = Scr_GetFloat(2);
    case 2:
        wetLevel = Scr_GetFloat(1);
    case 1:
        /* The command is sent inside the switch: its literal precedes the
         * usage text (retail .rdata 0x20075298/0x20075348). */
        roomType = Scr_GetString(0);
        trap_SendServerCommand(
            entityNum,
            RELIABLE_SERVER_COMMAND,
            va("r \"%s\" %g %g", roomType, (double)wetLevel, (double)fadeTime));
        break;
    default:
        Scr_Error(
            "USAGE: player setReverb(\"roomtype\", wetlevel = 0.5, fadetime = 1);\n"
            "wetlevel is a float from 0 (no effect) to 1 (full effect), "
            "fadetime is in sec and just modifies wetlevel\n");
        break;
    }
}

void ScrCmd_IsLookingAt(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    Scr_AddInt(ent->client->lookAtEntity == Scr_GetEntity(0));
}

void ScrCmd_PlayLocalSound(uint32_t entityNum)
{
    const char *name;
    uint8_t aliasIndex;

    if (entityNum < MAX_GENTITIES) {
        if (g_entities[entityNum].client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
    }

    name = Scr_GetString(0);
    aliasIndex = G_SoundAliasIndex(name);
    trap_SendServerCommand(entityNum, 0, va("s %i", (int)aliasIndex));
}

void ScrCmd_PlayLocalAnnouncerSound(uint32_t entityNum)
{
    const char *name;
    uint8_t aliasIndex;

    if (entityNum < MAX_GENTITIES) {
        if (g_entities[entityNum].client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
    }

    name = Scr_GetString(0);
    aliasIndex = G_SoundAliasIndex(name);
    trap_SendServerCommand(entityNum, 0, va("S %i", (int)aliasIndex));
}

void PlayerCmd_SayAll(uint32_t entityNum)
{
    gentity_t *ent;
    char message[MAX_STRING_CHARS];

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    Scr_ConstructMessageString(0, message + 1, PLAYER_SAY_TEXT_SIZE, SCRIPT_MESSAGE_MODE_CLIENT_CHAT);
    message[0] = PLAYER_SAY_PREFIX;
    G_Say(ent, NULL, PLAYER_SAY_ALL, message);
}

void PlayerCmd_SayTeam(uint32_t entityNum)
{
    gentity_t *ent;
    char message[MAX_STRING_CHARS];

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    Scr_ConstructMessageString(0, message + 1, PLAYER_SAY_TEXT_SIZE, SCRIPT_MESSAGE_MODE_CLIENT_CHAT);
    message[0] = PLAYER_SAY_PREFIX;
    G_Say(ent, NULL, PLAYER_SAY_TEAM, message);
}

void PlayerCmd_SaySquad(uint32_t entityNum)
{
    gentity_t *ent;
    char message[MAX_STRING_CHARS];

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    Scr_ConstructMessageString(0, message + 1, PLAYER_SAY_TEXT_SIZE, SCRIPT_MESSAGE_MODE_CLIENT_CHAT);
    message[0] = PLAYER_SAY_PREFIX;
    G_Say(ent, NULL, PLAYER_SAY_SQUAD, message);
}

void PlayerCmd_AllowSpectateTeam(uint32_t entityNum)
{
    gentity_t *ent;
    uint16_t teamName;
    uint32_t denyMask;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }
    teamName = Scr_GetConstString(0);
    denyMask = 0;
    if (teamName == scr_const_axis) {
        denyMask = PLAYER_SPECTATE_DENY_MASK_AXIS;
    } else if (teamName == scr_const_allies) {
        denyMask = PLAYER_SPECTATE_DENY_MASK_ALLIES;
    } else if (teamName == scr_const_none) {
        denyMask = PLAYER_SPECTATE_DENY_MASK_NONE;
    } else if (teamName == scr_const_freelook) {
        denyMask = PLAYER_SPECTATE_DENY_MASK_FREELOOK;
    } else {
        Scr_ParamError(0, "team must be \"axis\", \"allies\", \"none\", or \"freelook\"");
    }

    if (Scr_GetBool(1)) {
        ent->client->spectateTeamDenyMask &= ~denyMask;
    } else {
        ent->client->spectateTeamDenyMask |= denyMask;
    }
}

void PlayerCmd_GetGuid(uint32_t entityNum)
{
    if (entityNum < MAX_GENTITIES) {
        if (g_entities[entityNum].client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
    }

    if (Scr_GetNumParam() != 0) {
        Scr_Error("USAGE: self getGuid()\n");
    }

    Scr_AddInt(trap_GetGuid(entityNum));
}

void PlayerCmd_GetFatigue(uint32_t entityNum)
{
    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }

    if (Scr_GetNumParam() != 0) {
        Scr_Error("USAGE: self getFatigue()\n");
    }

    Scr_AddFloat(ent->client->ps.fatigueScale);
}

void PlayerCmd_SetFatigue(uint32_t entityNum)
{
    float fatigue;

    gentity_t *ent;

    if (entityNum < MAX_GENTITIES) {
        ent = &g_entities[entityNum];
        if (ent->client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
        ent = NULL;
    }


    if (Scr_GetNumParam() != 1) {
        Scr_Error("USAGE: self setFatigue([0.0,1.0])\n");
    }

    fatigue = Scr_GetFloat(0);
    if (fatigue < PLAYER_FATIGUE_MIN) {
        fatigue = PLAYER_FATIGUE_MIN;
    } else if (fatigue > PLAYER_FATIGUE_MAX) {
        fatigue = PLAYER_FATIGUE_MAX;
    }

    ent->client->ps.fatigueScale = fatigue;
}

void PlayerCmd_AutoDemoStart(uint32_t entityNum)
{
    if (entityNum < MAX_GENTITIES) {
        if (g_entities[entityNum].client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
    }
    if (Scr_GetNumParam() != 0) {
        Scr_Error("USAGE: self autoDemoStart()\n");
    }
    if (trap_Cvar_VariableIntegerValue("g_autodemo")) {
        trap_SendServerCommand(entityNum, RELIABLE_SERVER_COMMAND, AUTODEMO_START_COMMAND);
        Scr_AddInt(1);
    }
}

void PlayerCmd_AutoDemoStop(uint32_t entityNum)
{
    if (entityNum < MAX_GENTITIES) {
        if (g_entities[entityNum].client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
    }
    if (Scr_GetNumParam() != 0) {
        Scr_Error("USAGE: self autoDemoStop()\n");
    }
    if (trap_Cvar_VariableIntegerValue("g_autodemo")) {
        trap_SendServerCommand(entityNum, RELIABLE_SERVER_COMMAND, AUTODEMO_STOP_COMMAND);
        Scr_AddInt(1);
    }
}

void PlayerCmd_ClientAutoScreenshot(uint32_t entityNum)
{
    if (entityNum < MAX_GENTITIES) {
        if (g_entities[entityNum].client == NULL) {
            Scr_Error(va("entity %i is not a player", (int)entityNum));
        }
    } else {
        Scr_Error(va("%i is not a valid entity number", (int)entityNum));
    }
    if (Scr_GetNumParam() != 0) {
        Scr_Error("USAGE: self autoScreenshot()\n");
    }
    if (trap_Cvar_VariableIntegerValue("g_autoscreenshot")) {
        trap_SendServerCommand(entityNum, RELIABLE_SERVER_COMMAND, AUTOSCREENSHOT_COMMAND);
        Scr_AddInt(1);
    }
}

static const script_method_t playerMethods[] = {
    {"giveweapon", PlayerCmd_giveWeapon},
    {"takeweapon", PlayerCmd_takeWeapon},
    {"takeallweapons", PlayerCmd_takeAllWeapons},
    {"getcurrentweapon", PlayerCmd_getCurrentWeapon},
    {"hasweapon", PlayerCmd_hasWeapon},
    {"switchtoweapon", PlayerCmd_switchToWeapon},
    {"givestartammo", PlayerCmd_giveStartAmmo},
    {"giveclipammo", PlayerCmd_giveClipAmmo},
    {"givemaxammo", PlayerCmd_giveMaxAmmo},
    {"getfractionstartammo", PlayerCmd_getFractionStartAmmo},
    {"getfractionmaxammo", PlayerCmd_getFractionMaxAmmo},
    {"setorigin", PlayerCmd_setOrigin},
    {"setplayerangles", PlayerCmd_setAngles},
    {"usebuttonpressed", PlayerCmd_useButtonPressed},
    {"attackbuttonpressed", PlayerCmd_attackButtonPressed},
    {"meleebuttonpressed", PlayerCmd_meleeButtonPressed},
    {"isads", PlayerCmd_isAds},
    {"isinvehicle", PlayerCmd_isInVehicle},
    {"isonground", PlayerCmd_isOnGround},
    {"pingplayer", PlayerCmd_pingPlayer},
    {"setviewmodel", PlayerCmd_SetViewmodel},
    {"getviewmodel", PlayerCmd_GetViewmodel},
    {"sayall", PlayerCmd_SayAll},
    {"sayteam", PlayerCmd_SayTeam},
    {"saysquad", PlayerCmd_SaySquad},
    {"allowcomplaint", PlayerCmd_allowComplaint},
    {"showscoreboard", PlayerCmd_showScoreboard},
    {"setspawnweapon", PlayerCmd_setSpawnWeapon},
    {"dropitem", PlayerCmd_dropItem},
    {"finishplayerdamage", PlayerCmd_finishPlayerDamage},
    {"suicide", PlayerCmd_Suicide},
    {"openmenu", PlayerCmd_OpenMenu},
    {"openmenunomouse", PlayerCmd_OpenMenuNoMouse},
    {"closemenu", PlayerCmd_CloseMenu},
    {"freezecontrols", PlayerCmd_FreezeControls},
    {"disableweapon", PlayerCmd_DisableWeapon},
    {"enableweapon", PlayerCmd_EnableWeapon},
    {"setreverb", PlayerCmd_SetReverb},
    {"getweaponslotweapon", PlayerCmd_GetWeaponSlotWeapon},
    {"setweaponslotweapon", PlayerCmd_SetWeaponSlotWeapon},
    {"getweaponslotammo", PlayerCmd_GetWeaponSlotAmmo},
    {"setweaponslotammo", PlayerCmd_SetWeaponSlotAmmo},
    {"getweaponslotclipammo", PlayerCmd_GetWeaponSlotClipAmmo},
    {"setweaponslotclipammo", PlayerCmd_SetWeaponSlotClipAmmo},
    {"iprintln", iclientprintln},
    {"iprintlnbold", iclientprintlnbold},
    {"spawn", PlayerCmd_spawn},
    {"setentertime", PlayerCmd_setEnterTime},
    {"cloneplayer", PlayerCmd_ClonePlayer},
    {"setclientcvar", PlayerCmd_SetClientCvar},
    {"islookingat", ScrCmd_IsLookingAt},
    {"playlocalsound", ScrCmd_PlayLocalSound},
    {"playlocalannouncersound", ScrCmd_PlayLocalAnnouncerSound},
    {"allowspectateteam", PlayerCmd_AllowSpectateTeam},
    {"getguid", PlayerCmd_GetGuid},
    {"getfatigue", PlayerCmd_GetFatigue},
    {"setfatigue", PlayerCmd_SetFatigue},
    {"autodemostart", PlayerCmd_AutoDemoStart},
    {"autodemostop", PlayerCmd_AutoDemoStop},
    {"autoscreenshot", PlayerCmd_ClientAutoScreenshot},
};

script_method_callback_t Player_GetMethod(const char **name)
{
    const char *requestedName = *name;

    {
        uint32_t index = 0;
        for (; index < sizeof(playerMethods) / sizeof(playerMethods[0]);
             index++) {
            if (strcmp(requestedName, playerMethods[index].name) == 0) {
                *name = playerMethods[index].name;
                return playerMethods[index].callback;
            }
        }
    }

    return 0;
}
