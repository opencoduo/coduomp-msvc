#ifndef SERVER_CLIENT_MESSAGE_C_DECLS
#define SERVER_CLIENT_MESSAGE_C_DECLS
#include "reference_static_assert.h"
#include "server_client_message.h"

#include "qcommon/com_sprintf.h"
#include "filesystem/filesystem.h"
#include "qcommon/game_module_abi_types.h"
#include "qcommon/huffman.h"
#include "qcommon/info.h"
#include "qcommon/msg.h"
#include "qcommon/msg_delta.h"
#include "qcommon/netchan.h"
#include "qcommon/net_compare.h"
#include "qcommon/q_checksum.h"
#include "qcommon/q_command.h"
#include "qcommon/q_string.h"
#include "qcommon/qcommon_limits.h"
#include "server_authorize.h"
#include "server_client_gamestate.h"
#include "client/engine/localization/string_ed_api.h"
#include "server_client_release.h"
#include "server_commands.h"
#include "server_connect.h"
#include "server_download.h"
#include "server_game_data.h"
#include "server_operator_runtime.h"
#include "server_snapshot_send.h"
#include "qcommon/vm_runtime.h"
#include "animation/xanim.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern cvar_t *cl_languagetranslate;

enum {
    SERVER_DROP_NAME_BUFFER_SIZE = 32,
    SERVER_FS_PAK_FOUND = 1,
    SERVER_MAX_PURE_CHECKSUMS = 1024,
    SERVER_RATE_LOCAL = 99999,
    SERVER_RATE_DEFAULT = 5000,
    SERVER_RATE_MINIMUM = 1000,
    SERVER_RATE_MAXIMUM = 90000,
    SERVER_HANDICAP_MINIMUM = 1,
    SERVER_HANDICAP_MAXIMUM = 100,
    SERVER_HANDICAP_TEXT_MAX_LENGTH = 4,
    SERVER_SNAPS_MINIMUM = 1,
    SERVER_SNAPS_MAXIMUM = 30,
    SERVER_SNAPSHOT_MSEC_DEFAULT = 50,
    SERVER_MSEC_PER_SECOND = 1000,
    SERVER_DEDICATED_SERVER = 2,
    SERVER_CLIENT_COMMAND_FLOOD_DELAY_MSEC = 800,
    SERVER_RELIABLE_COMMAND_HASH_LENGTH = 32,
    SERVER_NEXT_SNAPSHOT_IMMEDIATE = -1,
    SERVER_TEST_CLIENT_NONE = -1
};

typedef enum serverClientMessageCommand_e {
    SERVER_CLC_MOVE = 0,
    SERVER_CLC_MOVE_NO_DELTA = 1,
    SERVER_CLC_CLIENT_COMMAND = 2,
    SERVER_CLC_EOF = 3
} serverClientMessageCommand_t;

enum {
    SERVER_CLC_COMMAND_BITS = 2
};

extern server_t sv;
extern serverStatic_t svs;
extern vm_t *sv_gameVM;
extern cvar_t *com_cl_running;
extern cvar_t *dedicated;
extern cvar_t *sv_floodProtect;
extern cvar_t *sv_maxclients;
extern cvar_t *sv_pure;
extern cvar_t *sv_showCommands;
extern int32_t sv_reconnectSequence;
extern int32_t sv_serverId;

void Com_DPrintf(const char *format, ...);
void Com_Printf(const char *format, ...);
qboolean Sys_IsLANAddress(netadr_t address);

REFERENCE_STATIC_ASSERT_MSG(server_engine_server_client_message, __LINE__, __alignof(sv_client_command_handler_t) == 4,
               "i386 client-command handler alignment changed");
REFERENCE_STATIC_ASSERT_MSG(server_engine_server_client_message, __LINE__, sizeof(sv_client_command_handler_t) == 0x08,
               "original client-command handler stride");
#endif /* SERVER_CLIENT_MESSAGE_C_DECLS */

#if !defined(SERVER_CLIENT_MESSAGE_C_PIECE) || SERVER_CLIENT_MESSAGE_C_PIECE == 1
/*
 * Complete client-message and drop lifecycle shared by the listen-server and
 * dedicated engines. The Windows client and its supporting Mac binary retain
 * the canonical names used here. Linux has the same bodies at:
 *
 *   SV_DropClient             0x0808ba15
 *   PB_DropClient             0x0808bbff
 *   SV_Disconnect_f           0x0808cf08
 *   SV_VerifyPaks_f           0x0808cf23
 *   SV_ResetPureClient_f      0x0808d2b5
 *   SV_UserinfoChanged        0x0808d2c7
 *   SV_UpdateUserinfo_f       0x0808d514
 *   SV_ExecuteClientCommand   0x0808d57a
 *   SV_ClientCommand          0x0808d629
 *   SV_ClientThink            0x0808d829
 *   SV_UserMove               0x0808d8af
 *   SV_ExecuteClientMessage   0x0808dba1
 *   SV_AddTestClient          0x0808de54
 *
 * The corresponding Windows addresses are 0x0045a6b0, 0x0045a8d0, and
 * 0x0045b840..0x0045c710. Target-owned service functions retain the only
 * authored edges: drop-message localization/presentation and the dedicated
 * build's optional external-authorization call.
 */

/* Source: CoDUOMP.exe 0x0045a6b0..0x0045a8a0. Retail has no NULL reason
 * guard: a NULL reason is broadcast and printed, then dereferenced by the
 * translation test. The name copy is a 32-byte frame buffer (0x0045a6d4). */
void SV_DropClient(client_t *client, const char *dropReason)
{
    char name[SERVER_DROP_NAME_BUFFER_SIZE];
    const char *localizedReason;
    int32_t i;
    challenge_t *challenge;

    if (client->state == CS_ZOMBIE) {
        return;
    }

    client->deferredDropReason = NULL;

    strcpy(name, client->name);
    SV_FreeClient(client);
    Com_DPrintf("Going to CS_ZOMBIE for %s\n", name);
    client->state = CS_ZOMBIE;

    if (client->gentity == NULL) {
        for (i = 0, challenge = svs.challenges; i < MAX_CHALLENGES; i++, challenge++) {
            if (NET_CompareAdr(client->netchan.remoteAddress, challenge->address)) {
                challenge->connected = qfalse;
                break;
            }
        }
    }

    if (!dropReason || Q_stricmp(dropReason, "EXE_DISCONNECTED")) {
        SV_SendServerCommand(NULL, qfalse, "e \"\x15%s^7 \x14%s\"", name, dropReason);
    }
    Com_Printf("%i:%s %s\n", client - svs.clients, name, dropReason);

    /* Retail 0x45a7f9 inlines SEH_StringEd_GetString's own checks once. */
    localizedReason = SEH_StringEd_GetString(dropReason);
    if (!localizedReason) {
        SV_SendServerCommand(client, qtrue, va("w \"%s^7 %s\"", name, dropReason));
    } else {
        SV_SendServerCommand(client, qtrue, va("w \"%s\"", dropReason));
    }

    for (i = 0; i < sv_maxclients->integer; i++) {
        if (svs.clients[i].state >= CS_CONNECTED) {
            break;
        }
    }
    if (i == sv_maxclients->integer) {
        SV_Heartbeat_f();
    }
}
#endif

#if !defined(SERVER_CLIENT_MESSAGE_C_PIECE) || SERVER_CLIENT_MESSAGE_C_PIECE == 2
void PB_DropClient(int32_t clientNum, const char *dropReason)
{
    SV_DropClient(&svs.clients[clientNum], dropReason);
}
#endif

#if !defined(SERVER_CLIENT_MESSAGE_C_PIECE) || SERVER_CLIENT_MESSAGE_C_PIECE == 3
void SV_Disconnect_f(client_t *client)
{
    SV_DropClient(client, "EXE_DISCONNECTED");
}

void SV_VerifyPaks_f(client_t *client)
{
    int nChkSum1, nChkSum2, nClientPaks, nServerPaks, i, j, nCurArg;
    int nClientChkSum[SERVER_MAX_PURE_CHECKSUMS];
    int nServerChkSum[SERVER_MAX_PURE_CHECKSUMS];
    const char *pPaks, *pArg;
    qboolean bGood;

    nChkSum1 = nChkSum2 = 0;
    bGood = (FS_FileIsInPAK(FS_ShiftStr("wqaeicogaoraz:80fnn", -2), &nChkSum1) == SERVER_FS_PAK_FOUND);
    if (bGood)
        bGood = (FS_FileIsInPAK(FS_ShiftStr("ztdzndrud}=;3iqq", -5), &nChkSum2) == SERVER_FS_PAK_FOUND);

    nClientPaks = Cmd_Argc();

    nCurArg = 1;

    // we basically use this while loop to avoid using 'goto' :)
    while (bGood) {
        // must be at least 6: "cl_paks cgame ui @ firstref ... numChecksums"
        if (nClientPaks < 6) {
            bGood = qfalse;
            break;
        }
        // verify first to be the cgame checksum
        pArg = Cmd_Argv(nCurArg++);
        if (!pArg || *pArg == '@' || atoi(pArg) != nChkSum1) {
            bGood = qfalse;
            break;
        }
        // verify the second to be the ui checksum
        pArg = Cmd_Argv(nCurArg++);
        if (!pArg || *pArg == '@' || atoi(pArg) != nChkSum2) {
            bGood = qfalse;
            break;
        }
        // should be sitting at the delimeter now
        pArg = Cmd_Argv(nCurArg++);
        if (*pArg != '@') {
            bGood = qfalse;
            break;
        }
        // store checksums since tokenization is not re-entrant
        for (i = 0; nCurArg < nClientPaks; i++) {
            nClientChkSum[i] = atoi(Cmd_Argv(nCurArg++));
        }

        // store number to compare against (minus one cause the last is the number of checksums)
        nClientPaks = i - 1;

        // make sure none of the client check sums are the same
        for (i = 0; i < nClientPaks; i++) {
            for (j = 0; j < nClientPaks; j++) {
                if (i == j)
                    continue;
                if (nClientChkSum[i] == nClientChkSum[j]) {
                    bGood = qfalse;
                    break;
                }
            }
            if (bGood == qfalse)
                break;
        }
        if (bGood == qfalse)
            break;

        // get the pure checksums of the pk3 files loaded by the server
        pPaks = FS_LoadedPakPureChecksums();
        Cmd_TokenizeString(pPaks);
        nServerPaks = Cmd_Argc();
        if (nServerPaks > SERVER_MAX_PURE_CHECKSUMS)
            nServerPaks = SERVER_MAX_PURE_CHECKSUMS;

        for (i = 0; i < nServerPaks; i++) {
            nServerChkSum[i] = atoi(Cmd_Argv(i));
        }

        // check if the client has provided any pure checksums of pk3 files not loaded by the server
        for (i = 0; i < nClientPaks; i++) {
            for (j = 0; j < nServerPaks; j++) {
                if (nClientChkSum[i] == nServerChkSum[j]) {
                    break;
                }
            }
            if (j >= nServerPaks) {
                bGood = qfalse;
                break;
            }
        }
        if (bGood == qfalse) {
            break;
        }

        // check if the number of checksums was correct
        nChkSum1 = sv.gamestateChecksumFeed;
        for (i = 0; i < nClientPaks; i++) {
            nChkSum1 ^= nClientChkSum[i];
        }
        nChkSum1 ^= nClientPaks;
        if (nChkSum1 != nClientChkSum[nClientPaks]) {
            bGood = qfalse;
            break;
        }

        // break out
        break;
    }

    if (bGood) {
        client->pureAuthState = SERVER_CLIENT_PURE_STATE_VALID;
    } else {
        client->pureAuthState = SERVER_CLIENT_PURE_STATE_INVALID;
    }
}

void SV_ResetPureClient_f(client_t *client)
{
    client->pureAuthState = SERVER_CLIENT_PURE_STATE_PENDING;
}

void SV_UserinfoChanged(client_t *client)
{
    const char *value;
    int32_t i;

    Q_strncpyz(client->name, Info_ValueForKey(client->userinfo, "name"), sizeof(client->name));

    /* coduo_lnxded 0x0808d306 calls the full Sys_IsLANAddress body at
     * 0x080ca1bc. The former NET_IsLocalAddress spelling was a transcription
     * error, not a Linux behavior difference. */
    if (Sys_IsLANAddress(client->netchan.remoteAddress) && dedicated->integer != SERVER_DEDICATED_SERVER) {
        client->rate = SERVER_RATE_LOCAL;
    } else {
        value = Info_ValueForKey(client->userinfo, "rate");
        if (strlen(value)) {
            i = atoi(value);
            client->rate = i;
            if (client->rate < SERVER_RATE_MINIMUM) {
                client->rate = SERVER_RATE_MINIMUM;
            } else if (client->rate > SERVER_RATE_MAXIMUM) {
                client->rate = SERVER_RATE_MAXIMUM;
            }
        } else {
            client->rate = SERVER_RATE_DEFAULT;
        }
    }

    value = Info_ValueForKey(client->userinfo, "handicap");
    if (strlen(value)) {
        i = atoi(value);
        if (i <= 0 || i > SERVER_HANDICAP_MAXIMUM || strlen(value) > SERVER_HANDICAP_TEXT_MAX_LENGTH) {
            Info_SetValueForKey(client->userinfo, "handicap", "100");
        }
    }

    value = Info_ValueForKey(client->userinfo, "snaps");
    if (strlen(value)) {
        i = atoi(value);
        if (i < SERVER_SNAPS_MINIMUM) {
            i = SERVER_SNAPS_MINIMUM;
        } else if (i > SERVER_SNAPS_MAXIMUM) {
            i = SERVER_SNAPS_MAXIMUM;
        }
        client->snapshotMsec = SERVER_MSEC_PER_SECOND / i;
    } else {
        client->snapshotMsec = SERVER_SNAPSHOT_MSEC_DEFAULT;
    }

    value = Info_ValueForKey(client->userinfo, "cl_wwwDownload");
    client->download.redirectAllowedByClient = qfalse;
    if (strlen(value)) {
        i = atoi(value);
        if (i)
            client->download.redirectAllowedByClient = qtrue;
    }
}

void SV_UpdateUserinfo_f(client_t *client)
{
    int32_t clientNum;

    Q_strncpyz(client->userinfo, Cmd_Argv(1), sizeof(client->userinfo));
    SV_UserinfoChanged(client);

    clientNum = (int32_t)(client - svs.clients);
    (void)VM_Call(sv_gameVM, GAME_CLIENT_USERINFO_CHANGED, clientNum);
}

/* Quake 3 ucmds: retail keeps the table in writable .data (0x005ca350). */
sv_client_command_handler_t ucmds[] = {
    {"userinfo", SV_UpdateUserinfo_f},
    {"disconnect", SV_Disconnect_f},
    {"cp", SV_VerifyPaks_f},
    {"vdr", SV_ResetPureClient_f},
    {"download", SV_BeginDownload_f},
    {"nextdl", SV_NextDownload_f},
    {"stopdl", SV_StopDownload_f},
    {"donedl", SV_DoneDownload_f},
    {"retransdl", SV_RetransmitDownload_f},
    {"wwwdl", SV_WWWDownload_f},
    {NULL, NULL}
};
REFERENCE_STATIC_ASSERT_MSG(server_engine_server_client_message, __LINE__, sizeof(ucmds) == 0x58,
               "original client-command handler table extent");

void SV_ExecuteClientCommand(client_t *client, const char *text,
                             qboolean clientOK)
{
    const sv_client_command_handler_t *handler;

    XAnimSetUser(XANIM_USER_SERVER);
    Cmd_TokenizeString(text);

    handler = ucmds;
    while (handler->commandName != NULL) {
        if (strcmp(Cmd_Argv(0), handler->commandName) == 0) {
            handler->handler(client);
            break;
        }
        ++handler;
    }

    if (clientOK != qfalse && handler->commandName == NULL &&
        sv.state == SS_GAME) {
        const int32_t clientNum = (int32_t)(client - svs.clients);
        (void)VM_Call(sv_gameVM, GAME_CLIENT_COMMAND, clientNum);
    }
}

qboolean SV_ClientCommand(client_t *client, msg_t *message)
{
    int32_t sequence;
    const char *command;
    qboolean clientOK = qtrue;
    qboolean floodProtect = qtrue;

    sequence = MSG_ReadLong(message);
    command = MSG_ReadString(message);

    // see if we have already executed it
    if (client->lastClientCommand >= sequence) {
        return qtrue;
    }

    if (sv_showCommands->integer != 0) {
        Com_Printf("clientCommand: %i : %s\n", sequence, command);
    }

    // drop the connection if we have somehow lost commands
    if (sequence > client->lastClientCommand + 1) {
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        Com_Printf("Client %s lost %i clientCommands\n", client->name,
                   sequence - client->lastClientCommand + 1);
        SV_DropClient(client, "EXE_LOSTRELIABLECOMMANDS");
        return qfalse;
    }

    if (Q_strncmp("team ", command, 5) == 0 ||
        Q_strncmp("score ", command, 6) == 0 ||
        Q_strncmp("mr ", command, 3) == 0) {
        floodProtect = qfalse;
    }

    if (com_cl_running->integer == 0 && client->state >= CS_ACTIVE &&
        sv_floodProtect->integer != 0 &&
        svs.realTime < client->nextReliableTime &&
        floodProtect != qfalse) {
        clientOK = qfalse;
        Com_DPrintf("client text ignored for %s: %s\n",
                    client->name, Cmd_Argv(0));
    }

    if (floodProtect != qfalse) {
        client->nextReliableTime =
            svs.realTime + SERVER_CLIENT_COMMAND_FLOOD_DELAY_MSEC;
    }

    SV_ExecuteClientCommand(client, command, clientOK);
    client->lastClientCommand = sequence;
    Com_sprintf(client->lastClientCommandString,
                sizeof(client->lastClientCommandString), "%s", command);
    return qtrue;
}

void SV_ClientThink(client_t *client, const usercmd_t *command)
{
    client->lastUsercmd = *command;

    if (client->state == CS_ACTIVE) {
        const int32_t clientNum = (int32_t)(client - svs.clients);
        XAnimSetUser(XANIM_USER_SERVER);
        (void)VM_Call(sv_gameVM, GAME_CLIENT_THINK, clientNum);
    }
}

void SV_UserMove(client_t *client, msg_t *message, qboolean delta)
{
    usercmd_t nullCommand;
    usercmd_t commands[MAX_PACKET_USERCMDS];
    int32_t commandCount;
    uint32_t key;
    int32_t clientNum;
    playerState_t *gameClient;
    const usercmd_t *from;
    int32_t index;

    if (delta) {
        client->deltaMessage = client->messageAcknowledge;
    } else {
        client->deltaMessage = SERVER_DELTA_MESSAGE_NONE;
    }

    if (client->reliableSequence - client->reliableAcknowledge >=
        MAX_RELIABLE_COMMANDS) {
        return;
    }

    commandCount = MSG_ReadByte(message);
    if (commandCount < 1) {
        Com_Printf("cmdCount < 1\n");
        return;
    }
    if (commandCount > MAX_PACKET_USERCMDS) {
        Com_Printf("cmdCount > MAX_PACKET_USERCMDS\n");
        return;
    }

    key = (uint32_t)client->messageAcknowledge ^
                   (uint32_t)sv.gamestateChecksumFeed;
    key ^= Com_HashKey(
        client->reliableCommands[
            client->reliableAcknowledge &
            (MAX_RELIABLE_COMMANDS - 1)].commandText,
        SERVER_RELIABLE_COMMAND_HASH_LENGTH);

    clientNum = (int32_t)(client - svs.clients);
    gameClient = SV_GameClientNum(clientNum);
    MSG_SetDefaultUserCmd(gameClient, &nullCommand);

    from = &nullCommand;
    for (index = 0; index < commandCount; ++index) {
        MSG_ReadDeltaUsercmdKey(message, key, from, &commands[index]);
        if (VM_Call(sv_gameVM, GAME_IS_VALID_WEAPON,
                    commands[index].weapon) == 0) {
            commands[index].weapon = (uint8_t)gameClient->currentWeapon;
        }
        from = &commands[index];
    }

    client->snapshotFrames[
        client->messageAcknowledge &
        (SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 1)].messageAcknowledgedTime =
            svs.realTime;

    if (client->state == CS_PRIMED) {
        XAnimSetUser(XANIM_USER_SERVER);
        SV_ClientEnterWorld(client, commands);
    }

    if (sv_pure->integer != 0 &&
        client->pureAuthState == SERVER_CLIENT_PURE_STATE_PENDING) {
        SV_DropClient(client, "EXE_CANNOTVALIDATEPURECLIENT");
        return;
    }

    if (client->state != CS_ACTIVE) {
        client->deltaMessage = SERVER_DELTA_MESSAGE_NONE;
        return;
    }

    for (index = 0; index < commandCount; ++index) {
        if (commands[index].commandTime > commands[commandCount - 1].commandTime)
            continue;
        if (commands[index].commandTime <= client->lastUsercmd.commandTime)
            continue;
        SV_ClientThink(client, &commands[index]);
    }
}

void SV_ExecuteClientMessage(client_t *client, msg_t *message)
{
    uint8_t decodedData[MAX_MSGLEN];
    msg_t decoded;
    int command;

    MSG_Init(&decoded, decodedData, sizeof(decodedData));
    decoded.cursize = MSG_ReadBitsCompress(message->data + message->readcount, decodedData, message->cursize - message->readcount);

    if (client->serverId != sv_serverId && !client->download.fileName[0]) {
        if ((client->serverId & SERVER_ID_HIGH_MASK) == (sv_serverId & SERVER_ID_HIGH_MASK)) {
            if (client->state == CS_PRIMED) {
                XAnimSetUser(XANIM_USER_SERVER);
                SV_ClientEnterWorld(client, &client->lastUsercmd);
            }
            return;
        }

        if (client->messageAcknowledge > client->gamestateMessageNum) {
            Com_DPrintf("%s : dropped gamestate, resending\n", client->name);
            SV_SendClientGameState(client);
            if (net_lanauthorize->integer || !Sys_IsLANAddress(client->netchan.remoteAddress))
                SV_AuthorizeRequest(client->netchan.remoteAddress, client->challenge);
        }
        return;
    }

    do {
        command = MSG_ReadBits(&decoded, SERVER_CLC_COMMAND_BITS);
        if (command == SERVER_CLC_EOF)
            break;
        if (command != SERVER_CLC_CLIENT_COMMAND)
            break;
        if (!SV_ClientCommand(client, &decoded))
            return;
        if (client->state == CS_ZOMBIE)
            return;
    } while (1);

    if (sv_pure->integer && client->pureAuthState == SERVER_CLIENT_PURE_STATE_INVALID) {
        client->nextSnapshotTime = SERVER_NEXT_SNAPSHOT_IMMEDIATE;
        client->state = CS_ACTIVE;
        SV_SendClientSnapshot(client);
        SV_DropClient(client, "EXE_UNPURECLIENTDETECTED");
    }

    if (command == SERVER_CLC_MOVE) {
        SV_UserMove(client, &decoded, qtrue);
    } else if (command == SERVER_CLC_MOVE_NO_DELTA) {
        SV_UserMove(client, &decoded, qfalse);
    } else if (command != SERVER_CLC_EOF) {
        Com_Printf("WARNING: bad command byte %i for client %i\n", command, client - svs.clients);
    }
}

int32_t SV_AddTestClient(void)
{
    int32_t i;
    client_t *cl;
    char userinfo[MAX_INFO_STRING];
    netadr_t adr;
    usercmd_t ucmd;

    /* coduo_lnxded 0x0808de54: Q3 bot-slot search, connect, and a second
     * search comparing the bot address against each client's address. */
    for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++) {
        if (cl->state == CS_FREE) {
            break;
        }
    }
    if (i == sv_maxclients->integer) {
        return SERVER_TEST_CLIENT_NONE;
    }

    sprintf(userinfo,
            "connect \"\\cl_guid\\unknown\\cg_predictItems\\1"
            "\\cl_punkbuster\\0\\cl_anonymous\\0\\handicap\\100"
            "\\color\\4\\head\\default\\model\\multi\\snaps\\20"
            "\\rate\\5000\\name\\bot%d\\protocol\\%d\"",
            sv_reconnectSequence, SERVER_PROTOCOL_VERSION);
    Cmd_TokenizeString(userinfo);

    memset(&adr, 0, sizeof(adr));
    adr.type = NA_BOT;
    adr.port = (uint16_t)sv_reconnectSequence;
    sv_reconnectSequence++;
    SV_DirectConnect(adr);

    for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++) {
        if (cl->state == CS_FREE) {
            continue;
        }
        if (NET_CompareBaseAdr(adr, cl->netchan.remoteAddress)) {
            break;
        }
    }
    if (i == sv_maxclients->integer) {
        return SERVER_TEST_CLIENT_NONE;
    }

    XAnimSetUser(XANIM_USER_SERVER);
    cl->isTestClient = qtrue;
    SV_SendClientGameState(cl);

    memset(&ucmd, 0, sizeof(ucmd));
    SV_ClientEnterWorld(cl, &ucmd);
    return i;
}
#endif
