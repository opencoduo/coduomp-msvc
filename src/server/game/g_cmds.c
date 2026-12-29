/*
 * Retail game g_cmds translation unit (0x200217e0..0x20025620): functions in
 * retail address order.
 */
#include <ctype.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "reference_crt.h"
#include "recovered_game.h"
#include "game_globals.h"
#include "level_locals.h"
#include "scr_vm.h"
#include "g_syscalls.h"
#include "game_functions.h"

/* ---- declarations of the former client_commands.c ---- */
#define COMMAND_SEND_UNRELIABLE 0
#define COMMAND_SEND_RELIABLE 1
#define COMMAND_NAME_COMPARE_LIMIT 99999
#define FOG_CONFIGSTRING 13
#define COLOR_ESCAPE_BYTE 27
#define GIVE_ALL_AMMO_AMOUNT 998
#define ITEM_AUTO_TOUCH_ENABLED 1
#define ITEM_TOUCH_TRACE_MODE 2
#define ENTITY_FLAG_GODMODE 0x00000001u
#define ENTITY_FLAG_NOTARGET 0x00000002u
#define SUICIDE_DAMAGE 100000
#define DEFAULT_KILLCAM_SECONDS 20
#define KILLCAM_MS_PER_SECOND 1000
#define CLIENT_ARCHIVE_NONE -1
#define PS_FLAGS_STOPFOLLOW_CLEAR 0x00106000u
#define STOPFOLLOW_TRACE_MASK 0x810011
#define STOPFOLLOW_VIEW_PITCH_OFFSET 15.0f
#define STOPFOLLOW_BACK_OFFSET -40.0f
#define STOPFOLLOW_UP_OFFSET 10.0f
#define STOPFOLLOW_CAPSULE_EXTENT 8.0f
#define GAMECOMMAND_MODE 2
#define GAMECOMMAND_MIN_ARGUMENTS 2
#define ENTITY_FLAG_VEHICLE_OCCUPANT 0x00100000u
#define FLAME_DAMAGE_ARG_BUFFER_SIZE 4
#define MENU_RESPONSE_CONFIGSTRING_BASE CS_SCRIPTMENUS
#define MENU_RESPONSE_CONFIGSTRING_COUNT CS_SCRIPTMENUS_COUNT
#define SAY_TEXT_COPY_SIZE 150
#define SAY_MIN_ARGUMENTS 2
#define SAY_LOCATION_BUFFER_SIZE 64
#define SAY_NAME_BUFFER_SIZE 64
#define SAY_PREFIX_BUFFER_SIZE 128
#define SAY_MODE_ALL 0
#define SAY_MODE_TEAM 1
#define SAY_MODE_TELL 2
#define SAY_MODE_SQUAD 3
#define SAY_COMMAND_TEAM "i"
#define SAY_COMMAND_ALL "h"
#define TARGET_LOCATION_INITIAL_BEST_DIST_SQ 201326592.0f
#define TARGET_LOCATION_COLOR_MIN 0
#define TARGET_LOCATION_COLOR_MAX 7
#define TARGET_LOCATION_COLOR_BASE '0'
#define TEAM_STATUS_TRACE_DISTANCE 8192.0f
#define TEAM_STATUS_MIN_VIEWHEIGHT 8.0f
#define TEAM_STATUS_MAX_TARGETS 64
#define TEAM_STATUS_TRACE_MASK (CONTENTS_SOLID | CONTENTS_BODY)
#define SAY_COLOR_ESCAPE '^'
#define SAY_COLOR_TELL '3'
#define SAY_COLOR_TEAM '5'
#define SAY_COLOR_ALL '7'
#define SAY_COLOR_AXIS "^9"
#define SAY_COLOR_ALLIES "^8"
#define SAY_COLOR_RESET "^7"
#define TELL_NAME_BUFFER_SIZE 64
#define TELL_MODE SAY_MODE_TELL
#define VOTE_ARG_BUFFER_SIZE 64
#define PS_FLAG_VOTE_CAST 0x00010000u
#define CALLVOTE_ARG_BUFFER_SIZE 256
#define CALLVOTE_CLIENT_NAME_BUFFER_SIZE 64
#define CALLVOTE_CVAR_BUFFER_SIZE 256
#define CALLVOTE_DURATION_MS 30000
/* The original game checks calledVotes against this limit, but never increments
 * calledVotes, so the limit never takes effect and players can call unlimited votes. */
#define CALLVOTE_MAX_CALLED 3
#define CALLVOTE_MAPNAME_BUFFER_SIZE 256
#define CALLVOTE_MAPNAME_CVAR_FLAGS      (CVAR_SERVERINFO | CVAR_ROM)
#define ACTIVATE_SCRIPT_SYSTEM 1
#define ACTIVATE_MOUNT_BLOCK_FLAG 0x6000u
#define SCOREBOARD_MAX_CLIENTS 64
#define SCOREBOARD_MESSAGE_BUFFER_SIZE 1400
#define SCOREBOARD_MESSAGE_LIMIT 1024
#define SCOREBOARD_CLIENT_CONNECTING 1


void G_SpawnItem(gentity_t *ent, gitem_t *item);
void G_VEH_CycleSlot(gentity_t *ent, int previous);
void G_CheckForCursorHints(gentity_t *ent);
void G_TryDoor(gentity_t *ent, gentity_t *other, gentity_t *activator);
gentity_t *G_IsVehicleUnusable(gentity_t *ent);
qboolean G_IsVehicleUsable(gentity_t *vehicle, gentity_t *player);
qboolean G_IsTurretUsable(gentity_t *turret, gentity_t *player);



static char concatArgsBuffer[MAX_STRING_CHARS];


void DeathmatchScoreboardMessage(gentity_t *ent)
{
    char message[SCOREBOARD_MESSAGE_BUFFER_SIZE];
    char entry[MAX_STRING_CHARS];
    int count;
    int length = 0;
    int index;

    message[0] = '\0';
    count = level.sortedClientCount;

    if (count > SCOREBOARD_MAX_CLIENTS) {
        count = SCOREBOARD_MAX_CLIENTS;
    }

    for (index = 0; index < count; index++) {
        gclient_t *client = &level.clients[level.sortedClients[index]];
        int ping = client->connectedState == SCOREBOARD_CLIENT_CONNECTING
                       ? -1
                       : trap_GetClientPing(level.sortedClients[index]);
        size_t entryLength;

        Com_sprintf(entry, MAX_STRING_CHARS,
                    " %i %i %i %i %i",
                    level.sortedClients[index], client->score, ping, client->deaths,
                    client->statusIcon);

        entryLength = strlen(entry);
        if ((int)(entryLength + (size_t)length) > SCOREBOARD_MESSAGE_LIMIT) {
            break;
        }

        strcpy(message + length, entry);
        length += (int)entryLength;
    }

    trap_SendServerCommand(
        (uint32_t)(int)(ent - g_entities),
        COMMAND_SEND_RELIABLE,
        va("b %i %i %i%s",
           index, level.teamScoreAxis, level.teamScoreAllies,
           message));
}

void Cmd_Score_f(gentity_t *ent)
{
    DeathmatchScoreboardMessage(ent);
}

qboolean CheatsOk(gentity_t *ent)
{
    if (g_cheats.integer == 0) {
        trap_SendServerCommand(
            (uint32_t)(int)(ent - g_entities),
            COMMAND_SEND_UNRELIABLE,
            va("e \"GAME_CHEATSNOTENABLED\""));
        return 0;
    }

    if (ent->health <= 0) {
        trap_SendServerCommand(
            (uint32_t)(int)(ent - g_entities),
            COMMAND_SEND_UNRELIABLE,
            va("e \"GAME_MUSTBEALIVECOMMAND\""));
        return 0;
    }

    return 1;
}

const char *ConcatArgs(int start)
{
    char arg[MAX_STRING_CHARS];
    int length = 0;
    int argc = trap_Argc();

    {
        int index = start;
        for (; index < argc; index++) {
            size_t argLength;

            trap_Argv(index, arg, MAX_STRING_CHARS);
            argLength = strlen(arg);

            if ((int)(argLength + (size_t)length) >= MAX_STRING_CHARS - 1) {
                break;
            }

            memcpy(concatArgsBuffer + length, arg, argLength);
            length += (int)argLength;

            if (index != argc - 1) {
                concatArgsBuffer[length] = ' ';
                length++;
            }
        }
    }

    concatArgsBuffer[length] = '\0';
    return concatArgsBuffer;
}

void SanitizeString(const char *input, char *output)
{
    while (*input != '\0') {
        signed char value = (signed char)*input;

        if (value == COLOR_ESCAPE_BYTE) {
            input = &input[2];
        } else if (value < ' ') {
            input++;
        } else {
            /* The original calls the CRT with the signed byte before advancing
             * either cursor. The preceding control-byte test excludes negatives. */
            *output = (char)tolower(value);
            output++;
            input++;
        }
    }

    *output = '\0';
}

int ClientNumberFromString(gentity_t *to, const char *text)
{
    int clientNum;

    /* Quake 3 order, numeric slots first: the slot literals precede the name
     * literal (retail .rdata 0x200761b4..0x20076207). */
    if (text[0] >= '0' && text[0] <= '9') {
        clientNum = atoi(text);
        if (clientNum < 0 || clientNum >= level.maxclients) {
            trap_SendServerCommand(
                (uint32_t)(int)(to - g_entities),
                COMMAND_SEND_UNRELIABLE,
                va("e \"GAME_BADCLIENTSLOT\x15" " %i\"", clientNum));
            return -1;
        }

        if (level.clients[clientNum].connectedState != CON_CONNECTED) {
            trap_SendServerCommand(
                (uint32_t)(int)(to - g_entities),
                COMMAND_SEND_UNRELIABLE,
                va("e \"GAME_CLIENTNOTACTIVE\x15" "%i\"", clientNum));
            return -1;
        }

        return clientNum;
    }

    {
        char cleanName[MAX_STRING_CHARS];
        char cleanInput[MAX_STRING_CHARS];
        gclient_t *client;

        SanitizeString(text, cleanInput);
        client = level.clients;
        {
            int clientNum = 0;
            for (; clientNum < level.maxclients;
                 clientNum++, client++) {
                if (client->connectedState != CON_CONNECTED) {
                    continue;
                }

                SanitizeString(client->userInfoName, cleanName);
                if (strcmp(cleanName, cleanInput) == 0) {
                    return clientNum;
                }
            }
        }

        trap_SendServerCommand(
            (uint32_t)(int)(to - g_entities),
            COMMAND_SEND_UNRELIABLE,
            va("e \"GAME_USERNOTONSERVER\x15" "%s\"", text));
        return -1;
    }
}

void G_setfog(const char *fog)
{
    float start, end, density, transitionTime;
    vec3_t color;

    trap_SetConfigstring(FOG_CONFIGSTRING, fog);

    level.fogOpaqueDist = FLT_MAX;
    level.fogOpaqueDistSq = FLT_MAX;

    if (sscanf(fog, "%f %f %f %f %f %f %f",
               &start, &end, &density, &color[0], &color[1], &color[2], &transitionTime) == 7 &&
        density >= 1.0f) {
        level.fogOpaqueDist = (end - start) + start;
        level.fogOpaqueDistSq = level.fogOpaqueDist * level.fogOpaqueDist;
    }
}

void Cmd_Fogswitch_f(void)
{
    G_setfog(ConcatArgs(1));
}

void Cmd_Give_f(gentity_t *ent)
{
    const char *name;
    const char *amountText;
    gitem_t *item;
    gentity_t *itemEnt;
    qboolean all;
    int weapon;
    int amount;

    if (!CheatsOk(ent)) {
        return;
    }

    amountText = ConcatArgs(2);
    amount = atoi(amountText);
    name = ConcatArgs(1);
    if (name == 0 || strlen(name) == 0) {
        return;
    }

    if (!Q_stricmpn(name, "all", COMMAND_NAME_COMPARE_LIMIT)) {
        all = qtrue;
    } else {
        all = qfalse;
    }

    if (all || !Q_stricmpn(name, "health", 6)) {
        if (amount != 0) {
            ent->health += amount;
        } else {
            ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
        }

        if (!all) {
            return;
        }
    }

    if (all || !Q_stricmpn(name, "weapons", COMMAND_NAME_COMPARE_LIMIT)) {
        level.spawning = 1;
        for (weapon = 1; weapon <= BG_GetNumWeapons(); weapon++) {
            BG_GivePlayerWeapon(&ent->client->ps, weapon);
        }
        level.spawning = 0;
        if (!all) {
            return;
        }
    }

    if (all || !Q_stricmpn(name, "ammo", 4)) {
        if (amount != 0) {
            if (ent->client->ps.currentWeapon != 0) {
                Add_Ammo(ent, ent->client->ps.currentWeapon, amount, 1);
            }
        } else {
            for (weapon = 1; weapon <= BG_GetNumWeapons(); weapon++) {
                if (Com_BitCheck(ent->client->ps.weaponBits, weapon)) {
                    Add_Ammo(ent, weapon, GIVE_ALL_AMMO_AMOUNT, 1);
                }
            }
        }

        if (!all) {
            return;
        }
    }

    if (!Q_stricmpn(name, "allammo", 7) && amount != 0) {
        for (weapon = 1; weapon <= BG_GetNumWeapons(); weapon++) {
            Add_Ammo(ent, weapon, amount, 1);
        }

        if (!all) {
            return;
        }
    }

    if (all) {
        return;
    }
    item = BG_FindItem(name);

    if (item == 0) {
        return;
    }

    level.spawning = 1;
    itemEnt = G_Spawn();
    itemEnt->currentOrigin[0] = ent->currentOrigin[0];
    itemEnt->currentOrigin[1] = ent->currentOrigin[1];
    itemEnt->currentOrigin[2] = ent->currentOrigin[2];
    G_SetConstString(&itemEnt->scriptClassname, item->classname);
    G_SpawnItem(itemEnt, item);
    itemEnt->activeState = ITEM_AUTO_TOUCH_ENABLED;
    Touch_Item(itemEnt, ent, ITEM_TOUCH_TRACE_MODE);
    itemEnt->activeState = 0;

    if (itemEnt->linked != 0) {
        G_FreeEntity(itemEnt);
    }

    level.spawning = 0;
}

void Cmd_Take_f(gentity_t *ent)
{
    int amount;
    const char *name;
    qboolean all;

    if (!CheatsOk(ent)) {
        return;
    }

    amount = atoi(ConcatArgs(2));
    name = ConcatArgs(1);
    if (name == 0 || strlen(name) == 0) {
        return;
    }

    if (!Q_stricmpn(name, "all", COMMAND_NAME_COMPARE_LIMIT)) {
        all = qtrue;
    } else {
        all = qfalse;
    }

    if (all || !Q_stricmpn(name, "health", 6)) {
        if (amount != 0) {
            ent->health -= amount;
            if (ent->health < 1) {
                ent->health = 1;
            }
        } else {
            ent->health = 1;
        }

        if (!all) {
            return;
        }
    }

    if (all || !Q_stricmpn(name, "weapons", COMMAND_NAME_COMPARE_LIMIT)) {
        {
            int weapon = 1;
            for (; weapon <= BG_GetNumWeapons(); weapon++) {
                BG_TakePlayerWeapon(&ent->client->ps, weapon);
                ent->client->ps.ammo[BG_AmmoForWeapon(weapon)] = 0;
                ent->client->ps.clips[BG_ClipForWeapon(weapon)] = 0;
            }
        }

        if (ent->client->ps.currentWeapon != 0) {
            ent->client->ps.currentWeapon = 0;
            trap_SendServerCommand(
                (uint32_t)(int)(ent - g_entities),
                COMMAND_SEND_RELIABLE,
                "a 0");
        }
        if (!all) {
            return;
        }
    }

    if (all || !Q_stricmpn(name, "ammo", 4)) {
        if (amount != 0) {
            int weapon = ent->client->ps.currentWeapon;
            if (weapon != 0) {
                ent->client->ps.ammo[BG_AmmoForWeapon(weapon)] -= amount;
                if (ent->client->ps.ammo[BG_AmmoForWeapon(weapon)] < 0) {
                    ent->client->ps.clips[BG_ClipForWeapon(weapon)] += ent->client->ps.ammo[BG_AmmoForWeapon(weapon)];
                    ent->client->ps.ammo[BG_AmmoForWeapon(weapon)] = 0;
                    if (ent->client->ps.clips[BG_ClipForWeapon(weapon)] < 0) {
                        ent->client->ps.clips[BG_ClipForWeapon(weapon)] = 0;
                    }
                }
            }
        } else {
            {
                int weapon = 1;
                for (; weapon <= BG_GetNumWeapons(); weapon++) {
                    ent->client->ps.ammo[BG_AmmoForWeapon(weapon)] = 0;
                    ent->client->ps.clips[BG_ClipForWeapon(weapon)] = 0;
                }
            }
        }

        if (!all) {
            return;
        }
    }

    if (!Q_stricmpn(name, "allammo", 7) && amount != 0) {
        {
            int weapon = 1;
            for (; weapon <= BG_GetNumWeapons(); weapon++) {
                ent->client->ps.ammo[BG_AmmoForWeapon(weapon)] -= amount;
                if (ent->client->ps.ammo[BG_AmmoForWeapon(weapon)] < 0) {
                    ent->client->ps.clips[BG_ClipForWeapon(weapon)] += ent->client->ps.ammo[BG_AmmoForWeapon(weapon)];
                    ent->client->ps.ammo[BG_AmmoForWeapon(weapon)] = 0;
                    if (ent->client->ps.clips[BG_ClipForWeapon(weapon)] < 0) {
                        ent->client->ps.clips[BG_ClipForWeapon(weapon)] = 0;
                    }
                }
            }
        }
    }
}

void Cmd_God_f(gentity_t *ent)
{
    const char *message;

    if (!CheatsOk(ent)) {
        return;
    }

    ent->flags ^= ENTITY_FLAG_GODMODE;
    if ((ent->flags & ENTITY_FLAG_GODMODE) == 0) {
        message = "GAME_GODMODEOFF";
    } else {
        message = "GAME_GODMODEON";
    }

    trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, va("e \"%s\"", message));
}

void Cmd_Notarget_f(gentity_t *ent)
{
    const char *message;

    if (!CheatsOk(ent)) {
        return;
    }

    ent->flags ^= ENTITY_FLAG_NOTARGET;
    if ((ent->flags & ENTITY_FLAG_NOTARGET) == 0) {
        message = "GAME_NOTARGETOFF";
    } else {
        message = "GAME_NOTARGETON";
    }

    trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, va("e \"%s\"", message));
}

void Cmd_Noclip_f(gentity_t *ent)
{
    const char *message;

    if (!CheatsOk(ent)) {
        return;
    }

    if (ent->client->noclip != 0) {
        message = "GAME_NOCLIPOFF";
    } else {
        message = "GAME_NOCLIPON";
    }

    ent->client->noclip = ent->client->noclip == 0;
    trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, va("e \"%s\"", message));
}

void Cmd_UFO_f(gentity_t *ent)
{
    const char *message;

    if (!CheatsOk(ent)) {
        return;
    }

    if (ent->client->ufo != 0) {
        message = "GAME_UFOOFF";
    } else {
        message = "GAME_UFOON";
    }

    ent->client->ufo = ent->client->ufo == 0;
    trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, va("e \"%s\"", message));
}

void Cmd_Kill_f(gentity_t *ent)
{
    if (ent->client->sessionState != SESS_STATE_PLAYING) {
        return;
    }

    ent->flags &= ~ENTITY_FLAG_GODMODE;
    ent->health = 0;
    ent->client->ps.stats[STAT_HEALTH] = 0;
    player_die(ent, ent, ent, SUICIDE_DAMAGE, MOD_SUICIDE, 0, 0, 0);
}

void StopFollowing(gentity_t *ent)
{
    gclient_t *client = ent->client;
    vec3_t angles;
    vec3_t forward;
    vec3_t up;
    vec3_t origin;
    vec3_t end;
    vec3_t mins;
    vec3_t maxs;
    trace_t trace;
    int axis;

    client->followClient = CLIENT_ARCHIVE_NONE;
    client->archiveClient = CLIENT_ARCHIVE_NONE;

    if ((client->ps.playerStateFlags & PSF_FOLLOWING) == 0) {
        return;
    }

    angles[0] = client->ps.viewAngles[0];
    angles[1] = client->ps.viewAngles[1];
    angles[2] = client->ps.viewAngles[2];

    AngleVectors(angles, forward, 0, up);
    angles[0] += STOPFOLLOW_VIEW_PITCH_OFFSET;

    origin[0] = client->ps.psOrigin[0];
    origin[1] = client->ps.psOrigin[1];
    origin[2] = client->ps.psOrigin[2];
    origin[2] += client->ps.viewHeightCurrent;
    G_AddLean(ent, origin);

    /* Ordinary evaluation retains the horizontal back-offsets in x87;
     * the vertical back-offset is stored to float before adding up. */
    for (axis = 0; axis < 3; axis++) {
        end[axis] = origin[axis] + forward[axis] * STOPFOLLOW_BACK_OFFSET;
    }
    for (axis = 0; axis < 3; axis++) {
        end[axis] = end[axis] + up[axis] * STOPFOLLOW_UP_OFFSET;
    }

    mins[0] = -STOPFOLLOW_CAPSULE_EXTENT;
    mins[1] = -STOPFOLLOW_CAPSULE_EXTENT;
    mins[2] = -STOPFOLLOW_CAPSULE_EXTENT;
    maxs[0] = STOPFOLLOW_CAPSULE_EXTENT;
    maxs[1] = STOPFOLLOW_CAPSULE_EXTENT;
    maxs[2] = STOPFOLLOW_CAPSULE_EXTENT;

    trap_TraceCapsule(&trace, origin, mins, maxs, end, ENTITYNUM_NONE,
                      STOPFOLLOW_TRACE_MASK);

    origin[0] = trace.endpos[0];
    origin[1] = trace.endpos[1];
    origin[2] = trace.endpos[2];

    client->ps.psClientNum = (int32_t)(uint32_t)(int)(ent - g_entities);
    client->ps.entityStateFlags &= ~PS_FLAGS_STOPFOLLOW_CLEAR;
    client->ps.viewLocked = 0;
    client->ps.viewLockedEntityNum = ENTITYNUM_NONE;
    client->ps.playerStateFlags &= ~(PSF_FOLLOWING | PMF_ADS);
    client->ps.adsFraction = 0;

    G_SetOrigin(ent, origin);
    client->ps.psOrigin[0] = origin[0];
    client->ps.psOrigin[1] = origin[1];
    client->ps.psOrigin[2] = origin[2];
    SetClientViewAngle(ent, angles);

    client->ps.motionState.externalVelocity[0] = 0.0f;
    client->ps.motionState.externalVelocity[1] = 0.0f;
    client->ps.motionState.externalVelocity[2] = 0.0f;
}

qboolean Cmd_FollowCycle_f(gentity_t *ent, int direction)
{
    playerState_t archivedPlayerState;
    clientState_t archiveMeta;
    int startClient;
    int clientNum;

    if (direction != 1 && direction != -1) {
        G_Error("Cmd_FollowCycle_f: bad dir %i", direction);
    }

    if (ent->client->sessionState != SESS_STATE_SPECTATOR) {
        return 0;
    }
    if (ent->client->followClient >= 0) {
        return 0;
    }

    clientNum = ent->client->archiveClient;
    if (clientNum < 0) {
        clientNum = 0;
    }
    startClient = clientNum;

    do {
        clientNum += direction;
        if (clientNum >= level.maxclients) {
            clientNum = 0;
        }
        if (clientNum < 0) {
            clientNum = level.maxclients - 1;
        }

        if (trap_GetArchivedClientInfo(clientNum, &ent->client->archiveTime,
                                       &archivedPlayerState, &archiveMeta) &&
            G_ClientCanSpectateTeam(ent->client, archiveMeta.team)) {
            ent->client->archiveClient = clientNum;
            ent->client->sessionState = SESS_STATE_SPECTATOR;
            return 1;
        }
    } while (clientNum != startClient);

    return 0;
}

qboolean Cmd_Killcam_f(gentity_t *ent)
{
    char arg[64];
    int seconds;
    int32_t archiveMsec;

    trap_Argv(1, arg, sizeof(arg));
    seconds = atoi(arg);
    if (seconds <= 0) {
        seconds = DEFAULT_KILLCAM_SECONDS;
    }
    archiveMsec = (int32_t)(
        (uint32_t)seconds * (uint32_t)KILLCAM_MS_PER_SECOND);

    ent->client->followClient = ent->s.clientNum;
    ent->client->archiveClient = ent->s.clientNum;
    ent->client->archiveTime = archiveMsec;
    ent->client->sessionState = SESS_STATE_SPECTATOR;
    trap_SendServerCommand((uint32_t)ent->s.clientNum,
                           COMMAND_SEND_UNRELIABLE,
                           va("C %i", archiveMsec));
    return 1;
}

qboolean G_IsPlaying(gentity_t *ent)
{
    return ent->client->sessionState == SESS_STATE_PLAYING;
}

void G_SayTo(gentity_t *ent, gentity_t *other, int mode, int color,
             const char *prefix, const char *message)
{
    const char *command;

    if (other == NULL || other->linked == 0 || other->client == NULL ||
        other->client->connectedState != CON_CONNECTED) {
        return;
    }

    if (mode == SAY_MODE_TEAM && OnSameTeam(ent, other) == 0) {
        return;
    }

    if (mode == SAY_MODE_SQUAD && InSameSquad(ent, other) == 0) {
        return;
    }

    if (g_deadChat.integer == 0 &&
        G_IsPlaying(ent) == 0 &&
        G_IsPlaying(other) != 0) {
        return;
    }

    command = mode == SAY_MODE_TEAM ? SAY_COMMAND_TEAM : SAY_COMMAND_ALL;
    trap_SendServerCommand(
        (uint32_t)(int)(other - g_entities),
        COMMAND_SEND_UNRELIABLE,
        va("%s \"\x15%s%c%c%s\"",
           command, prefix, SAY_COLOR_ESCAPE, color, message));
}

void G_Say(gentity_t *ent, gentity_t *target, int mode, const char *message)
{
    char cleanName[SAY_NAME_BUFFER_SIZE];
    char location[SAY_LOCATION_BUFFER_SIZE];
    char text[SAY_TEXT_COPY_SIZE];
    char namePrefix[SAY_NAME_BUFFER_SIZE];
    char messagePrefix[SAY_PREFIX_BUFFER_SIZE];
    const char *teamColor;
    const char *teamName;
    const char *squadName;
    int color;

    if (mode == SAY_MODE_TEAM &&
        ent->client->sessionTeam != TEAM_AXIS &&
        ent->client->sessionTeam != TEAM_ALLIES) {
        mode = SAY_MODE_ALL;
    } else if (mode == SAY_MODE_SQUAD &&
               ent->client->sessionSquad != SESS_SQUAD_ALPHA &&
               ent->client->sessionSquad != SESS_SQUAD_BRAVO) {
        mode = SAY_MODE_TEAM;
    }

    Q_strncpyz(cleanName, ent->client->userInfoName, SAY_NAME_BUFFER_SIZE);
    Q_CleanStr(cleanName);

    /* Case blocks are emitted by descending value whatever their order; the
     * literals follow source order (retail ^8 before ^9). */
    switch (ent->client->sessionTeam) {
    case TEAM_ALLIES:
        teamColor = SAY_COLOR_ALLIES;
        break;
    case TEAM_AXIS:
        teamColor = SAY_COLOR_AXIS;
        break;
    default:
        teamColor = "";
        break;
    }

    if (ent->client->sessionTeam == TEAM_SPECTATOR) {
        Com_sprintf(namePrefix, SAY_NAME_BUFFER_SIZE,
                    "\x15(\x14GAME_SPECTATOR\x15)");
    } else if (ent->client->sessionState != SESS_STATE_PLAYING) {
        Com_sprintf(namePrefix, SAY_NAME_BUFFER_SIZE,
                    "\x15%s(\x14GAME_DEAD\x15)", teamColor);
    } else {
        Com_sprintf(namePrefix, SAY_NAME_BUFFER_SIZE,
                    "\x15%s", teamColor);
    }

    /* Quake 3 order (default first): the say literals precede the team ones
     * in retail .rdata; the case blocks keep their emitted order. */
    switch (mode) {
    default: {
        int senderGuid = trap_GetGuid((uint32_t)ent->s.number);

        G_LogPrintf("say;%d;%d;%s;%s\n",
                    senderGuid, ent->s.number, cleanName, message);
        Com_sprintf(messagePrefix, SAY_PREFIX_BUFFER_SIZE,
                    "%s%s%s: ", namePrefix, cleanName, SAY_COLOR_RESET);
        color = SAY_COLOR_ALL;
        break;
    }
    case SAY_MODE_TEAM: {
        int senderGuid;

        teamName = ent->client->sessionTeam == TEAM_AXIS
                       ? "GAME_AXIS"
                       : "GAME_ALLIES";
        senderGuid = trap_GetGuid((uint32_t)ent->s.number);
        G_LogPrintf("sayteam;%d;%d;%s;%s\n",
                    senderGuid, ent->s.number, cleanName, message);

        if (Team_GetLocationMsg(ent, location, SAY_LOCATION_BUFFER_SIZE)) {
            Com_sprintf(messagePrefix, SAY_PREFIX_BUFFER_SIZE,
                        "%s(\x14%s\x15)%s%s (\x14%s\x15): ",
                        namePrefix, teamName, cleanName, SAY_COLOR_RESET,
                        location);
        } else {
            Com_sprintf(messagePrefix, SAY_PREFIX_BUFFER_SIZE,
                        "%s(\x14%s\x15)%s%s: ",
                        namePrefix, teamName, cleanName, SAY_COLOR_RESET);
        }
        color = SAY_COLOR_TEAM;
        break;
    }
    case SAY_MODE_TELL:
        if (target != NULL && target->client->sessionTeam == ent->client->sessionTeam &&
            Team_GetLocationMsg(ent, location, SAY_LOCATION_BUFFER_SIZE)) {
            Com_sprintf(messagePrefix, SAY_PREFIX_BUFFER_SIZE,
                        "%s[%s]%s (%s): ",
                        namePrefix, cleanName, SAY_COLOR_RESET, location);
        } else {
            Com_sprintf(messagePrefix, SAY_PREFIX_BUFFER_SIZE,
                        "%s[%s]%s: ",
                        namePrefix, cleanName, SAY_COLOR_RESET);
        }
        color = SAY_COLOR_TELL;
        break;
    case SAY_MODE_SQUAD: {
        int senderGuid;

        teamName = ent->client->sessionTeam == TEAM_AXIS
                       ? "GAME_AXIS"
                       : "GAME_ALLIES";
        squadName = ent->client->sessionSquad == SESS_SQUAD_ALPHA
                        ? "PATCH_1_5_SQUADALPHA"
                        : "PATCH_1_5_SQUADBRAVO";
        senderGuid = trap_GetGuid((uint32_t)ent->s.number);
        G_LogPrintf("saysquad;%d;%d;%s;%s\n",
                    senderGuid, ent->s.number, cleanName, message);

        if (Team_GetLocationMsg(ent, location, SAY_LOCATION_BUFFER_SIZE)) {
            Com_sprintf(messagePrefix, SAY_PREFIX_BUFFER_SIZE,
                        "%s(\x14%s\x15 \x14%s\x15)%s%s (\x14%s\x15): ",
                        namePrefix, teamName, squadName, cleanName,
                        SAY_COLOR_RESET, location);
        } else {
            Com_sprintf(messagePrefix, SAY_PREFIX_BUFFER_SIZE,
                        "%s(\x14%s\x15 \x14%s\x15)%s%s: ",
                        namePrefix, teamName, squadName, cleanName,
                        SAY_COLOR_RESET);
        }
        color = SAY_COLOR_TEAM;
        break;
    }
    }

    Q_strncpyz(text, message, SAY_TEXT_COPY_SIZE);

    if (target != NULL) {
        G_SayTo(ent, target, mode, color, messagePrefix, text);
        return;
    }

    if (g_dedicated.integer != 0) {
        G_Printf("%s%s\n", messagePrefix, text);
    }

    {
        int clientNum = 0;
        for (; clientNum < level.maxclients; clientNum++) {
            G_SayTo(ent, &g_entities[clientNum], mode, color,
                    messagePrefix, text);
        }
    }
}

void Cmd_Say_f(gentity_t *ent, int mode, qboolean arg0)
{
    const char *message;

    if (trap_Argc() < SAY_MIN_ARGUMENTS && arg0 == qfalse) {
        return;
    }

    if (arg0) {
        message = ConcatArgs(0);
    } else {
        message = ConcatArgs(1);
    }

    G_Say(ent, NULL, mode, message);
}

void Cmd_Tell_f(gentity_t *ent)
{
    char arg[MAX_STRING_CHARS];
    char senderName[TELL_NAME_BUFFER_SIZE];
    char targetName[TELL_NAME_BUFFER_SIZE];
    const char *message;
    gentity_t *target;
    int targetClientNum;
    int senderGuid;
    int targetGuid;

    if (trap_Argc() < 2) {
        return;
    }

    trap_Argv(1, arg, MAX_STRING_CHARS);
    targetClientNum = atoi(arg);
    if (targetClientNum < 0 || targetClientNum >= level.maxclients) {
        return;
    }

    target = &g_entities[targetClientNum];
    if (target == NULL || target->linked == 0 || target->client == NULL) {
        return;
    }

    message = ConcatArgs(2);

    Q_strncpyz(senderName, ent->client->userInfoName, sizeof(senderName));
    Q_CleanStr(senderName);
    Q_strncpyz(targetName, target->client->userInfoName, sizeof(targetName));
    Q_CleanStr(targetName);

    targetGuid = trap_GetGuid((uint32_t)target->s.number);
    senderGuid = trap_GetGuid((uint32_t)ent->s.number);
    G_LogPrintf("tell;%d;%d;%s;%d;%d;%s;%s\n",
                senderGuid, ent->s.number, senderName,
                targetGuid, target->s.number, targetName,
                message);

    G_Say(ent, target, TELL_MODE, message);
    G_Say(ent, ent, TELL_MODE, message);
}

void Cmd_Voice_f(gentity_t *ent)
{
    Scr_AddString(ConcatArgs(1));
    Scr_Notify(ent, scr_const_vsay, 1);
}

void G_Voice(void)
{
}

/* Quake 3 gc_orders: defined just before Cmd_GameCommand_f, so its strings
 * follow Cmd_Where_f's in retail .rdata (0x20075eb4..). */
static const char *gameCommandMessages[] = {
    "GAME_GC_HOLDYOURPOSITION",
    "GAME_GC_HOLDTHISPOSITION",
    "GAME_GC_COMEHERE",
    "GAME_GC_COVERME",
    "GAME_GC_GUARDLOCATION",
    "GAME_GC_SEARCHDESTROY",
    "GAME_GC_REPORT",
};

void Cmd_GameCommand_f(gentity_t *ent)
{
    char arg[MAX_STRING_CHARS];
    int clientNum;
    int commandIndex;
    gentity_t *target;

    if (trap_Argc() < GAMECOMMAND_MIN_ARGUMENTS) {
        return;
    }

    trap_Argv(1, arg, MAX_STRING_CHARS);
    clientNum = atoi(arg);
    trap_Argv(2, arg, MAX_STRING_CHARS);
    commandIndex = atoi(arg);

    if (clientNum < 0 || clientNum >= level.maxclients ||
        commandIndex < 0 ||
        commandIndex >= sizeof(gameCommandMessages) / sizeof(gameCommandMessages[0])) {
        return;
    }

    target = &g_entities[clientNum];
    G_Say(ent, target, GAMECOMMAND_MODE, gameCommandMessages[commandIndex]);
    G_Say(ent, ent, GAMECOMMAND_MODE, gameCommandMessages[commandIndex]);
}

void Cmd_Where_f(gentity_t *ent)
{
    trap_SendServerCommand(
        (uint32_t)(int)(ent - g_entities),
        COMMAND_SEND_UNRELIABLE,
        va("e \"\x15%s\n\"", vtos(ent->currentOrigin)));
}

void Cmd_CallVote_f(gentity_t *ent)
{
    level_locals_t *lvl = &level;
    char command[CALLVOTE_ARG_BUFFER_SIZE];
    char arg[CALLVOTE_ARG_BUFFER_SIZE];
    char currentValue[CALLVOTE_CVAR_BUFFER_SIZE];
    char cleanName[CALLVOTE_CLIENT_NAME_BUFFER_SIZE];
    int allowVote;
    int index;

    if (g_allowVote.integer == 0) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_VOTINGNOTENABLED\"");
        return;
    }

    if (lvl->voteTime != 0) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_VOTEALREADYINPROGRESS\"");
        return;
    }

    /* Retail tests calledVotes against three, but the original game module
     * contains no write to that field. The shipped behavior therefore permits
     * unlimited sequential vote calls while retaining this dormant gate. */
    if (ent->client->calledVotes >= CALLVOTE_MAX_CALLED) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_MAXVOTESCALLED\"");
        return;
    }

    if (ent->client->sessionTeam == TEAM_SPECTATOR) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_NOSPECTATORCALLVOTE\"");
        return;
    }

    trap_Argv(1, command, CALLVOTE_ARG_BUFFER_SIZE);
    trap_Argv(2, arg, CALLVOTE_ARG_BUFFER_SIZE);
    if (strchr(command, ';') != NULL || strchr(arg, ';') != NULL) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_INVALIDVOTESTRING\"");
        return;
    }

    if (Q_stricmp(command, "map_restart") == 0) {
        allowVote = g_allowVoteMapRestart.integer;
    } else if (Q_stricmp(command, "map_rotate") == 0) {
        allowVote = g_allowVoteMapRotate.integer;
    } else if (Q_stricmp(command, "typemap") == 0) {
        allowVote = g_allowVoteTypeMap.integer;
    } else if (Q_stricmp(command, "map") == 0) {
        allowVote = g_allowVoteMap.integer;
    } else if (Q_stricmp(command, "g_gametype") == 0) {
        allowVote = g_allowVoteGameType.integer;
    } else if (Q_stricmp(command, "kick") == 0) {
        allowVote = g_allowVoteKick.integer;
    } else if (Q_stricmp(command, "clientkick") == 0) {
        allowVote = g_allowVoteClientKick.integer;
    } else if (Q_stricmp(command, "tempBanUser") == 0) {
        allowVote = g_allowVoteTempBanUser.integer;
    } else if (Q_stricmp(command, "tempBanClient") == 0) {
        allowVote = g_allowVoteTempBanClient.integer;
    } else if (Q_stricmp(command, "drawfriend") == 0) {
        allowVote = g_allowVoteDrawFriend.integer;
    } else if (Q_stricmp(command, "killcam") == 0) {
        allowVote = g_allowVoteKillCam.integer;
    } else if (Q_stricmp(command, "friendlyfire") == 0) {
        allowVote = g_allowVoteFriendlyFire.integer;
    } else {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_INVALIDVOTESTRING\"");
        trap_SendServerCommand(
            (uint32_t)(int)(ent - g_entities),
            COMMAND_SEND_UNRELIABLE,
            "e \"GAME_VOTECOMMANDSARE\x15 map_restart, map_rotate, map "
            "<mapname>, g_gametype <typename>, typemap <typename> <mapname>, "
            "kick <player>, clientkick <clientnum>, tempBanUser <player>, "
            "tempBanClient <clientNum>, drawfriend <value>, killcam <value>, "
            "friendlyfire <value>\"");
        return;
    }

    if (allowVote == 0) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_VOTINGNOTENABLED\"");
        return;
    }

    if (lvl->voteExecuteTime != 0) {
        lvl->voteExecuteTime = 0;
        trap_SendConsoleCommand(GAMECOMMAND_MODE, va("%s\n", lvl->voteString));
    }

    if (Q_stricmp(command, "typemap") == 0) {
        char mapName[CALLVOTE_MAPNAME_BUFFER_SIZE];
        vmCvar_t mapnameCvar;

        if (Scr_IsValidGameType(arg) == 0) {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_INVALIDGAMETYPE\"");
            return;
        }

        if (Q_stricmp(arg, g_gametype.string) == 0) {
            arg[0] = '\0';
        }

        trap_Argv(3, mapName, CALLVOTE_MAPNAME_BUFFER_SIZE);
        if (trap_MapExists(mapName) == 0) {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                                   COMMAND_SEND_UNRELIABLE,
                                   "e \"\x15" "the server doesn't have that map\"");
            return;
        }

        trap_Cvar_Register(&mapnameCvar, "mapname", "",
                           CALLVOTE_MAPNAME_CVAR_FLAGS);
        if (Q_stricmp(mapName, mapnameCvar.string) == 0) {
            mapName[0] = '\0';
        }

        if (arg[0] == '\0' && mapName[0] == '\0') {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_TYPEMAP_NOCHANGE\"");
            return;
        }

        if (mapName[0] != '\0') {
            if (arg[0] != '\0') {
                Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                            "g_gametype %s; map %s", arg, mapName);
            } else {
                Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                            "map %s", mapName);
            }

            if (arg[0] != '\0') {
                Com_sprintf(lvl->voteDisplayString,
                            sizeof(lvl->voteDisplayString),
                            "GAME_VOTE_GAMETYPE\x14%s\x15 - \x14GAME_VOTE_MAP\x15%s",
                            Scr_GetGameTypeNameForScript(arg), mapName);
            } else {
                Com_sprintf(lvl->voteDisplayString,
                            sizeof(lvl->voteDisplayString),
                            "GAME_VOTE_MAP\x15%s", mapName);
            }
        } else {
            Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                        "g_gametype %s; map_restart", arg);
            Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString),
                        "GAME_VOTE_GAMETYPE\x14%s",
                        Scr_GetGameTypeNameForScript(arg));
        }
    } else if (Q_stricmp(command, "g_gametype") == 0) {
        if (Scr_IsValidGameType(arg) == 0) {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_INVALIDGAMETYPE\"");
            return;
        }
        Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                    "%s %s; map_restart", command, arg);
        Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString),
                    "GAME_VOTE_GAMETYPE\x14%s",
                    Scr_GetGameTypeNameForScript(arg));
    } else if (Q_stricmp(command, "map_restart") == 0) {
        Com_sprintf(lvl->voteString, sizeof(lvl->voteString), "%s", command);
        Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString),
                    "GAME_VOTE_MAPRESTART");
    } else if (Q_stricmp(command, "map_rotate") == 0) {
        Com_sprintf(lvl->voteString, sizeof(lvl->voteString), "%s", command);
        Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString),
                    "GAME_VOTE_NEXTMAP");
    } else if (Q_stricmp(command, "map") == 0) {
        if (trap_MapExists(arg) == 0) {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                                   COMMAND_SEND_UNRELIABLE,
                                   "e \"\x15" "the server doesn't have that map\"");
            return;
        }
        Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                    "%s %s", command, arg);
        Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString),
                    "GAME_VOTE_MAP\x15%s", arg);
    } else if (Q_stricmp(command, "kick") == 0 ||
               Q_stricmp(command, "clientkick") == 0 ||
               Q_stricmp(command, "tempBanUser") == 0 ||
               Q_stricmp(command, "tempBanClient") == 0) {
        int clientNum = SCOREBOARD_MAX_CLIENTS;
        const char *kickCommand;

        if (Q_stricmp(command, "kick") == 0 || Q_stricmp(command, "tempBanUser") == 0) {
            for (index = 0; index < SCOREBOARD_MAX_CLIENTS; index++) {
                if (level.clients[index].connectedState == CON_CONNECTED) {
                    Q_strncpyz(cleanName, level.clients[index].userInfoName, CALLVOTE_CLIENT_NAME_BUFFER_SIZE);
                    Q_CleanStr(cleanName);
                    if (Q_stricmp(cleanName, arg) == 0) {
                        clientNum = index;
                    }
                }
            }
        } else {
            clientNum = atoi(arg);
            if ((clientNum == 0 && Q_stricmp(arg, "0") != 0) || clientNum < 0 ||
                clientNum >= SCOREBOARD_MAX_CLIENTS || level.clients[clientNum].connectedState != CON_CONNECTED) {
                clientNum = SCOREBOARD_MAX_CLIENTS;
            } else {
                Q_strncpyz(cleanName, level.clients[clientNum].userInfoName, CALLVOTE_CLIENT_NAME_BUFFER_SIZE);
                Q_CleanStr(cleanName);
            }
        }

        if (clientNum == SCOREBOARD_MAX_CLIENTS) {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE, "e \"GAME_CLIENTNOTONSERVER\"");
            return;
        }

        kickCommand = (command[0] == 't' || command[0] == 'T')
                          ? "tempBanClient"
                          : "clientkick";
        Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                    "%s \"%d\"", kickCommand, clientNum);
        Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString),
                    "GAME_VOTE_KICK\x15(%i)%s",
                    clientNum, level.clients[clientNum].userInfoName);
    } else if (Q_stricmp(command, "drawfriend") == 0) {
        if (Q_stricmp(arg, "0") == 0 && Q_stricmp(arg, "1") == 0) {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                                   COMMAND_SEND_UNRELIABLE,
                                   va("e \"PATCH_1_5_VOTE_ARG_NOTVALID\x15%s\"",
                                      arg));
            return;
        }

        trap_Cvar_VariableStringBuffer("scr_drawfriend", currentValue,
                                       CALLVOTE_CVAR_BUFFER_SIZE);
        if (Q_stricmp(arg, currentValue) == 0) {
            trap_SendServerCommand(
                (uint32_t)(int)(ent - g_entities),
                COMMAND_SEND_UNRELIABLE,
                "e \"PATCH_1_5_DRAWFRIEND_NOCHANGE\"");
            return;
        }

        Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                    "setdrawfriend %s", arg);
        Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString),
                    "PATCH_1_5_VOTE_DRAWFRIEND\x14%s",
                    arg[0] == '1' ? "MENU_ON" : "MENU_OFF");
    } else if (Q_stricmp(command, "killcam") == 0) {
        trap_Cvar_VariableStringBuffer("scr_killcam", currentValue,
                                       CALLVOTE_CVAR_BUFFER_SIZE);
        if (Q_stricmp(arg, "0") == 0 && Q_stricmp(arg, "1") == 0) {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                                   COMMAND_SEND_UNRELIABLE,
                                   va("e \"PATCH_1_5_VOTE_ARG_NOTVALID\x15%s\"",
                                      arg));
            return;
        }

        if (Q_stricmp(arg, currentValue) == 0) {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                                   COMMAND_SEND_UNRELIABLE,
                                   "e \"PATCH_1_5_KILLCAM_NOCHANGE\"");
            return;
        }

        Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                    "setkillcam %s", arg);
        Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString),
                    "PATCH_1_5_VOTE_KILLCAM\x14%s",
                    arg[0] == '1' ? "MENU_ON" : "MENU_OFF");
    } else if (Q_stricmp(command, "friendlyfire") == 0) {
        trap_Cvar_VariableStringBuffer("scr_friendlyfire", currentValue,
                                       CALLVOTE_CVAR_BUFFER_SIZE);
        if (Q_stricmp(arg, currentValue) == 0) {
            trap_SendServerCommand(
                (uint32_t)(int)(ent - g_entities),
                COMMAND_SEND_UNRELIABLE,
                "e \"PATCH_1_5_FRIENDLYFIRE_NOCHANGE\"");
            return;
        }

        if (Q_stricmp(arg, "0") == 0) {
            Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString), "PATCH_1_5_VOTE_FRIENDLYFIRE\x14%s", "MENU_OFF");
        } else if (Q_stricmp(arg, "1") == 0) {
            Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString), "PATCH_1_5_VOTE_FRIENDLYFIRE\x14%s", "MENU_ON");
        } else if (Q_stricmp(arg, "2") == 0) {
            Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString), "PATCH_1_5_VOTE_FRIENDLYFIRE\x14%s", "MENU_REFLECT");
        } else if (Q_stricmp(arg, "3") == 0) {
            Com_sprintf(lvl->voteDisplayString, sizeof(lvl->voteDisplayString), "PATCH_1_5_VOTE_FRIENDLYFIRE\x14%s", "MENU_SHARED");
        } else {
            trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                                   COMMAND_SEND_UNRELIABLE,
                                   va("e \"PATCH_1_5_VOTE_ARG_NOTVALID\x15%s\"",
                                      arg));
            return;
        }

        Com_sprintf(lvl->voteString, sizeof(lvl->voteString),
                    "setfriendlyfire %s", arg);
    } else {
        return;
    }

    trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS,
                           COMMAND_SEND_UNRELIABLE,
                           va("e \"GAME_CALLEDAVOTE\x15%s\"",
                              ent->client->userInfoName));
    lvl->voteTime = (int32_t)(
        (uint32_t)trap_Milliseconds() + CALLVOTE_DURATION_MS);
    lvl->voteYes = 1;
    lvl->voteNo = 0;
    for (index = 0; index < lvl->maxclients; index++) {
        level.clients[index].ps.entityStateFlags &= ~PS_FLAG_VOTE_CAST;
    }
    ent->client->ps.entityStateFlags |= PS_FLAG_VOTE_CAST;
    trap_SetConfigstring(CS_VOTE_TIME,
                         va("%i", CALLVOTE_DURATION_MS));
    trap_SetConfigstring(CS_VOTE_STRING,
                         lvl->voteDisplayString);
    trap_SetConfigstring(CS_VOTE_YES, va("%i", lvl->voteYes));
    trap_SetConfigstring(CS_VOTE_NO, va("%i", lvl->voteNo));
}

void Cmd_Vote_f(gentity_t *ent)
{
    char arg[VOTE_ARG_BUFFER_SIZE];
    gclient_t *targetClient;
    int warningsLeft;

    if (ent->client->pendingComplaintTime > level.time) {
        targetClient = g_entities[ent->client->pendingComplaintClient].client;
        if (targetClient == NULL || targetClient->connectedState != CON_CONNECTED) {
            return;
        }
        if (targetClient->complaintDisabled != 0) {
            trap_SendServerCommand((int)(ent - g_entities), COMMAND_SEND_RELIABLE, "m -3");
            return;
        }

        ent->client->pendingComplaintTime = -1;
        ent->client->pendingComplaintClient = -1;
        trap_Argv(1, arg, sizeof(arg));

        if (arg[0] == 'y' || arg[1] == 'Y' || arg[1] == '1') {
            targetClient->complaintCount++;
            warningsLeft = g_complaintlimit.integer - targetClient->complaintCount;
            if (warningsLeft <= 0 && targetClient->complaintDisabled == 0) {
                trap_DropClient((int)(targetClient - level.clients), "GAME_KICKEDFROMCOMPLAINTS");
                trap_SendServerCommand((int)(ent - g_entities), COMMAND_SEND_RELIABLE, "m -1");
                return;
            }
            trap_SendServerCommand(targetClient->ps.psClientNum, COMMAND_SEND_UNRELIABLE,
                va("e \"\x15^1\x14GAME_WARNING\x15^7: \x14GAME_COMPLAINTFILEDAGAINST\x15%d\"", warningsLeft));
            trap_SendServerCommand((int)(ent - g_entities), COMMAND_SEND_RELIABLE, "m -1");
        } else {
            trap_SendServerCommand((int)(ent - g_entities), COMMAND_SEND_RELIABLE, "m -2");
        }
        return;
    }

    ent->client->pendingComplaintTime = -1;
    ent->client->pendingComplaintClient = -1;

    if (level.voteTime == 0) {
        trap_SendServerCommand((int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"GAME_NOVOTEINPROGRESS\"");
        return;
    }

    if ((ent->client->ps.entityStateFlags & PS_FLAG_VOTE_CAST) != 0) {
        trap_SendServerCommand((int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"GAME_VOTEALREADYCAST\"");
        return;
    }

    if (ent->client->sessionTeam == TEAM_SPECTATOR) {
        trap_SendServerCommand((int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"GAME_NOSPECTATORVOTE\"");
    } else {
        trap_SendServerCommand((int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"GAME_VOTECAST\"");
        ent->client->ps.entityStateFlags |= PS_FLAG_VOTE_CAST;

        trap_Argv(1, arg, VOTE_ARG_BUFFER_SIZE);
        if (arg[0] == 'y' || arg[1] == 'Y' || arg[1] == '1') {
            level.voteYes++;
            trap_SetConfigstring(CS_VOTE_YES, va("%i", level.voteYes));
        } else {
            level.voteNo++;
            trap_SetConfigstring(CS_VOTE_NO, va("%i", level.voteNo));
        }
    }
}

void Cmd_SetViewpos_f(gentity_t *ent)
{
    char arg[MAX_STRING_CHARS];
    vec3_t origin;
    vec3_t angles;

    if (g_cheats.integer == 0) {
        trap_SendServerCommand(
            (uint32_t)(int)(ent - g_entities),
            COMMAND_SEND_UNRELIABLE,
            va("e \"GAME_CHEATSNOTENABLED\""));
        return;
    }

    if (trap_Argc() != 5) {
        trap_SendServerCommand(
            (uint32_t)(int)(ent - g_entities),
            COMMAND_SEND_UNRELIABLE,
            va("e \"GAME_USAGE\x15: setviewpos x y z yaw\""));
        return;
    }

    angles[0] = angles[2] = 0.0f;
    {
        int axis = 0;
        for (; axis < 3; axis++) {
            trap_Argv(axis + 1, arg, MAX_STRING_CHARS);
            origin[axis] = (float)atof(arg);
        }
    }

    trap_Argv(4, arg, MAX_STRING_CHARS);
    angles[1] = (float)atof(arg);
    TeleportPlayer(ent, origin, angles);
}

qboolean Cmd_Activate_f(gentity_t *ent)
{
    gentity_t *unusableVehicle;
    gentity_t *target;
    uint16_t classname;
    qboolean result = 1;

    if (Scr_IsSystemActive(ACTIVATE_SCRIPT_SYSTEM) == 0) {
        return 0;
    }

    unusableVehicle = G_IsVehicleUnusable(ent);
    if (unusableVehicle != 0) {
        unusableVehicle->use(unusableVehicle, ent, ent);
        return 1;
    }

    if (ent->activeState != 0) {
        if ((ent->client->ps.entityStateFlags & ACTIVATE_MOUNT_BLOCK_FLAG) == 0) {
            ent->activeState = 0;
        } else {
            ent->activeState = 2;
        }
        return 1;
    }

    G_CheckForCursorHints(ent);
    if (ent->client->ps.cursorHintEntNum == ENTITYNUM_NONE) {
        return 0;
    }

    target = &g_entities[ent->client->ps.cursorHintEntNum];
    classname = target->scriptClassname;
    if (classname == 0) {
        return result;
    }

    if (classname == scr_const_func_door ||
        classname == scr_const_func_door_rotating) {
        G_TryDoor(target, ent, ent);
    } else if (classname == scr_const_trigger_use) {
        Scr_AddEntity(ent);
        Scr_Notify(target, scr_const_trigger, 1);
        target->use(target, ent, ent);
    } else if (target->s.eType == ET_VEHICLE) {
        if (G_IsVehicleUsable(target, ent) == 0) {
            return 0;
        }
        target->use(target, ent, ent);
    } else if (target->s.eType == ET_ITEM) {
        Scr_AddEntity(ent);
        Scr_Notify(target, scr_const_touch, 1);
        if (target->touch == 0) {
            result = 0;
        } else {
            target->activeState = 1;
            target->touch(target, ent, 0);
        }
    } else if (target->s.eType == ET_TURRET) {
        if (G_IsTurretUsable(target, ent) == 0) {
            return 0;
        }
        target->use(target, ent, ent);
    } else if (classname == scr_const_misc_flak &&
               target->activeState == 0) {
        if (infront(target, ent) != 0 || level.clients[ent->s.clientNum].ps.grenadeTimeLeft != 0) {
            result = 0;
        } else {
            target->activeState = 1;
            ent->activeState = 1;
            target->passEntityNum = ent->s.number;
            target->scriptMoverAngleTarget[0] = target->currentAngles[0];
            target->scriptMoverAngleTarget[1] = target->currentAngles[1];
            target->scriptMoverAngleTarget[2] = target->currentAngles[2];
        }
        return result;
    } else if (classname == scr_const_script_brushmodel) {
        Scr_AddEntity(ent);
        Scr_Notify(target, scr_const_trigger, 1);
        if (target->use == 0) {
            result = 0;
        } else {
            target->use(target, ent, ent);
        }
    } else if (classname == scr_const_team_WOLF_checkpoint) {
        /* This entity class stores its team selector in the otherwise generic
         * itemCount lane. The original compares that dword to sessionTeam. */
        const team_t checkpointTeam = (team_t)target->itemCount;
        if (checkpointTeam != ent->client->sessionTeam) {
            target->health = (int32_t)(
                (uint32_t)target->health + UINT32_C(1));
        }
    }

    return result;
}

void Cmd_EntityCount_f(gentity_t *ent)
{
    (void)ent;

    if (g_cheats.integer != 0) {
        G_Printf("entity count = %i\n", level.num_entities);
    }
}

void Cmd_MatchTimeout_f(gentity_t *ent)
{
    level_locals_t *lvl = &level;
    const char *teamName;
    char cleanName[CALLVOTE_CLIENT_NAME_BUFFER_SIZE];

    if (g_timeoutsAllowed.integer <= 0 || g_timeoutLength.integer <= 0) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"PATCH_1_5_TIMEOUT_NOTENABLED\"");
        return;
    }

    if (ent->client->sessionState != SESS_STATE_PLAYING ||
        ent->client->sessionTeam == TEAM_SPECTATOR) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"PATCH_1_5_TIMEOUT_MUSTBEPLAYING\"");
        return;
    }

    if (lvl->matchTimeoutDuration != 0 ||
        lvl->matchTimeoutRecoveryEndTime != 0) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"PATCH_1_5_TIMEOUT_ALREADYINPROGRESS\"");
        return;
    }

    if (ent->client->sessionTeam == TEAM_ALLIES) {
        teamName = "GAME_ALLIES";
        if (lvl->timeoutUsedAllies >= g_timeoutsAllowed.integer) {
            trap_SendServerCommand(
                (uint32_t)(int)(ent - g_entities),
                COMMAND_SEND_UNRELIABLE,
                va("e \"PATCH_1_5_TIMEOUT_MAXCALLED\x14%s\"", teamName));
            return;
        }
        if (lvl->timeoutCache1 <= 0) {
            trap_SendServerCommand(
                (uint32_t)(int)(ent - g_entities),
                COMMAND_SEND_UNRELIABLE,
                va("e \"PATCH_1_5_TIMEOUT_MAXTIMEUSED\x14%s\"", teamName));
            return;
        }

        lvl->timeoutUsedAllies = (int32_t)(
            (uint32_t)lvl->timeoutUsedAllies + UINT32_C(1));
        lvl->matchTimeoutTeam = TEAM_ALLIES;
        Com_sprintf(lvl->timeoutMessage, sizeof(lvl->timeoutMessage),
                    "PATCH_1_5_TIMEOUT_CALLED\x14%s\x15", teamName);
        if (lvl->timeoutCache1 > g_timeoutLength.integer) {
            lvl->matchTimeoutDuration = g_timeoutLength.integer;
        } else {
            lvl->matchTimeoutDuration = lvl->timeoutCache1;
        }
    } else if (ent->client->sessionTeam == TEAM_AXIS) {
        teamName = "GAME_AXIS";
        if (lvl->timeoutUsedAxis >= g_timeoutsAllowed.integer) {
            trap_SendServerCommand(
                (uint32_t)(int)(ent - g_entities),
                COMMAND_SEND_UNRELIABLE,
                va("e \"PATCH_1_5_TIMEOUT_MAXCALLED\x14%s\"", teamName));
            return;
        }
        if (lvl->timeoutCache2 <= 0) {
            trap_SendServerCommand(
                (uint32_t)(int)(ent - g_entities),
                COMMAND_SEND_UNRELIABLE,
                va("e \"PATCH_1_5_TIMEOUT_MAXTIMEUSED\x14%s\"", teamName));
            return;
        }

        lvl->timeoutUsedAxis = (int32_t)(
            (uint32_t)lvl->timeoutUsedAxis + UINT32_C(1));
        lvl->matchTimeoutTeam = TEAM_AXIS;
        Com_sprintf(lvl->timeoutMessage, sizeof(lvl->timeoutMessage),
                    "PATCH_1_5_TIMEOUT_CALLED\x14%s\x15", teamName);
        if (lvl->timeoutCache2 > g_timeoutLength.integer) {
            lvl->matchTimeoutDuration = g_timeoutLength.integer;
        } else {
            lvl->matchTimeoutDuration = lvl->timeoutCache2;
        }
    } else {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities), COMMAND_SEND_UNRELIABLE,
                               "e \"PATCH_1_5_TIMEOUT_INVALIDGAMETYPE\"");
        return;
    }

    Q_strncpyz(cleanName, ent->client->userInfoName,
               CALLVOTE_CLIENT_NAME_BUFFER_SIZE);
    Q_CleanStr(cleanName);
    trap_Cvar_Set("timescale", "0");
    lvl->matchTimeoutStartTime = trap_Milliseconds();
    trap_SetConfigstring(CS_TIMEOUT_TIME,
                         va("%i", lvl->matchTimeoutDuration));
    trap_SetConfigstring(CS_TIMEOUT_STRING,
                         lvl->timeoutMessage);
    trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS,
                           COMMAND_SEND_UNRELIABLE,
                           va("e \"PATCH_1_5_TIMEOUT_CALLED_PLAYERNAME\x15%s\"",
                              cleanName));
}

void Cmd_MatchTimein_f(gentity_t *ent)
{
    level_locals_t *lvl = &level;
    char cleanName[CALLVOTE_CLIENT_NAME_BUFFER_SIZE];

    if (g_timeoutsAllowed.integer <= 0) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"PATCH_1_5_TIMEOUT_NOTENABLED\"");
        return;
    }

    if (lvl->matchTimeoutDuration == 0) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"PATCH_1_5_TIMEOUT_NONEINPROGRESS\"");
        return;
    }

    if (ent->client->sessionState != SESS_STATE_PLAYING ||
        ent->client->sessionTeam == TEAM_SPECTATOR) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"PATCH_1_5_TIMEIN_MUSTBEPLAYING\"");
        return;
    }

    if (ent->client->sessionTeam != lvl->matchTimeoutTeam) {
        trap_SendServerCommand((uint32_t)(int)(ent - g_entities),
                               COMMAND_SEND_UNRELIABLE,
                               "e \"PATCH_1_5_TIMEIN_WRONGTEAM\"");
        return;
    }

    Com_sprintf(lvl->timeoutMessage, sizeof(lvl->timeoutMessage),
                "PATCH_1_5_TIMEOUT_ENDING\x15");
    Q_strncpyz(cleanName, ent->client->userInfoName,
               CALLVOTE_CLIENT_NAME_BUFFER_SIZE);
    Q_CleanStr(cleanName);
    if (lvl->matchTimeoutTeam == TEAM_ALLIES) {
        lvl->timeoutCache1 -= trap_Milliseconds() - lvl->matchTimeoutStartTime;
    } else {
        /* Both team branches debit the first timeout bank. */
        lvl->timeoutCache1 -= trap_Milliseconds() - lvl->matchTimeoutStartTime;
    }

    lvl->matchTimeoutDuration = 0;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    lvl->matchTimeoutRecoveryEndTime = (int32_t)(
        (uint32_t)g_timeoutRecovery.integer +
        (uint32_t)trap_Milliseconds());
    trap_SetConfigstring(CS_TIMEOUT_TIME,
                         va("%i", g_timeoutRecovery.integer));
    trap_SetConfigstring(CS_TIMEOUT_STRING,
                         lvl->timeoutMessage);
    trap_SendServerCommand(SERVER_COMMAND_ALL_CLIENTS,
                           COMMAND_SEND_UNRELIABLE,
                           va("e \"PATCH_1_5_TIMEIN_CALLED_PLAYERNAME\x15%s\"",
                              cleanName));
}

void Cmd_MenuResponse_f(gentity_t *ent)
{
    char response[MAX_STRING_CHARS];
    char menu[MAX_STRING_CHARS];
    char arg[MAX_STRING_CHARS];
    int menuIndex = -1;

    if (trap_Argc() != 4) {
        menu[0] = '\0';
        strcpy(response, "bad");
    } else {
        trap_Argv(1, arg, MAX_STRING_CHARS);
        if (atoi(arg) != trap_Cvar_VariableIntegerValue("sv_serverId")) {
            return;
        }

        trap_Argv(2, menu, MAX_STRING_CHARS);
        menuIndex = atoi(menu);
        if (menuIndex >= 0 &&
            menuIndex < MENU_RESPONSE_CONFIGSTRING_COUNT) {
            trap_GetConfigstring(
                menuIndex + MENU_RESPONSE_CONFIGSTRING_BASE,
                menu,
                MAX_STRING_CHARS);
        }

        trap_Argv(3, response, MAX_STRING_CHARS);
    }

    Scr_AddString(response);
    Scr_AddString(menu);
    Scr_Notify(ent, scr_const_menuresponse, 2);
}

void Cmd_NextVehSlot_f(gentity_t *ent)
{
    if ((ent->s.eFlags & ENTITY_FLAG_VEHICLE_OCCUPANT) != 0 &&
        ent->health > 0) {
        G_VEH_CycleSlot(ent, 0);
    }
}

void Cmd_PrevVehSlot_f(gentity_t *ent)
{
    if ((ent->s.eFlags & ENTITY_FLAG_VEHICLE_OCCUPANT) != 0 &&
        ent->health > 0) {
        G_VEH_CycleSlot(ent, 1);
    }
}

void Cmd_TraceProfile_f(gentity_t *ent)
{
    (void)ent;
}

void Cmd_FlameDamageClient_f(gentity_t *ent)
{
    char arg[FLAME_DAMAGE_ARG_BUFFER_SIZE];
    int inflictor;

    if (trap_Argc() != 2) {
        G_Printf("Cmd_FlameDamageClient_f: bad arg count\n");
        return;
    }

    trap_Argv(1, arg, FLAME_DAMAGE_ARG_BUFFER_SIZE);
    inflictor = atoi(arg);
    if (inflictor < 0 || inflictor > level.maxclients) {
        G_Printf("Cmd_FlameDamageClient_f: bad inflictor num\n");
        return;
    }

    ent->client->flameDamageInflictor = inflictor;
    ent->client->flameDamageTime = level.time;
}

/* "unknown command" format string at ELF 0x0a0f740 */

/* ------------------------------------------------------------------ */
/*  0x4eedd / image 0x5eedd  ClientCommand                            */
/* ------------------------------------------------------------------ */

/*
 * Client command dispatcher.  Called from vmMain GAME_CLIENT_COMMAND.
 *
 * Reads the first argument from the client's command buffer and
 * dispatches to the appropriate handler.  Cheat commands are gated
 * on the client not being in intermission.
 */
void ClientCommand(int clientNum)
{
    gentity_t *ent;
    char cmd[MAX_STRING_CHARS];

    ent = &g_entities[clientNum];
    if (ent->client == NULL) {
        return;
    }

    trap_Argv(0, cmd, sizeof(cmd));

    /* ---- Chat commands (always available) ---- */
    if (Q_stricmp(cmd, "say") == 0) {
        Cmd_Say_f(ent, SAY_MODE_ALL, qfalse);
        return;
    }
    if (Q_stricmp(cmd, "say_team") == 0) {
        Cmd_Say_f(ent, SAY_MODE_TEAM, qfalse);
        return;
    }
    if (Q_stricmp(cmd, "say_squad") == 0) {
        Cmd_Say_f(ent, SAY_MODE_SQUAD, qfalse);
        return;
    }
    if (Q_stricmp(cmd, "voice") == 0) {
        Cmd_Voice_f(ent);
        return;
    }
    if (Q_stricmp(cmd, "tell") == 0) {
        Cmd_Tell_f(ent);
        return;
    }
    if (Q_stricmp(cmd, "score") == 0) {
        Cmd_Score_f(ent);
        return;
    }

    /* ---- Cheat commands (gated on not in intermission) ---- */
    if (ent->client->ps.pmType != PM_TYPE_INTERMISSION) {
        if (Q_stricmp(cmd, "mr") == 0) {
            Cmd_MenuResponse_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "give") == 0) {
            Cmd_Give_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "take") == 0) {
            Cmd_Take_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "god") == 0) {
            Cmd_God_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "notarget") == 0) {
            Cmd_Notarget_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "noclip") == 0) {
            Cmd_Noclip_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "ufo") == 0) {
            Cmd_UFO_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "kill") == 0) {
            Cmd_Kill_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "follownext") == 0) {
            Cmd_FollowCycle_f(ent, 1);
            return;
        }
        if (Q_stricmp(cmd, "followprev") == 0) {
            Cmd_FollowCycle_f(ent, -1);
            return;
        }
        if (Q_stricmp(cmd, "where") == 0) {
            Cmd_Where_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "callvote") == 0) {
            Cmd_CallVote_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "vote") == 0) {
            Cmd_Vote_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "gc") == 0) {
            Cmd_GameCommand_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "setviewpos") == 0) {
            Cmd_SetViewpos_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "entitycount") == 0) {
            Cmd_EntityCount_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "nextvehslot") == 0) {
            Cmd_NextVehSlot_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "prevvehslot") == 0) {
            Cmd_PrevVehSlot_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "killcam") == 0) {
            Cmd_Killcam_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "fdc") == 0) {
            Cmd_FlameDamageClient_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "trace_profile") == 0) {
            Cmd_TraceProfile_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "matchtimeout") == 0) {
            Cmd_MatchTimeout_f(ent);
            return;
        }
        if (Q_stricmp(cmd, "matchtimein") == 0) {
            Cmd_MatchTimein_f(ent);
            return;
        }

        /* Unknown command */
        trap_SendServerCommand(clientNum, 0, va("e \"GAME_UNKNOWNCLIENTCOMMAND\x15%s\"", cmd));
    }
}
