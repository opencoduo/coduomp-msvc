#ifndef NET_ADDRESS_C_DECLS
#define NET_ADDRESS_C_DECLS


#include "reference_static_assert.h"
#include "net_address.h"
#include "../client/cgame.h"
#include "../server/server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <winsock.h>
#include <wsipx.h>
typedef SOCKET net_socket_handle_t;
#define NET_INVALID_SOCKET_HANDLE INVALID_SOCKET
#define NET_CLOSED_SOCKET_HANDLE ((net_socket_handle_t)0)

enum {
    NET_PLATFORM_SOCKET_COUNT = 2,
    NET_PLATFORM_IP_SOCKET = 0,
    NET_PLATFORM_IPX_SOCKET = 1,
    NET_SOCKS_UDP_HEADER_BYTES = 10,
    NET_PLATFORM_AF_IPX = 6,
    NET_PLATFORM_IPX_PROTOCOL = 1000,
    NET_LOCAL_IP_ADDRESS_COUNT = 16,
    NET_IPV4_ADDRESS_BYTES = 4,
    NET_IPV4_PRIVATE_A_PREFIX = 10,
    NET_IPV4_LOOPBACK_PREFIX = 127,
    NET_IPV4_LINK_LOCAL_PREFIX = 169,
    NET_IPV4_LINK_LOCAL_SECOND_OCTET = 254,
    NET_IPV4_PRIVATE_B_PREFIX = 172,
    NET_IPV4_PRIVATE_B_SECOND_OCTET_MASK = 240,
    NET_IPV4_PRIVATE_B_SECOND_OCTET = 16,
    NET_IPV4_PRIVATE_C_PREFIX = 192,
    NET_IPV4_PRIVATE_C_SECOND_OCTET = 168,
    NET_HOSTNAME_BUFFER_SIZE = 256,
    NET_SOCKET_OPTION_ENABLED = 1,
    NET_SOCKET_NO_PORT = -1,
    NET_PORT_RETRY_COUNT = 10,
    NET_IPV4_OCTET_MASK = 255,
    NET_SOCKS_VERSION = 5,
    NET_SOCKS_AUTH_VERSION = 1,
    NET_SOCKS_METHOD_NO_AUTH = 0,
    NET_SOCKS_METHOD_USERNAME_PASSWORD = 2,
    NET_SOCKS_COMMAND_UDP_ASSOCIATE = 3,
    NET_SOCKS_ADDRESS_IPV4 = 1,
    NET_SOCKS_REPLY_SUCCEEDED = 0,
    NET_SOCKS_CONTROL_BUFFER_BYTES = 64,
    NET_SOCKS_SEND_BUFFER_BYTES = 4096,
    NET_SOCKS_METHOD_REPLY_BYTES = 2,
    NET_SOCKS_AUTH_REPLY_BYTES = 2,
    NET_SOCKS_GREETING_NO_AUTH_BYTES = 3,
    NET_SOCKS_GREETING_AUTH_BYTES = 4,
    NET_SOCKS_AUTH_FIXED_BYTES = 3,
    NET_SOCKS_UDP_REQUEST_BYTES = 10,
    NET_SOCKS_REPLY_HEADER_BYTES = 4,
    NET_SOCKS_IPV4_REPLY_BYTES = 10,
    NET_WINSOCK_VERSION_1_1 = 257
};
           /* original 0x009cf358 */

/* Winsock owns the 14-byte SOCKADDR_IPX layout. The modern Unix targets do
 * not expose AF_IPX, but retaining the typed record keeps address conversion
 * consistent and lets unsupported IPX addresses remain inert there. */
typedef SOCKADDR_IPX net_sockaddr_ipx_t;

typedef union net_socket_address_u {
    struct sockaddr generic;
    struct sockaddr_in ipv4;
    net_sockaddr_ipx_t ipx;
} net_socket_address_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, __alignof(net_sockaddr_ipx_t) == 2,
               "i386 Winsock IPX address alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, offsetof(net_sockaddr_ipx_t, sa_family) == 0x00,
               "i386 Winsock IPX family moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, offsetof(net_sockaddr_ipx_t, sa_netnum) == 0x02,
               "i386 Winsock IPX network moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, sizeof(((net_sockaddr_ipx_t *)0)->sa_netnum) == 0x04,
               "i386 Winsock IPX network extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, offsetof(net_sockaddr_ipx_t, sa_nodenum) == 0x06,
               "i386 Winsock IPX node moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, sizeof(((net_sockaddr_ipx_t *)0)->sa_nodenum) == 0x06,
               "i386 Winsock IPX node extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, offsetof(net_sockaddr_ipx_t, sa_socket) == 0x0c,
               "i386 Winsock IPX socket moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, sizeof(net_sockaddr_ipx_t) == 0x0e,
               "i386 Winsock IPX address size changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, __alignof(net_socket_address_t) == 4,
               "i386 socket-address carrier alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, offsetof(net_socket_address_t, generic) == 0x00,
               "i386 generic socket-address view moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, offsetof(net_socket_address_t, ipv4) == 0x00,
               "i386 IPv4 socket-address view moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, offsetof(net_socket_address_t, ipx) == 0x00,
               "i386 IPX socket-address view moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_networking_net_address, __LINE__, sizeof(net_socket_address_t) == 0x10,
               "i386 socket-address carrier size changed");

/* Source: CoDUOMP.exe 0x0046cc20..0x0046ce84.
 * including
 * imports for sscanf, inet_addr, and gethostbyname.
 * Name: established id networking helper Sys_StringToSockaddr. A 21-byte
 * `xxxxxxxx.xxxxxxxxxxxx` spelling is decoded as four IPX network bytes and
 * six node bytes; every other spelling is resolved as dotted IPv4 or a host
 * name. */
#define DO(src, dest)                       \
    copy[0] = text[src];                    \
    copy[1] = text[(src) + 1];              \
    sscanf(copy, "%x", &val);               \
    socketAddress->ipx.dest = val
#endif /* NET_ADDRESS_C_DECLS */

#if !defined(NET_ADDRESS_C_PIECE) || NET_ADDRESS_C_PIECE == 1
/* Original Win32 networking globals: show-packets cvar 0x0491cd88, network
 * profiler cvar 0x04927d30, loopback queues 0x0491cda0, and client/server
 * profiler pointers 0x04df9698/0x0491cc48 respectively. The client pointer is
 * the clc.netProfile field and the server pointer is the svs.netProfile
 * field. */
cvar_t *showpackets;
cvar_t *net_profile;
loopback_t loopbacks[NET_LOOPBACK_QUEUE_COUNT]; /* 0x0491cda0 */

/* Source: CoDUOMP.exe 0x0044e090..0x0044e13c.
 * Name and argument roles: exact same-module Mac symbol NET_SendPacket. Local
 * addresses are copied into the opposite endpoint's 16-message ring; bad and
 * bot addresses are dropped, and other address types cross the platform
 * Sys_SendPacket boundary. */
void NET_SendPacket(netsrc_t source, int32_t length, const void *data,
                    netadr_t address)
{
    if (showpackets->integer && *(const int32_t *)data == -1)
        Com_Printf("send packet %4i\n", length);

    if (address.type == NA_LOOPBACK) {
        NET_SendLoopPacket(source, length, data);
        return;
    }

    if (address.type == NA_BAD || address.type == NA_BOT)
        return;
    Sys_SendPacket(length, data, address);
}
#endif

#if !defined(NET_ADDRESS_C_PIECE) || NET_ADDRESS_C_PIECE == 2
/* Quake 3 win_net.c file statics. The uninitialized ones are win_net's region-1 .bss (0x009cf2f4..0x009d04ff),
 * laid out by c1 name key; the three explicit-zero flags are region-2 .bss
 * (winsockInitialized 0x0389fdd0, usingSocks 0x0389fdd4, networkingEnabled 0x0389fdd8, declaration order).
 * Retail Windows uses zero for a closed socket. */
static WSADATA winsockdata;
static qboolean winsockInitialized = qfalse;
static qboolean usingSocks = qfalse;
static qboolean networkingEnabled = qfalse;

static cvar_t *net_noudp;
static cvar_t *net_noipx;

static cvar_t *net_socksEnabled;
static cvar_t *net_socksServer;
static cvar_t *net_socksPort;
static cvar_t *net_socksUsername;
static cvar_t *net_socksPassword;
static struct sockaddr_in socksRelayAddr;

static net_socket_handle_t ip_socket;
static net_socket_handle_t socks_socket;
static net_socket_handle_t ipx_socket;

static int32_t numIP;
static uint8_t localIP[NET_LOCAL_IP_ADDRESS_COUNT][NET_IPV4_ADDRESS_BYTES];

static uint8_t socksBuf[NET_SOCKS_SEND_BUFFER_BYTES];

/* Source: CoDUOMP.exe 0x0046c8e0..0x0046ca62.
 * its original
 * dispatch tables at 0x0046ca64..0x0046cb23, and strings at
 * 0x0059fa00..0x0059fca7.
 * Name: established by the socket-error callers and the recovered Linux
 * engine counterpart. The default string really is "NO ERROR", including for
 * unlisted Winsock errors. */
const char *NET_ErrorString(void)
{
    switch (WSAGetLastError()) {
    case WSAEINTR: return "WSAEINTR";
    case WSAEBADF: return "WSAEBADF";
    case WSAEACCES: return "WSAEACCES";
    /* WSAEDISCON third, as in retail literal order 0x0059fc78..0x0059fc84. */
    case WSAEDISCON: return "WSAEDISCON";
    case WSAEFAULT: return "WSAEFAULT";
    case WSAEINVAL: return "WSAEINVAL";
    case WSAEMFILE: return "WSAEMFILE";
    case WSAEWOULDBLOCK: return "WSAEWOULDBLOCK";
    case WSAEINPROGRESS: return "WSAEINPROGRESS";
    case WSAEALREADY: return "WSAEALREADY";
    case WSAENOTSOCK: return "WSAENOTSOCK";
    case WSAEDESTADDRREQ: return "WSAEDESTADDRREQ";
    case WSAEMSGSIZE: return "WSAEMSGSIZE";
    case WSAEPROTOTYPE: return "WSAEPROTOTYPE";
    case WSAENOPROTOOPT: return "WSAENOPROTOOPT";
    case WSAEPROTONOSUPPORT: return "WSAEPROTONOSUPPORT";
    case WSAESOCKTNOSUPPORT: return "WSAESOCKTNOSUPPORT";
    case WSAEOPNOTSUPP: return "WSAEOPNOTSUPP";
    case WSAEPFNOSUPPORT: return "WSAEPFNOSUPPORT";
    case WSAEAFNOSUPPORT: return "WSAEAFNOSUPPORT";
    case WSAEADDRINUSE: return "WSAEADDRINUSE";
    case WSAEADDRNOTAVAIL: return "WSAEADDRNOTAVAIL";
    case WSAENETDOWN: return "WSAENETDOWN";
    case WSAENETUNREACH: return "WSAENETUNREACH";
    case WSAENETRESET: return "WSAENETRESET";
    case WSAECONNABORTED:
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        return "WSWSAECONNABORTEDAEINTR";
    case WSAECONNRESET: return "WSAECONNRESET";
    case WSAENOBUFS: return "WSAENOBUFS";
    case WSAEISCONN: return "WSAEISCONN";
    case WSAENOTCONN: return "WSAENOTCONN";
    case WSAESHUTDOWN: return "WSAESHUTDOWN";
    case WSAETOOMANYREFS: return "WSAETOOMANYREFS";
    case WSAETIMEDOUT: return "WSAETIMEDOUT";
    case WSAECONNREFUSED: return "WSAECONNREFUSED";
    case WSAELOOP: return "WSAELOOP";
    case WSAENAMETOOLONG: return "WSAENAMETOOLONG";
    case WSAEHOSTDOWN: return "WSAEHOSTDOWN";
    case WSASYSNOTREADY: return "WSASYSNOTREADY";
    case WSAVERNOTSUPPORTED: return "WSAVERNOTSUPPORTED";
    case WSANOTINITIALISED: return "WSANOTINITIALISED";
    case WSAHOST_NOT_FOUND: return "WSAHOST_NOT_FOUND";
    case WSATRY_AGAIN: return "WSATRY_AGAIN";
    case WSANO_RECOVERY: return "WSANO_RECOVERY";
    case WSANO_DATA: return "WSANO_DATA";
    default: return "NO ERROR";
    }
}

/* Source: CoDUOMP.exe 0x0046cb30..0x0046cbc9.
 * Name: established id networking helper NetadrToSockadr. The original
 * accepts IPv4/IPX broadcast and unicast addresses and clears the full
 * 16-byte destination before selecting a representation. */
static void NetadrToSockadr(const netadr_t *address,
                            net_socket_address_t *socketAddress)
{
    memset(socketAddress, 0, sizeof(*socketAddress));

    if (address->type == NA_BROADCAST) {
        socketAddress->ipv4.sin_family = AF_INET;
        socketAddress->ipv4.sin_port = address->port;
        socketAddress->ipv4.sin_addr.s_addr = INADDR_BROADCAST;
    } else if (address->type == NA_IP) {
        socketAddress->ipv4.sin_family = AF_INET;
        memcpy(&socketAddress->ipv4.sin_addr, address->ip, sizeof(address->ip));
        socketAddress->ipv4.sin_port = address->port;
    } else if (address->type == NA_IPX) {
        socketAddress->ipx.sa_family = NET_PLATFORM_AF_IPX;
        memcpy(socketAddress->ipx.sa_netnum, address->ipx, sizeof(socketAddress->ipx.sa_netnum));
        memcpy(socketAddress->ipx.sa_nodenum, &address->ipx[sizeof(socketAddress->ipx.sa_netnum)],
               sizeof(socketAddress->ipx.sa_nodenum));
        socketAddress->ipx.sa_socket = address->port;
    } else if (address->type == NA_BROADCAST_IPX) {
        socketAddress->ipx.sa_family = NET_PLATFORM_AF_IPX;
        memset(socketAddress->ipx.sa_netnum, 0, sizeof(socketAddress->ipx.sa_netnum));
        memset(socketAddress->ipx.sa_nodenum, UINT8_MAX, sizeof(socketAddress->ipx.sa_nodenum));
        socketAddress->ipx.sa_socket = address->port;
    }
}

/* Source: CoDUOMP.exe 0x0046cbd0..0x0046cc1e.
 * Name: established id networking helper SockadrToNetadr. As in the
 * executable, fields not belonging to the selected address family are left
 * untouched. */
static void SockadrToNetadr(const net_socket_address_t *socketAddress,
                            netadr_t *address)
{
    if (socketAddress->generic.sa_family == AF_INET) {
        address->type = NA_IP;
        memcpy(address->ip, &socketAddress->ipv4.sin_addr,
               sizeof(address->ip));
        address->port = socketAddress->ipv4.sin_port;
    } else if (socketAddress->ipx.sa_family == NET_PLATFORM_AF_IPX) {
        address->type = NA_IPX;
        memcpy(&address->ipx[0], socketAddress->ipx.sa_netnum, 4);
        memcpy(&address->ipx[4], socketAddress->ipx.sa_nodenum, 6);
        address->port = socketAddress->ipx.sa_socket;
    }
}

static qboolean Sys_StringToSockaddr(
    const char *text, net_socket_address_t *socketAddress)
{
    enum {
        NET_IPX_TEXT_LENGTH = 21,
        NET_IPX_NETWORK_SEPARATOR_OFFSET = 8
    };
    struct hostent *h;
    int32_t val;
    int firstChar;
    char copy[MAX_STRING_CHARS];

    memset(socketAddress, 0, sizeof(*socketAddress));

    if (strlen(text) == NET_IPX_TEXT_LENGTH && text[NET_IPX_NETWORK_SEPARATOR_OFFSET] == '.') {
        socketAddress->ipx.sa_family = NET_PLATFORM_AF_IPX;
        socketAddress->ipx.sa_socket = 0;
        copy[2] = 0;
        DO(0, sa_netnum[0]);
        DO(2, sa_netnum[1]);
        DO(4, sa_netnum[2]);
        DO(6, sa_netnum[3]);
        DO(9, sa_nodenum[0]);
        DO(11, sa_nodenum[1]);
        DO(13, sa_nodenum[2]);
        DO(15, sa_nodenum[3]);
        DO(17, sa_nodenum[4]);
        DO(19, sa_nodenum[5]);
    } else {
        socketAddress->ipv4.sin_family = AF_INET;
        socketAddress->ipv4.sin_port = 0;

        firstChar = text[0];
        if (firstChar >= '0' && firstChar <= '9') {
            socketAddress->ipv4.sin_addr.s_addr = inet_addr(text);
        } else {
            h = gethostbyname(text);
            if (!h)
                return qfalse;
            socketAddress->ipv4.sin_addr.s_addr = *(int32_t *)h->h_addr_list[0];
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x0046ce90..0x0046ced5.
 * Name and signature: established id networking boundary Sys_StringToAdr.
 * It is exactly sockaddr resolution followed by the typed address conversion. */
qboolean Sys_StringToAdr(const char *name, netadr_t *address)
{
    net_socket_address_t socketAddress;
    if (Sys_StringToSockaddr(name, &socketAddress) == qfalse)
        return qfalse;

    SockadrToNetadr(&socketAddress, address);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0046cee0..0x0046d0ec.
 * Winsock import
 * identities, and the exact same-module Mac symbol Sys_GetPacket.
 * The Windows routine polls the IPv4 and IPX sockets in that order, unwraps
 * the ten-byte SOCKS5 UDP relay prefix, drops packets that exactly fill the
 * receive buffer, and otherwise returns one packet per call. */
qboolean Sys_GetPacket(netadr_t *address, msg_t *message)
{
    int32_t ret;
    net_socket_address_t from;
    int32_t fromlen;
    net_socket_handle_t socketHandle;
    int32_t protocol;
    int32_t error;

    for (protocol = 0; protocol < NET_PLATFORM_SOCKET_COUNT; protocol++) {
        if (protocol == NET_PLATFORM_IP_SOCKET)
            socketHandle = ip_socket;
        else
            socketHandle = ipx_socket;

        if (!socketHandle)
            continue;

        fromlen = sizeof(from);
        ret = recvfrom(socketHandle, (char *)message->data, message->maxsize, 0, &from.generic, &fromlen);
        if (ret == SOCKET_ERROR) {
            error = WSAGetLastError();

            if (error == WSAEWOULDBLOCK || error == WSAECONNRESET)
                continue;
            Com_Printf("NET_GetPacket: %s\n", NET_ErrorString());
            continue;
        }

        if (socketHandle == ip_socket)
            memset(from.ipv4.sin_zero, 0, sizeof(from.ipv4.sin_zero));

        if (usingSocks && socketHandle == ip_socket && memcmp(&from, &socksRelayAddr, fromlen) == 0) {
            if (ret < NET_SOCKS_UDP_HEADER_BYTES || message->data[0] != 0 || message->data[1] != 0 ||
                message->data[2] != 0 || message->data[3] != NET_SOCKS_ADDRESS_IPV4) {
                continue;
            }
            address->type = NA_IP;
            address->ip[0] = message->data[4];
            address->ip[1] = message->data[5];
            address->ip[2] = message->data[6];
            address->ip[3] = message->data[7];
            address->port = *(uint16_t *)&message->data[8];
            message->readcount = NET_SOCKS_UDP_HEADER_BYTES;
        } else {
            SockadrToNetadr(&from, address);
            message->readcount = 0;
        }

        if (ret == message->maxsize) {
            Com_Printf("Oversize packet from %s\n", NET_AdrToString(*address));
            continue;
        }

        message->cursize = ret;
        return qtrue;
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x0046d0f0..0x0046d22f.
 * Name and three-argument interface: established id networking boundary and
 * the call at 0x0044e132. The source endpoint selector is intentionally not
 * part of this platform call. SOCKS5 UDP relay traffic receives the original
 * ten-byte header before being sent to the configured relay. */
void Sys_SendPacket(int32_t length, const void *data, netadr_t address)
{
    int32_t ret;
    net_socket_address_t socketAddress;
    net_socket_handle_t socketHandle;
    int32_t error;

    if (address.type == NA_BROADCAST || address.type == NA_IP) {
        socketHandle = ip_socket;
    } else if (address.type == NA_IPX) {
        socketHandle = ipx_socket;
    } else if (address.type == NA_BROADCAST_IPX) {
        socketHandle = ipx_socket;
    } else {
        Com_Error(ERR_FATAL, "\x15Sys_SendPacket: bad address type");
        return;
    }

    if (!socketHandle)
        return;

    NetadrToSockadr(&address, &socketAddress);

    if (usingSocks && address.type == NA_IP) {
        socksBuf[0] = 0;
        socksBuf[1] = 0;
        socksBuf[2] = 0;
        socksBuf[3] = 1;
        memcpy(&socksBuf[4], &socketAddress.ipv4.sin_addr, sizeof(socketAddress.ipv4.sin_addr));
        memcpy(&socksBuf[8], &socketAddress.ipv4.sin_port, sizeof(socketAddress.ipv4.sin_port));
        memcpy(&socksBuf[NET_SOCKS_UDP_HEADER_BYTES], data, length);
        ret = sendto(socketHandle, (const char *)socksBuf, length + NET_SOCKS_UDP_HEADER_BYTES, 0,
                     (const struct sockaddr *)&socksRelayAddr, sizeof(socksRelayAddr));
    } else {
        ret = sendto(socketHandle, (const char *)data, length, 0, &socketAddress.generic, sizeof(socketAddress));
    }

    if (ret == SOCKET_ERROR) {
        error = WSAGetLastError();

        if (error == WSAEWOULDBLOCK)
            return;

        if (error == WSAEADDRNOTAVAIL && (address.type == NA_BROADCAST || address.type == NA_BROADCAST_IPX))
            return;

        Com_Printf("Sys_SendPacket: %s\n", NET_ErrorString());
    }
}

/* Source: CoDUOMP.exe 0x0046d230..0x0046d2b0.
 * Role and signature: same platform helper as the recovered Linux engine's
 * Sys_SendPacketByName. It resolves the textual host, installs the caller's
 * network-order port, then crosses the ordinary three-argument send boundary. */
void Sys_SendPacketByName(const char *name, uint16_t port, int32_t length, const void *data)
{
    netadr_t address;

    address.type = NA_IP;
    if (!Sys_StringToAdr(name, &address))
        return;

    address.port = htons(port);
    Sys_SendPacket(length, data, address);
}

/* Source: CoDUOMP.exe 0x0046d2c0..0x0046d360.
 * Name: exact same-module Mac symbol Sys_IsLANAddress. Besides loopback and
 * IPX, the Windows executable treats NA_BOT as local, recognizes RFC1918,
 * loopback, and IPv4 link-local prefixes, then compares the first three
 * octets against the discovered local-interface table. */
qboolean Sys_IsLANAddress(netadr_t address)
{
    int32_t index;

    if (address.type == NA_LOOPBACK)
        return qtrue;
    if (address.type == NA_BOT)
        return qtrue;
    if (address.type == NA_IPX)
        return qtrue;
    if (address.type != NA_IP)
        return qfalse;

    if (address.ip[0] == NET_IPV4_PRIVATE_A_PREFIX)
        return qtrue;
    if (address.ip[0] == NET_IPV4_LOOPBACK_PREFIX)
        return qtrue;
    if (address.ip[0] == NET_IPV4_LINK_LOCAL_PREFIX && address.ip[1] == NET_IPV4_LINK_LOCAL_SECOND_OCTET)
        return qtrue;
    if (address.ip[0] == NET_IPV4_PRIVATE_B_PREFIX && (address.ip[1] & NET_IPV4_PRIVATE_B_SECOND_OCTET_MASK) == NET_IPV4_PRIVATE_B_SECOND_OCTET)
        return qtrue;
    if (address.ip[0] == NET_IPV4_PRIVATE_C_PREFIX && address.ip[1] == NET_IPV4_PRIVATE_C_SECOND_OCTET)
        return qtrue;

    for (index = 0;
         index < numIP; ++index) {
        if (address.ip[0] == localIP[index][0] &&
            address.ip[1] == localIP[index][1] &&
            address.ip[2] == localIP[index][2]) {
            return qtrue;
        }
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0046d370..0x0046d3bc.
 * Name: exact same-module Mac symbol Sys_ShowIP. */
void Sys_ShowIP(void)
{
    int32_t index;

    for (index = 0;
         index < numIP; ++index) {
        Com_Printf(
            "IP: %i.%i.%i.%i\n",
            localIP[index][0],
            localIP[index][1],
            localIP[index][2],
            localIP[index][3]);
    }
}

/* Source: CoDUOMP.exe 0x0046d3c0..0x0046d551.
 * and its
 * Winsock imports for socket, ioctlsocket, setsockopt, bind, and closesocket.
 * Role name: established id networking helper Sys_OpenIPSocket. As in the
 * executable, failures before bind return without closing the newly created
 * socket; bind failure closes it. */
static net_socket_handle_t Sys_OpenIPSocket(
    const char *netInterface, int32_t port)
{
    net_socket_handle_t newsocket;
    net_socket_address_t address;
    u_long _true = qtrue;
    int32_t i = NET_SOCKET_OPTION_ENABLED;
    int32_t err;

    if (netInterface)
        Com_Printf("Opening IP socket: %s:%i\n", netInterface, port);
    else
        Com_Printf("Opening IP socket: localhost:%i\n", port);

    if ((newsocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == INVALID_SOCKET) {
        err = WSAGetLastError();
        if (err != WSAEAFNOSUPPORT)
            Com_Printf("WARNING: UDP_OpenSocket: socket: %s\n", NET_ErrorString());
        return NET_CLOSED_SOCKET_HANDLE;
    }

    if (ioctlsocket(newsocket, FIONBIO, &_true) == SOCKET_ERROR) {
        Com_Printf("WARNING: UDP_OpenSocket: ioctl FIONBIO: %s\n", NET_ErrorString());
        return NET_CLOSED_SOCKET_HANDLE;
    }

    if (setsockopt(newsocket, SOL_SOCKET, SO_BROADCAST, (char *)&i, sizeof(i)) == SOCKET_ERROR) {
        Com_Printf("WARNING: UDP_OpenSocket: setsockopt SO_BROADCAST: %s\n", NET_ErrorString());
        return NET_CLOSED_SOCKET_HANDLE;
    }

    if (!netInterface || !netInterface[0] || !Q_stricmp(netInterface, "localhost"))
        address.ipv4.sin_addr.s_addr = INADDR_ANY;
    else
        Sys_StringToSockaddr(netInterface, &address);

    if (port == NET_SOCKET_NO_PORT)
        address.ipv4.sin_port = 0;
    else
        address.ipv4.sin_port = htons((short)port);

    address.ipv4.sin_family = AF_INET;

    if (bind(newsocket, (void *)&address, sizeof(address)) == SOCKET_ERROR) {
        Com_Printf("WARNING: UDP_OpenSocket: bind: %s\n", NET_ErrorString());
        closesocket(newsocket);
        return NET_CLOSED_SOCKET_HANDLE;
    }

    return newsocket;
}

/* Source: CoDUOMP.exe 0x0046d560..0x0046d986.
 * Winsock
 * socket/connect/send/recv imports, and the exact embedded SOCKS diagnostics.
 * Role name: established id networking helper NET_OpenSocks. This is a
 * SOCKS5 TCP negotiation for a UDP ASSOCIATE relay, with optional RFC 1929
 * username/password authentication. */
static void NET_OpenSocks(int32_t port)
{
    struct sockaddr_in address;
    int32_t err;
    struct hostent *h;
    int32_t len;
    qboolean rfc1929;
    uint8_t buf[64];

    usingSocks = qfalse;

    Com_Printf("Opening connection to SOCKS server.\n");

    if ((socks_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) == INVALID_SOCKET) {
        err = WSAGetLastError();
        Com_Printf("WARNING: NET_OpenSocks: socket: %s\n", NET_ErrorString());
        return;
    }

    h = gethostbyname(net_socksServer->string);
    if (h == NULL) {
        err = WSAGetLastError();
        Com_Printf("WARNING: NET_OpenSocks: gethostbyname: %s\n", NET_ErrorString());
        return;
    }
    if (h->h_addrtype != AF_INET) {
        Com_Printf("WARNING: NET_OpenSocks: gethostbyname: address type was not AF_INET\n");
        return;
    }
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = *(int32_t *)h->h_addr_list[0];
    address.sin_port = htons((short)net_socksPort->integer);

    if (connect(socks_socket, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR) {
        err = WSAGetLastError();
        Com_Printf("NET_OpenSocks: connect: %s\n", NET_ErrorString());
        return;
    }

    /* send socks authentication handshake */
    if (*net_socksUsername->string || *net_socksPassword->string)
        rfc1929 = qtrue;
    else
        rfc1929 = qfalse;

    buf[0] = NET_SOCKS_VERSION;
    if (rfc1929) {
        buf[1] = 2;
        len = 4;
    } else {
        buf[1] = 1;
        len = 3;
    }
    buf[2] = NET_SOCKS_METHOD_NO_AUTH;
    if (rfc1929)
        buf[2] = NET_SOCKS_METHOD_USERNAME_PASSWORD;
    if (send(socks_socket, (char *)buf, len, 0) == SOCKET_ERROR) {
        err = WSAGetLastError();
        Com_Printf("NET_OpenSocks: send: %s\n", NET_ErrorString());
        return;
    }

    /* get the response */
    len = recv(socks_socket, (char *)buf, sizeof(buf), 0);
    if (len == SOCKET_ERROR) {
        err = WSAGetLastError();
        Com_Printf("NET_OpenSocks: recv: %s\n", NET_ErrorString());
        return;
    }
    if (len != 2 || buf[0] != NET_SOCKS_VERSION) {
        Com_Printf("NET_OpenSocks: bad response\n");
        return;
    }
    switch (buf[1]) {
    case NET_SOCKS_METHOD_NO_AUTH:
        break;
    case NET_SOCKS_METHOD_USERNAME_PASSWORD:
        break;
    default:
        Com_Printf("NET_OpenSocks: request denied\n");
        return;
    }

    /* do username/password authentication if needed */
    if (buf[1] == NET_SOCKS_METHOD_USERNAME_PASSWORD) {
        int32_t ulen;
        int32_t plen;

        ulen = strlen(net_socksUsername->string);
        plen = strlen(net_socksPassword->string);

        buf[0] = 1;
        buf[1] = ulen;
        if (ulen)
            memcpy(&buf[2], net_socksUsername->string, ulen);
        buf[2 + ulen] = plen;
        if (plen)
            memcpy(&buf[3 + ulen], net_socksPassword->string, plen);

        if (send(socks_socket, (char *)buf, 3 + ulen + plen, 0) == SOCKET_ERROR) {
            err = WSAGetLastError();
            Com_Printf("NET_OpenSocks: send: %s\n", NET_ErrorString());
            return;
        }

        len = recv(socks_socket, (char *)buf, sizeof(buf), 0);
        if (len == SOCKET_ERROR) {
            err = WSAGetLastError();
            Com_Printf("NET_OpenSocks: recv: %s\n", NET_ErrorString());
            return;
        }
        if (len != 2 || buf[0] != 1) {
            Com_Printf("NET_OpenSocks: bad response\n");
            return;
        }
        if (buf[1] != 0) {
            Com_Printf("NET_OpenSocks: authentication failed\n");
            return;
        }
    }

    /* send the UDP associate request */
    buf[0] = NET_SOCKS_VERSION;
    buf[1] = 3;
    buf[2] = 0;
    buf[3] = NET_SOCKS_ADDRESS_IPV4;
    *(int32_t *)&buf[4] = INADDR_ANY;
    *(int16_t *)&buf[8] = htons((short)port);
    /* Retail 0x0046d86b..0x0046d882 reports a failed UDP-associate send and
     * still reads the response (no return). */
    if (send(socks_socket, (char *)buf, NET_SOCKS_UDP_HEADER_BYTES, 0) == SOCKET_ERROR) {
        err = WSAGetLastError();
        Com_Printf("NET_OpenSocks: send: %s\n", NET_ErrorString());
    }

    /* get the response */
    len = recv(socks_socket, (char *)buf, sizeof(buf), 0);
    if (len == SOCKET_ERROR) {
        err = WSAGetLastError();
        Com_Printf("NET_OpenSocks: recv: %s\n", NET_ErrorString());
        return;
    }
    if (len < 2 || buf[0] != NET_SOCKS_VERSION) {
        Com_Printf("NET_OpenSocks: bad response\n");
        return;
    }
    /* check completion code */
    if (buf[1] != 0) {
        Com_Printf("NET_OpenSocks: request denied: %i\n", buf[1]);
        return;
    }
    if (buf[3] != NET_SOCKS_ADDRESS_IPV4) {
        Com_Printf("NET_OpenSocks: relay address is not IPV4: %i\n", buf[3]);
        return;
    }
    socksRelayAddr.sin_family = AF_INET;
    socksRelayAddr.sin_addr.s_addr = *(int32_t *)&buf[4];
    socksRelayAddr.sin_port = *(int16_t *)&buf[8];
    memset(socksRelayAddr.sin_zero, 0, sizeof(socksRelayAddr.sin_zero));

    usingSocks = qtrue;
}

/* Source: CoDUOMP.exe 0x0046d990..0x0046dae1.
 * and its
 * gethostname/gethostbyname/ntohl imports.
 * Role name: established id networking helper Sys_GetLocalIP. It prints the
 * canonical host and every alias, then retains at most sixteen IPv4
 * addresses for the first-three-octet LAN comparison. */
static void Sys_GetLocalIP(void)
{
    char hostname[NET_HOSTNAME_BUFFER_SIZE];
    struct hostent *hostInfo;
    int32_t error;
    char *p;
    int32_t ip;
    int32_t n;

    if (gethostname(hostname, NET_HOSTNAME_BUFFER_SIZE) == SOCKET_ERROR) {
        error = WSAGetLastError();
        return;
    }

    hostInfo = gethostbyname(hostname);
    if (!hostInfo) {
        error = WSAGetLastError();
        return;
    }

    Com_Printf("Hostname: %s\n", hostInfo->h_name);
    n = 0;
    while ((p = hostInfo->h_aliases[n++]) != NULL)
        Com_Printf("Alias: %s\n", p);

    if (hostInfo->h_addrtype != AF_INET)
        return;

    numIP = 0;
    while ((p = hostInfo->h_addr_list[numIP]) != NULL &&
           numIP < NET_LOCAL_IP_ADDRESS_COUNT) {
        ip = ntohl(*(int32_t *)p);
        localIP[numIP][0] = p[0];
        localIP[numIP][1] = p[1];
        localIP[numIP][2] = p[2];
        localIP[numIP][3] = p[3];
        Com_Printf("IP: %i.%i.%i.%i\n", (ip >> 24) & NET_IPV4_OCTET_MASK, (ip >> 16) & NET_IPV4_OCTET_MASK,
                   (ip >> 8) & NET_IPV4_OCTET_MASK, ip & NET_IPV4_OCTET_MASK);
        numIP++;
    }
}

/* Source: CoDUOMP.exe 0x0046daf0..0x0046db9a.
 * Role name: established id networking helper NET_OpenIP. The Windows client
 * tries ten consecutive ports, updates net_port after the first success,
 * optionally opens the configured SOCKS relay, then discovers local IPv4
 * addresses. Unlike the recovered Linux server, exhausting the port range
 * only prints a warning. */
static void NET_OpenIP(void)
{
    cvar_t *ip;
    int32_t port;
    int32_t i;

    ip = Cvar_Get("net_ip", "localhost", CVAR_LATCH);
    port = Cvar_Get("net_port", va("%i", NET_DEFAULT_PORT), CVAR_LATCH)->integer;

    for (i = 0; i < NET_PORT_RETRY_COUNT; i++) {
        ip_socket = Sys_OpenIPSocket(ip->string, port + i);
        if (ip_socket) {
            Cvar_SetValue("net_port", port + i);
            if (net_socksEnabled->integer)
                NET_OpenSocks(port + i);
            Sys_GetLocalIP();
            return;
        }
    }
    Com_Printf("WARNING: Couldn't allocate IP port\n");
}

/* Source: CoDUOMP.exe 0x0046dba0..0x0046dcdf.
 * and the
 * socket/ioctl/setsockopt/bind imports.
 * Role name: established id networking helper Sys_OpenIPXSocket. The
 * original bind length proves that SOCKADDR_IPX is fourteen bytes even
 * though generic socket-address scratch storage is sixteen bytes. */
static net_socket_handle_t Sys_OpenIPXSocket(int32_t port)
{
    net_socket_handle_t newsocket;
    net_sockaddr_ipx_t address;
    u_long _true = NET_SOCKET_OPTION_ENABLED;
    int32_t err;

    if ((newsocket = socket(NET_PLATFORM_AF_IPX, SOCK_DGRAM, NET_PLATFORM_IPX_PROTOCOL)) == NET_INVALID_SOCKET_HANDLE) {
        err = WSAGetLastError();
        if (err != WSAEAFNOSUPPORT)
            Com_Printf("WARNING: IPX_Socket: socket: %s\n", NET_ErrorString());
        return NET_CLOSED_SOCKET_HANDLE;
    }

    if (ioctlsocket(newsocket, FIONBIO, &_true) == SOCKET_ERROR) {
        Com_Printf("WARNING: IPX_Socket: ioctl FIONBIO: %s\n", NET_ErrorString());
        return NET_CLOSED_SOCKET_HANDLE;
    }

    if (setsockopt(newsocket, SOL_SOCKET, SO_BROADCAST, (char *)&_true, sizeof(_true)) == SOCKET_ERROR) {
        Com_Printf("WARNING: IPX_Socket: setsockopt SO_BROADCAST: %s\n", NET_ErrorString());
        return NET_CLOSED_SOCKET_HANDLE;
    }

    address.sa_family = NET_PLATFORM_AF_IPX;
    memset(address.sa_netnum, 0, sizeof(address.sa_netnum));
    memset(address.sa_nodenum, 0, sizeof(address.sa_nodenum));
    if (port == NET_SOCKET_NO_PORT)
        address.sa_socket = 0;
    else
        address.sa_socket = htons((short)port);

    if (bind(newsocket, (void *)&address, sizeof(address)) == SOCKET_ERROR) {
        Com_Printf("WARNING: IPX_Socket: bind: %s\n", NET_ErrorString());
        closesocket(newsocket);
        return NET_CLOSED_SOCKET_HANDLE;
    }

    return newsocket;
}

/* Source: CoDUOMP.exe 0x0046dce0..0x0046dd11.
 * Evidence: repaired function record.
 * Role name: established id networking helper NET_OpenIPX. */
static void NET_OpenIPX(void)
{
    cvar_t *const netPort = Cvar_Get(
        "net_port", va("%i", NET_DEFAULT_PORT), CVAR_LATCH);
    ipx_socket = Sys_OpenIPXSocket(netPort->integer);
}

/* Source: CoDUOMP.exe 0x0046dd20..0x0046de68.
 * Evidence: the seven
 * exact cvar strings/defaults in .rdata.
 * Role name: established id networking helper NET_GetCvars. Its return value
 * reports whether any previously registered network cvar was modified before
 * the pointers are refreshed. */
static qboolean NET_GetCvars(void)
{
    qboolean modified = qfalse;

    if (net_noudp != NULL && net_noudp->modified != qfalse)
        modified = qtrue;
    net_noudp = Cvar_Get(
        "net_noudp", "0", CVAR_ARCHIVE | CVAR_LATCH);

    if (net_noipx != NULL && net_noipx->modified != qfalse)
        modified = qtrue;
    net_noipx = Cvar_Get(
        "net_noipx", "0", CVAR_ARCHIVE | CVAR_LATCH);

    if (net_socksEnabled != NULL &&
        net_socksEnabled->modified != qfalse) {
        modified = qtrue;
    }
    net_socksEnabled = Cvar_Get(
        "net_socksEnabled", "0", CVAR_ARCHIVE | CVAR_LATCH);

    if (net_socksServer != NULL &&
        net_socksServer->modified != qfalse) {
        modified = qtrue;
    }
    net_socksServer = Cvar_Get(
        "net_socksServer", "", CVAR_ARCHIVE | CVAR_LATCH);

    if (net_socksPort != NULL &&
        net_socksPort->modified != qfalse) {
        modified = qtrue;
    }
    net_socksPort = Cvar_Get(
        "net_socksPort", "1080", CVAR_ARCHIVE | CVAR_LATCH);

    if (net_socksUsername != NULL &&
        net_socksUsername->modified != qfalse) {
        modified = qtrue;
    }
    net_socksUsername = Cvar_Get(
        "net_socksUsername", "", CVAR_ARCHIVE | CVAR_LATCH);

    if (net_socksPassword != NULL &&
        net_socksPassword->modified != qfalse) {
        modified = qtrue;
    }
    net_socksPassword = Cvar_Get(
        "net_socksPassword", "", CVAR_ARCHIVE | CVAR_LATCH);

    return modified;
}

/* Source: CoDUOMP.exe 0x0046de70..0x0046df57.
 * Role name: established id networking helper NET_Config. Enabling opens
 * only protocols not disabled by their cvars; modified cvars restart an
 * already-enabled network stack, while disabling closes every live socket. */
void NET_Config(qboolean enableNetworking)
{
    qboolean modified;
    qboolean stop;
    qboolean start;

    modified = NET_GetCvars();

    if (net_noudp->integer && net_noipx->integer)
        enableNetworking = qfalse;

    if (enableNetworking == networkingEnabled && !modified)
        return;

    if (enableNetworking == networkingEnabled) {
        if (enableNetworking) {
            stop = qtrue;
            start = qtrue;
        } else {
            stop = qfalse;
            start = qfalse;
        }
    } else {
        if (enableNetworking) {
            stop = qfalse;
            start = qtrue;
        } else {
            stop = qtrue;
            start = qfalse;
        }
        networkingEnabled = enableNetworking;
    }

    if (stop) {
        if (ip_socket && ip_socket != NET_INVALID_SOCKET_HANDLE) {
            closesocket(ip_socket);
            ip_socket = NET_CLOSED_SOCKET_HANDLE;
        }
        if (socks_socket && socks_socket != NET_INVALID_SOCKET_HANDLE) {
            closesocket(socks_socket);
            socks_socket = NET_CLOSED_SOCKET_HANDLE;
        }
        if (ipx_socket && ipx_socket != NET_INVALID_SOCKET_HANDLE) {
            closesocket(ipx_socket);
            ipx_socket = NET_CLOSED_SOCKET_HANDLE;
        }
    }

    if (start) {
        if (!net_noudp->integer)
            NET_OpenIP();
        if (!net_noipx->integer)
            NET_OpenIPX();
    }
}

/* Source: CoDUOMP.exe 0x0046df60..0x0046dfa7.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol Sys_InitNetworking. */
void Sys_InitNetworking(void)
{
    const int32_t result = WSAStartup(
        NET_WINSOCK_VERSION_1_1, &winsockdata);
    if (result != 0) {
        Com_Printf(
            "WARNING: Winsock initialization failed, returned %d\n",
            result);
        return;
    }

    winsockInitialized = qtrue;
    Com_Printf("Winsock Initialized\n");
    (void)NET_GetCvars();
    NET_Config(qtrue);
}

/* Source: CoDUOMP.exe 0x0046dfb0..0x0046dfcf.
 * Evidence: repaired executable-gap function record.
 * Name: exact same-module Mac symbol Sys_ShutdownNetworking. */
void Sys_ShutdownNetworking(void)
{
    if (winsockInitialized == qfalse)
        return;

    NET_Config(qfalse);
    (void)WSACleanup();
    winsockInitialized = qfalse;
}

/* Source: CoDUOMP.exe 0x0046dfd0..0x0046dfd7.
 * Evidence: executable-gap function record
 * and the Win32 Sleep
 * import. Name: exact same-module Mac symbol NET_Sleep. MSVC's whole-program
 * register allocation carries the sole argument in EAX in this unused retail
 * wrapper. */
void NET_Sleep(int32_t milliseconds)
{
    Sleep((DWORD)milliseconds);
}

/* Source: CoDUOMP.exe 0x0046dfe0..0x0046dfe9; an identical retained body at
 * 0x0046be00..0x0046be09 is the address registered by Sys_Init.
 * Evidence: both executable bodies.
 * Role name: established id networking command NET_Restart_f. */
void NET_Restart_f(void)
{
    NET_Config(networkingEnabled);
}

#undef DO
#endif
