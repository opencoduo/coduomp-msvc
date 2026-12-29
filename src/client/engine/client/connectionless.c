#ifndef CONNECTIONLESS_C_DECLS
#define CONNECTIONLESS_C_DECLS
#include "server_browser.h"

#include "cgame.h"
#include "console.h"
#include "../platform/crt_boundary.h"
#include "qcommon/q_string.h"
#include "../system_platform.h"
#include "../ui/ui_client_state.h"
#include "../platform/pbsdk.h"

#include <stdlib.h>
#include <string.h>
           /* original 0x04958060 */

enum {
    CL_CHALLENGE_IMMEDIATE_RESEND_TIME = -99999,
    CL_CONNECTED_IMMEDIATE_SEND_TIME = -9999,
    CL_AUTOUPDATE_SERVER_COUNT = 5,
    CL_AUTOUPDATE_SERVER_PORT = 28960,
    CL_GETSERVERS_RESPONSE_PREFIX_LENGTH = 18,
    CL_NEEDCDKEY_PREFIX_LENGTH = 9
};
#endif /* CONNECTIONLESS_C_DECLS */

#if !defined(CONNECTIONLESS_C_PIECE) || CONNECTIONLESS_C_PIECE == 1
/* Original Win32 clientConnection_t at 0x04dc8860..0x04df969b. */
clientConnection_t clc;

/* Autoupdate connection state. CL_CheckAutoUpdate resolves the address and
 * sets the latch at 0x04e19964; the connect response compares that address and
 * the cl_updateavailable control before setting the update-session flag. */
qboolean autoupdateChecked;       /* original 0x04e19964 */
qboolean autoupdateStarted;                   /* original 0x0495806c */
/* Source: CoDUOMP.exe 0x00412880..0x004131a6.
 * Name and arguments: exact same-module Mac symbol CL_ConnectionlessPacket.
 * PB_ packets go to the PunkBuster server ('S', '2', 'I' after the prefix)
 * or client glue before normal parsing. */
void CL_ConnectionlessPacket(netadr_t address, msg_t *message,
                             int32_t packetTime)
{
    const char *packetText;
    const char *command;

    /* Mac 0x11ac50 calls these three; retail inlines them (0x0041288b..
     * 0x004128c3, the -1 header read only advancing readcount). */
    MSG_BeginReading(message);
    MSG_ReadLong(message);
    CL_Netchan_AddOOBProfilePacket(message->cursize);

    if (!strnicmp((char *)message->data + sizeof(int32_t), "PB_", 3)) {
        if (message->data[7] == 'S' || message->data[7] == '2' || message->data[7] == 'I')
            PbSvAddEvent(PB_EV_PACKET, PB_ALL_CLIENTS, message->cursize - sizeof(int32_t), (char *)message->data + sizeof(int32_t));
        else
            PbClAddEvent(PB_EV_PACKET, message->cursize - sizeof(int32_t), (char *)message->data + sizeof(int32_t));
        return;
    }

    packetText = MSG_ReadStringLine(message);
    Cmd_TokenizeString(packetText);
    command = Cmd_Argv(0);

    Com_DPrintf("CL packet %s: %s\n", NET_AdrToString(address), command);

    if (Q_stricmp(command, "challengeResponse") == 0) {
        if (cls.state != CA_CONNECTING) {
            Com_Printf(
                "Unwanted challenge response received.  Ignored.\n");
            return;
        }

        clc.challenge = coduo_crt_atoi(Cmd_Argv(1));
        if (Cmd_Argc() > 2)
            clc.onlyVisibleClients = coduo_crt_atoi(Cmd_Argv(2));
        else
            clc.onlyVisibleClients = qfalse;
        cls.state = CA_CHALLENGING;
        clc.connectPacketCount = 0;
        clc.connectTime = CL_CHALLENGE_IMMEDIATE_RESEND_TIME;
        clc.serverAddress = address;
        Com_DPrintf("challenge: %d\n", clc.challenge);
        return;
    }

    if (Q_stricmp(command, "connectResponse") == 0) {
        if (cls.state >= CA_CONNECTED) {
            Com_Printf("Dup connect received.  Ignored.\n");
            return;
        }
        if (cls.state != CA_CHALLENGING) {
            Com_Printf(
                "connectResponse packet while not connecting.  Ignored.\n");
            return;
        }
        if (NET_CompareBaseAdr(address, clc.serverAddress) == qfalse) {
            Com_Printf(
                "connectResponse from a different address.  Ignored.\n");
            /* NET_AdrToString uses one static buffer. Retail evaluates the
             * arguments right to left: the server address first, its
             * pointer pushed before the received address is formatted
             * (0x00412c10..0x00412c3e). */
            Com_Printf("%s should have been %s\n", NET_AdrToString(address),
                       NET_AdrToString(clc.serverAddress));
            return;
        }

        if (autoupdateChecked != qfalse &&
            NET_CompareAdr(cls.autoUpdateServer, clc.serverAddress) !=
                qfalse &&
            cl_updateavailable->integer != 0) {
            autoupdateStarted = qtrue;
        }

        /* Quake 3 passes the qport cvar value straight to Netchan_Setup (retail 0x00412ce8 `call __ftol` feeds the
         * argument push; Mac 0x116780+0x354 `fctiwz` likewise); a named local here renumbers the inlined
         * Q_strncmp copies' spill slots. */
        Netchan_Setup(NS_CLIENT, &clc.netchan, address, Cvar_VariableValue("net_qport"));
        cls.state = CA_CONNECTED;
        clc.lastPacketTime = cls.realTime;
        clc.lastPacketSentTime = CL_CONNECTED_IMMEDIATE_SEND_TIME;
        return;
    }

    if (Q_stricmp(command, "infoResponse") == 0) {
        CL_ServerInfoPacket(address, message, packetTime);
        return;
    }
    if (Q_stricmp(command, "statusResponse") == 0) {
        CL_ServerStatusResponse(address, message);
        return;
    }
    if (Q_stricmp(command, "disconnect") == 0) {
        CL_DisconnectPacket(address);
        return;
    }
    if (Q_stricmp(command, "echo") == 0) {
        NET_OutOfBandPrint(NS_CLIENT, address, "%s", Cmd_Argv(1));
        return;
    }
    if (Q_stricmp(command, "keyAuthorize") == 0)
        return;
    if (Q_stricmp(command, "motd") == 0) {
        CL_MotdPacket(address);
        return;
    }
    if (Q_stricmp(command, "print") == 0) {
        const char *text = MSG_ReadBigString(message);
        Q_strncpyz(clc.serverMessage, text, sizeof(clc.serverMessage));
        Com_PrintMessage(CON_DEST_MINICONSOLE, text);
        return;
    }
    if (Q_stricmp(command, "error") == 0) {
        const char *errorText;
        const char *localizedError;
        if (cls.state == CA_DISCONNECTED ||
            NET_CompareBaseAdr(address, clc.serverAddress) == qfalse) {
            return;
        }

        errorText = MSG_ReadBigString(message);
        localizedError =
            SEH_LocalizeTextMessage(
                errorText, "server error", LOCMSG_SAFE);
        Com_Error(ERR_DROP, "%s", localizedError);
        return;
    }
    if (Q_stricmp(command, "updateResponse") == 0) {
        CL_UpdateInfoPacket(address);
        return;
    }
    if (!Q_strncmp(command, "getserversResponse", CL_GETSERVERS_RESPONSE_PREFIX_LENGTH)) {
        CL_ServersResponsePacket(address, message);
        return;
    }
    if (!Q_strncmp(command, "needcdkey", CL_NEEDCDKEY_PREFIX_LENGTH)) {
        Q_strncpyz(clc.serverMessage, "EXE_AWAITINGCDKEYAUTH", sizeof(clc.serverMessage));
        (void)SEH_LocalizeTextMessage("EXE_AWAITINGCDKEYAUTH", "need cd key message", LOCMSG_SAFE);
        Com_Printf("%s\n", clc.serverMessage);
        CL_RequestAuthorization();
        return;
    }
    if (Q_stricmp(command, "loadingnewmap") == 0) {
        const char *mapName;
        const char *gameType;
        if (NET_CompareBaseAdr(address, clc.serverAddress) == qfalse)
            return;

        mapName = va("%s", MSG_ReadStringLine(message));
        gameType = MSG_ReadStringLine(message);
        CL_SetupForNewServerMap(mapName, gameType);
        return;
    }

    Com_DPrintf("Unknown connectionless packet command.\n");
}
#endif

#if !defined(CONNECTIONLESS_C_PIECE) || CONNECTIONLESS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00413cc0..0x00413e61.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_CheckAutoUpdate. The first pass retains only hostnames that resolve, then
 * a randomized start and cyclic fallback choose the server used for the
 * connectionless version query. */
void CL_CheckAutoUpdate(void)
{
    const char *resolvedServerNames[CL_AUTOUPDATE_SERVER_COUNT];
    int32_t resolvedServerCount = 0;
    netadr_t resolvedAddress;
    int32_t serverIndex;
    int32_t firstServer;

    if (autoupdateChecked != qfalse)
        return;

    coduo_crt_srand(Com_Milliseconds());

    for (serverIndex = 0;
         serverIndex < CL_AUTOUPDATE_SERVER_COUNT;
         ++serverIndex) {
        if (NET_StringToAdr(cls.autoUpdateServerNames[serverIndex],
                            &resolvedAddress) != qfalse) {
            resolvedServerNames[resolvedServerCount++] =
                cls.autoUpdateServerNames[serverIndex];
        }
    }

    if (resolvedServerCount == 0) {
        Com_DPrintf(
            "Couldn't resolve an AutoUpdate Server address.\n");
        autoupdateChecked = qtrue;
        return;
    }

    firstServer =
        coduo_crt_randrange(0, resolvedServerCount);
    Com_DPrintf("Resolving AutoUpdate Server... ");

    if (NET_StringToAdr(resolvedServerNames[firstServer],
                        &cls.autoUpdateServer) == qfalse) {
        int32_t fallbackOffset;
        Com_DPrintf(
            "\nCouldn't resolve first address, trying others... ");

        for (fallbackOffset = 1;
             fallbackOffset < resolvedServerCount;
             ++fallbackOffset) {
            const int32_t resolvedIndex =
                (firstServer + fallbackOffset) % resolvedServerCount;
            if (NET_StringToAdr(resolvedServerNames[resolvedIndex],
                                &cls.autoUpdateServer) != qfalse) {
                Com_DPrintf("\nAlternate server address resolved... ");
                break;
            }
        }

        if (fallbackOffset == resolvedServerCount) {
            Com_DPrintf("\nFailed to resolve any Auto-update servers.\n");
            autoupdateChecked = qtrue;
            return;
        }
    }

    cls.autoUpdateServer.port =
        (uint16_t)BigShort((int16_t)CL_AUTOUPDATE_SERVER_PORT);
    Com_DPrintf("%i.%i.%i.%i:%i\n",
                cls.autoUpdateServer.ip[0],
                cls.autoUpdateServer.ip[1],
                cls.autoUpdateServer.ip[2],
                cls.autoUpdateServer.ip[3],
                (int32_t)BigShort(
                    (int16_t)cls.autoUpdateServer.port));

    NET_OutOfBandPrint(NS_CLIENT, cls.autoUpdateServer,
                       "getUpdateInfo \"%s\" \"%s\"\n",
                       "1.51", "win-x86");
    autoupdateChecked = qtrue;
}

/* Source: CoDUOMP.exe 0x00413e70..0x00413ee8.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_GetAutoUpdate. The Windows optimizer inlines Sys_OpenURL here; the Mac
 * body expresses the original source boundary directly as
 * Sys_OpenURL(cl_updatefiles->string, qtrue). */
void CL_GetAutoUpdate(void)
{
    if (autoupdateChecked == qfalse)
        return;
    if (!strlen(cl_updatefiles->string))
        return;

    Sys_OpenURL(cl_updatefiles->string, qtrue);
}
#endif

#if !defined(CONNECTIONLESS_C_PIECE) || CONNECTIONLESS_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00415a50..0x00415be8.
 * Name and by-value address argument: exact same-module Mac symbol
 * CL_UpdateInfoPacket. The original byte copies around NET_CompareAdr are the
 * i386 calling convention's two by-value netadr_t arguments, not independent
 * address fragments. */
void CL_UpdateInfoPacket(netadr_t address)
{
    if (cls.autoUpdateServer.type == NA_BAD) {
        Com_DPrintf(
            "CL_UpdateInfoPacket:  Auto-Updater has bad address\n");
        return;
    }

    Com_DPrintf(
        "Auto-Updater resolved to %i.%i.%i.%i:%i\n",
        cls.autoUpdateServer.ip[0],
        cls.autoUpdateServer.ip[1],
        cls.autoUpdateServer.ip[2],
        cls.autoUpdateServer.ip[3],
        (int32_t)BigShort(
            (int16_t)cls.autoUpdateServer.port));

    if (NET_CompareAdr(address, cls.autoUpdateServer) == qfalse) {
        Com_DPrintf(
            "CL_UpdateInfoPacket:  Received packet from "
            "%i.%i.%i.%i:%i\n",
            address.ip[0], address.ip[1],
            address.ip[2], address.ip[3],
            (int32_t)BigShort((int16_t)address.port));
        return;
    }

    (void)Cvar_Set(
        "cl_updateavailable", Cmd_Argv(1));
    if (cl_updateavailable->string == NULL ||
        Q_stricmp(cl_updateavailable->string, "1") != 0) {
        return;
    }

    (void)Cvar_Set(
        "cl_updatefiles", Cmd_Argv(2));
    (void)Cvar_Set(
        "cl_updateversion", Cmd_Argv(3));
    (void)Cvar_Set(
        "cl_updateoldversion", "1.51");
}
#endif
