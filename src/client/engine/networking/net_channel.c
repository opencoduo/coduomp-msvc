#ifndef NET_CHANNEL_C_DECLS
#define NET_CHANNEL_C_DECLS
#include "net_channel.h"
#include "../client/cgame.h"

#include <string.h>
/* Declarations for objects defined in a later piece of this file. */
extern netProfileMode_t net_profileActiveMode;

#endif /* NET_CHANNEL_C_DECLS */

#if !defined(NET_CHANNEL_C_PIECE) || NET_CHANNEL_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00417520..0x00417598.
 * Name and argument roles: exact same-module Mac symbol
 * CL_Netchan_SendOOBPacket. The diagnostic verifies the caller supplied the
 * four-byte -1 connectionless marker; the original still sends malformed data
 * after reporting it. */
void CL_Netchan_SendOOBPacket(netadr_t address, const void *data,
                              int32_t length)
{
    if (*(const int32_t *)data != -1)
        Com_Printf("CL_Netchan_SendOOBPacket used to send non-OOB packet.\n");

    NetProf_PrepProfiling(&clc.netProfile);
    NET_SendPacket(NS_CLIENT, length, data, address);

    if (net_profile->integer != 0) {
        NetProf_PrepProfiling(&clc.netProfile);
        NetProf_AddPacket(&clc.netProfile->send, length, qfalse);
    }
}
#endif

#if !defined(NET_CHANNEL_C_PIECE) || NET_CHANNEL_C_PIECE == 2
/* Network-control cvars populated by Netchan_Init: retail keeps them in the net_chan unit's common group with
 * showpackets, Quake 3's qport 0x0491cd8c and loopbacks, in name-key order (net_profile 0x04927d30, net_lanauthorize,
 * showdrop, net_showprofile 0x04927d3c). NetProf_PrepProfiling maintains the separate active-mode
 * slot. */
cvar_t *net_lanauthorize;
cvar_t *showdrop;
cvar_t *net_showprofile;
cvar_t *qport;

/* Source: CoDUOMP.exe 0x0044d450..0x0044d46f.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol Net_DisplayProfile. */
void Net_DisplayProfile(void)
{
    if (net_profileActiveMode == NET_PROFILE_OFF)
        return;

    if (net_profileActiveMode == NET_PROFILE_CLIENT)
        CL_Netchan_PrintProfileStats(qfalse);
    else
        SV_Netchan_PrintProfileStats(qfalse);
}
#endif
