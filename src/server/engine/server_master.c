#include "server_master.h"

#include "qcommon/game_module_abi_types.h"
#include "qcommon/net_text.h"
#include "qcommon/q_endian.h"
#include "qcommon/qcommon_runtime_types.h"
#include "server_packet.h"
#include "qcommon/vm_runtime.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

enum {
    SERVER_MASTER_DEDICATED_MODE = 2,
    SERVER_MASTER_HEARTBEAT_INTERVAL_MSEC = 180000,
    SERVER_MASTER_STATUS_INTERVAL_MSEC = 600000,
    SERVER_MASTER_PORT = 20610
};

extern serverStatic_t svs;
extern cvar_t *dedicated;
extern vm_t *sv_gameVM;

void Com_Printf(const char *format, ...);

#define MASTER_SERVER_NAME "coduomaster.activision.com"


/*
 * Complete server-master address, heartbeat, shutdown, and score-query
 * cluster shared by the Windows client engine and Linux dedicated engine:
 *
 * Function                         Windows       Linux
 * SV_MasterAddress                 0x00460f40    0x0809308f
 * SV_MasterHeartbeat               0x00461000    0x08093159
 * SV_MasterGameCompleteStatus      0x004610d0    0x0809324a
 * SV_MasterShutdown                0x00461130    0x080932ab
 * SV_GetClientScore                0x00461150    0x080932c9
 *
 * The operations, intervals, state gates, address cache, packet arguments,
 * VM command, and client-index calculation agree. The supporting Mac client
 * exports these same canonical names. Linux's prior formatted master-name
 * diagnostics were reconstruction artifacts: its rodata and call arguments
 * use the same fixed strings as Windows.
 */

netadr_t *SV_MasterAddress(void)
{
    /* This cache is separate from the remote-console and authorization addresses stored in serverStatic_t:
     * CoDUOMP.exe 0x009cd930 (sv_main region 1, after SV_ExpandNewlines' string) and coduo_lnxded 0x0829f1c0.
     * Function-local as Quake 3 SV_MasterHeartbeat's `adr`. */
    static netadr_t adr;

    if (adr.type != NA_BOT) {
        return &adr;
    }

    Com_Printf("Resolving %s\n", MASTER_SERVER_NAME);
    if (NET_StringToAdr(MASTER_SERVER_NAME, &adr) == qfalse) {
        Com_Printf("Couldn't resolve address: coduomaster.activision.com\n");
        return &adr;
    }

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (strstr(":", MASTER_SERVER_NAME) == NULL) {
        adr.port =
            (uint16_t)BigShort((int16_t)SERVER_MASTER_PORT);
    }

    Com_Printf(
        "coduomaster.activision.com resolved to %i.%i.%i.%i:%i\n",
        adr.ip[0], adr.ip[1],
        adr.ip[2], adr.ip[3],
        BigShort((int16_t)adr.port));
    return &adr;
}

void SV_MasterHeartbeat(const char *heartbeat)
{
    if (dedicated == NULL ||
        dedicated->integer != SERVER_MASTER_DEDICATED_MODE) {
        return;
    }

    if (svs.realTime >= svs.nextHeartbeatTime) {
        netadr_t *address;

        svs.nextHeartbeatTime =
            svs.realTime + SERVER_MASTER_HEARTBEAT_INTERVAL_MSEC;
        address = SV_MasterAddress();
        if (address->type != NA_BAD) {
            Com_Printf(
                "Sending heartbeat to coduomaster.activision.com\n");
            NET_OutOfBandPrint(NS_SERVER, *address, "heartbeat %s\n",
                               heartbeat);
        }
    }

    if (svs.realTime >= svs.nextStatusResponseTime) {
        netadr_t *address;

        svs.nextStatusResponseTime =
            svs.realTime + SERVER_MASTER_STATUS_INTERVAL_MSEC;
        address = SV_MasterAddress();
        if (address->type != NA_BAD) {
            SVC_Status(*address);
        }
    }
}

void SV_MasterGameCompleteStatus(void)
{
    netadr_t *address;

    if (dedicated == NULL ||
        dedicated->integer != SERVER_MASTER_DEDICATED_MODE) {
        return;
    }

    address = SV_MasterAddress();
    if (address->type != NA_BAD) {
        Com_Printf(
            "Sending gameCompleteStatus to coduomaster.activision.com\n");
        SVC_GameCompleteStatus(*address);
    }
}

void SV_MasterShutdown(void)
{
    svs.nextHeartbeatTime = INT32_MIN;
    SV_MasterHeartbeat("flatline");
}

int32_t SV_GetClientScore(client_t *client)
{
    if (sv_gameVM) {
        return VM_Call(sv_gameVM, GAME_GET_CLIENT_SCORE, client - svs.clients);
    }
    return 0;
}
