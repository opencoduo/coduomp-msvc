#include "cgame.h"
#include "console.h"
#include "download.h"
#include "server_browser.h"

#include "reference_client_crt.h"
#include "filesystem/filesystem.h"
#include "../filesystem/server_namespace.h"
#include "../math/vector_math.h"
#include "../networking/net_address.h"
#include "../physics/cm_trace.h"
#include "qcommon/fx_types.h"
#include "qcommon/q_string.h"
#include "../system_platform.h"

#include <stdlib.h>
#include <string.h>

#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))

enum {
    CL_SERVER_MESSAGE_MAX_BYTES = 32768,
    CL_PACKET_ENTITY_NUMBER_BITS = 10,
    CL_PACKET_CLIENT_NUMBER_BITS = 6,
    CL_PACKET_ENTITY_END = MAX_GENTITIES - 1,
    CL_PARSE_OLD_NUMBER_END = 99999,
    CL_SHOWNET_PACKET_DELTAS = 3,
    CL_ENTITY_RECENTLY_VISIBLE_MSEC = 600
};

enum {
    CL_SNAPSHOT_BACKUP_MASK = CODUO_SNAPSHOT_BACKUP_COUNT - 1,
    CL_SNAPSHOT_PARSE_SAFETY_MARGIN = 128,
    CL_SNAPSHOT_DEFAULT_PING = 999,
    CL_SHOWNET_SNAPSHOT_DETAILS = 3
};

enum {
    CL_SYSTEMINFO_CONFIGSTRING = 1,
    CL_SYSTEMINFO_PAIR_CAPACITY = BIG_INFO_STRING
};

enum {
    CL_GAMESTATE_STRING_DATA_START = 1
};

typedef enum clWwwDownloadFlag_e {
    CL_WWW_DOWNLOAD_DISCONNECT = 1,
    CL_WWW_DOWNLOAD_OPEN_URL = 2
} clWwwDownloadFlag_t;

typedef enum clServerMessageCommand_e {
    CL_SVC_READ_EXHAUSTED = -1,
    CL_SVC_BAD = 0,
    CL_SVC_NOP = 1,
    CL_SVC_GAMESTATE = 2,
    CL_SVC_CONFIGSTRING = 3,
    CL_SVC_BASELINE = 4,
    CL_SVC_SERVER_COMMAND = 5,
    CL_SVC_DOWNLOAD = 6,
    CL_SVC_SNAPSHOT = 7,
    CL_SVC_EOF = 8
} clServerMessageCommand_t;

#define CL_ENTITY_FLAG_NODRAW ((uint32_t)0x80)

/* The cl_parse unit's common group in name-key order: RtCW/ET cl_parse.c's entLastVisible 0x04957f60 (key 151;
 * the same isEntVisible filter writes it), then Quake 3 cl_parse.c's cl_connectedToPureServer
 * 0x04958060 (202). The visibility filter records the server time at which each player entity was last
 * trace-visible; CL_SystemInfoChanged sets the pure flag from sv_pure and CL_Disconnect clears it. */
int32_t entLastVisible[MAX_CLIENTS];
qboolean cl_connectedToPureServer;

/* Source: CoDUOMP.exe 0x00419500..0x004196b0.
 * Name and signature: same-module Mac symbol CL_ParseServerMessage. The
 * Windows body inlines MSG_Init and the byte reader around the decompressed
 * temporary message. */
/* Retail .data 0x005c45a0: 256 pointers, the first eight named. */
char *svc_strings[256] = {
    "svc_bad",
    "svc_nop",
    "svc_gamestate",
    "svc_configstring",
    "svc_baseline",
    "svc_serverCommand",
    "svc_download",
    "svc_snapshot"
};

/* Source: CoDUOMP.exe 0x00417ba0..0x00417bc2.
 * Name: exact same-module Mac symbol SHOWNET. */
void SHOWNET(const msg_t *message, const char *label)
{
    if (cl_shownet->integer >= 2) {
        Com_Printf("%3i:%s\n", message->readcount - 1, label);
    }
}

/* Source: CoDUOMP.exe 0x00417bd0..0x00418001.
 * Name and source-level vector construction: same-module Mac symbol
 * isEntVisible. Windows proves the seven CM_BoxTrace targets and uses only
 * CONTENTS_SOLID against the world collision model. */
qboolean isEntVisible(const entityState_t *ent)
{
    vec3_t start;
    vec3_t end;
    vec3_t temp;
    vec3_t dir;
    vec3_t forward;
    vec3_t up = {0.0f, 0.0f, 1.0f};
    vec3_t right;
    float z;
    trace_t tr;

    VectorCopy(cl.inputState.clientLerpOrigin, start);
    start[2] = start[2] + (cl.snap.ps.viewHeightCurrent - 1.0f);
    AddLeanToPosition(start, cl.snap.ps.viewAngles[1], cl.snap.ps.leanFraction, 16.0f, 20.0f);

    VectorCopy(ent->pos.trBase, end);
    VectorSubtract(end, start, dir);
    VectorNormalizeFast(dir);
    CrossProduct(dir, up, right);
    VectorNormalizeFast(right);
    /* Retail stores the 10-unit offset in the direction's dead slot and
     * scales right in place by 18 (0x00417cd5..0x00417d0c). */
    VectorScale(right, 10.0f, forward);
    VectorScale(right, 18.0f, right);

    if (ent->animMovetype)
        z = 16.0f;
    else
        z = 40.0f;

    end[2] += z;
    tr.fraction = 1.0f;
    CM_BoxTrace(&tr, start, end, NULL, NULL, CM_WORLD_MODEL, CONTENTS_SOLID, qfalse);
    if (tr.fraction == 1.0f)
        return qtrue;

    end[2] += 16.0f;
    tr.fraction = 1.0f;
    CM_BoxTrace(&tr, start, end, NULL, NULL, CM_WORLD_MODEL, CONTENTS_SOLID, qfalse);
    if (tr.fraction == 1.0f)
        return qtrue;

    end[2] -= 16.0f;
    end[2] -= z;
    tr.fraction = 1.0f;
    CM_BoxTrace(&tr, start, end, NULL, NULL, CM_WORLD_MODEL, CONTENTS_SOLID, qfalse);
    if (tr.fraction == 1.0f)
        return qtrue;

    VectorAdd(right, end, temp);
    temp[2] += 8.0f;
    tr.fraction = 1.0f;
    CM_BoxTrace(&tr, start, temp, NULL, NULL, CM_WORLD_MODEL, CONTENTS_SOLID, qfalse);
    if (tr.fraction == 1.0f)
        return qtrue;

    VectorAdd(forward, end, temp);
    /* Retail adds each constant in its own arm (0x00417e84). */
    if (ent->animMovetype)
        temp[2] += 28.0f;
    else
        temp[2] += 52.0f;
    tr.fraction = 1.0f;
    CM_BoxTrace(&tr, start, temp, NULL, NULL, CM_WORLD_MODEL, CONTENTS_SOLID, qfalse);
    if (tr.fraction == 1.0f)
        return qtrue;

    VectorScale(right, -1.0f, right);
    VectorScale(forward, -1.0f, forward);

    VectorAdd(forward, end, temp);
    temp[2] += 2.0f;
    tr.fraction = 1.0f;
    CM_BoxTrace(&tr, start, temp, NULL, NULL, CM_WORLD_MODEL, CONTENTS_SOLID, qfalse);
    if (tr.fraction == 1.0f)
        return qtrue;

    VectorAdd(right, end, temp);
    /* Retail adds each constant in its own arm (0x00417fb0). */
    if (ent->animMovetype)
        temp[2] += 16.0f;
    else
        temp[2] += 36.0f;
    tr.fraction = 1.0f;
    CM_BoxTrace(&tr, start, temp, NULL, NULL, CM_WORLD_MODEL, CONTENTS_SOLID, qfalse);
    if (tr.fraction == 1.0f)
        return qtrue;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00418010..0x004180b3.
 * Name and parameter roles: same-module Mac symbol CL_DeltaEntity and the
 * calls at 0x00418316/0x00418389. */
void CL_DeltaEntity(msg_t *message, clSnapshot_t *frame,
                    int32_t newNumber, const entityState_t *oldEntity,
                    qboolean unchanged)
{
    entityState_t *const entity =
        &cl.parseEntities[cl.parseEntitySequence & (CODUO_PARSE_RING_COUNT - 1)];

    if (unchanged != qfalse) {
        *entity = *oldEntity;
    } else if (MSG_ReadDeltaEntity(message, oldEntity, entity,
                                   newNumber) != qfalse) {
        return;
    }

    if (clc.onlyVisibleClients != qfalse &&
        entity->number < MAX_CLIENTS) {
        if (isEntVisible(entity) != qfalse) {
            entLastVisible[entity->number] = frame->serverTime;
            entity->eFlags &= ~CL_ENTITY_FLAG_NODRAW;
        } else if (
            entLastVisible[entity->number] <
            frame->serverTime - CL_ENTITY_RECENTLY_VISIBLE_MSEC) {
            entity->eFlags |= CL_ENTITY_FLAG_NODRAW;
        }
    }

    ++cl.parseEntitySequence;
    ++frame->numEntities;
}

/* Source: CoDUOMP.exe 0x004180c0..0x00418145.
 * Name and parameter roles: same-module Mac symbol CL_DeltaClient and the
 * calls at 0x004186cb/0x0041876a. */
void CL_DeltaClient(msg_t *message, clSnapshot_t *frame,
                    int32_t newNumber, const clientState_t *oldClient,
                    qboolean unchanged)
{
    clientState_t *const client =
        &cl.parseClients[
            (uint32_t)cl.parseClientSequence &
            (CODUO_PARSE_RING_COUNT - 1)];

    if (unchanged != qfalse) {
        *client = *oldClient;
    } else if (MSG_ReadDeltaClient(message, oldClient, client,
                                   newNumber) != qfalse) {
        return;
    }

    ++cl.parseClientSequence;
    ++frame->numClients;
}

/* Source: CoDUOMP.exe 0x00418150..0x004184d3.
 * Name and signature: same-module Mac symbol CL_ParsePacketEntities. Retail
 * tests oldframe for NULL only before the first lookup; later lookups are
 * reached only after a real old entity was consumed. */
void CL_ParsePacketEntities(msg_t *msg, clSnapshot_t *oldframe,
                            clSnapshot_t *newframe)
{
    int newnum;
    entityState_t *oldstate;
    int oldindex, oldnum;

    newframe->firstEntitySequence = cl.parseEntitySequence;
    newframe->numEntities = 0;

    /* delta from the entities present in oldframe */
    oldindex = 0;
    oldstate = NULL;
    if (!oldframe) {
        oldnum = CL_PARSE_OLD_NUMBER_END;
    } else {
        if (oldindex >= oldframe->numEntities) {
            oldnum = CL_PARSE_OLD_NUMBER_END;
        } else {
            oldstate = &cl.parseEntities[(oldframe->firstEntitySequence + oldindex) & (CODUO_PARSE_RING_COUNT - 1)];
            oldnum = oldstate->number;
        }
    }

    while (1) {
        /* read the entity index number */
        newnum = MSG_ReadBits(msg, CL_PACKET_ENTITY_NUMBER_BITS);

        if (newnum == CL_PACKET_ENTITY_END)
            break;

        if (msg->readcount > msg->cursize)
            Com_Error(ERR_DROP, "\x15" "CL_ParsePacketEntities: end of message");

        while (oldnum < newnum) {
            /* one or more entities from the old packet are unchanged */
            if (cl_shownet->integer == CL_SHOWNET_PACKET_DELTAS)
                Com_Printf("%3i:  unchanged: %i\n", msg->readcount, oldnum);
            CL_DeltaEntity(msg, newframe, oldnum, oldstate, qtrue);

            oldindex++;

            if (oldindex >= oldframe->numEntities) {
                oldnum = CL_PARSE_OLD_NUMBER_END;
            } else {
                oldstate = &cl.parseEntities[(oldframe->firstEntitySequence + oldindex) & (CODUO_PARSE_RING_COUNT - 1)];
                oldnum = oldstate->number;
            }
        }
        if (oldnum == newnum) {
            /* delta from previous state */
            if (cl_shownet->integer == CL_SHOWNET_PACKET_DELTAS)
                Com_Printf("%3i:  delta: %i\n", msg->readcount, newnum);
            CL_DeltaEntity(msg, newframe, newnum, oldstate, qfalse);

            oldindex++;

            if (oldindex >= oldframe->numEntities) {
                oldnum = CL_PARSE_OLD_NUMBER_END;
            } else {
                oldstate = &cl.parseEntities[(oldframe->firstEntitySequence + oldindex) & (CODUO_PARSE_RING_COUNT - 1)];
                oldnum = oldstate->number;
            }
        } else {
            /* the old entity isn't present in the new message */
            if (cl_shownet->integer == CL_SHOWNET_PACKET_DELTAS)
                Com_Printf("%3i:  baseline: %i\n", msg->readcount, newnum);
            CL_DeltaEntity(msg, newframe, newnum, &cl.entityBaselines[newnum], qfalse);
        }
    }

    /* any remaining entities in the old frame are copied over */
    while (oldnum != CL_PARSE_OLD_NUMBER_END) {
        /* one or more entities from the old packet are unchanged */
        if (cl_shownet->integer == CL_SHOWNET_PACKET_DELTAS)
            Com_Printf("%3i:  unchanged: %i\n", msg->readcount, oldnum);
        CL_DeltaEntity(msg, newframe, oldnum, oldstate, qtrue);

        oldindex++;

        if (oldindex >= oldframe->numEntities) {
            oldnum = CL_PARSE_OLD_NUMBER_END;
        } else {
            oldstate = &cl.parseEntities[(oldframe->firstEntitySequence + oldindex) & (CODUO_PARSE_RING_COUNT - 1)];
            oldnum = oldstate->number;
        }
    }

    if (cl_shownuments->integer)
        Com_Printf("Entities in packet: %i\n", newframe->numEntities);
}

/* Source: CoDUOMP.exe 0x004184e0..0x00418867.
 * Name and signature: same-module Mac symbol CL_ParsePacketClients. A new
 * client deltas from a zeroed local state. */
void CL_ParsePacketClients(msg_t *msg, clSnapshot_t *oldframe,
                           clSnapshot_t *newframe)
{
    int newnum;
    clientState_t *oldstate;
    int oldindex, oldnum;

    newframe->firstClientSequence = cl.parseClientSequence;
    newframe->numClients = 0;

    /* delta from the clients present in oldframe */
    oldindex = 0;
    oldstate = NULL;
    if (!oldframe) {
        oldnum = CL_PARSE_OLD_NUMBER_END;
    } else {
        if (oldindex >= oldframe->numClients) {
            oldnum = CL_PARSE_OLD_NUMBER_END;
        } else {
            oldstate = &cl.parseClients[(oldframe->firstClientSequence + oldindex) & (CODUO_PARSE_RING_COUNT - 1)];
            oldnum = oldstate->clientNum;
        }
    }

    while (MSG_ReadBit(msg)) {
        newnum = MSG_ReadBits(msg, CL_PACKET_CLIENT_NUMBER_BITS);

        if (msg->readcount > msg->cursize)
            Com_Error(ERR_DROP, "\x15" "CL_ParsePacketClients: end of message");

        while (oldnum < newnum) {
            /* one or more clients from the old packet are unchanged */
            if (cl_shownet->integer == CL_SHOWNET_PACKET_DELTAS)
                Com_Printf("%3i:  unchanged: %i\n", msg->readcount, oldnum);
            CL_DeltaClient(msg, newframe, oldnum, oldstate, qtrue);

            oldindex++;

            if (oldindex >= oldframe->numClients) {
                oldnum = CL_PARSE_OLD_NUMBER_END;
            } else {
                oldstate = &cl.parseClients[(oldframe->firstClientSequence + oldindex) & (CODUO_PARSE_RING_COUNT - 1)];
                oldnum = oldstate->clientNum;
            }
        }
        if (oldnum == newnum) {
            /* delta from previous state */
            if (cl_shownet->integer == CL_SHOWNET_PACKET_DELTAS)
                Com_Printf("%3i:  delta: %i\n", msg->readcount, newnum);
            CL_DeltaClient(msg, newframe, newnum, oldstate, qfalse);

            oldindex++;

            if (oldindex >= oldframe->numClients) {
                oldnum = CL_PARSE_OLD_NUMBER_END;
            } else {
                oldstate = &cl.parseClients[(oldframe->firstClientSequence + oldindex) & (CODUO_PARSE_RING_COUNT - 1)];
                oldnum = oldstate->clientNum;
            }
        } else {
            clientState_t dummy;

            /* the old client isn't present in the new message */
            if (cl_shownet->integer == CL_SHOWNET_PACKET_DELTAS)
                Com_Printf("%3i:  baseline: %i\n", msg->readcount, newnum);
            memset(&dummy, 0, sizeof(dummy));
            CL_DeltaClient(msg, newframe, newnum, &dummy, qfalse);
        }
    }

    /* any remaining clients in the old frame are copied over */
    while (oldnum != CL_PARSE_OLD_NUMBER_END) {
        /* one or more clients from the old packet are unchanged */
        if (cl_shownet->integer == CL_SHOWNET_PACKET_DELTAS)
            Com_Printf("%3i:  unchanged: %i\n", msg->readcount, oldnum);
        CL_DeltaClient(msg, newframe, oldnum, oldstate, qtrue);

        oldindex++;

        if (oldindex >= oldframe->numClients) {
            oldnum = CL_PARSE_OLD_NUMBER_END;
        } else {
            oldstate = &cl.parseClients[(oldframe->firstClientSequence + oldindex) & (CODUO_PARSE_RING_COUNT - 1)];
            oldnum = oldstate->clientNum;
        }
    }

    if (cl_shownuments->integer)
        Com_Printf("Clients in packet: %i\n", newframe->numClients);
}

/* Source: CoDUOMP.exe 0x00418870..0x00418b7a.
 * Name and signature: same-module Mac symbol CL_ParseSnapshot. The Windows
 * frame is one complete clSnapshot_t; its 0x4534-byte copy into cl.snap and
 * the 32-entry snapshot ring prove the retained native layout. */
void CL_ParseSnapshot(msg_t *message)
{
    clSnapshot_t *old;
    clSnapshot_t newSnap;
    int32_t deltaNum;
    int32_t oldMessageNum;
    int32_t i;
    int32_t packetNum;

    memset(&newSnap, 0, sizeof(newSnap));
    newSnap.serverCommandSequence = clc.serverCommandSequence;
    newSnap.serverTime = MSG_ReadLong(message);
    newSnap.messageNum = clc.serverMessageSequence;

    deltaNum = MSG_ReadByte(message);
    if (!deltaNum) {
        newSnap.deltaNum = -1;
    } else {
        newSnap.deltaNum = newSnap.messageNum - deltaNum;
    }
    newSnap.snapFlags = MSG_ReadByte(message);

    /* On every failure branch the stale ring entry remains the delta parent
     * so the message stream is still consumed record for record; valid stays
     * qfalse and the finished frame is discarded below (0x0041897a..0x004189eb
     * keep ESI; only the success paths reach the valid store at 0x00418922). */
    if (newSnap.deltaNum <= 0) {
        old = NULL;
        clc.demoWaiting = qfalse;
        newSnap.valid = qtrue;
    } else {
        old = &cl.snapshots[newSnap.deltaNum & CL_SNAPSHOT_BACKUP_MASK];
        if (!old->valid) {
            Com_Printf("Delta from invalid frame (not supposed to happen!).\n");
        } else if (old->messageNum != newSnap.deltaNum) {
            Com_DPrintf("Delta frame too old.\n");
        } else if (cl.parseEntitySequence - old->firstEntitySequence > CODUO_PARSE_RING_COUNT - CL_SNAPSHOT_PARSE_SAFETY_MARGIN) {
            Com_DPrintf("Delta parseEntitiesNum too old.\n");
        } else if (cl.parseClientSequence - old->firstClientSequence > CODUO_PARSE_RING_COUNT - CL_SNAPSHOT_PARSE_SAFETY_MARGIN) {
            Com_DPrintf("Delta parseClientsNum too old.\n");
        } else {
            newSnap.valid = qtrue;
        }
    }

    SHOWNET(message, "playerstate");
    if (old) {
        MSG_ReadDeltaPlayerstate(message, &old->ps, &newSnap.ps);
    } else {
        MSG_ReadDeltaPlayerstate(message, NULL, &newSnap.ps);
    }

    SHOWNET(message, "packet entities");
    CL_ParsePacketEntities(message, old, &newSnap);

    SHOWNET(message, "packet clients");
    CL_ParsePacketClients(message, old, &newSnap);

    /* 0x00418a62 tests the frame dword at +0x00 (valid) before the argument
     * pop; a frame parsed against a lost or aged delta parent is dropped
     * here without touching cl.snap or the snapshot ring. */
    if (!newSnap.valid) {
        return;
    }

    oldMessageNum = cl.snap.messageNum + 1;
    if (newSnap.messageNum - oldMessageNum >= CODUO_SNAPSHOT_BACKUP_COUNT) {
        oldMessageNum = newSnap.messageNum - (CODUO_SNAPSHOT_BACKUP_COUNT - 1);
    }
    for (; oldMessageNum < newSnap.messageNum; oldMessageNum++) {
        cl.snapshots[oldMessageNum & CL_SNAPSHOT_BACKUP_MASK].valid = qfalse;
    }

    cl.previousSnapshotServerTime = cl.snap.serverTime;
    cl.snap = newSnap;
    cl.snap.ping = CL_SNAPSHOT_DEFAULT_PING;

    /* The receive and send timestamps share the unscaled frame clock. */
    for (i = 0; i < CODUO_SNAPSHOT_BACKUP_COUNT; i++) {
        packetNum = (clc.netchan.outgoingSequence - 1 - i) & CL_SNAPSHOT_BACKUP_MASK;
        if (cl.snap.ps.commandTime >= cl.outPackets[packetNum].lastCommandTime) {
            cl.snap.ping = cls.realTime - cl.outPackets[packetNum].sendRealTime;
            break;
        }
    }

    cl.snapshots[cl.snap.messageNum & CL_SNAPSHOT_BACKUP_MASK] = cl.snap;

    if (cl_shownet->integer == CL_SHOWNET_SNAPSHOT_DETAILS) {
        Com_Printf("   snapshot:%i  delta:%i  ping:%i\n", cl.snap.messageNum, cl.snap.deltaNum, cl.snap.ping);
    }
    cl.newSnapshots = qtrue;
}

/* Source: CoDUOMP.exe 0x00418b80..0x00418d01.
 * Name and role: same-module Mac symbol CL_SystemInfoChanged. The system-info
 * configstring is index 1; the Windows source uses two 8192-byte Info_NextPair
 * work buffers before force-setting the received cvars. */
void CL_SystemInfoChanged(void)
{
    const char *const systemInfo =
        &cl.gameState.stringData[
            cl.gameState.stringOffsets[CL_SYSTEMINFO_CONFIGSTRING]];
    const char *loadedPakChecksums;
    const char *loadedPakNames;
    const char *referencedPakChecksums;
    const char *referencedPakNames;

    cl.serverId = coduo_crt_atoi(Info_ValueForKey(systemInfo, "sv_serverid"));
    memset(entLastVisible, 0,
           sizeof(entLastVisible));

    if (clc.demoPlayback != qfalse)
        return;

    if (coduo_crt_atoi(Info_ValueForKey(systemInfo, "sv_cheats")) == 0)
        Cvar_SetCheatState();

    loadedPakChecksums =
        Info_ValueForKey(systemInfo, "sv_paks");
    loadedPakNames =
        Info_ValueForKey(systemInfo, "sv_pakNames");
    FS_PureServerSetLoadedPaks(loadedPakChecksums, loadedPakNames);

    referencedPakChecksums =
        Info_ValueForKey(systemInfo, "sv_referencedPaks");
    referencedPakNames =
        Info_ValueForKey(systemInfo, "sv_referencedPakNames");
    FS_PureServerSetReferencedPaks(
        referencedPakChecksums, referencedPakNames);

    if (com_sv_running->integer == 0 && systemInfo != NULL) {
        const char *cursor = systemInfo;
        char key[CL_SYSTEMINFO_PAIR_CAPACITY];
        char value[CL_SYSTEMINFO_PAIR_CAPACITY];

        for (;;) {
            Info_NextPair(&cursor, key, value);
            if (key[0] == '\0')
                break;
            Cvar_Set(key, value);
        }
    }

    cl_connectedToPureServer =
        (qboolean)Cvar_VariableValue("sv_pure");
}

/* Source: CoDUOMP.exe 0x00418d10..0x00418f8f.
 * Name and signature: same-module Mac symbol CL_ParseGamestate. Configstrings
 * and entity baselines are the two commands legal inside a gamestate message;
 * the trailing client number and checksum feed become connection state only
 * after the embedded command stream reaches svc_EOF. */
void CL_ParseGamestate(msg_t *message)
{
    Con_Close();
    clc.connectPacketCount = 0;
    CL_ClearState();

    clc.serverCommandSequence = MSG_ReadLong(message);
    cl.gameState.dataCount = CL_GAMESTATE_STRING_DATA_START;

    for (;;) {
        const clServerMessageCommand_t command =
            (clServerMessageCommand_t)MSG_ReadByte(message);
        if (command == CL_SVC_EOF)
            break;

        if (command == CL_SVC_CONFIGSTRING) {
            const int32_t configstringIndex = MSG_ReadShort(message);
            const char *value;
            int len;

            if (configstringIndex < 0 ||
                configstringIndex >= MAX_CONFIGSTRINGS) {
                Com_Error(
                    ERR_DROP,
                    "\x15" "configstring > MAX_CONFIGSTRINGS");
            }

            value = MSG_ReadBigString(message);
            len = strlen(value);
            if (len + 1 + cl.gameState.dataCount > MAX_GAMESTATE_CHARS) {
                Com_Error(
                    ERR_DROP,
                    "\x15MAX_GAMESTATE_CHARS exceeded");
            }

            // append it to the gameState string buffer
            cl.gameState.stringOffsets[configstringIndex] =
                cl.gameState.dataCount;
            memcpy(cl.gameState.stringData + cl.gameState.dataCount, value, len + 1);
            cl.gameState.dataCount += len + 1;
            continue;
        }

        if (command == CL_SVC_BASELINE) {
            const int32_t entityNumber =
                MSG_ReadBits(message, CL_PACKET_ENTITY_NUMBER_BITS);
            entityState_t nullEntity;

            if (entityNumber < 0 ||
                entityNumber >= MAX_GENTITIES) {
                Com_Error(
                    ERR_DROP,
                    "\x15" "Baseline number out of range: %i",
                    entityNumber);
            }

            memset(&nullEntity, 0, sizeof(nullEntity));
            (void)MSG_ReadDeltaEntity(
                message, &nullEntity,
                &cl.entityBaselines[entityNumber], entityNumber);
            continue;
        }

        Com_Error(
            ERR_DROP,
            "\x15" "CL_ParseGamestate: bad command byte");
    }

    clc.clientNum = MSG_ReadLong(message);
    clc.checksumFeed = MSG_ReadLong(message);

    CL_SystemInfoChanged();

    /* Retail 0x00418eef skips the filesystem restart while a listen server
     * is running. */
    if (com_sv_running->integer == 0)
        FS_ConditionalRestart(clc.checksumFeed);

    if (net_lanauthorize->integer != 0 ||
        Sys_IsLANAddress(clc.serverAddress) == qfalse) {
        CL_RequestAuthorization();
    }
    CL_InitDownloads();
    Cvar_Set("cl_paused", "0");
}

/* Source: CoDUOMP.exe 0x00418f90..0x0041949a.
 * Name and signature: same-module Mac symbol CL_ParseDownload. A block number
 * of -1 introduces the WWW redirect record; all other values belong to the
 * ordered in-band block stream. The two streams deliberately share the
 * download names and completion state but have different file ownership.
 * The redirect-refusal search at 0x00419108 uses badChecksumList
 * (0x04de91c8), not the successful redirectedList (0x04de8dc8). */
void CL_ParseDownload(msg_t *message)
{
    uint8_t blockData[CL_SERVER_MESSAGE_MAX_BYTES];
    const int32_t blockNumber = MSG_ReadShort(message);
    int32_t blockLength;

    if (blockNumber == -1) {
        if (!clc.wwwDownloadActive) {
            const char *homePath;
            char localTempPath[MAX_OSPATH];

            homePath = Cvar_VariableString("fs_homepath");
            Q_strncpyz(cls.staticDownload.originalDownloadName, cls.staticDownload.downloadName, sizeof(cls.staticDownload.originalDownloadName));
            Q_strncpyz(cls.staticDownload.downloadName, MSG_ReadString(message), sizeof(cls.staticDownload.downloadName));
            clc.downloadSize = MSG_ReadLong(message);
            clc.downloadFlags = MSG_ReadLong(message);
            if (clc.downloadFlags & CL_WWW_DOWNLOAD_OPEN_URL) {
                Sys_OpenURL(cls.staticDownload.downloadName, qtrue);
                Cbuf_ExecuteText(EXEC_APPEND, "quit\n");
                CL_AddReliableCommand("wwwdl bbl8r");
                clc.wwwDownloadAborting = qtrue;
                return;
            }
            Cvar_SetValue("cl_downloadSize", clc.downloadSize);
            Com_DPrintf("Server redirected download: %s\n", cls.staticDownload.downloadName);
            clc.wwwDownloadActive = qtrue;
            CL_AddReliableCommand("wwwdl ack");
            if (strstr(clc.badChecksumList, va("@%s", cls.staticDownload.originalDownloadName))) {
                Com_Printf("refusing redirect to %s by server (bad checksum)\n", cls.staticDownload.downloadName);
                CL_AddReliableCommand("wwwdl fail");
                clc.wwwDownloadAborting = qtrue;
                return;
            }
            FS_BuildOSPath(homePath, cls.staticDownload.downloadTempName, "", localTempPath);
            Q_strncpyz(cls.staticDownload.downloadTempName, localTempPath, sizeof(cls.staticDownload.downloadTempName));
            cls.staticDownload.downloadTempName[strlen(cls.staticDownload.downloadTempName) - 1] = '\0';
            if (!DL_BeginDownload(cls.staticDownload.downloadTempName, cls.staticDownload.downloadName)) {
                CL_AddReliableCommand("wwwdl fail");
                clc.wwwDownloadAborting = qtrue;
                Com_Printf("Failed to initialize download for '%s'\n", cls.staticDownload.downloadName);
            }
            if (clc.downloadFlags & CL_WWW_DOWNLOAD_DISCONNECT) {
                CL_AddReliableCommand("wwwdl bbl8r");
                cls.wwwDownloadDisconnected = qtrue;
            }
            return;
        } else {
            MSG_ReadString(message);
            MSG_ReadLong(message);
            MSG_ReadLong(message);
            return;
        }
    }

    if (blockNumber == 0) {
        clc.downloadSize = MSG_ReadLong(message);
        Cvar_SetValue(
            "cl_downloadSize", (float)clc.downloadSize);
        if (clc.downloadSize < 0) {
            /* Retail passes the server text to Com_Error as its format. */
            Com_Error(ERR_DROP, MSG_ReadString(message));
            return;
        }
    }

    blockLength = MSG_ReadShort(message);
    if (blockLength > 0)
        MSG_ReadData(message, blockData, blockLength);

    if (clc.downloadBlock != blockNumber) {
        Com_DPrintf(
            "CL_ParseDownload: Expected block %d, got %d\n",
            clc.downloadBlock, blockNumber);
        if (blockNumber <= clc.downloadBlock)
            return;

        Com_DPrintf(
            "CL_ParseDownload: Sending retransmitt request "
            "to get the missed block\n");
        CL_AddReliableCommand(
            va("retransdl %d", clc.downloadBlock));
        return;
    }

    if (clc.downloadFile == 0) {
        if (cls.staticDownload.downloadTempName[0] == '\0') {
            Com_Printf(
                "Server sending download, but no download was "
                "requested\n");
            CL_AddReliableCommand("stopdl");
            return;
        }

        clc.downloadFile = FS_SV_FOpenFileWrite(cls.staticDownload.downloadTempName);
        if (clc.downloadFile == 0) {
            Com_Printf(
                "Could not create %s\n",
                cls.staticDownload.downloadTempName);
            CL_AddReliableCommand("stopdl");
            CL_NextDownload();
            return;
        }
    }

    if (blockLength != 0) {
        (void)FS_Write(
            blockData, blockLength, clc.downloadFile);
    }

    CL_AddReliableCommand(
        va("nextdl %d", clc.downloadBlock));
    clc.downloadBlock++;
    clc.downloadCount += blockLength;
    Cvar_SetValue(
        "cl_downloadCount", (float)clc.downloadCount);

    if (blockLength != 0)
        return;

    if (clc.downloadFile != 0) {
        FS_FCloseFile(clc.downloadFile);
        clc.downloadFile = 0;
        FS_SV_Rename(cls.staticDownload.downloadTempName, cls.staticDownload.downloadName);
    }

    cls.staticDownload.downloadTempName[0] = cls.staticDownload.downloadName[0] = '\0';
    (void)Cvar_Set(
        "cl_downloadName", "");
    /* Retail writes two packets to acknowledge the download
     * (0x00419475, 0x0041947a call CL_WritePacket). */
    CL_WritePacket();
    CL_WritePacket();
    CL_NextDownload();
}

/* Source: CoDUOMP.exe 0x004194a0..0x004194f8.
 * Name and signature: same-module Mac symbol CL_ParseCommandString. */
void CL_ParseCommandString(msg_t *message)
{
    const int32_t sequence = MSG_ReadLong(message);
    const char *const command = MSG_ReadString(message);

    if (clc.serverCommandSequence >= sequence)
        return;

    clc.serverCommandSequence = sequence;
    Q_strncpyz(
        clc.serverCommands[
            (uint32_t)sequence &
            (CODUO_RELIABLE_COMMAND_COUNT - 1)],
        command, CODUO_RELIABLE_COMMAND_CAPACITY);
}

void CL_ParseServerMessage(msg_t *message)
{
    uint8_t decompressedData[CL_SERVER_MESSAGE_MAX_BYTES];
    msg_t decompressed;
    int32_t command;

    if (cl_shownet->integer == 1) {
        Com_Printf("%i ", message->cursize);
    } else if (cl_shownet->integer >= 2) {
        Com_Printf("------------------\n");
    }

    MSG_Init(&decompressed, decompressedData, sizeof(decompressedData));
    /* Retail stores the decoder's byte count without a failure check. */
    /* Passing the buffer itself, not decompressed.data, leaves the data
     * field's first read to the inlined MSG_ReadByte, which then indexes
     * data by readcount as retail does (0x004195c7). */
    decompressed.cursize = MSG_ReadBitsCompress(
        message->data + message->readcount, decompressedData,
        message->cursize - message->readcount);

    for (;;) {
        if (decompressed.readcount > decompressed.cursize) {
            Com_Error(ERR_DROP, "\x15" "CL_ParseServerMessage: read past end of server message");
        }

        /* Mac calls MSG_ReadByte here; retail inlines it (0x004195c3), with
         * CL_SVC_READ_EXHAUSTED as its exhausted result. */
        command = MSG_ReadByte(&decompressed);

        if (command == CL_SVC_EOF) {
            SHOWNET(&decompressed, "END OF MESSAGE");
            break;
        }

        if (cl_shownet->integer >= 2) {
            /* Retail indexes the table with the unchecked command value. */
            if (!svc_strings[command]) {
                Com_Printf("%3i:BAD CMD %i\n", decompressed.readcount - 1, command);
            } else {
                SHOWNET(&decompressed, svc_strings[command]);
            }
        }

        switch (command) {
        default:
            Com_Error(ERR_DROP, "\x15" "CL_ParseServerMessage: Illegible server message %d\n", command);
            break;
        case CL_SVC_NOP:
            break;
        case CL_SVC_SERVER_COMMAND:
            CL_ParseCommandString(&decompressed);
            break;
        case CL_SVC_GAMESTATE:
            CL_ParseGamestate(&decompressed);
            break;
        case CL_SVC_SNAPSHOT:
            CL_ParseSnapshot(&decompressed);
            break;
        case CL_SVC_DOWNLOAD:
            CL_ParseDownload(&decompressed);
            break;
        }
    }
}
