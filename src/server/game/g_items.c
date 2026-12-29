/*
 * Retail game g_items translation unit (0x200283e0..0x2002ab50): functions in
 * retail address order.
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

extern const int bg_numItems;
extern gitem_t bg_itemlist[];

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

/* Original item records are initialized data; weapon definitions fill the
 * reserved weapon rows during setup. Keep the final null sentinel. */
#define BG_EMPTY_WEAPON_ITEM(name) { name, "", "", "", "", "", "", 0, IT_BAD, 0, 0, 0 }


weaponInfo_t *BG_AllocWeaponInfoDefaults(int weapon, const parseField_t *fields, int fieldCount);

#define PM_DEBUG_STATE_UNSET (-1)


/* Functions used before their definition in retail order. */
gentity_t *Drop_Weapon(gentity_t *ent, int weapon, const char *tagName);
void Touch_Item(gentity_t *itemEnt, gentity_t *player, int traceMode);
void RegisterItem(int itemIndex, int updateConfigString);


/* Stock addresses each registration flag with scale four and clears this
 * 256-entry table as one 0x400-byte span. */
int32_t itemRegistered[ITEM_REGISTERED_COUNT];

void Fill_Clip(gclient_t *client, int weapon)
{
    int ammoIndex = BG_AmmoForWeapon(weapon);
    int clipIndex = BG_ClipForWeapon(weapon);
    int refill;

    if (weapon <= 0 || weapon > BG_GetNumWeapons()) {
        return;
    }

    refill = BG_GetAmmoClipSize(clipIndex) - client->ps.clips[clipIndex];
    if (refill > client->ps.ammo[ammoIndex]) {
        refill = client->ps.ammo[ammoIndex];
    }

    if (refill != 0) {
        client->ps.ammo[ammoIndex] -= refill;
        client->ps.clips[clipIndex] += refill;
    }
}

int Add_Ammo(gentity_t *ent, int weapon, int amount, qboolean fillClip)
{
    int ammoIndex = BG_AmmoForWeapon(weapon);
    int clipIndex = BG_ClipForWeapon(weapon);
    qboolean clipOnly = qfalse;
    int oldAmmo = ent->client->ps.ammo[ammoIndex];
    int oldClip = ent->client->ps.clips[clipIndex];

    ent->client->ps.ammo[ammoIndex] += amount;
    if (BG_WeaponIsClipOnly(weapon)) {
        BG_GivePlayerWeapon(&ent->client->ps, weapon);
        clipOnly = qtrue;
    }

    if (fillClip || clipOnly) {
        Fill_Clip(ent->client, weapon);
    }

    if (clipOnly) {
        ent->client->ps.ammo[ammoIndex] = 0;
    } else {
        if (ent->client->ps.ammo[ammoIndex] > BG_GetAmmoTypeMax(ammoIndex)) {
            ent->client->ps.ammo[ammoIndex] = BG_GetAmmoTypeMax(ammoIndex);
        }
    }

    if (ent->client->ps.clips[clipIndex] > BG_GetAmmoClipSize(clipIndex)) {
        ent->client->ps.clips[clipIndex] = BG_GetAmmoClipSize(clipIndex);
    }

    if (((const weaponInfo_t *)BG_GetInfoForWeapon(weapon))->sharedAmmoCapIndex >= 0) {
        amount = BG_GetMaxPickupableAmmo(&ent->client->ps, weapon);
        if (amount < 0) {
            if (BG_WeaponIsClipOnly(weapon)) {
                ent->client->ps.clips[clipIndex] += amount;
                if (ent->client->ps.clips[clipIndex] <= 0) {
                    ent->client->ps.clips[clipIndex] = 0;
                    BG_TakePlayerWeapon(&ent->client->ps, weapon);
                    return 0;
                }
            } else {
                ent->client->ps.ammo[ammoIndex] += amount;
                if (ent->client->ps.ammo[ammoIndex] < 0) {
                    ent->client->ps.ammo[ammoIndex] = 0;
                }
            }
        }
    }

    return (ent->client->ps.ammo[ammoIndex] - oldAmmo) +
           (ent->client->ps.clips[clipIndex] - oldClip);
}

int Pickup_Ammo(gentity_t *itemEnt, gentity_t *player)
{
    int count = itemEnt->itemCount;

    if (count == 0) {
        count = itemEnt->itemInfo->quantity;
    }

    if (Add_Ammo(player, itemEnt->itemInfo->weapon, count, qfalse) == 0) {
        return 0;
    }

    if (BG_WeaponIsClipOnly(itemEnt->itemInfo->weapon) != 0) {
        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                               va("f \"GAME_PICKUP_CLIPONLY_AMMO\x14%s\"",
                                  ((const weaponInfo_t *)BG_GetInfoForWeapon(itemEnt->itemInfo->weapon))->displayName));
    } else {
        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                               va("f \"GAME_PICKUP_AMMO\x14%s\"",
                                  ((const weaponInfo_t *)BG_GetInfoForWeapon(itemEnt->itemInfo->weapon))->displayName));
    }

    Scr_AddEntity(player);
    Scr_Notify(itemEnt, scr_const_trigger, 1);
    return PICKUP_AMMO_RESPAWN_TIME;
}

int Pickup_Weapon(gentity_t *itemEnt, gentity_t *player, int *event, int traceMode)
{
    int alreadyOwned = 0;
    gentity_t *dropped = NULL;
    int weapon = itemEnt->itemInfo->weapon;
    const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(weapon);
    int reserveCount, clipCount;

    if (itemEnt->itemCount < 0) {
        reserveCount = 0;
    } else {
        if (itemEnt->itemCount == 0) {
            int maxAmmo = weaponInfo->dropAmmoMax;
            int minAmmo = weaponInfo->dropAmmoMin;
            if (maxAmmo < minAmmo) {
                maxAmmo = minAmmo;
                minAmmo = weaponInfo->dropAmmoMax;
            }
            if (maxAmmo == 0 && minAmmo == 0) {
                int clipSize = BG_GetAmmoClipSize(BG_ClipForWeapon(weapon));
                itemEnt->itemCount = Script_RoundToNearestInt((coduo_crt_randf() + 1.0f) * (clipSize - 1) * 0.5f) + 1;
            } else if (maxAmmo < 0) {
                itemEnt->itemCount = 0;
            } else {
                int count;
                if (maxAmmo != minAmmo) {
                    count = coduo_server_randrange(minAmmo, maxAmmo);
                } else {
                    count = minAmmo;
                }
                itemEnt->itemCount = count;
                if (count <= 0) {
                    itemEnt->itemCount = 0;
                }
            }
        }
        if (itemEnt->itemCount > BG_GetAmmoTypeMax(BG_AmmoForWeapon(weapon))) {
            itemEnt->itemCount = BG_GetAmmoTypeMax(BG_AmmoForWeapon(weapon));
        }
        reserveCount = itemEnt->itemCount;
    }

    if (itemEnt->droppedClipCount < 0) {
        clipCount = 0;
    } else {
        if (itemEnt->droppedClipCount == 0) {
            if (itemEnt->itemCount < 0) {
                itemEnt->droppedClipCount = 0;
            } else {
                itemEnt->droppedClipCount = BG_GetAmmoClipSize(BG_ClipForWeapon(weapon));
                if (itemEnt->droppedClipCount > itemEnt->itemCount) {
                    itemEnt->droppedClipCount = itemEnt->itemCount;
                }
                itemEnt->itemCount -= itemEnt->droppedClipCount;
                reserveCount = itemEnt->itemCount;
            }
        }
        if (itemEnt->droppedClipCount > BG_GetAmmoClipSize(BG_ClipForWeapon(weapon))) {
            itemEnt->droppedClipCount = BG_GetAmmoClipSize(BG_ClipForWeapon(weapon));
        }
        clipCount = itemEnt->droppedClipCount;
    }

    alreadyOwned = Com_BitCheck(player->client->ps.weaponBits, weapon);
    if (!alreadyOwned) {
        if (player->client->ps.currentWeapon) {
            if (!Com_BitCheck(player->client->ps.weaponBits, player->client->ps.currentWeapon)) {
                return 0;
            }
            if (!BG_IsPlayerWeaponInSlot(&player->client->ps, player->client->ps.currentWeapon, qtrue)) {
                if (!BG_GetStackSlotForWeapon(&player->client->ps, player->client->ps.currentWeapon,
                        BG_GetInfoForWeapon(player->client->ps.currentWeapon)->slot) &&
                    !BG_GetEmptySlotForWeapon(&player->client->ps, weapon)) {
                    Com_Printf("WARNING: cannot swap out a debug weapon (can result from too many weapons given to the player)\n");
                    return 0;
                }
            }
        }

        if (!BG_GetEmptySlotForWeapon(&player->client->ps, weapon)) {
            if (!BG_GetStackSlotForWeapon(&player->client->ps, weapon,
                    BG_GetInfoForWeapon(player->client->ps.currentWeapon)->slot)) {
                if (weaponInfo->slot == BG_GetInfoForWeapon(player->client->ps.currentWeapon)->slot) {
                    dropped = Drop_Weapon(player, player->client->ps.currentWeapon, NULL);
                } else if (weaponInfo->slot == WEAPSLOT_PISTOL || weaponInfo->slot == WEAPSLOT_GRENADE ||
                           weaponInfo->slot == WEAPSLOT_SMOKE_GRENADE || weaponInfo->slot == WEAPSLOT_SATCHEL ||
                           weaponInfo->slot == WEAPSLOT_BINOCULAR) {
                    dropped = Drop_Weapon(player, (int)(int8_t)player->client->ps.weaponSlots[weaponInfo->slot], NULL);
                } else {
                    int slot;
                    int oldWeapon;
                    for (slot = WEAPSLOT_PRIMARY_FIRST; slot <= WEAPSLOT_PRIMARY_SECOND; slot++) {
                        int ammoIndex, clipIndex;
                        oldWeapon = (int)(int8_t)player->client->ps.weaponSlots[slot];
                        ammoIndex = BG_AmmoForWeapon(weapon);
                        clipIndex = BG_ClipForWeapon(weapon);
                        if (player->client->ps.ammo[ammoIndex] == 0 && player->client->ps.clips[clipIndex] == 0) {
                            dropped = Drop_Weapon(player, oldWeapon, NULL);
                            break;
                        }
                    }
                    if (slot > WEAPSLOT_PRIMARY_SECOND) {
                        trap_SendServerCommand((int)(player - g_entities), 0, va("f \"GAME_CANT_GET_PRIMARY_WEAP_MESSAGE\""));
                        return 0;
                    }
                }

                if (dropped) {
                    vec3_t end;
                    if (itemEnt->flags & DROPPED_ITEM_FLAGS) {
                        end[0] = itemEnt->currentOrigin[0];
                        end[1] = itemEnt->currentOrigin[1];
                        end[2] = itemEnt->currentOrigin[2];
                        G_SetOrigin(dropped, end);
                        G_SetAngle(dropped, itemEnt->currentAngles);
                        trap_LinkEntity(dropped);
                    } else {
                        trace_t trace;
                        end[0] = dropped->currentOrigin[0];
                        end[1] = dropped->currentOrigin[1];
                        end[2] = dropped->currentOrigin[2] - WEAPON_REDROP_TRACE_DISTANCE;
                        trap_Trace(&trace, dropped->currentOrigin, dropped->mins, dropped->maxs, end,
                                   dropped->s.number, dropped->clipmask);
                        if (trace.fraction < 1.0f) {
                            G_SetOrigin(dropped, trace.endpos);
                            trap_LinkEntity(dropped);
                        }
                    }
                } else if (!BG_GetEmptySlotForWeapon(&player->client->ps, weapon)) {
                    return 0;
                }
            }
        }

        BG_GivePlayerWeapon(&player->client->ps, weapon);
        if (traceMode == ITEM_TOUCH_MANUAL) {
            trap_SendServerCommand((int)(player - g_entities), 1, va("a %i", weapon));
        }
    }

    if (alreadyOwned) {
        int added;
        *event = PICKUP_EVENT_EXISTING_WEAPON_AMMO;
        reserveCount += clipCount;
        added = Add_Ammo(player, weapon, reserveCount, qfalse);
        if (added) {
            if (BG_WeaponIsClipOnly(weapon)) {
                trap_SendServerCommand((int)(player - g_entities), 0,
                                       va("f \"GAME_PICKUP_CLIPONLY_AMMO\x14%s\"", weaponInfo->displayName));
            } else {
                trap_SendServerCommand((int)(player - g_entities), 0,
                                       va("f \"GAME_PICKUP_AMMO\x14%s\"", weaponInfo->displayName));
            }
        }
        if (added != reserveCount) {
            itemEnt->itemCount -= added;
            if (itemEnt->itemCount <= 0) {
                itemEnt->droppedClipCount += itemEnt->itemCount;
                itemEnt->itemCount = -1;
                if (itemEnt->droppedClipCount <= 0) {
                    itemEnt->droppedClipCount = -1;
                }
            }
            if ((itemEnt->itemCount > 0 || itemEnt->droppedClipCount > 0) && g_weaponAmmoPools.integer) {
                return 0;
            }
        }
    } else {
        if (clipCount >= 0) {
            if (clipCount > BG_GetAmmoClipSize(BG_ClipForWeapon(weapon))) {
                reserveCount += clipCount - BG_GetAmmoClipSize(BG_ClipForWeapon(weapon));
                clipCount = BG_GetAmmoClipSize(BG_ClipForWeapon(weapon));
            }
            player->client->ps.clips[BG_ClipForWeapon(weapon)] = clipCount;
        }
        Add_Ammo(player, weapon, reserveCount, clipCount == -1);
    }

    if (dropped) {
        Scr_AddEntity(dropped);
    } else {
        Scr_AddUndefined();
    }
    Scr_AddEntity(player);
    Scr_Notify(itemEnt, scr_const_trigger, 2);
    if (!(itemEnt->spawnflags & ITEM_SPAWNFLAG_WEAPON_RESPAWN)) {
        return -1;
    }
    return g_weaponRespawn.integer;
}

int Pickup_Health(gentity_t *itemEnt, gentity_t *player)
{
    int healthLimit;
    int amount = 0;
    int oldHealth;

    if (itemEnt->itemInfo->quantity == PICKUP_HEALTH_SMALL ||
        itemEnt->itemInfo->quantity == PICKUP_HEALTH_LARGE) {
        healthLimit = player->client->ps.stats[STAT_MAX_HEALTH] * 2;
    } else {
        healthLimit = player->client->ps.stats[STAT_MAX_HEALTH];
    }

    amount = itemEnt->itemCount;
    if (amount == 0) {
        amount = itemEnt->itemInfo->quantity;
    }

    oldHealth = player->health;
    /* Stock 0x543fc: fild amount * fild maxHealth * 0.01f(DWORD), fistp trunc. */
    player->health += (int32_t)((float)amount * player->client->ps.stats[STAT_MAX_HEALTH] * 0.01f);

    if (player->health > healthLimit) {
        player->health = healthLimit;
    } else {
        /* Stock 0x5447b/0x544cf: (int)(health*100) fild / fild maxHealth, fistp
         * trunc.  The *100 is integer arithmetic before the fild. */
        int currentPercent = (int32_t)((float)(player->health * 100) / player->client->ps.stats[STAT_MAX_HEALTH]);
        int oldPercent;

        if (currentPercent < 1) {
            currentPercent = 1;
        } else if (currentPercent > 100) {
            currentPercent = 100;
        }

        oldPercent = (int32_t)((float)(oldHealth * 100) / player->client->ps.stats[STAT_MAX_HEALTH]);
        if (oldPercent < 1) {
            oldPercent = 1;
        }

        oldPercent += amount;
        if (oldPercent > 100) {
            oldPercent = 100;
        }

        if (currentPercent != oldPercent) {
            player->health = (oldPercent * player->client->ps.stats[STAT_MAX_HEALTH]) / 100;
        }
    }

    player->client->ps.stats[STAT_HEALTH] = player->health;
    trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                           va("f \"GAME_PICKUP_HEALTH\x15%i\"", amount));
    Scr_AddEntity(player);
    Scr_Notify(itemEnt, scr_const_trigger, 1);
    return PICKUP_HEALTH_NO_RESPAWN;
}

void RespawnItem(gentity_t *ent)
{
    if ((uint16_t)ent->teamName != 0) {
        int teamCount;
        int selected;

        if (ent->teamMaster == 0) {
            G_Error("RespawnItem: bad teammaster");
        }

        ent = ent->teamMaster;
        teamCount = 0;
        {
            gentity_t *candidate = ent;
            for (; candidate != 0;
                 candidate = candidate->teamChain) {
                teamCount++;
            }
        }

        selected = rand() % teamCount;
        for (; selected > 0; selected--) {
            ent = ent->teamChain;
        }
    }

    ent->scriptContents = ITEM_RESPAWN_PACKED_STATE;
    ent->flags &= ~FL_NOCLIENT;
    ent->svFlags &= ~ITEM_SVF_RESPAWNING;
    trap_LinkEntity(ent);
    G_AddEvent(ent, EV_ITEM_RESPAWN, 0);
    ent->nextthink = 0;
}

void Touch_Item_Auto(gentity_t *itemEnt, gentity_t *other, int traceMode)
{
    itemEnt->activeState = 1;
    Touch_Item(itemEnt, other, traceMode);
}

void Touch_Item(gentity_t *itemEnt, gentity_t *player, int traceMode)
{
    char cleanName[CLIENT_CLEAN_NAME_LEN];
    int event = EV_ITEM_PICKUP;
    int respawnSeconds;

    if (itemEnt->activeState == 0) {
        return;
    }

    itemEnt->activeState = 0;

    if (player->client == 0) {
        return;
    }
    if (player->health < 1) {
        return;
    }

    if (BG_CanItemBeGrabbed(&itemEnt->s, &player->client->ps,
                            traceMode) == 0 &&
        traceMode != ITEM_TOUCH_AUTOGRAB) {
        if (traceMode == ITEM_TOUCH_MANUAL &&
            itemEnt->s.clientNum != player->s.number) {
            switch (itemEnt->itemInfo->type) {
            case IT_WEAPON: {
                int weapon = itemEnt->itemInfo->weapon;

                if (Com_BitCheck(player->client->ps.weaponBits, weapon)) {
                    trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                        va("f \"GAME_PICKUP_CANTCARRYMOREAMMO\x14%s\"", BG_GetInfoForWeapon(weapon)->displayName));
                } else {
                    switch (BG_GetInfoForWeapon(weapon)->slot) {
                    case WEAPSLOT_PRIMARY_FIRST:
                    case WEAPSLOT_PRIMARY_SECOND:
                        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                            va("f \"GAME_CANT_GET_PRIMARY_WEAP_MESSAGE\""));
                        break;
                    case WEAPSLOT_PISTOL:
                        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                            va("f \"GAME_CANT_GET_PISTOL_WEAP_MESSAGE\""));
                        break;
                    case WEAPSLOT_GRENADE:
                        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                            va("f \"GAME_CANT_GET_GRENADE_WEAP_MESSAGE\""));
                        break;
                    case WEAPSLOT_SMOKE_GRENADE:
                        trap_SendServerCommand((uint32_t)(int)(player - g_entities), 0,
                            va("f \"GAME_CANT_GET_SMOKER_WEAP_MESSAGE\""));
                        break;
                    default:
                        break;
                    }
                }
                break;
            }
            default:
                break;
            }
        }
        return;
    }

    Q_strncpyz(cleanName, player->client->userInfoName, sizeof(cleanName));
    Q_CleanStr(cleanName);

    if (itemEnt->itemInfo->type == IT_WEAPON) {
        const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(itemEnt->itemInfo->weapon);
        G_LogPrintf("Weapon;%d;%d;%s;%s\n", trap_GetGuid(player->s.number), player->s.number,
                    cleanName, weaponInfo->pickupName);
    } else {
        G_LogPrintf("Item;%d;%d;%s;%s\n", trap_GetGuid(player->s.number), player->s.number,
                    cleanName, itemEnt->itemInfo->classname);
    }

    switch (itemEnt->itemInfo->type) {
    case IT_WEAPON:
        respawnSeconds = Pickup_Weapon(itemEnt, player, &event, traceMode);
        break;
    case IT_AMMO:
        respawnSeconds = Pickup_Ammo(itemEnt, player);
        break;
    case IT_HEALTH:
        respawnSeconds = Pickup_Health(itemEnt, player);
        break;
    default:
        return;
    }
    if (respawnSeconds == 0) {
        return;
    }

    if (itemEnt->itemSoundAlias != 0) {
        event = EV_ITEM_PICKUP_QUIET;
        G_PlaySoundAlias(player,
                         itemEnt->itemSoundAlias);
    }

    if (player->client->predictItems) {
        G_AddPredictableEvent(player, event,
                              itemEnt->s.itemIndex);
    } else {
        G_AddEvent(player, event,
                   itemEnt->s.itemIndex);
    }

    if (itemEnt->itemWait == PICKUP_HEALTH_NO_RESPAWN) {
        itemEnt->flags |= FL_NOCLIENT;
        itemEnt->s.eFlags |= EF_NODRAW;
        itemEnt->scriptContents = 0;
        itemEnt->unlinkOnTimeout = 1;
        return;
    }

    if (itemEnt->itemWait != 0.0f) {
        respawnSeconds = (int)itemEnt->itemWait;
    }

    if (itemEnt->itemRandom != 0.0f) {
        float sample = coduo_crt_randf();
        respawnSeconds += (int)((sample + sample - 1.0f) * itemEnt->itemRandom);
        if (respawnSeconds < 1) {
            respawnSeconds = 1;
        }
    }

    if (itemEnt->flags & DROPPED_ITEM_FLAGS) {
        itemEnt->skipTypeDispatch = 1;
    }
    itemEnt->svFlags |= ITEM_SVF_RESPAWNING;
    itemEnt->flags |= FL_NOCLIENT;
    itemEnt->scriptContents = 0;

    if (respawnSeconds <= 0) {
        itemEnt->nextthink = 0;
        itemEnt->think = 0;
    } else {
        itemEnt->nextthink = level.time + respawnSeconds * 1000;
        itemEnt->think = RespawnItem;
    }

    if (itemEnt->flags & DROPPED_ITEM_FLAGS) {
        itemEnt->think = G_FreeEntity;
        itemEnt->nextthink = level.time + DROPPED_ITEM_PICKUP_FREE_DELAY_MS;
    }
    trap_LinkEntity(itemEnt);
}

int GetFreeCueSpot(void)
{
    gentity_t *dropped;

    int farthestSlot = 0;
    float farthestNearestDistance = -1.0f;
    int slotLimit = g_maxDroppedWeapons.integer;

    if (slotLimit < DROPPED_WEAPON_MIN_SLOTS) {
        slotLimit = DROPPED_WEAPON_MIN_SLOTS;
    } else if (slotLimit > DROPPED_WEAPON_SLOT_COUNT) {
        slotLimit = DROPPED_WEAPON_SLOT_COUNT;
    }

    {
        int slot = 0;
        for (; slot < slotLimit; slot++) {
            gentity_t *dropped = level.droppedWeaponSlots[slot];
            float nearestClientDistance;

            if (dropped == 0) {
                return slot;
            }

            nearestClientDistance = 9.99998e11f; /* original float32 0x5368d487 */
            {
                int clientNum = 0;
                for (; clientNum < level.maxclients; clientNum++) {
                    if (level.clients[clientNum].connectedState == CON_CONNECTED &&
                        level.clients[clientNum].sessionState == SESS_STATE_PLAYING) {
                        float distance = VectorDistanceSquared(g_entities[clientNum].currentOrigin, dropped->currentOrigin);

                        if (distance < nearestClientDistance) {
                            nearestClientDistance = distance;
                        }
                    }
                }
            }

            if (nearestClientDistance > farthestNearestDistance) {
                farthestNearestDistance = nearestClientDistance;
                farthestSlot = slot;
            }
        }
    }

    dropped = level.droppedWeaponSlots[farthestSlot];
    dropped->think = G_FreeEntity;
    dropped->nextthink = level.time + 1;
    return farthestSlot;
}

void DroppedItemClearOwner(gentity_t *ent)
{
    ent->s.clientNum = ENTITYNUM_WORLD;
}

gentity_t *LaunchItem(gitem_t *item, const float *origin, const float *velocity,
                      int ownerNum)
{
    int itemIndex = (int)(item - bg_itemlist);
    gentity_t *dropped;
    int slot;

    RegisterItem(itemIndex, 1);

    dropped = G_Spawn();
    slot = GetFreeCueSpot();
    level.droppedWeaponSlots[slot] = dropped;

    dropped->s.eType = ET_ITEM;
    dropped->s.itemIndex = itemIndex;
    G_SetConstString(&dropped->scriptClassname, item->classname);
    dropped->itemInfo = item;
    if (item->type == IT_WEAPON) {
        dropped->mins[0] = -1.0f;
        dropped->mins[1] = -1.0f;
        dropped->mins[2] = -1.0f;
        dropped->maxs[0] = 1.0f;
        dropped->maxs[1] = 1.0f;
        dropped->maxs[2] = 1.0f;
    } else {
        dropped->mins[0] = -1.0f;
        dropped->mins[1] = -1.0f;
        dropped->mins[2] = 0.0f;
        dropped->maxs[0] = 1.0f;
        dropped->maxs[1] = 1.0f;
        dropped->maxs[2] = 2.0f;
    }
    dropped->svFlags |= SVF_CAPSULE;
    dropped->s.eFlags |= EF_CAPSULE;
    dropped->scriptContents = ITEM_SPAWN_PACKED_STATE;
    dropped->clipmask =
        DROPPED_ITEM_CLIPMASK;
    dropped->s.clientNum = ownerNum;

    G_SetModel(dropped, item->worldModel);
    G_DObjUpdate(dropped);
    dropped->touch = Touch_Item_Auto;
    G_SetOrigin(dropped, origin);

    dropped->s.pos.trType =
        TR_GRAVITY;
    dropped->s.pos.trTime = level.time;
    dropped->s.pos.trDelta[0] = velocity[0];
    dropped->s.pos.trDelta[1] = velocity[1];
    dropped->s.pos.trDelta[2] = velocity[2];

    dropped->think = DroppedItemClearOwner;
    dropped->nextthink = level.time + DROPPED_ITEM_CLEAR_OWNER_MS;
    dropped->flags = DROPPED_ITEM_FLAGS;
    trap_LinkEntity(dropped);
    return dropped;
}

gentity_t *Drop_Item(gentity_t *ent, gitem_t *item, float angleOffset,
                     int stationary)
{
    vec3_t angles;
    vec3_t velocity;
    vec3_t origin;

    angles[0] = 0.0f;
    angles[1] = ent->currentAngles[1];
    angles[2] = 0.0f;
    angles[1] += angleOffset;

    if (stationary) {
        velocity[0] = velocity[1] = velocity[2] = 0.0f;
    } else {
        AngleVectors(angles, velocity, 0, 0);
        velocity[0] *= DROPPED_ITEM_THROW_SPEED;
        velocity[1] *= DROPPED_ITEM_THROW_SPEED;
        velocity[2] *= DROPPED_ITEM_THROW_SPEED;
        /* Seed: randSigned*RANDOM + THROW_UP kept 80-bit, + velocity[2], one store.
         * Windows adds velocity[2] before THROW_UP and uses binary32 operands. */
        velocity[2] = velocity[2] + (coduo_crt_randf() * 2.0f - 1.0f) * DROPPED_ITEM_THROW_UP_RANDOM + DROPPED_ITEM_THROW_UP;
    }

    origin[0] = ent->currentOrigin[0];
    origin[1] = ent->currentOrigin[1];
    origin[2] = ent->currentOrigin[2];
    /* (maxs[2]-mins[2])*0.5 kept 80-bit, + currentOrigin[2], one store. */
    origin[2] += (ent->maxs[2] - ent->mins[2]) * 0.5f;

    return LaunchItem(item, origin, velocity, ent->s.number);
}

gentity_t *Drop_Weapon(gentity_t *ent, int weapon, const char *tagName)
{
    gitem_t *item = &bg_itemlist[weapon];
    int ammoIndex, clipIndex;
    int ammoCount, clipCount;
    gentity_t *dropped;

    if (ent->client && !Com_BitCheck(ent->client->ps.weaponBits, weapon)) {
        BG_TakePlayerWeapon(&ent->client->ps, weapon);
        return NULL;
    }
    ammoIndex = BG_AmmoForWeapon(weapon);
    clipIndex = BG_ClipForWeapon(weapon);
    if (BG_GetInfoForWeapon(weapon)->dropDisabled) {
        return NULL;
    }
    if (BG_WeaponIsClipOnly(weapon) && !ent->client->ps.clips[clipIndex]) {
        BG_TakePlayerWeapon(&ent->client->ps, weapon);
        return NULL;
    }

    dropped = Drop_Item(ent, item, 0.0f, qfalse);
    if (ent->client) {
        ammoCount = ent->client->ps.ammo[ammoIndex];
        ent->client->ps.ammo[ammoIndex] = 0;
        clipCount = ent->client->ps.clips[clipIndex];
        ent->client->ps.clips[clipIndex] = 0;
        BG_TakePlayerWeapon(&ent->client->ps, weapon);
    } else {
        ammoCount = BG_GetInfoForWeapon(weapon)->dropAmmoMax;
        clipCount = BG_GetInfoForWeapon(weapon)->dropAmmoMin;
        if (ammoCount < clipCount) {
            ammoCount = clipCount;
            clipCount = BG_GetInfoForWeapon(weapon)->dropAmmoMax;
        }
        if (!ammoCount && !clipCount) {
            int clipSize = BG_GetAmmoClipSize(clipIndex);
            ammoCount = Script_RoundToNearestInt((coduo_crt_randf() + 1.0f) * (clipSize - 1) * 0.5f) + 1;
            clipCount = Script_RoundToNearestInt(ammoCount * (coduo_crt_randf() * 0.5f + 0.25f));
            ammoCount -= clipCount;
        } else if (ammoCount < 0) {
            ammoCount = 0;
            clipCount = 0;
        } else {
            if (ammoCount != clipCount) {
                ammoCount = coduo_server_randrange(clipCount, ammoCount);
            } else {
                ammoCount = clipCount;
            }
            if (ammoCount <= 0) {
                ammoCount = 0;
                clipCount = 0;
            } else {
                int clipSize = BG_GetAmmoClipSize(clipIndex);
                clipCount = clipSize ? rand() % clipSize : 0;
                if (clipCount >= ammoCount) {
                    clipCount = ammoCount;
                    ammoCount = 0;
                } else {
                    ammoCount -= clipCount;
                }
            }
        }
    }
    dropped->itemCount = ammoCount;
    dropped->droppedClipCount = clipCount;
    if (!ammoCount) {
        dropped->itemCount = -1;
    }
    if (!clipCount) {
        dropped->droppedClipCount = -1;
    }

    if (tagName) {
        DObjSkelMat tagMatrix;
        vec3_t tagAngles;
        vec3_t angularVelocity;
        float draw;
        if (G_DObjGetWorldTagMatrix(ent, tagName, &tagMatrix)) {
            trace_t trace;
            vec3_t start;
            start[0] = ent->maxs[0] + ent->mins[0];
            start[1] = ent->maxs[1] + ent->mins[1];
            start[2] = ent->maxs[2] + ent->mins[2];
            start[0] *= 0.5f;
            start[1] *= 0.5f;
            start[2] *= 0.5f;
            start[0] += ent->currentOrigin[0];
            start[1] += ent->currentOrigin[1];
            start[2] += ent->currentOrigin[2];
            trap_TraceCapsule(&trace, start, dropped->mins, dropped->maxs, tagMatrix.origin, ent->s.number, ITEM_TRACE_CONTENTS);
            dropped->s.pos.trBase[0] = trace.endpos[0];
            dropped->s.pos.trBase[1] = trace.endpos[1];
            dropped->s.pos.trBase[2] = trace.endpos[2];
            dropped->currentOrigin[0] = trace.endpos[0];
            dropped->currentOrigin[1] = trace.endpos[1];
            dropped->currentOrigin[2] = trace.endpos[2];
            dropped->s.pos.trTime = level.time;
            Axis4ToAngles(&tagMatrix, tagAngles);
        }
        G_SetAngle(dropped, ent->currentAngles);
        draw = (float)rand();
        angularVelocity[0] = DROPPED_WEAPON_SPIN(draw, DROPPED_WEAPON_TAG_YAW_RANDOM);
        draw = (float)rand();
        angularVelocity[1] = DROPPED_WEAPON_SPIN(draw, DROPPED_WEAPON_TAG_PITCH_RANDOM);
        draw = (float)rand();
        angularVelocity[2] = DROPPED_WEAPON_SPIN(draw, DROPPED_WEAPON_TAG_ROLL_RANDOM);
        dropped->s.apos.trType = TR_LINEAR;
        dropped->s.apos.trTime = level.time;
        dropped->s.apos.trDelta[0] = angularVelocity[0];
        dropped->s.apos.trDelta[1] = angularVelocity[1];
        dropped->s.apos.trDelta[2] = angularVelocity[2];
    }
    return dropped;
}

void Use_Item(gentity_t *ent, gentity_t *other, gentity_t *activator)
{
    (void)other;
    (void)activator;
    RespawnItem(ent);
}

void FinishSpawningItem(gentity_t *ent)
{
    trace_t trace;
    vec3_t mins, maxs, dest;

    if (ent->spawnflags & ITEM_SPAWNFLAG_NO_DROP_TO_FLOOR) {
        G_SetOrigin(ent, ent->currentOrigin);
    } else {
        /* Linux RVA 0x55a14 and Windows RVA 0x29d82 select temporary
         * trace bounds through itemInfo; the entity's bounds stay intact. */
        if (ent->itemInfo->type == IT_WEAPON) {
            VectorSet(mins, -1.0f, -1.0f, -1.0f);
            VectorSet(maxs, 1.0f, 1.0f, 1.0f);
        } else {
            VectorSet(mins, -1.0f, -1.0f, 0.0f);
            VectorSet(maxs, 1.0f, 1.0f, 2.0f);
        }
        ent->svFlags |= SVF_CAPSULE;
        ent->s.eFlags |= EF_CAPSULE;

        VectorSet(dest, ent->currentOrigin[0], ent->currentOrigin[1], ent->currentOrigin[2] - ITEM_DROP_TRACE_DISTANCE);

        trap_TraceCapsule(&trace, ent->currentOrigin, mins, maxs, dest, ent->s.number, ITEM_TRACE_CONTENTS);

        if (trace.startsolid != 0) {
            vec3_t start;

            VectorCopy(ent->currentOrigin, start);
            start[2] -= ITEM_STARTSOLID_RETRY_Z;
            VectorSet(dest, ent->currentOrigin[0], ent->currentOrigin[1], ent->currentOrigin[2] - ITEM_DROP_TRACE_DISTANCE);
            trap_TraceCapsule(&trace, start, mins, maxs, dest, ent->s.number, ITEM_TRACE_CONTENTS);
        }

        if (trace.startsolid != 0) {
            G_Printf("FinishSpawningItem: %s startsolid at %s\n",
                     SL_ConvertToString(ent->scriptClassname),
                     vtos(ent->currentOrigin));
            G_FreeEntity(ent);
            return;
        }

        ent->s.groundEntityNum = trace.entityNum;
        G_SetOrigin(ent, trace.endpos);

        if (trace.fraction < 1.0f) {
            axis_t axis;
            vec3_t angles;

            axis[2][0] = trace.normal[0];
            axis[2][1] = trace.normal[1];
            axis[2][2] = trace.normal[2];
            AngleVectors(ent->currentAngles, axis[0], 0, 0);
            CrossProduct(axis[2], axis[0], axis[1]);
            CrossProduct(axis[1], axis[2], axis[0]);
            AxisToAngles((const vec_t (*)[3])axis, angles);

            if (bg_itemlist[ent->s.itemIndex].type == IT_WEAPON) {
                angles[2] += ITEM_WEAPON_ANGLE_ADJUST;
            }

            G_SetAngle(ent, angles);
        }
    }

    trap_LinkEntity(ent);
}

void ClearRegisteredItems(void)
{
    memset(itemRegistered, 0, sizeof(itemRegistered));
    itemRegistered[0] = 1;
}

void SaveRegisteredItems(void)
{
    char config[ITEM_REGISTERED_COUNT + 1];
    int out;
    int bits;
    int bit;

    level.registeredItemsDirty = 0;
    out = 0;
    bits = 0;
    bit = 0;

    {
        int itemIndex = 0;
        for (; itemIndex < bg_numItems; itemIndex++) {
            if (itemRegistered[itemIndex] != 0) {
                bits += 1 << bit;
            }

            bit++;
            if (bit == ITEM_REGISTERED_NIBBLE_BITS) {
                config[out++] = bits + (bits < 10 ? '0' : 'a' - 10);
                bits = 0;
                bit = 0;
            }
        }
    }

    if (bit != 0) {
        config[out++] = bits + (bits < 10 ? '0' : 'a' - 10);
    }

    config[out] = '\0';
    trap_SetConfigstring(ITEM_CONFIGSTRING_REGISTERED, config);
}

void RegisterItem(int itemIndex, int updateConfigString)
{
    if (itemRegistered[itemIndex] != 0) {
        return;
    }

    if (level.spawning == 0) {
        const char *name = bg_itemlist[itemIndex].pickupName;

        if ((name == 0 || *name == '\0') && itemIndex <= BG_GetNumWeapons()) {
            name = ((const weaponInfo_t *)BG_GetInfoForWeapon(itemIndex))->pickupName;
        }

        if (name == 0 || *name == '\0') {
            /* Intentional runtime fallback for late item-registration errors. */
            name = "<<unknown>>";
        }

        Scr_Error(va("game tried to register the item '%s' after initialization finished\n",
                     name));
    }

    itemRegistered[itemIndex] = 1;

    if (bg_itemlist[itemIndex].type == IT_WEAPON) {
        int weapon = itemIndex;

        do {
            const weaponInfo_t *weaponInfo;

            itemRegistered[weapon] = 1;
            weaponInfo = BG_GetInfoForWeapon(weapon);
            G_ModelIndex(weaponInfo->worldModel);
            G_ModelIndex(weaponInfo->viewModel);
            G_ModelIndex(weaponInfo->pickupModel);
            G_ModelIndex(weaponInfo->clipModel);

            weapon = weaponInfo->altWeapon;
            if (weapon == 0) {
                break;
            }
        } while (weapon != itemIndex);
    } else {
        const char *worldModel = bg_itemlist[itemIndex].worldModel;

        if (worldModel != 0) {
            G_ModelIndex(worldModel);
        }
        if (bg_itemlist[itemIndex].iconModel != 0) {
            G_ModelIndex(bg_itemlist[itemIndex].iconModel);
        }
    }

    if (updateConfigString != 0) {
        level.registeredItemsDirty = 1;
    }
}

qboolean IsItemRegistered(int itemIndex)
{
    return itemRegistered[itemIndex];
}

void G_SpawnItem(gentity_t *ent, gitem_t *item)
{
    const char *noiseAlias;

    G_SpawnFloat("random", "0", &ent->itemRandom);
    G_SpawnFloat("wait", "0", &ent->itemWait);
    RegisterItem((int)(item - bg_itemlist), 0);

    ent->itemInfo = item;
    G_SetModel(ent, item->worldModel);

    if (G_SpawnString("noise", 0, &noiseAlias) != 0) {
        ent->itemSoundAlias =
            G_SoundAliasIndex(noiseAlias);
    }

    ent->bounceFactor = 0;
    if (item->type == IT_WEAPON) {
        ent->mins[0] = -1.0f;
        ent->mins[1] = -1.0f;
        ent->mins[2] = -1.0f;
        ent->maxs[0] = 1.0f;
        ent->maxs[1] = 1.0f;
        ent->maxs[2] = 1.0f;
    } else {
        ent->mins[0] = -1.0f;
        ent->mins[1] = -1.0f;
        ent->mins[2] = 0.0f;
        ent->maxs[0] = 1.0f;
        ent->maxs[1] = 1.0f;
        ent->maxs[2] = 2.0f;
    }

    ent->svFlags |= SVF_CAPSULE;
    ent->s.eFlags |= EF_CAPSULE;
    ent->scriptContents = ITEM_SPAWN_PACKED_STATE;
    ent->touch = Touch_Item_Auto;
    ent->s.eType = ET_ITEM;
    ent->s.itemIndex = (int)(ent->itemInfo - bg_itemlist);
    G_DObjUpdate(ent);

    ent->s.clientNum = ENTITYNUM_WORLD;
    ent->use = Use_Item;
    ent->flags |= FL_SUPPORTS_LINKTO;

    if (level.spawningMapEntities) {
        G_SetAngle(ent, ent->currentAngles);
        ent->nextthink = level.time + ITEM_DELAYED_SPAWN_MS;
        ent->think = FinishSpawningItem;
    } else {
        if ((ent->spawnflags &
             ITEM_SPAWNFLAG_NO_DROP_TO_FLOOR) == 0) {
            ent->s.groundEntityNum = ENTITYNUM_NONE;
            if (item->type == IT_WEAPON) {
                ent->currentAngles[2] += ITEM_WEAPON_ANGLE_ADJUST;
            }
        }

        G_SetAngle(ent, ent->currentAngles);
        G_SetOrigin(ent, ent->currentOrigin);
        trap_LinkEntity(ent);
    }
}

void G_BounceItem(gentity_t *ent, trace_t *trace)
{
    /* Stock 0x56481: (fild)(time-previousTime) * fraction, fistp-direct trunc. */
    int bounceTime =
        (int)((level.time - level.previousTime) * trace->fraction) +
        level.previousTime;
    vec3_t velocity;
    float dot, reflectionScale;
    /* Reload each reflected component for the in-place bounce scaling. */
    volatile gentity_t *velocityEntity = ent;

    BG_EvaluateTrajectoryDelta(&ent->s.pos, bounceTime, velocity);

    /* Original i386 G_BounceItem 0x564ef..0x5657f stores the reflected
     * delta to float first (dot * -2.0f * normal + velocity), then scales
     * by bounceFactor as a second float store per component.  The velocity.normal
     * dot (0x564d0) is 3-mul/2-add kept 80-bit, stored to float. */
    dot = velocity[0] * trace->normal[0] +
          velocity[1] * trace->normal[1] +
          velocity[2] * trace->normal[2];
    reflectionScale = dot * -2.0f;
    ent->s.pos.trDelta[0] = reflectionScale * trace->normal[0] + velocity[0];
    ent->s.pos.trDelta[1] = reflectionScale * trace->normal[1] + velocity[1];
    ent->s.pos.trDelta[2] = reflectionScale * trace->normal[2] + velocity[2];
    velocityEntity->s.pos.trDelta[0] *= ent->bounceFactor;
    velocityEntity->s.pos.trDelta[1] *= ent->bounceFactor;
    velocityEntity->s.pos.trDelta[2] *= ent->bounceFactor;

    if (trace->startsolid != 0) {
        vec3_t end;

        ent->s.pos.trDelta[0] = ent->s.pos.trDelta[1] = ent->s.pos.trDelta[2] = 0.0f;
        end[0] = ent->currentOrigin[0];
        end[1] = ent->currentOrigin[1];
        end[2] = ent->currentOrigin[2];
        end[2] -= ITEM_BOUNCE_RETRACE_Z;

        if (ent->s.eFlags & EF_CAPSULE) {
            trap_TraceCapsule(trace, ent->currentOrigin,
                              ent->mins,
                              ent->maxs,
                              end, ent->s.number, ITEM_TRACE_CONTENTS);
        } else {
            trap_Trace(trace, ent->currentOrigin,
                       ent->mins,
                       ent->maxs,
                       end, ent->s.number, ITEM_TRACE_CONTENTS);
        }
    }

    /* Original i386 0x56676..0x56689 loads normal.z, loads 0.0f, then FXCH
     * makes FUCOMPP compare normal.z against zero; JA therefore requires an
     * ordered normal.z > 0.0f.  The second JA requires 40.0f > delta.z. */
    if (trace->normal[2] > 0.0f && ent->s.pos.trDelta[2] < ITEM_BOUNCE_STOP_Z) {
        axis_t axis;
        vec3_t angles;
        float settledHeight;

        settledHeight = (coduo_crt_randf() + 1.0f) * ITEM_BOUNCE_SETTLE_RANDOM_Z;
        trace->endpos[2] += settledHeight;
        G_SetOrigin(ent, trace->endpos);
        ent->s.groundEntityNum = trace->entityNum;

        axis[2][0] = trace->normal[0];
        axis[2][1] = trace->normal[1];
        axis[2][2] = trace->normal[2];
        AngleVectors(ent->currentAngles, axis[0], 0, 0);
        CrossProduct(axis[2], axis[0], axis[1]);
        CrossProduct(axis[1], axis[2], axis[0]);
        AxisToAngles((const vec_t (*)[3])axis, angles);

        if (bg_itemlist[ent->s.itemIndex].type == IT_WEAPON) {
            angles[2] += ITEM_WEAPON_ANGLE_ADJUST;
        }

        G_SetAngle(ent, angles);
        trap_LinkEntity(ent);
        return;
    }

    ent->currentOrigin[0] = (double)ent->currentOrigin[0] + trace->normal[0];
    ent->currentOrigin[1] = ent->currentOrigin[1] + trace->normal[1];
    ent->currentOrigin[2] = ent->currentOrigin[2] + trace->normal[2];
    ent->s.pos.trBase[0] =
        ent->currentOrigin[0];
    ent->s.pos.trBase[1] =
        ent->currentOrigin[1];
    ent->s.pos.trBase[2] =
        ent->currentOrigin[2];
    ent->s.pos.trTime = level.time;
}

void G_RunItem(gentity_t *ent)
{
    if (ent->s.groundEntityNum == ENTITYNUM_NONE &&
        ent->s.pos.trType !=
            TR_GRAVITY) {
        ent->s.pos.trType =
            TR_GRAVITY;
        ent->s.pos.trTime = level.time;
    }

    if (ent->s.pos.trType ==
            TR_STATIONARY ||
        ent->s.pos.trType ==
            TR_LINKED) {
        G_RunThink(ent);
    } else {
        trace_t trace;
        vec3_t nextOrigin;
        int clipmask;

        BG_EvaluateTrajectory(&ent->s.pos, level.time, nextOrigin);
        clipmask = ent->clipmask;
        if (clipmask == 0) {
            clipmask = ITEM_DEFAULT_CLIPMASK;
        }

        if (ent->s.eFlags & EF_CAPSULE) {
            trap_TraceCapsule(&trace, ent->currentOrigin,
                              ent->mins,
                              ent->maxs,
                              nextOrigin,
                              ent->passEntityNum,
                              clipmask);
        } else {
            trap_Trace(&trace, ent->currentOrigin,
                       ent->mins,
                       ent->maxs,
                       nextOrigin,
                       ent->passEntityNum,
                       clipmask);
        }

        ent->currentOrigin[0] = trace.endpos[0];
        ent->currentOrigin[1] = trace.endpos[1];
        ent->currentOrigin[2] = trace.endpos[2];

        if (trace.startsolid != 0) {
            trace.fraction = 0.0f;
        }

        trap_LinkEntity(ent);
        G_RunThink(ent);

        if (ent->linked != 0 && trace.fraction != 1.0f) {
            int contents = trap_PointContents(ent->currentOrigin,
                                              PASS_ENTITY_NONE,
                                              ITEM_POINT_CONTENTS_MASK);

            if (contents != 0) {
                G_FreeEntity(ent);
            } else {
                G_BounceItem(ent, &trace);
            }
        }
    }
}
