#ifndef NET_TEXT_C_DECLS
#define NET_TEXT_C_DECLS
#include "net_text.h"

#include "com_sprintf.h"
#include "q_endian.h"
#include "q_string.h"
#include "qcommon_limits.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#endif /* NET_TEXT_C_DECLS */

#if !defined(NET_TEXT_C_PIECE) || NET_TEXT_C_PIECE == 1
/* CoDUOMP.exe 0x009b7fe0 and coduo_lnxded 0x0828aea0.  Linux's
 * NET_BaseAdrToString is an additional consumer of this same static-return
 * storage; retaining one shared object preserves that overwrite behavior. A file static: net_chan's
 * region-1 .bss. */
static char com_netadrString[NET_ADDRESS_STRING_SIZE];

/*
 * The original address formatters agree on the three address-class paths,
 * 64-byte static return buffer, byte promotion, signed host-order port, and
 * exact format strings:
 *
 *   CoDUOMP.exe   0x0044dde0..0x0044deb0
 *   coduo_lnxded  0x080848f8..0x080849fd
 */
const char *NET_AdrToString(netadr_t address)
{
    int16_t port;

    if (address.type == NA_LOOPBACK) {
        Com_sprintf(com_netadrString, sizeof(com_netadrString), "loopback");
    } else if (address.type == NA_IP) {
        port = BigShort((int16_t)address.port);
        Com_sprintf(com_netadrString, sizeof(com_netadrString),
                    "%i.%i.%i.%i:%i", address.ip[0], address.ip[1],
                    address.ip[2], address.ip[3], port);
    } else {
        port = BigShort((int16_t)address.port);
        Com_sprintf(com_netadrString, sizeof(com_netadrString),
                    "%02x%02x%02x%02x.%02x%02x%02x%02x%02x%02x:%i",
                    address.ipx[0], address.ipx[1], address.ipx[2],
                    address.ipx[3], address.ipx[4], address.ipx[5],
                    address.ipx[6], address.ipx[7], address.ipx[8],
                    address.ipx[9], port);
    }

    return com_netadrString;
}
#endif

#if !defined(NET_TEXT_C_PIECE) || NET_TEXT_C_PIECE == 2
/*
 * CoDUOMP.exe 0x0044e420..0x0044e547 (/GS, string on the stack, address in
 * EBX under LTCG, Sys_StringToAdr inlined); coduo_lnxded 0x08084fc8.  Quake
 * III shape: strstr(base, ":") and one BigShort call per port arm.
 */
qboolean NET_StringToAdr(const char *s, netadr_t *a)
{
    char base[MAX_STRING_CHARS];
    char *port;

    if (!strcmp(s, "localhost")) {
        memset(a, 0, sizeof(*a));
        a->type = NA_LOOPBACK;
        return qtrue;
    }

    // look for a port number
    Q_strncpyz(base, s, sizeof(base));
    port = strstr(base, ":");
    if (port) {
        *port = 0;
        port++;
    }

    if (!Sys_StringToAdr(base, a)) {
        a->type = NA_BAD;
        return qfalse;
    }

    // inet_addr returns this if out of range
    if (a->ip[0] == 255 && a->ip[1] == 255 && a->ip[2] == 255 && a->ip[3] == 255) {
        a->type = NA_BAD;
        return qfalse;
    }

    if (port)
        a->port = BigShort((short)atoi(port));
    else
        a->port = BigShort(NET_DEFAULT_PORT);

    return qtrue;
}
#endif
