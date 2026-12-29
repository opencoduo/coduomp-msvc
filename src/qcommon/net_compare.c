#ifndef NET_COMPARE_C_DECLS
#define NET_COMPARE_C_DECLS
#include "net_compare.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>


void Com_Printf(const char *format, ...);
#endif /* NET_COMPARE_C_DECLS */

#if !defined(NET_COMPARE_C_PIECE) || NET_COMPARE_C_PIECE == 1
/*
 * Windows CoDUOMP.exe 0x0044dd50 and 0x0044dec0 compare the address bytes
 * with the memcmp intrinsic (REPZ CMPSB), which reduces the first mismatch
 * to -1 or +1.
 */
int32_t NET_CompareBaseAdrSigned(const netadr_t *left,
                                 const netadr_t *right)
{
    if (left->type != right->type) {
        return left->type - right->type;
    }
    if (left->type == NA_LOOPBACK) {
        return 0;
    }
    if (left->type == NA_BOT) {
        return left->port - right->port;
    }
    if (left->type == NA_IP) {
        return memcmp(left->ip, right->ip, sizeof(left->ip));
    }
    if (left->type == NA_IPX) {
        return memcmp(left->ipx, right->ipx, sizeof(left->ipx));
    }

    Com_Printf("NET_CompareBaseAdrSigned: bad address type\n");
    return 0;
}

qboolean NET_CompareBaseAdr(netadr_t left, netadr_t right)
{
    return NET_CompareBaseAdrSigned(&left, &right) == 0;
}
#endif

#if !defined(NET_COMPARE_C_PIECE) || NET_COMPARE_C_PIECE == 2
int32_t NET_CompareAdrSigned(const netadr_t *left,
                             const netadr_t *right)
{
    if (left->type != right->type) {
        return left->type - right->type;
    }
    if (left->type == NA_LOOPBACK) {
        return 0;
    }
    if (left->type == NA_IP) {
        if (left->port != right->port) {
            return left->port - right->port;
        }
        return memcmp(left->ip, right->ip, sizeof(left->ip));
    }
    if (left->type == NA_IPX) {
        if (left->port != right->port) {
            return left->port - right->port;
        }
        return memcmp(left->ipx, right->ipx, sizeof(left->ipx));
    }

    Com_Printf("NET_CompareAdrSigned: bad address type\n");
    return 0;
}

qboolean NET_CompareAdr(netadr_t left, netadr_t right)
{
    return NET_CompareAdrSigned(&left, &right) == 0;
}

qboolean NET_IsLocalAddress(netadr_t address)
{
    return address.type == NA_LOOPBACK || address.type == NA_BOT
               ? qtrue
               : qfalse;
}
#endif
