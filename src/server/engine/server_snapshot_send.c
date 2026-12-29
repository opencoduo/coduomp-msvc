#ifndef SERVER_SNAPSHOT_SEND_C_DECLS
#define SERVER_SNAPSHOT_SEND_C_DECLS
#include "server_snapshot_send.h"

#include "qcommon/huffman.h"
#include "qcommon/msg_delta.h"
#include "qcommon/net_text.h"
#include "qcommon/q_cvar.h"
#include "server_commands.h"
#include "server_client_message.h"
#include "server_download.h"
#include "server_game_data.h"
#include "server_netchan.h"
#include "server_snapshot_archive.h"

#include <stdint.h>
#include <string.h>

extern serverStatic_t svs;
extern cvar_t *sv_maxRate;
extern cvar_t *sv_maxclients;
extern cvar_t *sv_padPackets;
extern cvar_t *sv_showAverageBPS;

void Com_DPrintf(const char *format, ...);
void Com_Printf(const char *format, ...);
qboolean Sys_IsLANAddress(netadr_t address);
#ifndef SV_SNAPSHOT_ENTITY_NUMBER_BITS
#define SV_SNAPSHOT_ENTITY_NUMBER_BITS 10
#endif
#ifndef SV_SNAPSHOT_ENTITY_END_NUMBER
#define SV_SNAPSHOT_ENTITY_END_NUMBER (MAX_GENTITIES - 1)
#endif
enum {
    SV_PACKET_END_SORT_KEY = 9999,
    SV_SNAPSHOT_MAX_DELTA_FRAMES =
        SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 4,
    SV_SNAPSHOT_NO_DELTA = 0,
    SV_SNAPSHOT_RATE_DELAYED_FLAG = 1,
    SV_SNAPSHOT_NOT_ACTIVE_FLAG = 2,
    SV_SNAPSHOT_PAD_BYTE = 1,
    SV_RATE_MAX_ACCOUNTED_MESSAGE_BYTES = 1500,
    SV_RATE_MINIMUM_BYTES_PER_SECOND = 1000,
    SV_RATE_PACKET_OVERHEAD_BYTES = 48,
    SV_RATE_MILLISECONDS_PER_SECOND = 1000,
    SV_MESSAGE_ACKNOWLEDGEMENT_BYTES = sizeof(int32_t),
    SV_CONNECTING_CLIENT_MIN_SNAPSHOT_MSEC = 1000
};
#endif /* SERVER_SNAPSHOT_SEND_C_DECLS */

#if !defined(SERVER_SNAPSHOT_SEND_C_PIECE) || SERVER_SNAPSHOT_SEND_C_PIECE == 1
/* Original 0x04907ab0..0x04907b68. SV_SendClientMessages shifts the two
 * 20-frame bandwidth histories and maintains their diagnostic maxima and
 * compression-ratio average when sv_showAverageBPS is enabled. The original
 * executable resets and samples sv.ubpsTotalBytes but has no
 * direct instruction that increments it. */

/*
 * Complete server snapshot-delta, compression, rate-scheduling, and delivery
 * subsystem shared by the Windows client engine and Linux dedicated engine:
 *
 * Function                    Windows       Linux
 * SV_EmitPacketEntities       0x00464000    0x080963b4
 * SV_EmitPacketClients        0x00464170    0x08096527
 * SV_WriteSnapshotToClient    0x00464390    0x08096673
 * SV_RateMsec                 0x00465d40    0x0809899f
 * SV_SendMessageToClient      0x00465da0    0x08098a23
 * SV_SendClientSnapshot       0x00465f40    0x08098c23
 * SV_SendClientMessages       0x00466bd0    0x08099a2c
 *
 * The supporting Mac client exports the same canonical names. The common
 * implementation retains the Windows operation graph where the two i386
 * compilers merely chose different spill patterns; those are not authored
 * platform behaviors.
 */

/* Source: CoDUOMP.exe 0x00464000..0x0046416e.
 * Name: exact same-module Mac symbol SV_EmitPacketEntities. The old and new
 * rings are sorted by entity number, so one merge walk emits unchanged,
 * introduced, and removed entities without serializing the ring order. */
void SV_EmitPacketEntities(int32_t oldNumEntities,
                           int32_t oldFirstEntity,
                           int32_t newNumEntities,
                           int32_t newFirstEntity,
                           msg_t *message)
{
    const entityState_t *oldEntity;
    const entityState_t *newEntity;
    int32_t oldIndex;
    int32_t newIndex;
    int32_t oldEntityNum;
    int32_t newEntityNum;

    newEntity = NULL;
    oldEntity = NULL;
    newIndex = 0;
    oldIndex = 0;
    while (newIndex < newNumEntities || oldIndex < oldNumEntities) {
        if (newIndex >= newNumEntities) {
            newEntityNum = SV_PACKET_END_SORT_KEY;
        } else {
            newEntity = &svs.entityStateSnapshots[(newFirstEntity + newIndex) % svs.numEntityStateSnapshots];
            newEntityNum = newEntity->number;
        }

        if (oldIndex >= oldNumEntities) {
            oldEntityNum = SV_PACKET_END_SORT_KEY;
        } else {
            oldEntity = &svs.entityStateSnapshots[(oldFirstEntity + oldIndex) % svs.numEntityStateSnapshots];
            oldEntityNum = oldEntity->number;
        }

        if (newEntityNum == oldEntityNum) {
            MSG_WriteDeltaEntity(message, oldEntity, newEntity, qfalse);
            oldIndex++;
            newIndex++;
            continue;
        }

        if (newEntityNum < oldEntityNum) {
            MSG_WriteDeltaEntity(message, &sv.svEntities[newEntityNum].baseline.state, newEntity, qtrue);
            newIndex++;
            continue;
        }

        if (newEntityNum > oldEntityNum) {
            MSG_WriteDeltaEntity(message, oldEntity, NULL, qtrue);
            oldIndex++;
            continue;
        }
    }

    MSG_WriteBits(message, SV_SNAPSHOT_ENTITY_END_NUMBER,
                  SV_SNAPSHOT_ENTITY_NUMBER_BITS);
}

/* Source: CoDUOMP.exe 0x00464170..0x0046438d.
 * Name: exact same-module Mac symbol SV_EmitPacketClients. The compiler
 * inlines MSG_WriteDeltaClient, including its zero baseline and force bit;
 * the maintained call preserves those proven semantics. */
void SV_EmitPacketClients(int32_t oldNumClients,
                          int32_t oldFirstClient,
                          int32_t newNumClients,
                          int32_t newFirstClient,
                          msg_t *message)
{
    const clientState_t *oldClient;
    const clientState_t *newClient;
    int32_t oldIndex;
    int32_t newIndex;
    int32_t oldClientNum;
    int32_t newClientNum;

    newClient = NULL;
    oldClient = NULL;
    newIndex = 0;
    oldIndex = 0;
    while (newIndex < newNumClients || oldIndex < oldNumClients) {
        if (newIndex >= newNumClients) {
            newClientNum = SV_PACKET_END_SORT_KEY;
        } else {
            newClient = &svs.clientSnapshots[(newFirstClient + newIndex) % svs.numClientSnapshots];
            newClientNum = newClient->clientNum;
        }

        if (oldIndex >= oldNumClients) {
            oldClientNum = SV_PACKET_END_SORT_KEY;
        } else {
            oldClient = &svs.clientSnapshots[(oldFirstClient + oldIndex) % svs.numClientSnapshots];
            oldClientNum = oldClient->clientNum;
        }

        if (newClientNum == oldClientNum) {
            MSG_WriteDeltaClient(message, oldClient, newClient, qfalse);
            oldIndex++;
            newIndex++;
            continue;
        }

        if (newClientNum < oldClientNum) {
            MSG_WriteDeltaClient(message, NULL, newClient, qtrue);
            newIndex++;
            continue;
        }

        if (newClientNum > oldClientNum) {
            MSG_WriteDeltaClient(message, oldClient, NULL, qtrue);
            oldIndex++;
            continue;
        }
    }

    MSG_WriteBit0(message);
}

/* Source: CoDUOMP.exe 0x00464390..0x00464578.
 * Name: exact same-module Mac symbol SV_WriteSnapshotToClient. A requested
 * delta is usable only while its frame and entity-ring entries both remain
 * live; otherwise the client receives a full player-state/entity snapshot. */
void SV_WriteSnapshotToClient(client_t *client, msg_t *message)
{
    int32_t snapshotFlags;
    int32_t oldNumEntities;
    int32_t oldFirstEntity;
    int32_t oldNumClients;
    int32_t oldFirstClient;
    int32_t padIndex;

    clientSnapshot_t *newFrame;
    clientSnapshot_t *oldFrame;
    int32_t deltaFrame;

    /* this is the snapshot we are creating */
    newFrame = &client->snapshotFrames[client->netchan.outgoingSequence & (SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 1)];

    /* try to use a previous frame as the source for delta compressing the snapshot */
    if (client->deltaMessage <= 0 || client->state != CS_ACTIVE) {
        /* client is asking for a retransmit */
        oldFrame = NULL;
        deltaFrame = SV_SNAPSHOT_NO_DELTA;
    } else if (client->netchan.outgoingSequence - client->deltaMessage >= SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 3) {
        /* client hasn't gotten a good message through in a long time */
        Com_DPrintf("%s: Delta request from out of date packet.\n", client->name);
        oldFrame = NULL;
        deltaFrame = SV_SNAPSHOT_NO_DELTA;
    } else {
        /* we have a valid snapshot to delta from */
        oldFrame = &client->snapshotFrames[client->deltaMessage & (SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 1)];
        deltaFrame = client->netchan.outgoingSequence - client->deltaMessage;

        /* the snapshot's entities may still have rolled off the buffer, though */
        if (oldFrame->firstEntity < svs.nextEntityStateSnapshot - svs.numEntityStateSnapshots) {
            Com_DPrintf("%s: Delta request from out of date entities.\n", client->name);
            oldFrame = NULL;
            deltaFrame = SV_SNAPSHOT_NO_DELTA;
        }
    }

    MSG_WriteByte(message, SERVER_SVC_SNAPSHOT);
    MSG_WriteLong(message, svs.time);
    MSG_WriteByte(message, deltaFrame);

    snapshotFlags = svs.snapFlagServerBit;
    if (client->rateDelayed) {
        snapshotFlags |= SV_SNAPSHOT_RATE_DELAYED_FLAG;
    }

    if (client->state == CS_ACTIVE) {
        client->sendAsActive = qtrue;
    } else if (client->state != CS_ZOMBIE) {
        client->sendAsActive = qfalse;
    }
    if (!client->sendAsActive) {
        snapshotFlags |= SV_SNAPSHOT_NOT_ACTIVE_FLAG;
    }
    MSG_WriteByte(message, snapshotFlags);

    if (oldFrame != NULL) {
        MSG_WriteDeltaPlayerstate(message, &oldFrame->playerState,
                                  &newFrame->playerState);
        oldNumEntities = oldFrame->numEntities;
        oldFirstEntity = oldFrame->firstEntity;
        oldNumClients = oldFrame->numClients;
        oldFirstClient = oldFrame->firstClient;
    } else {
        MSG_WriteDeltaPlayerstate(message, NULL, &newFrame->playerState);
        oldNumEntities = 0;
        oldFirstEntity = 0;
        oldNumClients = 0;
        oldFirstClient = 0;
    }

    SV_EmitPacketEntities(oldNumEntities, oldFirstEntity,
                          newFrame->numEntities, newFrame->firstEntity,
                          message);
    SV_EmitPacketClients(oldNumClients, oldFirstClient,
                         newFrame->numClients, newFrame->firstClient,
                         message);

    // padding for rate debugging
    if (sv_padPackets->integer) {
        for (padIndex = 0; padIndex < sv_padPackets->integer; padIndex++) {
            MSG_WriteByte(message, SV_SNAPSHOT_PAD_BYTE);
        }
    }
}
#endif

#if !defined(SERVER_SNAPSHOT_SEND_C_PIECE) || SERVER_SNAPSHOT_SEND_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00465d40..0x00465d9d.
 * Name: exact same-module Mac symbol SV_RateMsec. The 48-byte addition is
 * packet overhead charged by the original rate scheduler, not message data.
 * Linux spells the same expression as messageSize*1000 + 48000. */
int32_t SV_RateMsec(client_t *client, int32_t messageSize)
{
    int32_t rate;

    if (messageSize > SV_RATE_MAX_ACCOUNTED_MESSAGE_BYTES)
        messageSize = SV_RATE_MAX_ACCOUNTED_MESSAGE_BYTES;

    rate = client->rate;
    if (sv_maxRate->integer != 0) {
        if (sv_maxRate->integer <
            SV_RATE_MINIMUM_BYTES_PER_SECOND) {
            (void)Cvar_Set(
                "sv_MaxRate", "1000");
        }
        if (sv_maxRate->integer < rate)
            rate = sv_maxRate->integer;
    }

    return
        ((messageSize + SV_RATE_PACKET_OVERHEAD_BYTES) *
         SV_RATE_MILLISECONDS_PER_SECOND) /
        rate;
}

/* Source: CoDUOMP.exe 0x00465da0..0x00465f3c.
 * Name: exact same-module Mac symbol SV_SendMessageToClient. The leading
 * acknowledgement dword remains uncompressed; the encoded/compressed packet
 * size is the value charged to rate scheduling and bandwidth accounting.
 * Windows's 0x8004 stack probe includes its four-byte security cookie: both
 * originals expose exactly MAX_MSGLEN bytes of packet storage here. */
void SV_SendMessageToClient(msg_t *message, client_t *client)
{
    uint8_t packetData[MAX_MSGLEN];
    int32_t packetSize;
    int32_t rateMsec;

    memcpy(
        packetData, message->data,
        SV_MESSAGE_ACKNOWLEDGEMENT_BYTES);
    packetSize = MSG_WriteBitsCompress(
            message->data + SV_MESSAGE_ACKNOWLEDGEMENT_BYTES,
            packetData + SV_MESSAGE_ACKNOWLEDGEMENT_BYTES,
            message->cursize - SV_MESSAGE_ACKNOWLEDGEMENT_BYTES) +
        SV_MESSAGE_ACKNOWLEDGEMENT_BYTES;

    if (client->deferredDropReason != NULL) {
        SV_DropClient(client, client->deferredDropReason);
    }

    client->snapshotFrames[client->netchan.outgoingSequence & (SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 1)].messageSize =
        packetSize;
    client->snapshotFrames[client->netchan.outgoingSequence & (SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 1)].messageSentTime =
        svs.realTime;
    client->snapshotFrames[client->netchan.outgoingSequence & (SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 1)]
        .messageAcknowledgedTime = -1;

    SV_Netchan_Transmit(client, packetData, packetSize);

    if (client->netchan.remoteAddress.type == NA_LOOPBACK ||
        Sys_IsLANAddress(client->netchan.remoteAddress) != qfalse) {
        client->nextSnapshotTime = svs.realTime - 1;
        return;
    }

    rateMsec = SV_RateMsec(client, packetSize);
    if (rateMsec < client->snapshotMsec) {
        rateMsec = client->snapshotMsec;
        client->rateDelayed = qfalse;
    } else {
        client->rateDelayed = qtrue;
    }

    client->nextSnapshotTime =
        svs.realTime + rateMsec;
    if (client->state != CS_ACTIVE &&
        client->download.fileName[0] == '\0' &&
        client->nextSnapshotTime <
            svs.realTime +
                SV_CONNECTING_CLIENT_MIN_SNAPSHOT_MSEC) {
        client->nextSnapshotTime =
            svs.realTime +
                SV_CONNECTING_CLIENT_MIN_SNAPSHOT_MSEC;
    }

    sv.bpsTotalBytes += packetSize;
}

/* Source: CoDUOMP.exe 0x00465f40..0x0046615a.
 * Name: exact same-module Mac symbol SV_SendClientSnapshot. Active and zombie
 * clients build snapshot state and append reliable commands; zombie clients
 * deliberately skip download traffic. If the first message overflows, the
 * original retries with only the reliable-command overflow limiter before
 * disconnecting a client whose reduced message still does not fit. */
void SV_SendClientSnapshot(client_t *client)
{
    uint8_t messageData[MAX_MSGLEN];
    msg_t message;

    if (client->state == CS_ACTIVE ||
        client->state == CS_ZOMBIE) {
        SV_BuildClientSnapshot(client);
    }

    MSG_Init(&message, messageData, sizeof(messageData));
    MSG_WriteLong(&message, client->lastClientCommand);

    if (client->state == CS_ACTIVE ||
        client->state == CS_ZOMBIE) {
        SV_UpdateServerCommandsToClient(client, &message);
        SV_WriteSnapshotToClient(client, &message);
    }

    if (client->state != CS_ZOMBIE)
        SV_WriteDownloadToClient(client, &message);

    MSG_WriteByte(&message, SERVER_SVC_EOF);
    if (message.overflowed != qfalse) {
        Com_Printf(
            "WARNING: msg overflowed for %s, trying to recover\n",
            client->name);

        if (client->state == CS_ACTIVE ||
            client->state == CS_ZOMBIE) {
            SV_PrintServerCommandsForClient(client);

            MSG_Init(
                &message, messageData, sizeof(messageData));
            MSG_WriteLong(
                &message, client->lastClientCommand);
            SV_UpdateServerCommandsToClient_PreventOverflow(
                client, &message, sizeof(messageData));
            MSG_WriteByte(&message, SERVER_SVC_EOF);
        }

        if (message.overflowed != qfalse) {
            Com_Printf(
                "WARNING: client disconnected for msg overflow: %s\n",
                client->name);
            NET_OutOfBandPrint(
                NS_SERVER, client->netchan.remoteAddress,
                "disconnect");
            SV_DropClient(
                client, "EXE_SERVERMESSAGEOVERFLOW");
        }
    }

    SV_SendMessageToClient(&message, client);
}
#endif

#if !defined(SERVER_SNAPSHOT_SEND_C_PIECE) || SERVER_SNAPSHOT_SEND_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00466bd0..0x00466f41.
 * Name: exact same-module Mac symbol SV_SendClientMessages. Due clients either
 * send the next queued netchan fragment or build a fresh snapshot. The
 * optional bandwidth report uses the exact 20-frame rolling histories and
 * float constants encoded by the Windows executable. */

void SV_SendClientMessages(void)
{
    int i;
    client_t *c;
    int numclients = 0;

    sv.bpsTotalBytes = 0;
    sv.ubpsTotalBytes = 0;

    /* send a message to each connected client */
    for (i = 0, c = svs.clients; i < sv_maxclients->integer; i++, c++) {
        if (!c->state) {
            continue; /* not connected */
        }

        /* Retail reads svs.realTime here and below (0x00466c05,
         * 0x00466c33). */
        if (svs.realTime < c->nextSnapshotTime) {
            continue; /* not time yet */
        }

        numclients++;

        /* send additional message fragments if the last message
         * was too large to send at once */
        if (c->netchan.unsentFragments) {
            c->nextSnapshotTime = svs.realTime + SV_RateMsec(c, c->netchan.unsentLength - c->netchan.unsentFragmentStart);
            SV_Netchan_TransmitNextFragment(&c->netchan);
            continue;
        }

        /* generate and send a new message */
        SV_SendClientSnapshot(c);
    }

    if (sv_showAverageBPS->integer && numclients > 0) {
        float ave = 0, uave = 0;

        for (i = 0; i < MAX_BPS_WINDOW - 1; i++) {
            sv.bpsWindow[i] = sv.bpsWindow[i + 1];
            ave += sv.bpsWindow[i];

            sv.ubpsWindow[i] = sv.ubpsWindow[i + 1];
            uave += sv.ubpsWindow[i];
        }

        sv.bpsWindow[MAX_BPS_WINDOW - 1] = sv.bpsTotalBytes;
        ave += sv.bpsTotalBytes;

        sv.ubpsWindow[MAX_BPS_WINDOW - 1] = sv.ubpsTotalBytes;
        uave += sv.ubpsTotalBytes;

        if (sv.bpsTotalBytes >= sv.bpsMaxBytes) {
            sv.bpsMaxBytes = sv.bpsTotalBytes;
        }

        if (sv.ubpsTotalBytes >= sv.ubpsMaxBytes) {
            sv.ubpsMaxBytes = sv.ubpsTotalBytes;
        }

        sv.bpsWindowSteps++;

        if (sv.bpsWindowSteps >= MAX_BPS_WINDOW) {
            float comp_ratio;

            sv.bpsWindowSteps = 0;

            /* Quake 3 division; MSVC multiplies by the float 1/20 at
             * 0x005b9d60 (0x3d4ccccd) and schedules the window reset after
             * the comp-ratio FDIV (0x00466ed3). */
            ave = (ave / (float)MAX_BPS_WINDOW);
            uave = (uave / (float)MAX_BPS_WINDOW);

            comp_ratio = (1 - ave / uave) * 100.f;
            sv.ucompAve += comp_ratio;
            sv.ucompNum++;

            Com_DPrintf("bpspc(%2.0f) bps(%2.0f) pk(%i) ubps(%2.0f) upk(%i) cr(%2.2f) acr(%2.2f)\n",
                        ave / (float)numclients, ave, sv.bpsMaxBytes, uave, sv.ubpsMaxBytes, comp_ratio,
                        sv.ucompAve / sv.ucompNum);
        }
    }
}
#endif
