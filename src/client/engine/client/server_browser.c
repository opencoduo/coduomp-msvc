#ifndef SERVER_BROWSER_C_DECLS
#define SERVER_BROWSER_C_DECLS
#include "reference_static_assert.h"
#include "server_browser.h"

#include "cgame.h"
#include "../networking/net_address.h"
#include "../ui/ui_client_state.h"
#include "reference_client_crt.h"
#include "reference_client_crt.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* Mac symbol and the call at 0x0041b2f8 identify the message-pump boundary.
 * Its recovery is owned by the common event-loop subsystem. */

enum {
    LAN_SERVER_INFO_STRING_SIZE = MAX_STRING_CHARS,
    /* Retail 0x004159a1 copies 0x3ff bytes and strncat's with 0x400: a 1023
     * character message plus the appended newline writes its NUL one byte
     * past the buffer (Quake 3 form, kept for byte identity). */
    LAN_SERVER_PRINT_MESSAGE_CAPACITY = LAN_SERVER_INFO_STRING_SIZE,
    LAN_SERVER_CACHE_VERSION = 1,
    LAN_ADD_SERVER_DUPLICATE = 0,
    LAN_ADD_SERVER_ADDED = 1,
    LAN_ADD_SERVER_LIST_FULL = -1,
    LAN_ADD_SERVER_BAD_ADDRESS = -2,
    LAN_SERVER_RECENT_MASTER_RESPONSE_AGE_LIMIT = 3,
    CL_SERVERINFO_CONFIGSTRING = 0,
    CL_CDKEY_PB_COPY_LIMIT = 32
};
 /* original 0x005c51f0 */


static lan_server_info_t *LAN_GetServerPtr(lan_server_source_t source, int32_t serverIndex);

/* The cache compatibility marker is the combined byte count of the two
 * serialized arrays. It is 0x2eaf00 in the original build: 0x2e6300 bytes of
 * global-server records followed by 0x4c00 bytes of favorite records. */
#define LAN_SERVER_CACHE_ARRAY_BYTES (sizeof(cls.globalServers) + sizeof(cls.favoriteServers))

/* Source: CoDUOMP.exe 0x00412530..0x00412608.
 * Name and address argument: exact same-module Mac symbol
 * CL_FindServerInfo. A match refreshes every adjacent copy of the address in
 * the sorted global list; the return value tells the master-response parser
 * whether it must append a new record. */
/* Retail calls CL_InitServerInfo here (0x004125d9) but inlines it into
 * CL_ServersResponsePacket. */
#define LAN_SERVER_GAMETYPE_COPY_SIZE 16

#endif /* SERVER_BROWSER_C_DECLS */

#if !defined(SERVER_BROWSER_C_PIECE) || SERVER_BROWSER_C_PIECE == 1
/* Original Win32 16-entry pending-ping list at 0x04dc4660. */
cl_ping_t cl_pinglist[CL_MAX_PING_REQUESTS];
/* Original Win32 16-entry server-status response cache at 0x04df96c0 and its
 * fallback round-robin selector at 0x04ad3d40. */
cl_server_status_t cl_serverStatusList[CL_SERVER_STATUS_SLOT_COUNT];
int32_t serverStatusCount;
/* Original server-status resend interval cvar pointer at 0x04e19968. */
cvar_t *cl_serverStatusResendTime;

/* cl_cdkey and cl_cdkeyChecksums are defined with the common unit's CD-key code (filesystem_cdkey.c). */
/* Source: CoDUOMP.exe 0x004121d0..0x0041222c.
 * Name and destination role: exact same-module Mac symbol PBget_cl_cdkey.
 * PunkBuster receives at most the first 32 alphanumeric CD-key characters;
 * separators and any other punctuation are omitted. */
void PBget_cl_cdkey(char *destination)
{
    int sourceLength;
    int destinationLength;
    int index;

    destination[0] = '\0';
    destinationLength = 0;

    sourceLength = strlen(cl_cdkey);
    if (sourceLength > CL_CDKEY_PB_COPY_LIMIT)
        sourceLength = CL_CDKEY_PB_COPY_LIMIT;

    for (index = 0; index < sourceLength; ++index) {
        const char character = cl_cdkey[index];
        if ((character >= '0' && character <= '9') ||
            (character >= 'a' && character <= 'z') ||
            (character >= 'A' && character <= 'Z')) {
            destination[destinationLength++] = character;
        }
    }
    destination[destinationLength] = '\0';
}

/* Source: CoDUOMP.exe 0x00412230..0x0041226e.
 * Evidence: repaired function record.
 * Name and argument roles: exact same-module Mac symbol CL_SendPbPacket. */
void CL_SendPbPacket(int32_t length, const uint8_t *data)
{
    NET_OutOfBandPbPacket(NS_CLIENT, clc.serverAddress, data, length);
}

/* Source: CoDUOMP.exe 0x00412270..0x0041227b.
 * Evidence: repaired function record.
 * Name and return role: exact same-module Mac symbol PB_Q_Serverinfo. */
const char *PB_Q_Serverinfo(void)
{
    return &cl.gameState.stringData[
        cl.gameState.stringOffsets[CL_SERVERINFO_CONFIGSTRING]];
}

/* Source: CoDUOMP.exe 0x00412280..0x004122b9.
 * Name and return role: exact same-module Mac symbol PB_Q_Serveraddr. */
const char *PB_Q_Serveraddr(void)
{
    return NET_AdrToString(clc.serverAddress);
}

/* Source: CoDUOMP.exe 0x004122c0..0x0041238c.
 * Name and address argument: exact same-module Mac symbol
 * CL_DisconnectPacket. The three-second guard prevents an old or forged
 * connectionless disconnect from immediately tearing down an active channel. */
void CL_DisconnectPacket(netadr_t address)
{
    enum {
        CL_DISCONNECT_PACKET_GRACE_MSEC = 3000
    };

    if (cls.state == CA_DISCONNECTED)
        return;
    if (!NET_CompareAdr(address, clc.netchan.remoteAddress))
        return;
    if (cls.realTime - clc.lastPacketTime <
            CL_DISCONNECT_PACKET_GRACE_MSEC) {
        return;
    }

    if (cls.wwwDownloadDisconnected == 0) {
        Com_Error(ERR_DROP, "EXE_SERVER_DISCONNECTED");
        CL_Disconnect(qtrue);
        return;
    }

    CL_Disconnect(qfalse);
    (void)Cvar_Set("ui_dl_running", "1");
}

/* Source: CoDUOMP.exe 0x00412390..0x00412492.
 * Name and address argument: exact same-module Mac symbol CL_MotdPacket.
 * Only the configured update server and the outstanding challenge may update
 * the retained info string and user-visible MOTD cvar. */
void CL_MotdPacket(netadr_t address)
{
    const char *challenge;
    const char *info;

    /* if not from our server, ignore it */
    if (!NET_CompareAdr(address, cls.updateServer))
        return;

    info = Cmd_Argv(1);

    /* check challenge */
    challenge = Info_ValueForKey(info, "challenge");
    if (strcmp(challenge, cls.updateChallenge))
        return;

    challenge = Info_ValueForKey(info, "motd");

    Q_strncpyz(cls.updateInfoString, info, sizeof(cls.updateInfoString));
    (void)Cvar_Set("cl_motdString", challenge);
}

/* Source: CoDUOMP.exe 0x004124a0..0x004124f6.
 * Name and by-value address argument: exact same-module Mac symbol
 * CL_InitServerInfo. The function deliberately initializes only this subset
 * of the record. In particular, +0x21 is live state rather than alignment:
 * the master-query path at 0x004164b5 increments it as a saturating age, and
 * LAN_SaveServersToCache rejects records whose age has reached three. */
void CL_InitServerInfo(lan_server_info_t *server, netadr_t address)
{
    server->address = address;
    server->clients = 0;
    server->hostName[0] = '\0';
    server->mapName[0] = '\0';
    server->maxClients = 0;
    server->maxPing = 0;
    server->minPing = 0;
    server->ping = -1;
    server->game[0] = '\0';
    server->gameType[0] = '\0';
    server->netType = 0;
    server->allowAnonymous = 0;
    server->dirty = 1;
    server->masterResponseAge = 0;
}

/* Source: CoDUOMP.exe 0x00412500..0x0041250c.
 * Name and qsort-compatible argument roles: exact same-module Mac symbol
 * CL_CompareAdrSigned. */
int CL_CompareAdrSigned(const void *left, const void *right)
{
    const lan_server_info_t *leftServer = left;
    const lan_server_info_t *rightServer = right;
    return NET_CompareAdrSigned(&leftServer->address, &rightServer->address);
}

/* Source: CoDUOMP.exe 0x00412510..0x0041252d, recovered from an exporter
 * function-boundary gap.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_SortGlobalServers. */
void CL_SortGlobalServers(void)
{
    coduo_crt_qsort(cls.globalServers, (size_t)cls.numGlobalServers,
                        sizeof(cls.globalServers[0]), CL_CompareAdrSigned);
}
#pragma inline_depth(0)
qboolean CL_FindServerInfo(netadr_t address)
{
    int32_t lower;
    int32_t upper;
    int32_t middle;
    int32_t comparison;

    lower = 0;
    upper = cls.numGlobalServers;
    while (lower < upper) {
        middle = (lower + upper) / 2;
        comparison = NET_CompareAdrSigned(&address, &cls.globalServers[middle].address);
        if (comparison < 0) {
            upper = middle;
        } else if (comparison > 0) {
            lower = middle + 1;
        } else {
            while (--middle >= 0 && !NET_CompareAdrSigned(&address, &cls.globalServers[middle].address))
                ;
            middle++;
            do {
                CL_InitServerInfo(&cls.globalServers[middle], address);
                middle++;
            } while (middle < cls.numGlobalServers && !NET_CompareAdrSigned(&address, &cls.globalServers[middle].address));
            return qtrue;
        }
    }

    return qfalse;
}
#pragma inline_depth()

/* Source: CoDUOMP.exe 0x00412610..0x00412875.
 * Name and message argument: exact same-module Mac symbol
 * CL_ServersResponsePacket. Retail's caller copies the unused sender
 * address by value before the message (0x00413028). The master protocol packs each address as a
 * backslash, four IPv4 octets, and a two-byte network-order port; `\EOT`
 * terminates the list. */
void CL_ServersResponsePacket(netadr_t from, msg_t *message)
{
    typedef struct master_server_address_s {
        uint8_t ip[4];
        uint16_t port;
    } master_server_address_t;
    enum { MAX_MASTER_SERVERS_PER_PACKET = 256 };
    REFERENCE_STATIC_ASSERT_MSG(client_engine_client_server_browser, __LINE__, __alignof(master_server_address_t) == 2,
                   "i386 master-response address alignment changed");
    REFERENCE_STATIC_ASSERT_MSG(client_engine_client_server_browser, __LINE__, offsetof(master_server_address_t, ip) == 0x0,
                   "original master-response IP offset");
    REFERENCE_STATIC_ASSERT_MSG(client_engine_client_server_browser, __LINE__, sizeof(((master_server_address_t *)0)->ip) == 0x4,
                   "original master-response IP extent");
    REFERENCE_STATIC_ASSERT_MSG(client_engine_client_server_browser, __LINE__, offsetof(master_server_address_t, port) == 0x4,
                   "original master-response port offset");
    REFERENCE_STATIC_ASSERT_MSG(client_engine_client_server_browser, __LINE__, sizeof(master_server_address_t) == 0x6,
                   "original master-response address extent");

    master_server_address_t parsedAddresses[MAX_MASTER_SERVERS_PER_PACKET];
    int32_t parsedCount;
    uint8_t *cursor;
    uint8_t *end;
    int32_t globalServerCount;
    int32_t index;

    Com_PumpMessageLoop();
    Com_Printf("CL_ServersResponsePacket\n");
    cls.waitingForMasterResponse = qfalse;

    /* Retail clears the count after the banner (0x00412648). */
    parsedCount = 0;
    cursor = message->data;
    end = message->data + message->cursize;
    while (cursor + 1 < end) {
        /* advance to initial token */
        do {
            if (*cursor++ == '\\')
                break;
        } while (cursor < end);

        if (cursor >= end - 6)
            break;

        /* parse out ip */
        parsedAddresses[parsedCount].ip[0] = *cursor++;
        parsedAddresses[parsedCount].ip[1] = *cursor++;
        parsedAddresses[parsedCount].ip[2] = *cursor++;
        parsedAddresses[parsedCount].ip[3] = *cursor++;

        /* parse out port */
        parsedAddresses[parsedCount].port = (*cursor++) << 8;
        parsedAddresses[parsedCount].port += *cursor++;
        parsedAddresses[parsedCount].port = BigShort(parsedAddresses[parsedCount].port);

        /* syntax check */
        if (*cursor != '\\')
            break;

        Com_DPrintf("server: %d ip: %d.%d.%d.%d:%d\n", parsedCount,
                    parsedAddresses[parsedCount].ip[0], parsedAddresses[parsedCount].ip[1],
                    parsedAddresses[parsedCount].ip[2], parsedAddresses[parsedCount].ip[3],
                    parsedAddresses[parsedCount].port);

        parsedCount++;
        if (parsedCount >= MAX_MASTER_SERVERS_PER_PACKET)
            break;

        /* parse out EOT; retail reads these bytes without an end check */
        if (cursor[1] == 'E' && cursor[2] == 'O' && cursor[3] == 'T')
            break;
    }

    /* Keep the published count fixed while appending. CL_FindServerInfo
     * binary-searches the published, sorted prefix; 0x00412721 snapshots that
     * count, 0x004127b4 increments only the stack-local copy, and 0x00412841
     * publishes it immediately before the final qsort. */
    globalServerCount = cls.numGlobalServers;
    for (index = 0;
         index < parsedCount &&
             globalServerCount < LAN_GLOBAL_SERVER_CAPACITY;
         ++index) {
        netadr_t address;
        /* Retail reads the parsed record through one pointer biased at ip[2]
         * (0x00412743 `lea esi,[esp+0x32]`) and copies the four address bytes
         * one at a time (0x0041275c..0x0041277a). */
        master_server_address_t *parsed = &parsedAddresses[index];

        address.type = NA_IP;
        address.ip[0] = parsed->ip[0];
        address.ip[1] = parsed->ip[1];
        address.ip[2] = parsed->ip[2];
        address.ip[3] = parsed->ip[3];
        address.port = parsed->port;

        if (CL_FindServerInfo(address) == qfalse) {
            /* The slot is taken and the count advanced before the inlined
             * initializer (0x004127b4..0x004127c3). */
            lan_server_info_t *server = &cls.globalServers[globalServerCount];
            ++globalServerCount;
            CL_InitServerInfo(server, address);
        }
    }

    cls.numGlobalServers = globalServerCount;
    coduo_crt_qsort(cls.globalServers, (size_t)globalServerCount,
                        sizeof(cls.globalServers[0]), CL_CompareAdrSigned);
    Com_Printf("%d servers parsed (total %d)\n",
               parsedCount, globalServerCount);
}
#endif

#if !defined(SERVER_BROWSER_C_PIECE) || SERVER_BROWSER_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00415180..0x0041537e.
 * Evidence: the exact
 * key strings at 0x0058e7e0/0x00593334..0x005933dc.
 * Name and argument roles: exact same-module Mac symbol CL_SetServerInfo.
 * A null info string updates only the ping, while a non-null response replaces
 * the browser fields represented by the received info keys. */
void CL_SetServerInfo(lan_server_info_t *server, const char *info,
                      int32_t pingTime)
{
    if (server == NULL)
        return;

    if (info != NULL) {
        server->clients = (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "clients"));

        Q_strncpyz(server->hostName, Info_ValueForKey(info, "hostname"), sizeof(server->hostName));

        Q_strncpyz(server->mapName, Info_ValueForKey(info, "mapname"), sizeof(server->mapName));

        server->maxClients =
            (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "sv_maxclients"));

        Q_strncpyz(server->game, Info_ValueForKey(info, "game"), sizeof(server->game));

        /* The original copies 15 bytes although the containing record reserves
         * 18 bytes for gameType; bytes 16 and 17 retain their prior values. */
        Q_strncpyz(server->gameType, Info_ValueForKey(info, "gametype"), LAN_SERVER_GAMETYPE_COPY_SIZE);

        server->netType =
            (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "nettype"));
        server->minPing =
            (int16_t)coduo_crt_atoi(Info_ValueForKey(info, "minping"));
        server->maxPing =
            (int16_t)coduo_crt_atoi(Info_ValueForKey(info, "maxping"));
        server->allowAnonymous =
            (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "sv_allowAnonymous"));
        server->consoleDisabled =
            (int8_t)coduo_crt_atoi(Info_ValueForKey(info, "con_disabled"));
        server->passwordRequired =
            (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "pswrd"));
        server->pure = (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "pure"));
        server->friendlyFire =
            (int8_t)coduo_crt_atoi(Info_ValueForKey(info, "ff"));
        server->killCam = (int8_t)coduo_crt_atoi(Info_ValueForKey(info, "kc"));
        server->hardware = (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "hw"));
        server->mod = (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "mod"));
        server->timeoutsAllowed =
            (int16_t)coduo_crt_atoi(Info_ValueForKey(info, "timeoutsallowed"));
        server->jeepsAllowed =
            (int16_t)coduo_crt_atoi(Info_ValueForKey(info, "jps"));
        server->tanksAllowed =
            (int16_t)coduo_crt_atoi(Info_ValueForKey(info, "tnk"));
        server->punkBuster =
            (uint8_t)coduo_crt_atoi(Info_ValueForKey(info, "pb"));
    }

    server->ping = (int16_t)pingTime;
}

/* Source: CoDUOMP.exe 0x00415380..0x004153eb.
 * The original helper has no Mac traceback symbol. Its role is proven by the
 * two ui_lastServerRefresh cvar format strings and the clean-server/client
 * accumulation over the selected browser list. */
static void CL_UpdateServerTotals(lan_server_info_t *servers, int32_t serverCount, lan_server_source_t source)
{
    int32_t cleanServerCount;
    int32_t playerCount;
    int32_t index;
    const char *value;
    const char *name;

    playerCount = 0;
    cleanServerCount = 0;
    for (index = 0; index < serverCount; ++index) {
        if (servers[index].dirty == 0) {
            playerCount += servers[index].clients;
            ++cleanServerCount;
        }
    }

    value = va("%i", cleanServerCount);
    name = va("ui_lastServerRefreshServers_%i", source);
    (void)Cvar_Set(name, value);

    value = va("%i", playerCount);
    name = va("ui_lastServerRefreshPlayers_%i", source);
    (void)Cvar_Set(name, value);
}

/* Source: CoDUOMP.exe 0x004153f0..0x004155ed.
 * Name and argument roles: exact same-module Mac symbol
 * CL_SetServerInfoByAddress. Local and favorite matching deliberately scan
 * their complete 128-slot storage; the sorted global list uses binary search
 * and then updates every adjacent duplicate address. */
void CL_SetServerInfoByAddress(netadr_t address, const char *info,
                               int32_t pingTime)
{
    int32_t index;
    int32_t lower;
    int32_t upper;
    int32_t middle;
    int32_t comparison;

    Com_PumpMessageLoop();

    for (index = 0; index < LAN_LOCAL_SERVER_CAPACITY; ++index) {
        if (NET_CompareAdr(address, cls.localServers[index].address)) {
            CL_SetServerInfo(&cls.localServers[index], info, pingTime);
            CL_UpdateServerTotals(
                cls.localServers, cls.numLocalServers,
                LAN_SERVER_SOURCE_LOCAL);
        }
    }

    /* Retail 0x004154e6 walks back from the match and refreshes forward
     * with a do-while, as CL_FindServerInfo does. The search is entered at
     * its test (`goto search_test`, body before test in source order): the
     * body and the found code wait for the test block in c2's frequency
     * pass, so the favourites loop gets call-site frequency 0 and retail
     * calls NET_CompareAdr there (0x004155a6) while it inlines the local
     * scan; the block order is retail's. */
    lower = 0;
    upper = cls.numGlobalServers;
    goto search_test;
search_body:
    middle = (lower + upper) / 2;
    comparison = NET_CompareAdrSigned(&address, &cls.globalServers[middle].address);
    if (comparison < 0) {
        upper = middle;
    } else if (comparison > 0) {
        lower = middle + 1;
    } else {
        goto found;
    }
search_test:
    if (lower < upper)
        goto search_body;
    goto favorites;
found:
    while (--middle >= 0 && !NET_CompareAdrSigned(&address, &cls.globalServers[middle].address))
        ;
    middle++;
    do {
        CL_SetServerInfo(&cls.globalServers[middle], info, pingTime);
        CL_UpdateServerTotals(
            cls.globalServers, cls.numGlobalServers,
            LAN_SERVER_SOURCE_GLOBAL);
        middle++;
    } while (middle < cls.numGlobalServers &&
             !NET_CompareAdrSigned(&address, &cls.globalServers[middle].address));
favorites:
    for (index = 0; index < LAN_FAVORITE_SERVER_CAPACITY; ++index) {
        if (NET_CompareAdr(address,
                           cls.favoriteServers[index].address) != qfalse) {
            CL_SetServerInfo(&cls.favoriteServers[index], info, pingTime);
            CL_UpdateServerTotals(
                cls.favoriteServers, cls.numFavoriteServers,
                LAN_SERVER_SOURCE_FAVORITES);
        }
    }
}

/* Source: CoDUOMP.exe 0x004155f0..0x00415a3f.
 * Name and argument roles: exact same-module Mac symbol
 * CL_ServerInfoPacket. A response first completes a matching pending ping.
 * An unsolicited response is useful only during local-server discovery: it
 * adds an address-only browser entry which a subsequent ping will populate. */
void CL_ServerInfoPacket(netadr_t address, msg_t *message,
                         int32_t packetTime)
{
    const char *const info = MSG_ReadString(message);
    const int32_t packetProtocol =
        coduo_crt_atoi(Info_ValueForKey(info, "protocol"));
    float expectedProtocol;
    int32_t index;
    int32_t serverIndex;
    char *str;
    char printMessage[LAN_SERVER_PRINT_MESSAGE_CAPACITY];

    expectedProtocol =
        Cvar_VariableString("debug_protocol")[0] == '\0'
            ? (float)CL_NETWORK_PROTOCOL_VERSION
            : Cvar_VariableValue("debug_protocol");

    if ((float)packetProtocol != expectedProtocol) {
        Com_DPrintf(
            "Different protocol info packet: %s\n", info);
        return;
    }

    for (index = 0; index < CL_MAX_PING_REQUESTS; index++) {
        if (cl_pinglist[index].address.port && !cl_pinglist[index].pingMsec &&
            NET_CompareAdr(address, cl_pinglist[index].address)) {
            int32_t netType;

            cl_pinglist[index].pingMsec = packetTime - cl_pinglist[index].requestStartTime + 1;
            Com_DPrintf("ping time %dms from %s\n", cl_pinglist[index].pingMsec, NET_AdrToString(address));

            Q_strncpyz(cl_pinglist[index].serverInfo, info, sizeof(cl_pinglist[index].serverInfo));

            /* Quake 3's unused `str` stores: retail keeps "udp", "ipx" and
             * "???" unreferenced at 0x005932a4..0x0059329c, between this
             * function's "ping time" and "MAX_OTHER_SERVERS" literals. */
            switch (address.type) {
            case NA_BROADCAST:
            case NA_IP:
                str = "udp";
                netType = 1;
                break;
            case NA_IPX:
            case NA_BROADCAST_IPX:
                str = "ipx";
                netType = 2;
                break;
            default:
                str = "???";
                netType = 0;
                break;
            }
            Info_SetValueForKey(cl_pinglist[index].serverInfo, "nettype", va("%d", netType));
            CL_SetServerInfoByAddress(address, info, cl_pinglist[index].pingMsec);
            return;
        }
    }

    if (cls.pingUpdateSource != LAN_SERVER_SOURCE_LOCAL)
        return;

    for (serverIndex = 0; serverIndex < LAN_LOCAL_SERVER_CAPACITY; serverIndex++) {
        if (cls.localServers[serverIndex].address.port == 0)
            break;
        if (NET_CompareAdr(address, cls.localServers[serverIndex].address))
            return;
    }

    if (serverIndex == LAN_LOCAL_SERVER_CAPACITY) {
        Com_DPrintf(
            "MAX_OTHER_SERVERS hit, dropping infoResponse\n");
        return;
    }

    /* Retail 0x0041590f indexes each field from the slot, as in Quake 3. */
    cls.numLocalServers = serverIndex + 1;
    cls.localServers[serverIndex].address = address;
    cls.localServers[serverIndex].clients = 0;
    cls.localServers[serverIndex].hostName[0] = '\0';
    cls.localServers[serverIndex].mapName[0] = '\0';
    cls.localServers[serverIndex].maxClients = 0;
    cls.localServers[serverIndex].maxPing = 0;
    cls.localServers[serverIndex].minPing = 0;
    cls.localServers[serverIndex].ping = -1;
    cls.localServers[serverIndex].game[0] = '\0';
    cls.localServers[serverIndex].gameType[0] = '\0';
    cls.localServers[serverIndex].netType = (uint8_t)address.type;
    cls.localServers[serverIndex].allowAnonymous = 0;
    cls.localServers[serverIndex].punkBuster = 0;

    Q_strncpyz(printMessage, MSG_ReadString(message), sizeof(printMessage));
    if (strlen(printMessage)) {
        if (printMessage[strlen(printMessage) - 1] != '\n') {
            strncat(printMessage, "\n", sizeof(printMessage));
        }
        Com_Printf("%s: %s", NET_AdrToString(address), printMessage);
    }
}
#endif

#if !defined(SERVER_BROWSER_C_PIECE) || SERVER_BROWSER_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00415bf0..0x00415d4c.
 * Name and return role: exact same-module Mac symbol CL_GetServerStatus. An
 * address match wins first, then a retrieved slot, then the oldest outstanding
 * request. The round-robin fallback is retained although the fixed non-empty
 * slot array normally makes the oldest-slot selection conclusive. */
cl_server_status_t *CL_GetServerStatus(netadr_t address)
{
    int32_t index;
    int32_t oldestIndex;
    int32_t oldestStartTime;

    for (index = 0; index < CL_SERVER_STATUS_SLOT_COUNT; ++index) {
        if (NET_CompareAdr(address, cl_serverStatusList[index].address))
            return &cl_serverStatusList[index];
    }

    for (index = 0; index < CL_SERVER_STATUS_SLOT_COUNT; ++index) {
        if (cl_serverStatusList[index].responseRetrieved != qfalse)
            return &cl_serverStatusList[index];
    }

    oldestIndex = -1;
    oldestStartTime = 0;
    for (index = 0; index < CL_SERVER_STATUS_SLOT_COUNT; ++index) {
        if (oldestIndex == -1 ||
            cl_serverStatusList[index].requestStartTime < oldestStartTime) {
            oldestIndex = index;
            oldestStartTime = cl_serverStatusList[index].requestStartTime;
        }
    }

    if (oldestIndex == -1) {
        ++serverStatusCount;
        oldestIndex = serverStatusCount &
                      (CL_SERVER_STATUS_SLOT_COUNT - 1);
    }
    return &cl_serverStatusList[oldestIndex];
}

/* Source: CoDUOMP.exe 0x00415d50..0x00415f82.
 * Name and arguments: exact same-module Mac symbol CL_ServerStatus. Passing a
 * null address resets the cache; passing a null destination releases the
 * selected record. A completed response is copied once, while pending requests
 * are retransmitted only after cl_serverStatusResendTime expires. */
qboolean CL_ServerStatus(const char *address, char *status,
                         int32_t statusSize)
{
    netadr_t serverAddress;
    cl_server_status_t *serverStatus;

    if (address == NULL) {
        int32_t index;

        for (index = 0; index < CL_SERVER_STATUS_SLOT_COUNT; ++index) {
            cl_serverStatusList[index].address.port = 0;
            cl_serverStatusList[index].responseRetrieved = qtrue;
        }
        return qfalse;
    }

    if (NET_StringToAdr(address, &serverAddress) == qfalse)
        return qfalse;

    serverStatus =
        CL_GetServerStatus(serverAddress);
    if (status == NULL) {
        serverStatus->responseRetrieved = qtrue;
        return qfalse;
    }
    if (NET_CompareAdr(serverAddress, serverStatus->address)) {
        if (!serverStatus->requestPending) {
            /* Retail copies with the caller's size and no further bound. */
            Q_strncpyz(status, serverStatus->responseText, statusSize);
            serverStatus->responseRetrieved = qtrue;
            serverStatus->requestStartTime = 0;
            return qtrue;
        } else if (serverStatus->requestStartTime < (int32_t)Sys_Milliseconds() - cl_serverStatusResendTime->integer) {
            serverStatus->printResponse = qfalse;
            serverStatus->requestPending = qtrue;
            serverStatus->responseRetrieved = qfalse;
            serverStatus->responseReceivedTime = 0;
            serverStatus->requestStartTime = Sys_Milliseconds();
            NET_OutOfBandPrint(NS_CLIENT, serverAddress, "getstatus");
            return qfalse;
        }
    } else if (serverStatus->responseRetrieved) {
        serverStatus->address = serverAddress;
        serverStatus->printResponse = qfalse;
        serverStatus->requestPending = qtrue;
        serverStatus->responseRetrieved = qfalse;
        serverStatus->requestStartTime = Sys_Milliseconds();
        serverStatus->responseReceivedTime = 0;
        NET_OutOfBandPrint(NS_CLIENT, serverAddress, "getstatus");
        return qfalse;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00415f90..0x004162d7.
 * Name and arguments: exact same-module Mac symbol CL_ServerStatusResponse.
 * The cached form begins with the original 0x15 control marker, followed by
 * the sanitized settings line, backslash-delimited player lines, and a final
 * backslash. Console-query slots also print settings as aligned key/value
 * pairs and players as number/score/ping/name. */
void CL_ServerStatusResponse(netadr_t address, msg_t *message)
{
    char *s;
    char info[MAX_INFO_STRING];
    int i, l, score, ping;
    int len;
    cl_server_status_t *serverStatus;

    serverStatus = NULL;
    for (i = 0; i < CL_SERVER_STATUS_SLOT_COUNT; i++) {
        if (NET_CompareAdr(address, cl_serverStatusList[i].address)) {
            serverStatus = &cl_serverStatusList[i];
            break;
        }
    }
    /* if we didn't request this server status */
    if (!serverStatus)
        return;

    s = MSG_ReadStringLine(message);

    Com_sprintf(serverStatus->responseText, CL_SERVER_STATUS_TEXT_SIZE, "%s", s);

    if (serverStatus->printResponse) {
        Com_Printf("Server settings:\n");
        /* print cvars */
        while (*s) {
            for (i = 0; i < 2 && *s; i++) {
                if (*s == '\\')
                    s++;
                l = 0;
                while (*s) {
                    info[l++] = *s;
                    if (l >= MAX_INFO_STRING - 1)
                        break;
                    s++;
                    if (*s == '\\')
                        break;
                }
                info[l] = '\0';
                if (i)
                    Com_Printf("%s\n", info);
                else
                    Com_Printf("%-24s", info);
            }
        }
    }

    len = strlen(serverStatus->responseText);
    Com_sprintf(&serverStatus->responseText[len], CL_SERVER_STATUS_TEXT_SIZE - len, "\\");

    if (serverStatus->printResponse) {
        Com_Printf("\nPlayers:\n");
        Com_Printf("num: score: ping: name:\n");
    }
    for (i = 0, s = MSG_ReadStringLine(message); *s; s = MSG_ReadStringLine(message), i++) {
        len = strlen(serverStatus->responseText);
        Com_sprintf(&serverStatus->responseText[len], CL_SERVER_STATUS_TEXT_SIZE - len, "\\%s", s);

        if (serverStatus->printResponse) {
            score = ping = 0;
            sscanf(s, "%d %d", &score, &ping);
            s = strchr(s, ' ');
            if (s)
                s = strchr(s + 1, ' ');
            if (s)
                s++;
            else
                s = "unknown";
            Com_Printf("%-2d   %-3d    %-3d   %s\n", i, score, ping, s);
        }
    }
    len = strlen(serverStatus->responseText);
    Com_sprintf(&serverStatus->responseText[len], CL_SERVER_STATUS_TEXT_SIZE - len, "\\");

    serverStatus->responseReceivedTime = Sys_Milliseconds();
    serverStatus->address = address;
    serverStatus->requestPending = qfalse;
    if (serverStatus->printResponse)
        serverStatus->responseRetrieved = qtrue;
}

/* Source: CoDUOMP.exe 0x004162e0..0x00416450.
 * Name and command behavior: exact same-module Mac symbol CL_LocalServers_f.
 * The two four-port broadcast passes cover 28960..28963. Resetting each local
 * record deliberately preserves its dirty byte, ping, and trailing strings. */
void CL_LocalServers_f(void)
{
    enum {
        LAN_LOCAL_SCAN_FIRST_PORT = 28960,
        LAN_LOCAL_SCAN_PORT_COUNT = 4,
        LAN_LOCAL_SCAN_PASSES = 2
    };
    char *message;
    int i, j;
    netadr_t to;

    Com_Printf("Scanning for servers on the local network...\n");

    /* reset the list, waiting for response */
    cls.numLocalServers = 0;
    cls.pingUpdateSource = LAN_SERVER_SOURCE_LOCAL;
    cls.numGlobalServerAddresses = 0;

    /* Retail clears each whole 152-byte record and keeps only its dirty
     * byte (0x00416325 pushes 0x26 dwords). */
    for (i = 0; i < LAN_LOCAL_SERVER_CAPACITY; i++) {
        qboolean b = cls.localServers[i].dirty;
        Com_Memset(&cls.localServers[i], 0, sizeof(cls.localServers[i]));
        cls.localServers[i].dirty = b;
    }
    Com_Memset(&to, 0, sizeof(to));

    /* The 'xxx' in the message is a challenge that will be echoed back by
     * the server. */
    message = "\377\377\377\377getinfo xxx";

    /* send each message twice in case one is dropped */
    for (j = 0; j < LAN_LOCAL_SCAN_PASSES; j++) {
        /* send a broadcast packet on each server port; we support multiple
         * server ports so a single machine can run multiple servers */
        for (i = 0; i < LAN_LOCAL_SCAN_PORT_COUNT; i++) {
            to.port = BigShort((short)(LAN_LOCAL_SCAN_FIRST_PORT + i));
            to.type = NA_BROADCAST;
            CL_Netchan_SendOOBPacket(to, message, strlen(message));
        }
    }
}

/* Source: CoDUOMP.exe 0x00416460..0x0041663d.
 * Evidence: repaired function record.
 * Name and command behavior: exact same-module Mac symbol
 * CL_GlobalServers_f.
 * The master index argument remains part of the command syntax but this build
 * always resolves the single UO master hostname. */
void CL_GlobalServers_f(void)
{
    enum {
        LAN_MASTER_PORT = 20610,
        LAN_MASTER_QUERY_SIZE = 1024
    };
    int32_t index;
    netadr_t masterAddress;
    char query[LAN_MASTER_QUERY_SIZE];
    char *buffptr;
    int32_t count;
    int32_t argument;

    if (Cmd_Argc() < 3) {
        Com_Printf(
            "usage: globalservers <master# 0-1> <protocol> [keywords]\n");
        return;
    }

    for (index = 0; index < cls.numGlobalServers; ++index) {
        ++cls.globalServers[index].masterResponseAge;
        if (cls.globalServers[index].masterResponseAge == 0)
            cls.globalServers[index].masterResponseAge = UINT8_MAX;
        cls.globalServers[index].clients = 0;
    }

    Com_Printf("Requesting servers from the master...\n");

    (void)NET_StringToAdr("coduomaster.activision.com", &masterAddress);
    cls.waitingForMasterResponse = qtrue;
    cls.pingUpdateSource = LAN_SERVER_SOURCE_GLOBAL;
    cls.numGlobalServerAddresses = 0;
    masterAddress.type = NA_IP;
    masterAddress.port = BigShort(LAN_MASTER_PORT);

    /* Retail builds the query with unbounded sprintf calls and sends it as
     * the out-of-band format string. */
    sprintf(query, "getservers %s", Cmd_Argv(2));
    buffptr = query + strlen(query);
    count = Cmd_Argc();
    for (argument = 3; argument < count; ++argument)
        buffptr += sprintf(buffptr, " %s", Cmd_Argv(argument));

    if (Cvar_VariableValue("fs_restrict")) {
        sprintf(buffptr, " demo");
    }

    NET_OutOfBandPrint(NS_SERVER, masterAddress, query);
}

/* Source: CoDUOMP.exe 0x00416640..0x00416751.
 * Name and argument roles: exact same-module Mac symbol CL_GetPing. An
 * unfinished request reports a provisional elapsed time only after it reaches
 * cl_maxPing (with the original 100 ms floor); server-list metadata is updated
 * with the stored completed time, not that provisional value. */
void CL_GetPing(int32_t n, char *buf, int32_t buflen, int32_t *pingtime)
{
    const char *str;
    int32_t time;
    int32_t maxPing;

    if (!cl_pinglist[n].address.port) {
        /* empty slot */
        buf[0] = '\0';
        *pingtime = 0;
        return;
    }

    str = NET_AdrToString(cl_pinglist[n].address);
    Q_strncpyz(buf, str, buflen);

    time = cl_pinglist[n].pingMsec;
    if (!time) {
        /* check for timeout */
        time = Sys_Milliseconds() - cl_pinglist[n].requestStartTime;
        maxPing = Cvar_VariableIntegerValue("cl_maxPing");
        if (maxPing < 100)
            maxPing = 100;
        if (time < maxPing) {
            /* not timed out yet */
            time = 0;
        }
    }

    CL_SetServerInfoByAddress(cl_pinglist[n].address, cl_pinglist[n].serverInfo, cl_pinglist[n].pingMsec);

    *pingtime = time;
}

/* Source: CoDUOMP.exe 0x00416760..0x004167ae, retained uncalled body.
 * Name: Quake 3 CL_UpdateServerInfo (its neighbours CL_GetPing and
 * CL_GetPingInfo keep the Quake 3 order); the Mac linker dead-stripped it. */
void CL_UpdateServerInfo(int n)
{
    if (!cl_pinglist[n].address.port)
        return;

    CL_SetServerInfoByAddress(cl_pinglist[n].address, cl_pinglist[n].serverInfo, cl_pinglist[n].pingMsec);
}

/* Source: CoDUOMP.exe 0x004167b0..0x004167e1.
 * Name and output behavior: exact same-module Mac symbol CL_GetPingInfo. */
void CL_GetPingInfo(int32_t pingIndex, char *buffer, int32_t bufferSize)
{
    if (!cl_pinglist[pingIndex].address.port) {
        /* empty slot */
        if (bufferSize)
            buffer[0] = '\0';
        return;
    }

    Q_strncpyz(buffer, cl_pinglist[pingIndex].serverInfo, bufferSize);
}

/* Source: CoDUOMP.exe 0x004167f0..0x00416808.
 * Name and 16-slot bounds: exact same-module Mac symbol CL_ClearPing. The
 * address port alone is the pending-slot occupancy marker. */
void CL_ClearPing(int32_t pingIndex)
{
    if (pingIndex >= 0 && pingIndex < CL_MAX_PING_REQUESTS)
        cl_pinglist[pingIndex].address.port = 0;
}

/* Source: CoDUOMP.exe 0x00416810..0x00416851.
 * Name and 16-slot extent: exact same-module Mac symbol
 * CL_GetPingQueueCount. A pending slot is identified solely by its nonzero
 * network-address port. */
int32_t CL_GetPingQueueCount(void)
{
    int32_t index;
    int32_t count;
    cl_ping_t *ping;

    count = 0;
    ping = cl_pinglist;

    for (index = 0; index < CL_MAX_PING_REQUESTS; index++, ping++) {
        if (ping->address.port)
            count++;
    }
    return count;
}

/* Source: CoDUOMP.exe 0x00416860..0x00416944.
 * Name and return role: exact same-module Mac symbol CL_GetFreePing. Empty or
 * 500-ms-old slots are reused immediately and have their address port cleared;
 * if every slot is younger, the request with the greatest age is returned
 * without a preliminary clear. */
cl_ping_t *CL_GetFreePing(void)
{
    enum {
        CL_PING_SLOT_TIMEOUT_MSEC = 500
    };
    cl_ping_t *pingptr;
    cl_ping_t *best;
    int32_t oldest;
    int32_t i;
    int32_t time;
    int32_t now;

    now = Sys_Milliseconds();
    pingptr = cl_pinglist;
    for (i = 0; i < CL_MAX_PING_REQUESTS; i++, pingptr++) {
        if (pingptr->address.port) {
            if (!pingptr->pingMsec) {
                if (now - pingptr->requestStartTime < CL_PING_SLOT_TIMEOUT_MSEC)
                    continue;
            } else if (pingptr->pingMsec < CL_PING_SLOT_TIMEOUT_MSEC) {
                continue;
            }
        }

        pingptr->address.port = 0;
        return pingptr;
    }

    pingptr = cl_pinglist;
    best = cl_pinglist;
    oldest = INT_MIN;
    for (i = 0; i < CL_MAX_PING_REQUESTS; i++, pingptr++) {
        time = now - pingptr->requestStartTime;
        if (time > oldest) {
            oldest = time;
            best = pingptr;
        }
    }

    return best;
}

/* Source: CoDUOMP.exe 0x00416950..0x00416a80.
 * Name and command contract: exact same-module Mac symbol CL_Ping_f. The
 * original sends the same connectionless getinfo challenge used by browser
 * refreshes and leaves the slot's old info bytes untouched until a response
 * replaces them. */
void CL_Ping_f(void)
{
    netadr_t to;
    cl_ping_t *pingptr;
    const char *server;

    if (Cmd_Argc() != 2) {
        Com_Printf("usage: ping [server]\n");
        return;
    }

    memset(&to, 0, sizeof(netadr_t));

    server = Cmd_Argv(1);

    if (!NET_StringToAdr(server, &to))
        return;

    pingptr = CL_GetFreePing();

    memcpy(&pingptr->address, &to, sizeof(netadr_t));
    pingptr->requestStartTime = Sys_Milliseconds();
    pingptr->pingMsec = 0;

    CL_SetServerInfoByAddress(pingptr->address, NULL, 0);

    NET_OutOfBandPrint(NS_CLIENT, to, "getinfo xxx");
}

/* Source: CoDUOMP.exe 0x00416a90..0x00416d81.
 * Name and source selector: exact same-module Mac symbol
 * CL_UpdateDirtyPings. Dirty servers with ping == -1 receive at most one
 * outstanding getinfo request each. Completed or timed-out requests are
 * harvested through CL_GetPing and released by clearing their address port. */
qboolean CL_UpdateDirtyPings(lan_server_source_t source)
{
    int slots, i;
    char buff[CL_PING_INFO_SIZE];
    int pingTime;
    int max;
    qboolean status = qfalse;

    if (cls.state != CA_DISCONNECTED || source < LAN_SERVER_SOURCE_LOCAL || source > LAN_SERVER_SOURCE_FAVORITES)
        return qfalse;

    cls.pingUpdateSource = source;

    slots = CL_GetPingQueueCount();
    if (slots < CL_MAX_PING_REQUESTS) {
        lan_server_info_t *server = NULL;

        max = (source == LAN_SERVER_SOURCE_GLOBAL) ? LAN_GLOBAL_SERVER_CAPACITY : LAN_LOCAL_SERVER_CAPACITY;
        switch (source) {
        case LAN_SERVER_SOURCE_LOCAL:
            server = &cls.localServers[0];
            max = cls.numLocalServers;
            break;
        case LAN_SERVER_SOURCE_GLOBAL:
            server = &cls.globalServers[0];
            max = cls.numGlobalServers;
            break;
        case LAN_SERVER_SOURCE_FAVORITES:
            server = &cls.favoriteServers[0];
            max = cls.numFavoriteServers;
            break;
        }
        for (i = 0; i < max; i++) {
            if (server[i].dirty) {
                if (server[i].ping == -1) {
                    int j;

                    if (slots >= CL_MAX_PING_REQUESTS)
                        break;
                    for (j = 0; j < CL_MAX_PING_REQUESTS; j++) {
                        if (!cl_pinglist[j].address.port)
                            continue;
                        if (NET_CompareAdr(cl_pinglist[j].address, server[i].address)) {
                            /* already on the list */
                            break;
                        }
                    }
                    if (j >= CL_MAX_PING_REQUESTS) {
                        status = qtrue;
                        for (j = 0; j < CL_MAX_PING_REQUESTS; j++) {
                            if (!cl_pinglist[j].address.port)
                                break;
                        }
                        memcpy(&cl_pinglist[j].address, &server[i].address, sizeof(netadr_t));
                        cl_pinglist[j].requestStartTime = Sys_Milliseconds();
                        cl_pinglist[j].pingMsec = 0;
                        NET_OutOfBandPrint(NS_CLIENT, cl_pinglist[j].address, "getinfo xxx");
                        slots++;
                    }
                }
            }
        }
    }

    if (slots)
        status = qtrue;
    for (i = 0; i < CL_MAX_PING_REQUESTS; i++) {
        if (!cl_pinglist[i].address.port)
            continue;
        CL_GetPing(i, buff, CL_PING_INFO_SIZE, &pingTime);
        if (pingTime != 0) {
            CL_ClearPing(i);
            status = qtrue;
        }
    }

    return status;
}

/* Source: CoDUOMP.exe 0x00416d90..0x00416eb8.
 * Name and command behavior: exact same-module Mac symbol CL_ServerStatus_f.
 * With no explicit argument, the command targets the active non-demo server;
 * its response is marked for immediate console formatting. */
void CL_ServerStatus_f(void)
{
    netadr_t to;
    const char *server;
    cl_server_status_t *serverStatus;

    Com_Memset(&to, 0, sizeof(netadr_t));

    if (Cmd_Argc() != 2) {
        if (cls.state != CA_ACTIVE || clc.demoPlayback) {
            Com_Printf("Not connected to a server.\n");
            Com_Printf("Usage: serverstatus [server]\n");
            return;
        }
        server = cls.serverName;
    } else {
        server = Cmd_Argv(1);
    }

    if (!NET_StringToAdr(server, &to))
        return;

    NET_OutOfBandPrint(NS_CLIENT, to, "getstatus");

    serverStatus = CL_GetServerStatus(to);
    serverStatus->address = to;
    serverStatus->printResponse = qtrue;
    serverStatus->requestPending = qtrue;
}

/* Source: CoDUOMP.exe 0x00416ec0..0x00416ec5.
 * Name: exact same-module Mac symbol CL_ShowIP_f. The original is a tail
 * wrapper around the platform networking implementation. */
void CL_ShowIP_f(void)
{
    Sys_ShowIP();
}

/* Source: CoDUOMP.exe 0x00416ed0..0x00416f3e.
 * Name and return role: exact same-module Mac symbol
 * CL_GetServerIPAddress. The original uses a dedicated 128-byte buffer,
 * rather than NET_AdrToString's rotating storage. */
const char *CL_GetServerIPAddress(void)
{
    static char s[128]; /* original 0x008ce8e0 */
    if (cls.state < CA_CONNECTED) {
        memset(s, 0, sizeof(s));
        return s;
    }

    Com_sprintf(
        s, sizeof(s),
        "%i.%i.%i.%i:%i",
        clc.serverAddress.ip[0], clc.serverAddress.ip[1],
        clc.serverAddress.ip[2], clc.serverAddress.ip[3],
        (int32_t)(int16_t)BigShort((int16_t)clc.serverAddress.port));
    return s;
}
#endif

#if !defined(SERVER_BROWSER_C_PIECE) || SERVER_BROWSER_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0041a4e0..0x0041a5a3.
 * Name and file-handle argument: exact same-module Mac symbol
 * LAN_LoadCachedServersInternal. Every read must return its complete byte
 * count. The original unsigned bounds reject a cache containing exactly the
 * nominal array capacity as well as corrupt negative counts. */
qboolean LAN_LoadCachedServersInternal(int fileIn)
{
    int version;
    int size;

    if (FS_Read(&version, sizeof(version), fileIn) != sizeof(version))
        return qfalse;
    if (version != LAN_SERVER_CACHE_VERSION)
        return qfalse;
    if (FS_Read(&cls.numGlobalServers, sizeof(cls.numGlobalServers), fileIn) != sizeof(cls.numGlobalServers))
        return qfalse;
    if ((unsigned)cls.numGlobalServers >= LAN_GLOBAL_SERVER_CAPACITY)
        return qfalse;
    if (FS_Read(&cls.numFavoriteServers, sizeof(cls.numFavoriteServers), fileIn) != sizeof(cls.numFavoriteServers))
        return qfalse;
    if ((unsigned)cls.numFavoriteServers >= LAN_FAVORITE_SERVER_CAPACITY)
        return qfalse;
    if (FS_Read(&size, sizeof(size), fileIn) != sizeof(size))
        return qfalse;
    if (size != LAN_SERVER_CACHE_ARRAY_BYTES)
        return qfalse;
    if (FS_Read(cls.globalServers, sizeof(cls.globalServers), fileIn) != sizeof(cls.globalServers))
        return qfalse;
    if (FS_Read(cls.favoriteServers, sizeof(cls.favoriteServers), fileIn) != sizeof(cls.favoriteServers))
        return qfalse;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0041a5b0..0x0041a617.
 * Name: exact same-module Mac symbol LAN_LoadCachedServers. A failed open or
 * malformed/truncated cache discards both active counts but deliberately does
 * not clear the backing arrays. */
void LAN_LoadCachedServers(void)
{
    int32_t fileHandle;
    qboolean loaded;

    if (FS_SV_FOpenFileRead("uoservercache.dat", &fileHandle)) {
        loaded = LAN_LoadCachedServersInternal(fileHandle);
        FS_FCloseFile(fileHandle);
        if (loaded) {
            coduo_crt_qsort(cls.globalServers, cls.numGlobalServers, sizeof(cls.globalServers[0]), CL_CompareAdrSigned);
            return;
        }
    }

    cls.numGlobalServers = 0;
    cls.numFavoriteServers = 0;
}

/* Source: CoDUOMP.exe 0x0041a620..0x0041a73a.
 * Name: exact same-module Mac symbol LAN_SaveServersToCache. Before writing,
 * stale master responses and adjacent duplicate addresses are removed by
 * replacing each rejected slot with the current last record. The resulting
 * active prefix is then restored to address order. */
void LAN_SaveServersToCache(void)
{
    const int32_t fileHandle =
        FS_SV_FOpenFileWrite("uoservercache.dat");
    int32_t cacheVersion = LAN_SERVER_CACHE_VERSION;
    int32_t serializedArrayBytes;
    int32_t serverIndex;

    (void)FS_Write(&cacheVersion, (int32_t)sizeof(cacheVersion), fileHandle);

    for (serverIndex = cls.numGlobalServers - 1;
         serverIndex >= 0; --serverIndex) {
        /* Stale entries and adjacent duplicates are removed; the first entry
         * has no predecessor to compare, so the scan ends there (retail
         * 0x0041a67f jumps straight to the loop exit). */
        if (cls.globalServers[serverIndex].masterResponseAge < LAN_SERVER_RECENT_MASTER_RESPONSE_AGE_LIMIT) {
            if (!serverIndex)
                break;
            if (NET_CompareAdrSigned(&cls.globalServers[serverIndex].address,
                                     &cls.globalServers[serverIndex - 1].address))
                continue;
        }
        --cls.numGlobalServers;
        cls.globalServers[serverIndex] = cls.globalServers[cls.numGlobalServers];
    }

    coduo_crt_qsort(cls.globalServers, (size_t)cls.numGlobalServers,
                        sizeof(cls.globalServers[0]), CL_CompareAdrSigned);
    (void)FS_Write(&cls.numGlobalServers,
                   (int32_t)sizeof(cls.numGlobalServers), fileHandle);
    (void)FS_Write(&cls.numFavoriteServers,
                   (int32_t)sizeof(cls.numFavoriteServers), fileHandle);
    /* Retail 0x0041a6f5 stores the size immediately before writing it. */
    serializedArrayBytes = LAN_SERVER_CACHE_ARRAY_BYTES;
    (void)FS_Write(&serializedArrayBytes,
                   (int32_t)sizeof(serializedArrayBytes), fileHandle);
    (void)FS_Write(cls.globalServers, (int32_t)sizeof(cls.globalServers),
                   fileHandle);
    (void)FS_Write(cls.favoriteServers,
                   (int32_t)sizeof(cls.favoriteServers), fileHandle);
    FS_FCloseFile(fileHandle);
}

/* Source: CoDUOMP.exe 0x0041a740..0x0041a77d.
 * Name: exact same-module Mac symbol LAN_ResetPings. */
void LAN_ResetPings(lan_server_source_t source)
{
    int32_t count, i;
    lan_server_info_t *servers = NULL;

    count = 0;
    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        servers = &cls.localServers[0];
        count = LAN_LOCAL_SERVER_CAPACITY;
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        servers = &cls.globalServers[0];
        count = cls.numGlobalServers;
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        servers = &cls.favoriteServers[0];
        count = LAN_FAVORITE_SERVER_CAPACITY;
        break;
    }
    if (servers) {
        for (i = 0; i < count; i++)
            servers[i].ping = -1;
    }
}

/* Source: CoDUOMP.exe 0x0041a780..0x0041a941.
 * Name, signature, and return meanings: exact same-module Mac symbol
 * LAN_AddServer and UI command 88. Only address, hostname, and dirty are
 * written in the newly exposed slot; the original does not reinitialize the
 * rest of a slot that may previously have been beyond the active count. */
int32_t LAN_AddServer(lan_server_source_t source, const char *name,
                      const char *address)
{
    int max, *count, i;
    netadr_t adr;
    lan_server_info_t *servers = NULL;

    max = LAN_LOCAL_SERVER_CAPACITY;
    count = NULL;

    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        count = &cls.numLocalServers;
        servers = &cls.localServers[0];
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        max = LAN_GLOBAL_SERVER_CAPACITY;
        count = &cls.numGlobalServers;
        servers = &cls.globalServers[0];
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        count = &cls.numFavoriteServers;
        servers = &cls.favoriteServers[0];
        break;
    }

    if (servers && *count < max) {
        if (!NET_StringToAdr(address, &adr))
            return LAN_ADD_SERVER_BAD_ADDRESS;

        for (i = 0; i < *count; i++) {
            if (NET_CompareAdr(servers[i].address, adr))
                break;
        }

        if (i >= *count) {
            servers[*count].address = adr;
            Q_strncpyz(servers[*count].hostName, name, sizeof(servers[*count].hostName));
            servers[*count].dirty = 1;
            (*count)++;
            if (source == LAN_SERVER_SOURCE_GLOBAL)
                coduo_crt_qsort(cls.globalServers, cls.numGlobalServers, sizeof(cls.globalServers[0]),
                                CL_CompareAdrSigned);
            return LAN_ADD_SERVER_ADDED;
        }
        return LAN_ADD_SERVER_DUPLICATE;
    }
    return LAN_ADD_SERVER_LIST_FULL;
}

/* Source: CoDUOMP.exe 0x0041a950..0x0041aa85.
 * Name and signature: exact same-module Mac symbol LAN_RemoveServer and UI
 * command 89. Address parse failure is intentionally ignored before the
 * comparison scan, matching the original. */
void LAN_RemoveServer(lan_server_source_t source, const char *address)
{
    int32_t *count;
    int32_t i;
    lan_server_info_t *servers = NULL;

    count = 0;
    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        count = &cls.numLocalServers;
        servers = &cls.localServers[0];
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        count = &cls.numGlobalServers;
        servers = &cls.globalServers[0];
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        count = &cls.numFavoriteServers;
        servers = &cls.favoriteServers[0];
        break;
    }
    if (servers) {
        netadr_t comp;

        NET_StringToAdr(address, &comp);
        for (i = 0; i < *count; i++) {
            if (NET_CompareAdr(comp, servers[i].address)) {
                int32_t j = i;

                while (j < *count - 1) {
                    Com_Memcpy(&servers[j], &servers[j + 1], sizeof(servers[j]));
                    j++;
                }
                (*count)--;
                break;
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x0041aa90..0x0041aaaf.
 * Name: exact same-module Mac symbol LAN_GetServerCount. */
int32_t LAN_GetServerCount(lan_server_source_t source)
{
    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        return cls.numLocalServers;
    case LAN_SERVER_SOURCE_GLOBAL:
        return cls.numGlobalServers;
    case LAN_SERVER_SOURCE_FAVORITES:
        return cls.numFavoriteServers;
    default:
        return 0;
    }
}

/* Source: CoDUOMP.exe 0x0041aab0..0x0041aabb.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol LAN_WaitServerResponse. Only the global
 * master-server source has an asynchronous response latch; local and favorite
 * sources return false. */
qboolean LAN_WaitServerResponse(lan_server_source_t source)
{
    switch (source) {
    case LAN_SERVER_SOURCE_GLOBAL:
        return cls.waitingForMasterResponse;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0041aac0..0x0041ab7c.
 * Name and argument roles: exact same-module Mac symbol
 * LAN_GetServerAddressString and UI syscall command 81. */
void LAN_GetServerAddressString(lan_server_source_t source,
                                int32_t serverIndex, char *buffer,
                                int32_t bufferSize)
{
    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        if (serverIndex >= 0 && serverIndex < LAN_LOCAL_SERVER_CAPACITY) {
            Q_strncpyz(buffer, NET_AdrToString(cls.localServers[serverIndex].address), bufferSize);
            return;
        }
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        if (serverIndex >= 0 && serverIndex < cls.numGlobalServers) {
            Q_strncpyz(buffer, NET_AdrToString(cls.globalServers[serverIndex].address), bufferSize);
            return;
        }
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        if (serverIndex >= 0 && serverIndex < LAN_FAVORITE_SERVER_CAPACITY) {
            Q_strncpyz(buffer, NET_AdrToString(cls.favoriteServers[serverIndex].address), bufferSize);
            return;
        }
        break;
    }
    buffer[0] = '\0';
}

/* Source: CoDUOMP.exe 0x0041ab80..0x0041af37.
 * and exact
 * .rdata key strings at 0x00593334..0x005933e3.
 * Name and argument roles: exact same-module Mac symbol LAN_GetServerInfo and
 * UI syscall command 82. The signed loads for friendly-fire, kill-cam, and
 * console-disabled values, and the signed word loads for the final six numeric
 * fields, are deliberately retained by the record types. */
void LAN_GetServerInfo(lan_server_source_t source, int32_t serverIndex,
                       char *buffer, int32_t bufferSize)
{
    char info[LAN_SERVER_INFO_STRING_SIZE];
    lan_server_info_t *server = NULL;

    info[0] = '\0';
    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        if (serverIndex >= 0 && serverIndex < LAN_LOCAL_SERVER_CAPACITY)
            server = &cls.localServers[serverIndex];
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        if (serverIndex >= 0 && serverIndex < cls.numGlobalServers)
            server = &cls.globalServers[serverIndex];
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        if (serverIndex >= 0 && serverIndex < LAN_FAVORITE_SERVER_CAPACITY)
            server = &cls.favoriteServers[serverIndex];
        break;
    }
    if (server && buffer) {
        buffer[0] = '\0';
        Info_SetValueForKey(info, "hostname", server->hostName);
        Info_SetValueForKey(info, "mapname", server->mapName);
        Info_SetValueForKey(info, "clients", va("%i", server->clients));
        Info_SetValueForKey(info, "sv_maxclients", va("%i", server->maxClients));
        Info_SetValueForKey(info, "ping", va("%i", server->ping));
        Info_SetValueForKey(info, "minping", va("%i", server->minPing));
        Info_SetValueForKey(info, "maxping", va("%i", server->maxPing));
        Info_SetValueForKey(info, "game", server->game);
        Info_SetValueForKey(info, "gametype", server->gameType);
        Info_SetValueForKey(info, "nettype", va("%i", server->netType));
        Info_SetValueForKey(info, "addr", NET_AdrToString(server->address));
        Info_SetValueForKey(info, "sv_allowAnonymous",
                            va("%i", server->allowAnonymous));
        Info_SetValueForKey(info, "con_disabled",
                            va("%i", server->consoleDisabled));
        Info_SetValueForKey(info, "pswrd", va("%i", server->passwordRequired));
        Info_SetValueForKey(info, "pure", va("%i", server->pure));
        Info_SetValueForKey(info, "ff", va("%i", server->friendlyFire));
        Info_SetValueForKey(info, "kc", va("%i", server->killCam));
        Info_SetValueForKey(info, "hw", va("%i", server->hardware));
        Info_SetValueForKey(info, "mod", va("%i", server->mod));
        Info_SetValueForKey(info, "timeoutsallowed",
                            va("%i", server->timeoutsAllowed));
        Info_SetValueForKey(info, "jps", va("%i", server->jeepsAllowed));
        Info_SetValueForKey(info, "tnk", va("%i", server->tanksAllowed));
        Info_SetValueForKey(info, "pb", va("%i", server->punkBuster));

        /* Retail copies with the caller's size and no further bound. */
        Q_strncpyz(buffer, info, bufferSize);
    } else {
        if (buffer) {
            buffer[0] = '\0';
        }
    }
}

/* Source: CoDUOMP.exe 0x0041af40..0x0041af9e.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol LAN_GetServerPing. */
int32_t LAN_GetServerPing(lan_server_source_t source, int32_t serverIndex)
{
    lan_server_info_t *server = NULL;

    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        if (serverIndex >= 0 && serverIndex < LAN_LOCAL_SERVER_CAPACITY)
            server = &cls.localServers[serverIndex];
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        if (serverIndex >= 0 && serverIndex < cls.numGlobalServers)
            server = &cls.globalServers[serverIndex];
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        if (serverIndex >= 0 && serverIndex < LAN_FAVORITE_SERVER_CAPACITY)
            server = &cls.favoriteServers[serverIndex];
        break;
    }
    if (server)
        return server->ping;
    return -1;
}

/* Source: CoDUOMP.exe 0x0041afa0..0x0041affe.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol LAN_GetServerPunkBuster. */
int32_t LAN_GetServerPunkBuster(lan_server_source_t source,
                                int32_t serverIndex)
{
    lan_server_info_t *server = NULL;

    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        if (serverIndex >= 0 && serverIndex < LAN_LOCAL_SERVER_CAPACITY)
            server = &cls.localServers[serverIndex];
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        if (serverIndex >= 0 && serverIndex < cls.numGlobalServers)
            server = &cls.globalServers[serverIndex];
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        if (serverIndex >= 0 && serverIndex < LAN_FAVORITE_SERVER_CAPACITY)
            server = &cls.favoriteServers[serverIndex];
        break;
    }
    if (server)
        return server->punkBuster;
    return -1;
}

/* Source: CoDUOMP.exe 0x0041b000..0x0041b053.
 * Name: exact same-module Mac symbol LAN_GetServerPtr. */
static lan_server_info_t *LAN_GetServerPtr(lan_server_source_t source, int32_t serverIndex)
{
    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        if (serverIndex >= 0 && serverIndex < LAN_LOCAL_SERVER_CAPACITY)
            return &cls.localServers[serverIndex];
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        if (serverIndex >= 0 && serverIndex < cls.numGlobalServers)
            return &cls.globalServers[serverIndex];
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        if (serverIndex >= 0 && serverIndex < LAN_FAVORITE_SERVER_CAPACITY)
            return &cls.favoriteServers[serverIndex];
        break;
    }
    return NULL;
}

/* Source: CoDUOMP.exe 0x0041b060..0x0041b091.
 * Name and argument roles: exact same-module Mac symbol LAN_CleanHostname. */
void LAN_CleanHostname(const char *source, char *destination)
{
    char character;

    while ((character = *source) != '\0') {
        /* The CRT callee at 0x0056ce4d tests ctype mask 0x0103 (_ALPHA),
         * so digits and punctuation do not participate in collation. */
        if (coduo_crt_isalpha((unsigned char)character))
            *destination++ = character;
        source++;
    }
    *destination = '\0';
}

/* Source: CoDUOMP.exe 0x0041b0a0..0x0041b108.
 * Name and argument roles: exact same-module Mac symbol LAN_CompareHostname.
 * In strict-stock builds, cleaned names sort first and original spelling
 * breaks normalized ties. Compatibility builds use the visible-name ordering
 * above instead. */
int32_t LAN_CompareHostname(const char *left, const char *right)
{
    char cleanLeft[LAN_SERVER_HOSTNAME_SIZE];
    char cleanRight[LAN_SERVER_HOSTNAME_SIZE];
    int32_t comparison;

    LAN_CleanHostname(left, cleanLeft);
    LAN_CleanHostname(right, cleanRight);
    comparison = Q_stricmp(cleanLeft, cleanRight);
    if (comparison != 0)
        return comparison;
    /* Retail 0x0041b0d6..0x0041b0e7: the inlined Q_stricmp null tests and
     * its 99999-character Q_stricmpn limit. */
    return Q_stricmp(left, right);
}

/* Source: CoDUOMP.exe 0x0041b110..0x0041b230.
 * Evidence: jump table
 * 0x0041b234. Name, signature, and sort-key meanings: exact same-module Mac
 * symbol LAN_CompareServers plus UI command 100 and the UI server columns.
 * In strict-stock builds, every equal primary key falls through to ping, game
 * type, then normalized hostname as deterministic tie breakers. Compatibility
 * builds instead use hostname, ping, maximum players, map name, then game type.
 * Hardware value zero is ordered after nonzero hardware values before optional
 * direction reversal. */
int32_t LAN_CompareServers(lan_server_source_t source,
                           lan_server_sort_key_t sortKey,
                           qboolean sortDescending, int32_t firstServerIndex,
                           int32_t secondServerIndex)
{
    const lan_server_info_t *first;
    const lan_server_info_t *second;
    int32_t comparison;

    first = LAN_GetServerPtr(source, firstServerIndex);
    second = LAN_GetServerPtr(source, secondServerIndex);
    if (!first || !second)
        return 0;

    comparison = 0;
    switch (sortKey) {
    case LAN_SERVER_SORT_PASSWORD:
        comparison = first->passwordRequired - second->passwordRequired;
        if (comparison)
            goto done;
        break;
    case LAN_SERVER_SORT_HARDWARE:
        comparison = first->hardware - second->hardware;
        if (comparison) {
            if (comparison < 0) {
                if (!first->hardware)
                    comparison = 1;
            } else if (!second->hardware) {
                comparison = -1;
            }
            goto done;
        }
        break;
    case LAN_SERVER_SORT_HOSTNAME:
        comparison = LAN_CompareHostname(first->hostName, second->hostName);
        if (comparison)
            goto done;
        break;
    case LAN_SERVER_SORT_MAPNAME:
        comparison = Q_stricmp(first->mapName, second->mapName);
        if (comparison)
            goto done;
        break;
    case LAN_SERVER_SORT_CLIENTS:
        comparison = first->clients - second->clients;
        if (comparison)
            goto done;
        break;
    case LAN_SERVER_SORT_GAMETYPE:
        comparison = Q_stricmp(first->gameType, second->gameType);
        if (comparison)
            goto done;
        break;
    case LAN_SERVER_SORT_PUNKBUSTER:
        comparison = first->punkBuster - second->punkBuster;
        if (comparison)
            goto done;
        break;
    case LAN_SERVER_SORT_MOD:
        comparison = first->mod - second->mod;
        if (comparison)
            goto done;
        break;
    case LAN_SERVER_SORT_PING:
        goto comparePing;
    default:
        goto done;
    }

    /* Retail clears the requested direction before the tie breaks of every
     * key except ping, so those tie breaks are always ascending. Each key
     * tests its own result (0x0041b1e6 shares only the final branch). */
    sortDescending = qfalse;

comparePing:
    comparison = first->ping - second->ping;
    if (!comparison)
        comparison = Q_stricmp(first->gameType, second->gameType);
    if (!comparison)
        comparison = LAN_CompareHostname(first->hostName, second->hostName);

done:
    if (sortDescending)
        return -comparison;
    return comparison;
}

/* Source: CoDUOMP.exe 0x0041b260..0x0041b264.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol LAN_GetPingQueueCount. */
int32_t LAN_GetPingQueueCount(void)
{
    return CL_GetPingQueueCount();
}

/* Source: CoDUOMP.exe 0x0041b270..0x0041b288.
 * Name and bounds: exact same-module Mac symbol LAN_ClearPing. */
void LAN_ClearPing(int32_t pingIndex)
{
    CL_ClearPing(pingIndex);
}

/* Source: CoDUOMP.exe 0x0041b290..0x0041b2a2.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol LAN_GetPing. */
void LAN_GetPing(int32_t pingIndex, char *address, int32_t addressSize,
                 int32_t *pingTime)
{
    CL_GetPing(pingIndex, address, addressSize, pingTime);
}

/* Source: CoDUOMP.exe 0x0041b2b0..0x0041b2e1.
 * Name and output behavior: exact same-module Mac symbol LAN_GetPingInfo. */
void LAN_GetPingInfo(int32_t pingIndex, char *buffer, int32_t bufferSize)
{
    CL_GetPingInfo(pingIndex, buffer, bufferSize);
}

/* Source: CoDUOMP.exe 0x0041b2f0..0x0041b3a0.
 * Name: exact same-module Mac symbol LAN_MarkServerDirty. */
void LAN_MarkServerDirty(lan_server_source_t source, int32_t serverIndex,
                         qboolean dirty)
{
    Com_PumpMessageLoop();

    if (serverIndex == -1) {
        int32_t count = LAN_LOCAL_SERVER_CAPACITY;
        lan_server_info_t *server = NULL;

        switch (source) {
        case LAN_SERVER_SOURCE_LOCAL:
            server = &cls.localServers[0];
            break;
        case LAN_SERVER_SOURCE_GLOBAL:
            server = &cls.globalServers[0];
            count = cls.numGlobalServers;
            break;
        case LAN_SERVER_SOURCE_FAVORITES:
            server = &cls.favoriteServers[0];
            break;
        }
        if (server) {
            for (serverIndex = 0; serverIndex < count; serverIndex++)
                server[serverIndex].dirty = dirty;
        }
    } else {
        switch (source) {
        case LAN_SERVER_SOURCE_LOCAL:
            if (serverIndex >= 0 && serverIndex < LAN_LOCAL_SERVER_CAPACITY)
                cls.localServers[serverIndex].dirty = dirty;
            break;
        case LAN_SERVER_SOURCE_GLOBAL:
            if (serverIndex >= 0 && serverIndex < cls.numGlobalServers)
                cls.globalServers[serverIndex].dirty = dirty;
            break;
        case LAN_SERVER_SOURCE_FAVORITES:
            if (serverIndex >= 0 && serverIndex < LAN_FAVORITE_SERVER_CAPACITY)
                cls.favoriteServers[serverIndex].dirty = dirty;
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x0041b3b0..0x0041b409.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol LAN_ServerIsDirty. */
qboolean LAN_ServerIsDirty(lan_server_source_t source, int32_t serverIndex)
{
    switch (source) {
    case LAN_SERVER_SOURCE_LOCAL:
        if (serverIndex >= 0 && serverIndex < LAN_LOCAL_SERVER_CAPACITY)
            return cls.localServers[serverIndex].dirty;
        break;
    case LAN_SERVER_SOURCE_GLOBAL:
        if (serverIndex >= 0 && serverIndex < cls.numGlobalServers)
            return cls.globalServers[serverIndex].dirty;
        break;
    case LAN_SERVER_SOURCE_FAVORITES:
        if (serverIndex >= 0 && serverIndex < LAN_FAVORITE_SERVER_CAPACITY)
            return cls.favoriteServers[serverIndex].dirty;
        break;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0041b410..0x0041b414.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol LAN_UpdateDirtyPings. */
qboolean LAN_UpdateDirtyPings(lan_server_source_t source)
{
    return CL_UpdateDirtyPings(source);
}

/* Source: CoDUOMP.exe 0x0041b420..0x0041b42b.
 * Evidence: repaired function record.
 * Name and argument roles: exact same-module Mac symbol LAN_GetServerStatus. */
qboolean LAN_GetServerStatus(const char *address, char *status,
                             int32_t statusSize)
{
    return CL_ServerStatus(address, status, statusSize);
}
#endif
