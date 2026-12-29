/*
 * Retail game g_team translation unit (0x20050250..0x200506f0): functions in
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


int OnSameTeam(gentity_t *ent1, gentity_t *ent2)
{
    if (ent1->client == NULL || ent2->client == NULL) {
        return qfalse;
    }

    if (ent1->client->sessionTeam == TEAM_FREE) {
        return qfalse;
    }

    if (ent1->client->sessionTeam == ent2->client->sessionTeam) {
        return qtrue;
    }
    return qfalse;
}

int InSameSquad(gentity_t *ent1, gentity_t *ent2)
{
    int16_t squad1;

    if (!OnSameTeam(ent1, ent2)) {
        return qfalse;
    }
    squad1 = (int16_t)ent1->client->sessionSquad;
    if (squad1 == SESS_SQUAD_NONE) {
        return qfalse;
    }
    if (squad1 == (int16_t)ent2->client->sessionSquad) {
        return qtrue;
    }
    return qfalse;
}

gentity_t *Team_GetLocation(gentity_t *ent)
{
    gentity_t *bestLocation = NULL;
    float bestDistanceSquared = TARGET_LOCATION_INITIAL_BEST_DIST_SQ;
    vec3_t origin;

    origin[0] = ent->currentOrigin[0];
    origin[1] = ent->currentOrigin[1];
    origin[2] = ent->currentOrigin[2];

    {
        gentity_t *location = level.targetLocationHead;
        for (; location != NULL;
             location = location->targetLocationNext) {
            /* Ordinary MSVC evaluation retains the axis deltas and the sum in
             * x87. The float assignment saves a copy for the later best update;
             * the following comparison still consumes the live wide sum. */
            float distanceSquared = (float)(
                ((long double)origin[0] -
                 (long double)location->currentOrigin[0]) *
                    ((long double)origin[0] -
                     (long double)location->currentOrigin[0]) +
                ((long double)origin[1] -
                 (long double)location->currentOrigin[1]) *
                    ((long double)origin[1] -
                     (long double)location->currentOrigin[1]) +
                ((long double)origin[2] -
                 (long double)location->currentOrigin[2]) *
                    ((long double)origin[2] -
                     (long double)location->currentOrigin[2]));

            /* Windows 0x50350..0x50363 saves the float copy without reloading it
             * for comparison. Only ordered greater-than skips the PVS call. */
            if (!(distanceSquared > bestDistanceSquared) &&
                trap_InPVS(origin, location->currentOrigin) != qfalse) {
                bestDistanceSquared = distanceSquared;
                bestLocation = location;
            }
        }
    }

    return bestLocation;
}

int Team_GetLocationMsg(gentity_t *ent, char *buffer, int bufferSize)
{
    gentity_t *location = Team_GetLocation(ent);

    if (location == NULL) {
        return 0;
    }

    if (location->itemCount != 0) {
        const char *locationName;

        if (location->itemCount < TARGET_LOCATION_COLOR_MIN) {
            location->itemCount = TARGET_LOCATION_COLOR_MIN;
        }
        if (location->itemCount > TARGET_LOCATION_COLOR_MAX) {
            location->itemCount = TARGET_LOCATION_COLOR_MAX;
        }

        locationName = SL_ConvertToString(location->targetLocationMessage);
        Com_sprintf(buffer, bufferSize, "\x15%c%c\x14%s\x15^7",
                    SAY_COLOR_ESCAPE,
                    location->itemCount + TARGET_LOCATION_COLOR_BASE,
                    locationName);
    } else {
        const char *locationName =
            SL_ConvertToString(location->targetLocationMessage);

        Com_sprintf(buffer, bufferSize, "\x14%s\x15", locationName);
    }

    return 1;
}

void TeamplayInfoMessage(gentity_t *ent)
{
    vec3_t start;
    vec3_t end;
    trace_t trace;
    int targetNum;
    int32_t targetLocation;

    if (ent->client->sessionState == SESS_STATE_PLAYING) {
    weapon_muzzle_t muzzle;

        if (ent->client->sessionTeam == TEAM_FREE) {
            ent->client->ps.stats[STAT_IDENT_CLIENT_NUM] = -1;
            ent->client->ps.stats[STAT_IDENT_CLIENT_HEALTH] = 0;
            return;
        }



        CalcMuzzlePoints(ent, &muzzle);
        start[0] = muzzle.origin[0];
        start[1] = muzzle.origin[1];
        start[2] = muzzle.origin[2];
        end[0] = start[0] + TEAM_STATUS_TRACE_DISTANCE * muzzle.forward[0];
        end[1] = start[1] + TEAM_STATUS_TRACE_DISTANCE * muzzle.forward[1];
        end[2] = start[2] + TEAM_STATUS_TRACE_DISTANCE * muzzle.forward[2];
    } else {
        vec3_t forward;

        AngleVectors(ent->client->ps.viewAngles, forward, NULL, NULL);
        CalcMuzzlePoint(ent, start);
        if (ent->client->ps.viewHeightCurrent < TEAM_STATUS_MIN_VIEWHEIGHT) {
            start[2] = (float)(
                (TEAM_STATUS_MIN_VIEWHEIGHT -
                 ent->client->ps.viewHeightCurrent) +
                start[2]);
        }

        end[0] = start[0] + TEAM_STATUS_TRACE_DISTANCE * forward[0];
        end[1] = start[1] + TEAM_STATUS_TRACE_DISTANCE * forward[1];
        end[2] = start[2] + TEAM_STATUS_TRACE_DISTANCE * forward[2];
    }

    trap_Trace(&trace, start, vec3_origin, vec3_origin, end,
               ent->client->ps.psClientNum, TEAM_STATUS_TRACE_MASK);

    targetNum = trace.entityNum;
    if (targetNum < TEAM_STATUS_MAX_TARGETS && g_entities[targetNum].client != NULL &&
        (G_IsPlaying(ent) == 0 || g_entities[targetNum].teamName == ent->teamName)) {
        targetLocation = g_entities[targetNum].health;
    } else {
        targetNum = -1;
        targetLocation = 0;
    }

    ent->client->ps.stats[STAT_IDENT_CLIENT_NUM] = targetNum;
    ent->client->ps.stats[STAT_IDENT_CLIENT_HEALTH] = targetLocation;
}

void CheckTeamStatus(void)
{
    level_locals_t *lvl = &level;

    if (lvl->time - lvl->teamStatusTime <= 0) {
        return;
    }

    lvl->teamStatusTime = lvl->time;
    {
        int clientNum = 0;
        for (; clientNum < g_maxclients.integer; clientNum++) {
            gentity_t *ent = &g_entities[clientNum];

            if (ent->linked != 0 &&
                (ent->client->ps.playerStateFlags & PSF_FOLLOWING) == 0) {
                TeamplayInfoMessage(ent);
            }
        }
    }

    return;
}
