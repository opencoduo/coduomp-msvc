#ifndef SERVER_PACKET_C_DECLS
#define SERVER_PACKET_C_DECLS
#include "server_packet.h"

#include "qcommon/com_event_queue.h"
#include "qcommon/com_redirect.h"
#include "qcommon/com_sprintf.h"
#include "qcommon/com_string.h"
#include "animation/dobj.h"
#include "filesystem/filesystem.h"
#include "qcommon/huffman.h"
#include "qcommon/hunk.h"
#include "qcommon/info.h"
#include "qcommon/net_compare.h"
#include "qcommon/net_text.h"
#include "qcommon/netchan.h"
#include "qcommon/q_command.h"
#include "qcommon/q_cvar.h"
#include "qcommon/q_string.h"
#include "server_authorize.h"
#include "server_client_message.h"
#include "server_connect.h"
#include "server_master.h"
#include "server_netchan.h"
#include "server_packet_services.h"
#include "client/engine/platform/pbsdk.h"
#include "qcommon/server_runtime_types.h"

#include <stdlib.h>
#include <string.h>

enum {
    SERVER_STATUS_INFO_BUFFER_SIZE = MAX_STRING_CHARS,
    SERVER_STATUS_LINE_BUFFER_SIZE = MAX_STRING_CHARS,
    SERVER_STATUS_INFO_CVAR_FLAGS =
        CVAR_SERVERINFO | CVAR_SCRIPT_SETCVAR_SERVERINFO,
    SERVER_RCON_OUTPUT_CHUNK_SIZE = 1300,
    SERVER_RCON_REDIRECT_BUFFER_SIZE = MAX_MSGLEN - 16,
    SERVER_RCON_COMMAND_BUFFER_SIZE = MAX_STRING_CHARS,
    SERVER_RCON_THROTTLE_MSEC = 500,
    SERVER_CONNECTIONLESS_MARKER_SIZE = sizeof(int32_t),
    SERVER_CONNECT_COMPRESSED_PAYLOAD_OFFSET = 12,
    SERVER_PUNKBUSTER_PREFIX_LENGTH = sizeof("pb_") - 1,
    SERVER_CONNECT_PREFIX_LENGTH = sizeof("connect") - 1
};

extern serverStatic_t svs;
extern cvar_t *sv_maxclients;
extern cvar_t *sv_disableClientConsole;
extern cvar_t *sv_pure;
extern cvar_t *fs_basegame;
extern cvar_t *sv_privateClients;
extern cvar_t *sv_hostname;
extern cvar_t *sv_mapname;
extern cvar_t *sv_gametype;
extern cvar_t *sv_minPing;
extern cvar_t *sv_maxPing;
extern cvar_t *sv_allowAnonymous;
extern cvar_t *sv_punkbuster;
extern cvar_t *sv_rconPassword;
extern cvar_t *sv_packet_info;
extern qboolean sv_frameRunning;

void Com_Printf(const char *format, ...);
void Com_DPrintf(const char *format, ...);

/* Server-browser "hw" values: dedicated server, listen server. */
#define SERVER_INFO_HW_DEDICATED 2
#define SERVER_INFO_HW_LISTEN 4
#endif /* SERVER_PACKET_C_DECLS */

#if !defined(SERVER_PACKET_C_PIECE) || SERVER_PACKET_C_PIECE == 1
/* CoDUOMP.exe 0x0389fdc0 and coduo_lnxded 0x080f5108. The first rcon packet
 * is never throttled because zero is the sentinel for an uninitialized
 * prior-command time. */
static uint32_t sv_lastRemoteCommandTime = 0; /* Quake 3 SVC_RemoteCommand `static unsigned int lasttime = 0` */
/*
 * Complete server query, RCON, connectionless-packet, and sequenced-packet
 * cluster shared by the Windows client engine and Linux dedicated engine.
 * The supporting Mac client exports all seven canonical names.
 *
 * Function                    Windows       Linux
 * SVC_Status                  0x00461190    0x08093316
 * SVC_GameCompleteStatus      0x004614e0    0x08093702
 * SVC_Info                    0x004616f0    0x0809392e
 * SV_FlushRedirect            0x00461ff0    0x08093f49
 * SVC_RemoteCommand           0x004620d0    0x08094031
 * SV_ConnectionlessPacket     0x004623c0    0x080942c3
 * SV_PacketEvent              0x00462ab0    0x080949fb
 *
 * Query construction, throttling, redirect chunking, dispatch, channel
 * matching, decode, acknowledgement, and cleanup agree. The server-browser
 * `hw` value and the optional PunkBuster packet consumer are the only genuine
 * target-owned edges and remain in server_packet_services.h.
 */

/* Source: CoDUOMP.exe 0x00461190..0x004614d8.
 * Name: exact same-module Mac symbol SVC_Status. */
void SVC_Status(netadr_t from)
{
    char info[SERVER_STATUS_INFO_BUFFER_SIZE];
    char line[SERVER_STATUS_LINE_BUFFER_SIZE];
    char restrictedKeywords[SERVER_STATUS_LINE_BUFFER_SIZE];
    char status[MAX_MSGLEN];
    int32_t statusLength;
    int32_t clientNum;
    const char *password;
    qboolean reportsMod = qfalse;
    const char *fsGame;

    strcpy(info, Cvar_InfoString(SERVER_STATUS_INFO_CVAR_FLAGS));
    Info_SetValueForKey(info, "challenge", Cmd_Argv(1));

    if (Cvar_VariableValue("fs_restrict")) {
        Com_sprintf(restrictedKeywords, sizeof(restrictedKeywords),
                    "demo %s", Info_ValueForKey(info, "sv_keywords"));
        Info_SetValueForKey(info, "sv_keywords", restrictedKeywords);
    }

    status[0] = '\0';
    statusLength = 0;
    for (clientNum = 0;
         clientNum < sv_maxclients->integer;
         ++clientNum) {
        client_t *const client = &svs.clients[clientNum];
        int32_t lineLength;
        if (client->state < CS_CONNECTED)
            continue;

        Com_sprintf(line, sizeof(line), "%i %i \"%s\"\n",
                    SV_GetClientScore(client), client->ping, client->name);
        lineLength = (int32_t)strlen(line);
        if (statusLength + lineLength >= sizeof(status))
            break;

        strcpy(status + statusLength, line);
        statusLength += lineLength;
    }

    if (sv_disableClientConsole->integer != 0) {
        Info_SetValueForKey(info, "con_disabled",
                            va("%i", sv_disableClientConsole->integer));
    }

    password = Cvar_VariableString("g_password");
    if (password != NULL && password[0] != '\0')
        Info_SetValueForKey(info, "pswrd", "1");
    else
        Info_SetValueForKey(info, "pswrd", "0");

    fsGame = Cvar_VariableString("fs_game");
    if (sv_pure->integer == 0 ||
        (fsGame != NULL && fsGame[0] != '\0')) {
        reportsMod = qtrue;
    } else {
        const char *const referencedPakNames =
            Cvar_VariableString("sv_referencedPakNames");
        if (referencedPakNames != NULL &&
            referencedPakNames[0] != '\0') {
            int32_t pakCount;
            int32_t pakIndex;

            Cmd_TokenizeString(referencedPakNames);
            pakCount = Cmd_Argc();
            for (pakIndex = 0;
                 pakIndex < pakCount;
                 ++pakIndex) {
                if (FS_idPak(
                        Cmd_Argv(pakIndex), "main",
                        fs_basegame->string) == qfalse) {
                    reportsMod = qtrue;
                    break;
                }
            }
        }
    }
    Info_SetValueForKey(info, "mod", va("%i", reportsMod));

    NET_OutOfBandPrint(NS_SERVER, from, "statusResponse\n%s\n%s",
                       info, status);
}

/* Source: CoDUOMP.exe 0x004614e0..0x004616e3.
 * Name: exact same-module Mac symbol SVC_GameCompleteStatus. */
void SVC_GameCompleteStatus(netadr_t from)
{
    char info[SERVER_STATUS_INFO_BUFFER_SIZE];
    char line[SERVER_STATUS_LINE_BUFFER_SIZE];
    char restrictedKeywords[SERVER_STATUS_LINE_BUFFER_SIZE];
    char status[MAX_MSGLEN];
    int32_t statusLength;
    int32_t clientNum;

    strcpy(info, Cvar_InfoString(SERVER_STATUS_INFO_CVAR_FLAGS));
    Info_SetValueForKey(info, "challenge", Cmd_Argv(1));

    if (Cvar_VariableValue("fs_restrict")) {
        Com_sprintf(restrictedKeywords, sizeof(restrictedKeywords),
                    "demo %s", Info_ValueForKey(info, "sv_keywords"));
        Info_SetValueForKey(info, "sv_keywords", restrictedKeywords);
    }

    status[0] = '\0';
    statusLength = 0;
    for (clientNum = 0;
         clientNum < sv_maxclients->integer;
         ++clientNum) {
        client_t *const client = &svs.clients[clientNum];
        int32_t lineLength;
        if (client->state < CS_CONNECTED)
            continue;

        Com_sprintf(line, sizeof(line), "%i %i \"%s\"\n",
                    SV_GetClientScore(client), client->ping, client->name);
        lineLength = (int32_t)strlen(line);
        if (statusLength + lineLength >= sizeof(status))
            break;

        strcpy(status + statusLength, line);
        statusLength += lineLength;
    }

    NET_OutOfBandPrint(NS_SERVER, from,
                       "gameCompleteStatus\n%s\n%s", info, status);
}

/* Source: CoDUOMP.exe 0x004616f0..0x00461fee.
 * Name: exact same-module Mac symbol SVC_Info. The repeated Cvar_FindVar and
 * case-insensitive hash-chain walks in the Windows instructions are expressed
 * through the maintained cvar API. */
void SVC_Info(netadr_t from)
{
    int32_t privateClientCount;
    int32_t clientNum;
    int32_t connectedClientCount;
    char info[SERVER_STATUS_INFO_BUFFER_SIZE];
    int32_t publicClientSlots;
    const char *fsGame;
    const char *value;
    qboolean reportsMod;

    /* Retail stores the cleared flag as an immediate (0x0046171a). */
    reportsMod = qfalse;
    privateClientCount = 0;
    for (clientNum = 0; clientNum < sv_privateClients->integer; ++clientNum) {
        if (svs.clients[clientNum].state >= CS_CONNECTED)
            ++privateClientCount;
    }

    connectedClientCount = privateClientCount;
    for (; clientNum < sv_maxclients->integer; ++clientNum) {
        if (svs.clients[clientNum].state >= CS_CONNECTED)
            ++connectedClientCount;
    }

    info[0] = '\0';
    Info_SetValueForKey(info, "challenge", Cmd_Argv(1));
    Info_SetValueForKey(info, "protocol",
                        va("%i", SERVER_PROTOCOL_VERSION));
    Info_SetValueForKey(info, "hostname", sv_hostname->string);
    Info_SetValueForKey(info, "mapname", sv_mapname->string);

    if (connectedClientCount != 0) {
        Info_SetValueForKey(info, "clients",
                            va("%i", connectedClientCount));
    }

    publicClientSlots = sv_maxclients->integer - sv_privateClients->integer +
        privateClientCount;
    if (publicClientSlots > 0) {
        Info_SetValueForKey(info, "sv_maxclients",
                            va("%i", publicClientSlots));
    }

    Info_SetValueForKey(info, "gametype", sv_gametype->string);
    if (sv_pure->integer != 0)
        Info_SetValueForKey(info, "pure", va("%i", sv_pure->integer));
    if (sv_minPing->integer != 0) {
        Info_SetValueForKey(info, "minPing",
                            va("%i", sv_minPing->integer));
    }
    if (sv_maxPing->integer != 0) {
        Info_SetValueForKey(info, "maxPing",
                            va("%i", sv_maxPing->integer));
    }

    fsGame = Cvar_VariableString("fs_game");
    if (fsGame && fsGame[0] != '\0')
        Info_SetValueForKey(info, "game", fsGame);

    if (sv_allowAnonymous->integer != 0) {
        Info_SetValueForKey(info, "sv_allowAnonymous",
                            va("%i", sv_allowAnonymous->integer));
    }

    value = Cvar_VariableString("g_password");
    if (value && value[0] != '\0')
        Info_SetValueForKey(info, "pswrd", "1");

    value = Cvar_VariableString("scr_friendlyfire");
    if (value && atoi(value) != 0)
        Info_SetValueForKey(info, "ff", value);

    value = Cvar_VariableString("scr_killcam");
    if (value && atoi(value) != 0)
        Info_SetValueForKey(info, "kc", value);

    value = Cvar_VariableString("g_timeoutsallowed");
    if (value && atoi(value) != 0)
        Info_SetValueForKey(info, "timeoutsAllowed", value);

    value = Cvar_VariableString("scr_allow_jeeps");
    if (value && atoi(value) != 0)
        Info_SetValueForKey(info, "jps", value);

    value = Cvar_VariableString("scr_allow_tanks");
    if (value && atoi(value) != 0)
        Info_SetValueForKey(info, "tnk", value);

    if (dedicated && dedicated->integer)
        Info_SetValueForKey(info, "hw", va("%i", SERVER_INFO_HW_DEDICATED));
    else
        Info_SetValueForKey(info, "hw", va("%i", SERVER_INFO_HW_LISTEN));
    Info_SetValueForKey(info, "pb", va("%i", sv_punkbuster->integer));

    if (sv_pure->integer == 0 || (fsGame && fsGame[0] != '\0')) {
        reportsMod = qtrue;
    } else {
        value = Cvar_VariableString("sv_referencedPakNames");
        if (value && value[0] != '\0') {
            const char *baseGame = Cvar_VariableString("fs_basegame");
            int32_t pakCount;
            int32_t pakIndex;

            Cmd_TokenizeString(value);
            pakCount = Cmd_Argc();
            for (pakIndex = 0; pakIndex < pakCount; ++pakIndex) {
                if (FS_idPak(Cmd_Argv(pakIndex), "main", baseGame) == qfalse) {
                    reportsMod = qtrue;
                    break;
                }
            }
        }
    }
    Info_SetValueForKey(info, "mod", va("%i", reportsMod));

    NET_OutOfBandPrint(NS_SERVER, from, "infoResponse\n%s", info);
}

/* Source: CoDUOMP.exe 0x00461ff0..0x004620ce.
 * Name and text argument: exact same-module Mac symbol SV_FlushRedirect. */
void SV_FlushRedirect(char *text)
{
    int32_t length = (int32_t)strlen(text);
    while (length > SERVER_RCON_OUTPUT_CHUNK_SIZE) {
        const char saved = text[SERVER_RCON_OUTPUT_CHUNK_SIZE];
        text[SERVER_RCON_OUTPUT_CHUNK_SIZE] = '\0';
        NET_OutOfBandPrint(NS_SERVER, svs.redirectAddress,
                           "print\n%s", text);
        length -= SERVER_RCON_OUTPUT_CHUNK_SIZE;
        text += SERVER_RCON_OUTPUT_CHUNK_SIZE;
        *text = saved;
    }

    NET_OutOfBandPrint(NS_SERVER, svs.redirectAddress,
                       "print\n%s", text);
}

/* Source: CoDUOMP.exe 0x004620d0..0x004623b3.
 * Name and by-value address argument: exact same-module Mac symbol
 * SVC_RemoteCommand. Com_BeginRedirect/Com_EndRedirect express the three
 * redirect globals whose source helpers the Windows compiler inlined here. */
void SVC_RemoteCommand(netadr_t from)
{
    char redirectBuffer[SERVER_RCON_REDIRECT_BUFFER_SIZE];
    char commandBuffer[SERVER_RCON_COMMAND_BUFFER_SIZE];

    const uint32_t now = Com_Milliseconds();
    qboolean validPassword;
    const int32_t elapsed =
        (int32_t)(now - sv_lastRemoteCommandTime);
    if (sv_lastRemoteCommandTime != 0 &&
        elapsed < SERVER_RCON_THROTTLE_MSEC) {
        return;
    }
    sv_lastRemoteCommandTime = now;

    if (!strlen(sv_rconPassword->string) || strcmp(Cmd_Argv(1), sv_rconPassword->string)) {
        validPassword = qfalse;
        Com_Printf("Bad rcon from %s:\n%s\n", NET_AdrToString(from),
                   Cmd_Argv(2));
    } else {
        validPassword = qtrue;
        Com_Printf("Rcon from %s:\n%s\n", NET_AdrToString(from),
                   Cmd_Argv(2));
    }

    svs.redirectAddress = from;
    Com_BeginRedirect(redirectBuffer, SERVER_RCON_REDIRECT_BUFFER_SIZE,
                      SV_FlushRedirect);

    if (!strlen(sv_rconPassword->string)) {
        Com_Printf("No rconpassword set on the server.\n");
    } else if (validPassword == qfalse) {
        Com_Printf("Bad rconpassword.\n");
    } else {
        int32_t commandLength = 0;
        const int32_t argumentCount = Cmd_Argc();
        int32_t argument;
        for (argument = 2;
             argument < argumentCount;
             ++argument) {
            commandLength = Com_AddToString(
                Cmd_Argv(argument), commandBuffer, commandLength,
                SERVER_RCON_COMMAND_BUFFER_SIZE, qtrue);
            commandLength = Com_AddToString(
                " ", commandBuffer, commandLength,
                SERVER_RCON_COMMAND_BUFFER_SIZE, qfalse);
        }

        if (commandLength < SERVER_RCON_COMMAND_BUFFER_SIZE) {
            commandBuffer[commandLength] = '\0';
            Cmd_ExecuteString(commandBuffer);
            if (Q_stricmpn(commandBuffer, "pb_sv_", 6) == 0)
                PbServerForceProcess();
        }
    }

    Com_EndRedirect();
}

/* Source: CoDUOMP.exe 0x004623c0..0x004628d2.
 * Name and arguments: exact same-module Mac symbol
 * SV_ConnectionlessPacket. pb_ packets go to the PunkBuster client glue
 * ('C', '1', 'J' after the prefix, listen servers only) or to the server
 * glue with the sending client's index before normal parsing. */
void SV_ConnectionlessPacket(netadr_t from, msg_t *message)
{
    const char *commandText;
    const char *command;
    client_t *client;
    int32_t clientNum;
    int32_t pbClientNum;

    /* Retail stores the client slot before reading (0x004623d3). */
    pbClientNum = PB_ALL_CLIENTS;

    /* Mac 0x13eb90 calls these three; retail inlines them (0x004623cb..
     * 0x0046240b, the header read only advancing readcount). */
    MSG_BeginReading(message);
    MSG_ReadLong(message);
    SV_Netchan_AddOOBProfilePacket(message->cursize);

    /* No packet-data local: Quake 3 and ET write `&msg->data[4]` at each
     * use. Retail keeps message->data + 4 in EDI across the PunkBuster test
     * and the client loop (`lea edi,[eax+4]`, 0x0046240e), a CSE temporary;
     * a named local coalesces with the load instead (`add edi,4`). */
    if (Q_stricmpn((const char *)message->data + SERVER_CONNECTIONLESS_MARKER_SIZE, "pb_", SERVER_PUNKBUSTER_PREFIX_LENGTH) == 0) {
        for (clientNum = 0, client = svs.clients; clientNum < sv_maxclients->integer; clientNum++, client++) {
            if (client->state != CS_FREE &&
                NET_CompareBaseAdr(from, client->netchan.remoteAddress) &&
                client->netchan.remoteAddress.port == from.port) {
                pbClientNum = clientNum;
                break;
            }
        }
        if (message->data[7] == 'C' || message->data[7] == '1' || message->data[7] == 'J') {
            if (dedicated == NULL || dedicated->integer == 0)
                PbClAddEvent(PB_EV_PACKET, message->cursize - SERVER_CONNECTIONLESS_MARKER_SIZE, (char *)message->data + SERVER_CONNECTIONLESS_MARKER_SIZE);
        } else {
            PbSvAddEvent(PB_EV_PACKET, pbClientNum, message->cursize - SERVER_CONNECTIONLESS_MARKER_SIZE, (char *)message->data + SERVER_CONNECTIONLESS_MARKER_SIZE);
        }
        return;
    }

    /* NOT_FROM_ORIGINAL_SOURCE scaffolding: retail inlines Q_strncmp here with two pointer
     * IVs and the entry copies in count, pointer, literal order
     * (0x00462602..0x00462617). Written out in place: s1 is numbered first
     * (dead initializer) but assigned last, so c2's basic-IV merge
     * (0x1079a700) keeps s1 and aborts on s2's use after s1's increment. */
    {
        const char *s1 = NULL, *s2;
        int c1, c2, count, result;
        count = SERVER_CONNECT_PREFIX_LENGTH;
        s2 = (const char *)message->data + SERVER_CONNECTIONLESS_MARKER_SIZE;
        s1 = "connect";
        do {
            c1 = *s1++;
            c2 = *s2++;
            if (!count--) { result = 0; goto compared; }
            if (c1 != c2) { result = c1 < c2 ? -1 : 1; goto compared; }
        } while (c1);
        result = 0;
compared:
        if (!result)
            Huff_Decompress(message, SERVER_CONNECT_COMPRESSED_PAYLOAD_OFFSET);
    }

    commandText = MSG_ReadStringLine(message);
    Cmd_TokenizeString(commandText);
    command = Cmd_Argv(0);

    if (sv_packet_info->integer != 0) {
        Com_Printf("SV packet %s : %s\n", NET_AdrToString(from),
                   command);
    }

    if (Q_stricmp(command, "getstatus") == 0) {
        SVC_Status(from);
    } else if (Q_stricmp(command, "getinfo") == 0) {
        SVC_Info(from);
    } else if (Q_stricmp(command, "getchallenge") == 0) {
        SV_GetChallenge(from);
    } else if (Q_stricmp(command, "connect") == 0) {
        PbPassConnectString(
            NET_IsLocalAddress(from) != qfalse
                ? "localhost"
                : NET_AdrToString(from),
            (char *)message->data);
        SV_DirectConnect(from);
    } else if (Q_stricmp(command, "ipAuthorize") == 0) {
        SV_AuthorizeIpPacket(from);
    } else if (Q_stricmp(command, "rcon") == 0) {
        SVC_RemoteCommand(from);
    } else if (Q_stricmp(command, "disconnect") != 0) {
        Com_DPrintf("bad connectionless packet from %s:\n%s\n",
                    NET_AdrToString(from), commandText);
    }
}
#endif

#if !defined(SERVER_PACKET_C_PIECE) || SERVER_PACKET_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00462ab0..0x00462d46.
 * Name and by-value address/message arguments: exact same-module Mac symbol
 * SV_PacketEvent. Address matching deliberately ignores the UDP port until
 * the translated-port repair below; qport selects the client channel. */
void SV_PacketEvent(netadr_t from, msg_t *message)
{
    int32_t qport;
    client_t *client;
    int32_t clientNum;

    /* Retail reads the marker as one dword at data (0x00462ac1). */
    if (message->cursize >= SERVER_CONNECTIONLESS_MARKER_SIZE && *(int32_t *)message->data == -1) {
        SV_ConnectionlessPacket(from, message);
        return;
    }

    ++com_skelTimeStamp;
    if (com_skelTimeStamp == 0)
        ++com_skelTimeStamp;

    sv_frameRunning = qtrue;
    message->readcount = 0;
    message->bit = 0;
    if (message->cursize >= SERVER_CONNECTIONLESS_MARKER_SIZE)
        message->readcount = SERVER_CONNECTIONLESS_MARKER_SIZE;
    qport = MSG_ReadShort(message) & 0xffff;

    for (clientNum = 0, client = svs.clients;
         clientNum < sv_maxclients->integer;
         ++clientNum, ++client) {
        if (client->state == CS_FREE ||
            NET_CompareBaseAdr(from, client->netchan.remoteAddress) ==
                qfalse ||
            client->netchan.qport != qport) {
            continue;
        }

        if (client->netchan.remoteAddress.port != from.port) {
            Com_Printf(
                "SV_ReadPackets: fixing up a translated port\n");
            client->netchan.remoteAddress.port = from.port;
        }

        if (Netchan_Process(&client->netchan, message) != qfalse) {
            client->serverId = MSG_ReadByte(message);
            client->messageAcknowledge = MSG_ReadLong(message);
            if (client->messageAcknowledge >= 0) {
                client->reliableAcknowledge = MSG_ReadLong(message);
                /* Retail lays out the overflow reset first and shares the
                 * common exit (0x00462cf4..0x00462d05). */
                if (client->reliableSequence - client->reliableAcknowledge >= MAX_RELIABLE_COMMANDS) {
                    client->reliableAcknowledge = client->reliableSequence;
                } else {
                    SV_Netchan_Decode(
                        client, message->data + message->readcount,
                        message->cursize - message->readcount);
                    if (client->state != CS_ZOMBIE) {
                        client->lastPacketTime = svs.realTime;
                        SV_ExecuteClientMessage(client, message);
                    }
                }
            }
        }

        /* Retail joins the disconnect path's single frame-end tail
         * (0x00462c84, 0x00462d42 -> 0x00462c2b). */
        goto frameEnd;
    }

    NET_OutOfBandPrint(NS_SERVER, from, "disconnect");
frameEnd:
    sv_frameRunning = qfalse;
    Hunk_ClearTempMemory();
}
#endif
