#include "server_connect.h"

#include "qcommon/game_module_abi_types.h"
#include "qcommon/info.h"
#include "qcommon/net_compare.h"
#include "qcommon/net_text.h"
#include "qcommon/netchan.h"
#include "qcommon/q_command.h"
#include "qcommon/q_string.h"
#include "qcommon/qcommon_limits.h"
#include "qcommon/qcommon_runtime_types.h"
#include "scripting/script_variable.h"
#include "server_client_release.h"
#include "server_client_message.h"
#include "server_connect_services.h"
#include "client/engine/platform/pbsdk.h"
#include "server_game_data.h"
#include "server_operator_runtime.h"
#include "qcommon/server_runtime_types.h"
#include "qcommon/vm_runtime.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
    SERVER_CONNECT_MILLISECONDS_PER_SECOND = 1000
};

extern serverStatic_t svs;
extern cvar_t *sv_maxclients;
extern cvar_t *sv_reconnectlimit;
extern cvar_t *sv_minPing;
extern cvar_t *sv_maxPing;
extern cvar_t *sv_privateClients;
extern cvar_t *sv_privatePassword;
extern vm_t *sv_gameVM;

void Com_DPrintf(const char *format, ...);
void Com_Printf(const char *format, ...);
qboolean Sys_IsLANAddress(netadr_t address);
/*
 * Complete direct-connect transaction shared by both server engines:
 *
 *   CoDUOMP.exe   0x00459b20..0x0045a5dc
 *   coduo_lnxded  0x0808ac82..0x0808b9b5
 *
 * Both bodies agree on protocol and reconnect validation, full-address
 * challenge matching, ping gates, client-slot selection, old-client release,
 * record initialization, game-VM admission, the client-indexed challenge
 * reset, state/timestamp initialization, and heartbeat selection. A
 * PunkBuster rejection (PbAuthClient) ends the connect.
 */
void SV_DirectConnect(netadr_t from)
{
    char userinfo[MAX_STRING_CHARS];
    int32_t protocol;
    int32_t challengeNumber;
    int32_t qport;
    client_t *client;
    int32_t i;
    int32_t clientNum;
    int32_t guid;
    int32_t clPunkbuster;
    const char *clGuid;
    const char *pbReject;
    const char *pbAddress;
    client_t emptyClient;
    client_t *newcl;
    const char *password;
    int32_t startIndex;
    const char *gameReject;
    int32_t connectedCount;

    Com_DPrintf("SVC_DirectConnect ()\n");
    Q_strncpyz(userinfo, Cmd_Argv(1), sizeof(userinfo));

    protocol = atoi(Info_ValueForKey(userinfo, "protocol"));
    if (protocol != SERVER_PROTOCOL_VERSION) {
        NET_OutOfBandPrint(NS_SERVER, from, "error\nEXE_SERVER_IS_DIFFERENT_VER\x15%s\n",
                           "1.51");
        Com_DPrintf(
            "    rejected connect from protocol version %i (should be %i)\n",
            protocol, SERVER_PROTOCOL_VERSION);
        return;
    }

    challengeNumber = atoi(Info_ValueForKey(userinfo, "challenge"));
    qport = atoi(Info_ValueForKey(userinfo, "qport"));

    client = svs.clients;
    for (i = 0;
         i < sv_maxclients->integer;
         ++i, ++client) {
        if (NET_CompareBaseAdr(from, client->netchan.remoteAddress) != qfalse &&
            (client->netchan.qport == qport ||
             from.port == client->netchan.remoteAddress.port)) {
            if (svs.realTime - client->lastConnectTime <
                sv_reconnectlimit->integer *
                    SERVER_CONNECT_MILLISECONDS_PER_SECOND) {
                Com_DPrintf("%s:reconnect rejected : too soon\n",
                            NET_AdrToString(from));
                return;
            }
            break;
        }
    }

    guid = 0;
    if (NET_IsLocalAddress(from) == qfalse) {
        int32_t ping;

        /* coduo_lnxded 0x0808af07..0x0808b26e indexes svs.challenges[] at
         * every use; retail scales the index per access (0x00459d24). */
        for (i = 0;
             i < MAX_CHALLENGES;
             ++i) {
            /* Both authoritative bodies require the original source port as
             * well as the address bytes when matching a challenge row. */
            if (NET_CompareAdr(from, svs.challenges[i].address)) {
                if (challengeNumber == svs.challenges[i].challengeNumber) {
                    guid = svs.challenges[i].numericGuid;
                    break;
                }
            }
        }

        if (i == MAX_CHALLENGES) {
            NET_OutOfBandPrint(NS_SERVER, from,
                               "error\nEXE_BAD_CHALLENGE");
            return;
        }

        if (svs.challenges[i].firstPingMsec == 0) {
            ping = svs.realTime - svs.challenges[i].pingStartTime;
            svs.challenges[i].firstPingMsec = ping;
        } else {
            ping = svs.challenges[i].firstPingMsec;
        }

        Com_Printf("Client %i connecting with %i challenge ping from %s\n",
                   i, ping, NET_AdrToString(from));
        svs.challenges[i].connected = qtrue;

        if (Sys_IsLANAddress(from) == qfalse) {
            /* Both x87 bodies compare the exact FILD result directly with the
             * binary32 cvar value; no float store occurs. */
            if (sv_minPing->value && ping < sv_minPing->value) {
                NET_OutOfBandPrint(NS_SERVER, from,
                                   "error\nEXE_ERR_HIGH_PING_ONLY");
                Com_DPrintf("Client %i rejected on a too low ping\n",
                            i);
                return;
            }
            if (sv_maxPing->value && ping > sv_maxPing->value) {
                NET_OutOfBandPrint(NS_SERVER, from,
                                   "error\nEXE_ERR_LOW_PING_ONLY");
                Com_DPrintf(
                    "Client %i rejected on a too high ping: %i\n",
                    i, ping);
                return;
            }
        }
    }

    clPunkbuster = atoi(Info_ValueForKey(userinfo, "cl_punkbuster"));
    clGuid = Info_ValueForKey(userinfo, "cl_guid");
    /* Retail 0x00459fe9 resolves the address before testing the callback
     * slot and sends an "error\n" rejection as the packet format string. */
    pbAddress = NET_IsLocalAddress(from) ? "localhost" : NET_AdrToString(from);
    pbReject = PbAuthClient(pbAddress, clPunkbuster, clGuid);
    if (pbReject) {
        if (!strnicmp(pbReject, "error\n", 6)) {
            NET_OutOfBandPrint(NS_SERVER, from, pbReject);
        }
        return;
    }

    /* coduo_lnxded 0x0808b3a7..0x0808b6ab: Q3 slot search. A reconnecting
     * client's slot is reused through `goto gotnewcl`; only a fresh slot
     * clears its reliable sequence counters. */
    newcl = &emptyClient;
    memset(newcl, 0, sizeof(client_t));

    for (i = 0, client = svs.clients; i < sv_maxclients->integer; i++, client++) {
        if (client->state == CS_FREE) {
            continue;
        }
        if (NET_CompareBaseAdr(from, client->netchan.remoteAddress) &&
            (client->netchan.qport == qport ||
             from.port == client->netchan.remoteAddress.port)) {
            Com_Printf("%s:reconnect\n", NET_AdrToString(from));
            if (client->state >= CS_CONNECTED) {
                SV_FreeClient(client);
            }
            newcl = client;
            goto gotnewcl;
        }
    }

    password = Info_ValueForKey(userinfo, "password");
    if (!strcmp(password, sv_privatePassword->string)) {
        startIndex = 0;
    } else {
        startIndex = sv_privateClients->integer;
    }

    newcl = NULL;
    for (i = startIndex; i < sv_maxclients->integer; i++) {
        client = &svs.clients[i];
        if (client->state == CS_FREE) {
            newcl = client;
            break;
        }
    }

    if (!newcl) {
        NET_OutOfBandPrint(NS_SERVER, from, "error\nEXE_SERVERISFULL");
        Com_DPrintf("Rejected a connection.\n");
        return;
    }

    client->reliableAcknowledge = 0;
    client->reliableSequence = 0;

gotnewcl:
    *newcl = emptyClient;
    clientNum = (int32_t)(newcl - svs.clients);
    newcl->gentity = SV_GentityNum(clientNum);
    newcl->scriptId = Scr_AllocArray();
    newcl->challenge = challengeNumber;
    newcl->guid = guid;
    Netchan_Setup(NS_SERVER, &newcl->netchan, from, qport);
    Q_strncpyz(newcl->userinfo, userinfo, sizeof(newcl->userinfo));

    gameReject = (const char *)VM_Call(sv_gameVM, GAME_CLIENT_CONNECT, clientNum, newcl->scriptId);
    if (gameReject != NULL) {
        NET_OutOfBandPrint(NS_SERVER, from, "error\n%s", gameReject);
        Com_DPrintf("Game rejected a connection: %s.\n", gameReject);
        SV_FreeClientScriptId(newcl);
        return;
    }

    SV_UserinfoChanged(newcl);
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    svs.challenges[i].firstPingMsec = 0;
    NET_OutOfBandPrint(NS_SERVER, from, "connectResponse");
    Com_Printf(
        "Going from CS_FREE to CS_CONNECTED for %s (num %i guid %i)\n",
        newcl->name, clientNum, newcl->guid);
    newcl->state = CS_CONNECTED;
    newcl->lastPacketTime = svs.realTime;
    newcl->lastConnectTime = svs.realTime;
    newcl->nextSnapshotTime = svs.realTime;
    newcl->gamestateMessageNum = -1;

    connectedCount = 0;
    for (i = 0;
         i < sv_maxclients->integer;
         ++i) {
        if (svs.clients[i].state >= CS_CONNECTED) {
            ++connectedCount;
        }
    }
    if (connectedCount == 1 || connectedCount == sv_maxclients->integer) {
        SV_Heartbeat_f();
    }
}
