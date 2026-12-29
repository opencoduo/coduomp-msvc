#include "../client_recovered.h"
#include "../globals.h"
#include "qcommon/qcommon_limits.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x30038e70..0x30039382
//
// CG_ConfigStringModified — refresh the cgame gameState and dispatch the changed
// config-string index supplied as command argument 1. The same-module PPC name
// agrees with the complete x86 behavior. The former weapon-position assignment
// was a forbidden size match; this routine performs no weapon-position math.

enum {
    CS_CLIENT_STATE_11    = 11,
    CS_HUD_STAT_14        = 14,
    CG_ASSET_SORT_2D      = 5,
    CG_HUD_TEXT_CAPACITY  = 255
};

void CG_ConfigStringModified(void)
{
    int index;
    const char *value;

    index = atoi(CG_Argv(1));
    trap_GetGameState(&cgs.gameState);

    value = CG_ConfigString(index);

    if (index == CS_ITEMS) {
        CG_RegisterItems();
    } else if (index == CS_AMBIENT) {
        CG_StartAmbient();
    } else if (index == CS_SERVERINFO) {
        CG_ParseServerinfo();
    } else if (index >= CS_CONFIGVALUE_NAMES &&
               index < CS_CONFIGVALUE_VALUES + CS_CONFIGVALUE_COUNT) {
        CG_ParseWolfinfo();
    } else if (index == CS_TEAM_SCORE_AXIS) {
        cgs.scores1 = atoi(value);
    } else if (index == CS_TEAM_SCORE_ALLIES) {
        cgs.scores2 = atoi(value);
    } else if (index == CS_HUD_STAT_14) {
        cgs.levelStartTime = atoi(value);
    } else if (index == CS_VOTE_TIME) {
        cgs.voteTime = atoi(value);
        if (cgs.voteTime != 0) {
            cgs.voteTime += trap_Milliseconds();
        }
        cgs.voteModified = qtrue;
    } else if (index == CS_VOTE_YES) {
        cgs.voteYes = atoi(value);
        cgs.voteModified = qtrue;
    } else if (index == CS_VOTE_NO) {
        cgs.voteNo = atoi(value);
        cgs.voteModified = qtrue;
    } else if (index == CS_VOTE_STRING) {
        value = trap_SE_LocalizeMessage(value, "vote string");
        Q_strncpyz(cgs.voteString, value, sizeof(cgs.voteString));
    } else if (index == CS_TIMEOUT_TIME) {
        cgs.timeoutEndTime = atoi(value);
        if (cgs.timeoutEndTime != 0) {
            cgs.timeoutEndTime += trap_Milliseconds();
        }
        cgs.timeoutActive = 0;
    } else if (index == CS_TIMEOUT_STRING) {
        value = trap_SE_LocalizeMessage(value, "timeout string");
        Q_strncpyz(cgs.timeoutString, value, sizeof(cgs.timeoutString));
    } else if (index == CS_FOGVARS) {
        CG_ParseFog();
    } else if (index >= CS_MODELS && index < CS_SOUNDS) {
        cgs.gameModels[index - CS_MODELS] = trap_R_RegisterModel(value, 7);
    } else if (index >= CS_EFFECTS && index < CS_FX) {
        cgs.effectDefs[index - CS_EFFECTS] = trap_FX_RegisterEffect(value);
    } else if (index >= CS_SHELLSHOCKS &&
               index < CS_SHELLSHOCKS + CS_SHELLSHOCKS_COUNT) {
        if (value[0] == '\0' || CG_LoadShellShockCvars(value) == 0) {
            return;
        }
        /* Retail indexes the one shellshock_t[16]: (index - CS_SHELLSHOCKS) * 0x7c. */
        CG_SetShellShockParmsFromCvars(&cgs.shellshocks[index - CS_SHELLSHOCKS]);
    } else if (index >= CS_SCRIPTMENUS &&
               index < CS_SCRIPTMENUS + CS_SCRIPTMENUS_COUNT) {
        CG_PrecacheScriptMenu(index);
    } else if (index >= CS_STATUS_ICONS && index < CS_HEAD_ICONS) {
        trap_R_RegisterShaderNoMip(CG_ConfigString(index), CG_ASSET_SORT_2D);
    } else if (index >= CS_HEAD_ICONS && index < CS_LOCATIONS) {
        trap_R_RegisterShader(CG_ConfigString(index), CG_ASSET_SORT_2D);
    } else if (index >= CS_SHADERS && index < CS_SHADERS + CS_SHADERS_COUNT) {
        CG_RegisterServerShader(index);
    } else if (index == CS_CLIENT_STATE_11) {
        CG_NorthDirectionChanged();
    } else if (index == CS_WIND) {
        char buffer[128];
        vec3_t direction;
        float intensity;

        strcpy(buffer, CG_ConfigString(CS_WIND));
        sscanf(buffer, "%f %f %f %f", &direction[0], &direction[1], &direction[2], &intensity);
        trap_FX_SetWind(direction, intensity);
    }
}
