#ifndef SERVER_SNAPSHOT_ARCHIVE_C_DECLS
#define SERVER_SNAPSHOT_ARCHIVE_C_DECLS
#include "server_snapshot_archive.h"

#include "collision/collision_area.h"
#include "collision/collision_leaf_queries.h"
#include "collision/collision_queries.h"
#include "qcommon/game_module_abi_types.h"
#include "qcommon/msg.h"
#include "qcommon/msg_delta.h"
#include "math/q_math.h"
#include "qcommon/q_memory.h"
#include "qcommon/qcommon_runtime_types.h"
#include "server_game_data.h"
#include "qcommon/vm_runtime.h"

#include <float.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])

#ifndef SV_SNAPSHOT_ENTITY_NUMBER_BITS
#define SV_SNAPSHOT_ENTITY_NUMBER_BITS 10
#endif
#ifndef SV_SNAPSHOT_ENTITY_END_NUMBER
#define SV_SNAPSHOT_ENTITY_END_NUMBER (MAX_GENTITIES - 1)
#endif
enum {
    SV_ENTITY_EFLAG_IN_VEHICLE = 0x100000,
    SV_VEHICLE_SEAT_MASK = 7,
    SV_HIDDEN_VEHICLE_TYPE = 2,
    SV_HIDDEN_VEHICLE_SEAT = 1,
    SV_ARCHIVED_VISIBILITY_MAX_LEAVES = 128,
    SV_PLAYERSTATE_FOLLOWING_FLAG = 0x40000,
    SV_ARCHIVE_MESSAGE_BUFFER_SIZE = 131072,
    SV_ARCHIVE_CLIENT_NUMBER_BITS = 6,
    SV_ARCHIVE_CLIENT_SORT_END = 9999,
    SV_ARCHIVE_NO_OLD_CLIENT = 99999,
    SV_SNAPSHOT_COUNTER_WRAP_LIMIT = INT32_MAX - 1
};

extern server_t sv;
extern serverStatic_t svs;
extern cvar_t *sv_fps;
extern cvar_t *sv_maxclients;
extern vm_t *sv_gameVM;

void Com_Error(errorParm_t code, const char *format, ...);
#endif /* SERVER_SNAPSHOT_ARCHIVE_C_DECLS */

#if !defined(SERVER_SNAPSHOT_ARCHIVE_C_PIECE) || SERVER_SNAPSHOT_ARCHIVE_C_PIECE == 1
/*
 * Complete archived-snapshot ownership and selection subsystem shared by the
 * Windows client engine and Linux dedicated engine. The supporting Mac client
 * supplies the canonical function names, including
 * SV_AddCachedEntitiesVisibleFromPoint.
 *
 * Function                                      Windows       Linux
 * SV_EnableArchivedSnapshot                     0x0045f7f0    0x08091999
 * SV_InitArchivedSnapshot                       0x0045f8f0    0x08091a14
 * SV_FreeArchivedSnapshot                       0x0045f920    0x08091a55
 * SV_AddEntToSnapshot                           0x00464750    0x08096b4b
 * SV_AddArchivedEntToSnapshot                   0x00464770    0x08096b71
 * SV_AddEntitiesVisibleFromPoint                0x00464790    0x08096b97
 * SV_GetClientArchiveTime                       0x00464a70    0x08096f2b
 * SV_AddCachedEntitiesVisibleFromPoint          0x00464a90    0x08096f4f
 * SV_GetClientState                             0x00464d10    0x08097250
 * SV_SetClientArchiveTime                       0x00464d30    0x08097274
 * SV_GetCachedSnapshotInternal                  0x00464d50    0x0809729f
 * SV_GetCachedSnapshot                          0x00465610    0x08097d7d
 * SV_GetFollowPlayerState                       0x004656c0    0x08097e9d
 * SV_GetCurrentClientInfo                       0x004656e0    0x08097ec8
 * SV_GetArchivedClientInfo                      0x00465740    0x08097f44
 * SV_BuildClientSnapshot                        0x00465930    0x080982cf
 * SV_ArchiveSnapshot                            0x00466160    0x08098e10
 *
 * The retained implementation expresses the common operation graph directly.
 * Compiler-only register allocation, inlining, CRT expansion, and signed
 * remainder lowering are not source-level platform variants.
 */

void SV_EnableArchivedSnapshot(qboolean enabled)
{
    svs.archiveEnabled = enabled;
    if (enabled == qfalse || svs.archivedSnapshotFrames != NULL) {
        return;
    }

    /*
     * Windows emits raw allocation followed by explicit zeroing. Linux calls
     * Z_MallocInternal, whose original body performs that same allocation,
     * out-of-memory check, and zeroing. The shared allocator owns that proven
     * contract, so each ring needs one call here.
     */
    svs.cachedSnapshotEntities = Z_MallocInternal(
        SERVER_CACHED_SNAPSHOT_ENTITY_COUNT *
        sizeof(*svs.cachedSnapshotEntities));
    svs.cachedSnapshotClients = Z_MallocInternal(
        SERVER_CACHED_SNAPSHOT_CLIENT_COUNT *
        sizeof(*svs.cachedSnapshotClients));
    svs.archivedSnapshotFrames = Z_MallocInternal(
        SERVER_ARCHIVED_SNAPSHOT_FRAME_COUNT *
        sizeof(*svs.archivedSnapshotFrames));
    svs.archivedSnapshotBuffer =
        Z_MallocInternal(SERVER_ARCHIVED_SNAPSHOT_BUFFER_SIZE);
    svs.cachedSnapshotFrames = Z_MallocInternal(
        SERVER_CACHED_SNAPSHOT_FRAME_COUNT *
        sizeof(*svs.cachedSnapshotFrames));
}

void SV_InitArchivedSnapshot(void)
{
    svs.archiveEnabled = qfalse;
    svs.nextArchivedSnapshotFrames = 0;
    svs.nextArchivedSnapshotBuffer = 0;
    svs.nextCachedSnapshotEntities = 0;
    svs.nextCachedSnapshotClients = 0;
    svs.nextCachedSnapshotFrames = 0;
}

void SV_FreeArchivedSnapshot(void)
{
    if (svs.cachedSnapshotEntities != NULL) {
        Z_FreeInternal(svs.cachedSnapshotEntities);
        svs.cachedSnapshotEntities = NULL;
    }
    if (svs.cachedSnapshotClients != NULL) {
        Z_FreeInternal(svs.cachedSnapshotClients);
        svs.cachedSnapshotClients = NULL;
    }
    if (svs.archivedSnapshotFrames != NULL) {
        Z_FreeInternal(svs.archivedSnapshotFrames);
        svs.archivedSnapshotFrames = NULL;
    }
    if (svs.archivedSnapshotBuffer != NULL) {
        Z_FreeInternal(svs.archivedSnapshotBuffer);
        svs.archivedSnapshotBuffer = NULL;
    }
    if (svs.cachedSnapshotFrames != NULL) {
        Z_FreeInternal(svs.cachedSnapshotFrames);
        svs.cachedSnapshotFrames = NULL;
    }
}
#endif

#if !defined(SERVER_SNAPSHOT_ARCHIVE_C_PIECE) || SERVER_SNAPSHOT_ARCHIVE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00464750..0x00464760.
 * Name: exact same-module Mac symbol SV_AddEntToSnapshot. */
void SV_AddEntToSnapshot(int32_t entityNum,
                         snapshotEntityNumbers_t *entityNumbers)
{
    if (entityNumbers->count != MAX_GENTITIES) {
        entityNumbers->entityRefs[entityNumbers->count] = entityNum;
        ++entityNumbers->count;
    }
}

/* Source: CoDUOMP.exe 0x00464770..0x00464780.
 * Name: exact same-module Mac symbol SV_AddArchivedEntToSnapshot. The stored
 * reference is relative to the archived frame's first cached entity. */
void SV_AddArchivedEntToSnapshot(
    int32_t entityNum,
    snapshotEntityNumbers_t *entityNumbers)
{
    if (entityNumbers->count != MAX_GENTITIES) {
        entityNumbers->entityRefs[entityNumbers->count] = entityNum;
        ++entityNumbers->count;
    }
}

/* Source: CoDUOMP.exe 0x00464790..0x00464a60.
 * Name: exact same-module Mac symbol SV_AddEntitiesVisibleFromPoint. The
 * lastCluster equality below is unusual but literal: both this function and
 * SV_inSnapshot use that exact comparison in the Windows executable. */
void SV_AddEntitiesVisibleFromPoint(
    const vec3_t origin, int32_t clientNum,
    snapshotEntityNumbers_t *entityNumbers)
{
    const int32_t viewLeaf = CM_PointLeafnum(origin);
    const int32_t viewArea = CM_LeafArea(viewLeaf);
    const uint8_t *pvs;
    float fogDistanceSquared;
    int32_t entityNum;
    if (viewArea < 0)
        return;

    pvs = CM_ClusterPVS(CM_LeafCluster(viewLeaf));
    *(int32_t *)&fogDistanceSquared = VM_Call(sv_gameVM, GAME_GET_FOG_OPAQUE_DIST_SQ_BITS);
    if (fogDistanceSquared == FLT_MAX)
        fogDistanceSquared = 0.0f;

    for (entityNum = 0;
         entityNum < sv.num_entities;
         ++entityNum) {
        sharedEntity_t *gentity = SV_GentityNum(entityNum);
        svEntity_t *serverEntity;
        int32_t clusterIndex;
        int32_t testCluster;

        if (gentity->linked == qfalse)
            continue;

        if (gentity->entityState.eType == ET_SOUND_BLEND &&
            gentity->entityState.otherEntityNum != ENTITYNUM_NONE) {
            gentity =
                SV_GentityNum(gentity->entityState.otherEntityNum);
        }

        if ((gentity->svFlags & SVF_NOCLIENT) != 0)
            continue;
        if ((gentity->svFlags & SVF_SINGLECLIENT) != 0 &&
            gentity->singleClient != clientNum) {
            continue;
        }
        if ((gentity->svFlags & SVF_NOTSINGLECLIENT) != 0 &&
            gentity->singleClient == clientNum) {
            continue;
        }
        if (entityNum == clientNum)
            continue;

        if ((gentity->svFlags &
             SVF_VISIBILITY_BYPASS_MASK) != 0) {
            SV_AddEntToSnapshot(entityNum, entityNumbers);
            continue;
        }

        if (gentity->soundTime != 0) {
            /* RECONSTRUCTION_FIX: both originals subtract svs.time and test
             * the sign of the wrapped dword (Windows 0x004648df, Linux
             * 0x08096d25). The former Windows recovery used a relational
             * comparison, which differs when the signed clock wraps. */
            if (gentity->soundTime < 0 ||
                gentity->soundTime - svs.time >= 0) {
                SV_AddEntToSnapshot(entityNum, entityNumbers);
                continue;
            }
            gentity->soundTime = 0;
        }

        serverEntity = SV_SvEntityForGentity(gentity);

        /* Vehicle type and packed occupant state use the shared surface/type lane. */
        if (gentity->entityState.eType == ET_PLAYER &&
            (gentity->entityState.eFlags & SV_ENTITY_EFLAG_IN_VEHICLE) != 0) {
            /* CoDUOMP.exe 0x00464927: the owner's vehicle type is loaded and
             * reduced with SUB, the switch form of the single-type test. */
            switch (SV_GentityNum(gentity->ownerNum)->entityState.vehicleType) {
            case SV_HIDDEN_VEHICLE_TYPE:
                if ((gentity->entityState.vehicleAnimState & SV_VEHICLE_SEAT_MASK) == SV_HIDDEN_VEHICLE_SEAT)
                    continue;
                break;
            }
        }

        if (CM_AreasConnected(viewArea, serverEntity->areaNum) ==
                qfalse &&
            CM_AreasConnected(viewArea, serverEntity->areaNum2) ==
                qfalse) {
            continue;
        }
        if (serverEntity->numClusters == 0)
            continue;

        testCluster = 0;
        clusterIndex = 0;
        while (clusterIndex < serverEntity->numClusters) {
            testCluster = serverEntity->clusterNums[clusterIndex];
            if ((pvs[testCluster >> 3] &
                 (1u << (testCluster & 7))) != 0) {
                break;
            }
            ++clusterIndex;
        }

        if (clusterIndex == serverEntity->numClusters) {
            if (serverEntity->lastCluster == 0)
                continue;

            /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
            while (testCluster <= serverEntity->lastCluster &&
                   (pvs[testCluster >> 3] &
                    (1u << (testCluster & 7))) == 0) {
                ++testCluster;
            }
            if (testCluster == serverEntity->lastCluster)
                continue;
        }

        if (fogDistanceSquared != 0.0f &&
            BoxDistSqrdExceeds(gentity->absMin, gentity->absMax,
                               origin, fogDistanceSquared) != qfalse) {
            continue;
        }

        SV_AddEntToSnapshot(entityNum, entityNumbers);
    }
}

/* Source: CoDUOMP.exe 0x00464a70..0x00464a80.
 * Name: exact same-module Mac symbol SV_GetClientArchiveTime. */
int32_t SV_GetClientArchiveTime(int32_t clientNum)
{
    return VM_Call(sv_gameVM, GAME_GET_CLIENT_ARCHIVE_TIME, clientNum);
}

/* Source: CoDUOMP.exe 0x00464a90..0x00464d00.
 * Name: exact same-module Mac symbol
 * SV_AddCachedEntitiesVisibleFromPoint. Entity numbers appended here are
 * indices relative to firstEntity, as consumed by the caller's archived ring
 * copy loop. */
void SV_AddCachedEntitiesVisibleFromPoint(
    int32_t numEntities, int32_t firstEntity,
    const vec3_t origin, int32_t clientNum,
    snapshotEntityNumbers_t *entityNumbers,
    const clientSnapshot_t *frame)
{
    const int32_t viewLeaf = CM_PointLeafnum(origin);
    const int32_t viewArea = CM_LeafArea(viewLeaf);
    const uint8_t *pvs;
    float fogDistanceSquared;
    int32_t entityIndex;
    if (viewArea < 0)
        return;

    pvs = CM_ClusterPVS(CM_LeafCluster(viewLeaf));
    *(int32_t *)&fogDistanceSquared = VM_Call(sv_gameVM, GAME_GET_FOG_OPAQUE_DIST_SQ_BITS);
    if (fogDistanceSquared == FLT_MAX)
        fogDistanceSquared = 0.0f;

    for (entityIndex = 0;
         entityIndex < numEntities;
         ++entityIndex) {
        int32_t leaves[SV_ARCHIVED_VISIBILITY_MAX_LEAVES];
        int32_t lastLeaf;
        int32_t leafCount;
        int32_t leafIndex;

        archivedEntity_t *const entity =
            &svs.cachedSnapshotEntities[
                (firstEntity + entityIndex) %
                SERVER_CACHED_SNAPSHOT_ENTITY_COUNT];

        if (((uint32_t)entity->svFlags &
             SVF_SINGLECLIENT) != 0 &&
            entity->singleClient != clientNum) {
            continue;
        }
        if (((uint32_t)entity->svFlags &
             SVF_NOTSINGLECLIENT) != 0 &&
            entity->singleClient == clientNum) {
            continue;
        }
        if (entity->state.number == clientNum &&
            (frame->playerState.playerStateFlags &
             SV_PLAYERSTATE_FOLLOWING_FLAG) != 0) {
            continue;
        }

        if (((uint32_t)entity->svFlags &
             SVF_VISIBILITY_BYPASS_MASK) != 0) {
            SV_AddArchivedEntToSnapshot(entityIndex, entityNumbers);
            continue;
        }

        leafCount = CM_BoxLeafnums(entity->absmin, entity->absmax,
                           leaves, SV_ARCHIVED_VISIBILITY_MAX_LEAVES,
                           &lastLeaf);
        if (leafCount == 0)
            continue;

        /* coduo_lnxded 0x08097147: the leaf area goes straight to
         * CM_AreasConnected, whose own negative-area test is the only one. */
        leafIndex = 0;
        while (leafIndex < leafCount) {
            if (CM_AreasConnected(viewArea, CM_LeafArea(leaves[leafIndex])) != qfalse)
                break;
            ++leafIndex;
        }
        if (leafIndex == leafCount)
            continue;

        leafIndex = 0;
        while (leafIndex < leafCount) {
            const int32_t cluster =
                CM_LeafCluster(leaves[leafIndex]);
            if (cluster != -1 &&
                (pvs[cluster >> 3] &
                 (1u << (cluster & 7))) != 0) {
                break;
            }
            ++leafIndex;
        }
        if (leafIndex == leafCount)
            continue;

        if (fogDistanceSquared != 0.0f &&
            BoxDistSqrdExceeds(entity->absmin, entity->absmax,
                               origin, fogDistanceSquared) != qfalse) {
            continue;
        }

        SV_AddArchivedEntToSnapshot(entityIndex, entityNumbers);
    }
}

/* Source: CoDUOMP.exe 0x00464d10..0x00464d20.
 * Name: exact same-module Mac symbol SV_GetClientState. */
const clientState_t *SV_GetClientState(int32_t clientNum)
{
    return (const clientState_t *)VM_Call(sv_gameVM, GAME_GET_CLIENT_STATE, clientNum);
}

/* Source: CoDUOMP.exe 0x00464d30..0x00464d41.
 * Name: exact same-module Mac symbol SV_SetClientArchiveTime. */
void SV_SetClientArchiveTime(int32_t clientNum, int32_t archiveTime)
{
    VM_Call(sv_gameVM, GAME_SET_CLIENT_ARCHIVE_TIME, clientNum, archiveTime);
}

/* Source: CoDUOMP.exe 0x00464d50..0x00465609.
 * Name: exact same-module Mac symbol SV_GetCachedSnapshotInternal. The
 * archived-frame index is the cache key at record +0x00; the actual
 * millisecond server time follows at +0x04. Delta archives recursively recover
 * their base frame before merging
 * the sorted client stream; entity records are always decoded relative to the
 * live server baseline. */
serverCachedSnapshotFrame_t *
SV_GetCachedSnapshotInternal(int32_t archivedFrameIndex)
{
    /* coduo_lnxded 0x0809729f: function-scope frame/client cursors, the
     * message copied through message.data, the new client slot taken inside
     * each merge arm, and the frame counter published at the end of each
     * branch. */
    serverCachedSnapshotFrame_t *cachedFrame;
    serverCachedSnapshotFrame_t *oldFrame;
    archivedEntity_t *entity;
    serverCachedSnapshotClient_t *newClient;
    serverCachedSnapshotClient_t *oldClient;
    int32_t frameIndex;
    int32_t num;
    archivedSnapshotFrameIndex_t *archivedFrame;
    int32_t wrappedFirstByte;
    int32_t firstCopyBytes;
    int32_t oldestCachedFrame;
    int32_t deltaFrameIndex;
    int32_t oldClientIndex;
    int32_t oldClientNum;
    msg_t message;
    uint8_t archivePayload[SV_ARCHIVE_MESSAGE_BUFFER_SIZE];

    archivedFrame = &svs.archivedSnapshotFrames[archivedFrameIndex % SERVER_ARCHIVED_SNAPSHOT_FRAME_COUNT];
    if (archivedFrame->firstByte < svs.nextArchivedSnapshotBuffer - SERVER_ARCHIVED_SNAPSHOT_BUFFER_SIZE)
        return NULL;

    oldestCachedFrame = svs.nextCachedSnapshotFrames - SERVER_CACHED_SNAPSHOT_FRAME_COUNT;
    if (oldestCachedFrame < 0)
        oldestCachedFrame = 0;

    for (frameIndex = svs.nextCachedSnapshotFrames - 1; frameIndex >= oldestCachedFrame; frameIndex--) {
        cachedFrame = &svs.cachedSnapshotFrames[frameIndex % SERVER_CACHED_SNAPSHOT_FRAME_COUNT];
        if (cachedFrame->archivedFrameIndex != archivedFrameIndex)
            continue;
        if (cachedFrame->firstEntity < svs.nextCachedSnapshotEntities - SERVER_CACHED_SNAPSHOT_ENTITY_COUNT)
            break;
        if (cachedFrame->firstClient < svs.nextCachedSnapshotClients - SERVER_CACHED_SNAPSHOT_CLIENT_COUNT)
            break;
        return cachedFrame;
    }

    MSG_Init(&message, archivePayload, sizeof(archivePayload));
    message.cursize = archivedFrame->byteCount;

    wrappedFirstByte = archivedFrame->firstByte % SERVER_ARCHIVED_SNAPSHOT_BUFFER_SIZE;
    firstCopyBytes = SERVER_ARCHIVED_SNAPSHOT_BUFFER_SIZE - wrappedFirstByte;
    if (message.cursize <= firstCopyBytes) {
        memcpy(message.data, &svs.archivedSnapshotBuffer[wrappedFirstByte], message.cursize);
    } else {
        memcpy(message.data, &svs.archivedSnapshotBuffer[wrappedFirstByte], firstCopyBytes);
        memcpy(message.data + firstCopyBytes, svs.archivedSnapshotBuffer, message.cursize - firstCopyBytes);
    }

    if (!MSG_ReadBit(&message)) {
        deltaFrameIndex = MSG_ReadLong(&message);
        if (deltaFrameIndex < svs.nextArchivedSnapshotFrames - SERVER_ARCHIVED_SNAPSHOT_FRAME_COUNT)
            return NULL;

        archivedFrame = &svs.archivedSnapshotFrames[deltaFrameIndex % SERVER_ARCHIVED_SNAPSHOT_FRAME_COUNT];
        if (archivedFrame->firstByte < svs.nextArchivedSnapshotBuffer - SERVER_ARCHIVED_SNAPSHOT_BUFFER_SIZE)
            return NULL;

        oldFrame = SV_GetCachedSnapshotInternal(deltaFrameIndex);
        if (!oldFrame)
            return NULL;

        cachedFrame = &svs.cachedSnapshotFrames[svs.nextCachedSnapshotFrames % SERVER_CACHED_SNAPSHOT_FRAME_COUNT];
        cachedFrame->archivedFrameIndex = archivedFrameIndex;
        cachedFrame->numEntities = 0;
        cachedFrame->firstEntity = svs.nextCachedSnapshotEntities;
        cachedFrame->numClients = 0;
        cachedFrame->firstClient = svs.nextCachedSnapshotClients;
        cachedFrame->decodedFromDelta = qtrue;
        cachedFrame->messageTime = MSG_ReadLong(&message);

        oldClientIndex = 0;
        oldClient = NULL;
        if (oldClientIndex >= oldFrame->numClients) {
            oldClientNum = SV_ARCHIVE_NO_OLD_CLIENT;
        } else {
            oldClient = &svs.cachedSnapshotClients[(oldFrame->firstClient + oldClientIndex) % SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
            oldClientNum = oldClient->snapshot.clientNum;
        }

        while (MSG_ReadBit(&message)) {
            num = MSG_ReadBits(&message, SV_ARCHIVE_CLIENT_NUMBER_BITS);
            if (message.readcount > message.cursize)
                Com_Error(ERR_DROP, "\x15" "SV_GetCachedSnapshot: end of message");

            while (oldClientNum < num) {
                oldClientIndex++;
                if (oldClientIndex >= oldFrame->numClients) {
                    oldClientNum = SV_ARCHIVE_NO_OLD_CLIENT;
                } else {
                    oldClient = &svs.cachedSnapshotClients[(oldFrame->firstClient + oldClientIndex) % SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
                    oldClientNum = oldClient->snapshot.clientNum;
                }
            }

            if (oldClientNum == num) {
                newClient = &svs.cachedSnapshotClients[svs.nextCachedSnapshotClients % SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
                MSG_ReadDeltaClient(&message, &oldClient->snapshot, &newClient->snapshot, num);
                newClient->playerStateValid = MSG_ReadBit(&message);
                if (newClient->playerStateValid)
                    MSG_ReadDeltaPlayerstate(&message, &oldClient->playerState, &newClient->playerState);
                svs.nextCachedSnapshotClients++;
                if (svs.nextCachedSnapshotClients >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
                    Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotClients wrapped");
                cachedFrame->numClients++;

                oldClientIndex++;
                if (oldClientIndex >= oldFrame->numClients) {
                    oldClientNum = SV_ARCHIVE_NO_OLD_CLIENT;
                } else {
                    oldClient = &svs.cachedSnapshotClients[(oldFrame->firstClient + oldClientIndex) % SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
                    oldClientNum = oldClient->snapshot.clientNum;
                }
            } else {
                newClient = &svs.cachedSnapshotClients[svs.nextCachedSnapshotClients % SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
                MSG_ReadDeltaClient(&message, NULL, &newClient->snapshot, num);
                newClient->playerStateValid = MSG_ReadBit(&message);
                if (newClient->playerStateValid)
                    MSG_ReadDeltaPlayerstate(&message, NULL, &newClient->playerState);
                svs.nextCachedSnapshotClients++;
                if (svs.nextCachedSnapshotClients >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
                    Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotClients wrapped");
                cachedFrame->numClients++;
            }
        }

        while (1) {
            num = MSG_ReadBits(&message, SV_SNAPSHOT_ENTITY_NUMBER_BITS);
            if (num == SV_SNAPSHOT_ENTITY_END_NUMBER)
                break;
            if (message.readcount > message.cursize)
                Com_Error(ERR_DROP, "\x15" "SV_GetCachedSnapshot: end of message");
            entity = &svs.cachedSnapshotEntities[svs.nextCachedSnapshotEntities % SERVER_CACHED_SNAPSHOT_ENTITY_COUNT];
            MSG_ReadDeltaArchivedEntity(&message, &sv.svEntities[num].baseline, entity, num);
            svs.nextCachedSnapshotEntities++;
            if (svs.nextCachedSnapshotEntities >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
                Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotEntities wrapped");
            cachedFrame->numEntities++;
        }

        svs.nextCachedSnapshotFrames++;
        if (svs.nextCachedSnapshotFrames >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
            Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotFrames wrapped");
    } else {
        cachedFrame = &svs.cachedSnapshotFrames[svs.nextCachedSnapshotFrames % SERVER_CACHED_SNAPSHOT_FRAME_COUNT];
        cachedFrame->archivedFrameIndex = archivedFrameIndex;
        cachedFrame->numEntities = 0;
        cachedFrame->firstEntity = svs.nextCachedSnapshotEntities;
        cachedFrame->numClients = 0;
        cachedFrame->firstClient = svs.nextCachedSnapshotClients;
        cachedFrame->decodedFromDelta = qfalse;
        cachedFrame->messageTime = MSG_ReadLong(&message);

        while (MSG_ReadBit(&message)) {
            num = MSG_ReadBits(&message, SV_ARCHIVE_CLIENT_NUMBER_BITS);
            if (message.readcount > message.cursize)
                Com_Error(ERR_DROP, "\x15" "SV_GetCachedSnapshot: end of message");
            newClient = &svs.cachedSnapshotClients[svs.nextCachedSnapshotClients % SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
            MSG_ReadDeltaClient(&message, NULL, &newClient->snapshot, num);
            newClient->playerStateValid = MSG_ReadBit(&message);
            if (newClient->playerStateValid)
                MSG_ReadDeltaPlayerstate(&message, NULL, &newClient->playerState);
            svs.nextCachedSnapshotClients++;
            if (svs.nextCachedSnapshotClients >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
                Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotClients wrapped");
            cachedFrame->numClients++;
        }

        while (1) {
            num = MSG_ReadBits(&message, SV_SNAPSHOT_ENTITY_NUMBER_BITS);
            if (num == SV_SNAPSHOT_ENTITY_END_NUMBER)
                break;
            if (message.readcount > message.cursize)
                Com_Error(ERR_DROP, "\x15" "SV_GetCachedSnapshot: end of message");
            entity = &svs.cachedSnapshotEntities[svs.nextCachedSnapshotEntities % SERVER_CACHED_SNAPSHOT_ENTITY_COUNT];
            MSG_ReadDeltaArchivedEntity(&message, &sv.svEntities[num].baseline, entity, num);
            svs.nextCachedSnapshotEntities++;
            if (svs.nextCachedSnapshotEntities >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
                Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotEntities wrapped");
            cachedFrame->numEntities++;
        }

        svs.nextCachedSnapshotFrames++;
        if (svs.nextCachedSnapshotFrames >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
            Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotFrames wrapped");
    }

    return cachedFrame;
}

/* Source: CoDUOMP.exe 0x00465610..0x004656b6.
 * Name: exact same-module Mac symbol SV_GetCachedSnapshot. archiveTime is an
 * in/out millisecond offset: clamping an unavailable request rewrites it to
 * the oldest representable archive time, while complete lookup failure clears
 * it to zero. */
serverCachedSnapshotFrame_t *
SV_GetCachedSnapshot(int32_t *archiveTime)
{
    int32_t archivedFrameIndex;
    serverCachedSnapshotFrame_t *cachedFrame;

    if (!svs.archiveEnabled)
        return NULL;
    if (*archiveTime <= 0)
        return NULL;

    archivedFrameIndex = svs.nextArchivedSnapshotFrames -
        sv_fps->integer * *archiveTime / 1000;

    if (archivedFrameIndex < svs.nextArchivedSnapshotFrames - SERVER_ARCHIVED_SNAPSHOT_FRAME_COUNT) {
        archivedFrameIndex = svs.nextArchivedSnapshotFrames - SERVER_ARCHIVED_SNAPSHOT_FRAME_COUNT;
        *archiveTime = 1000 * (svs.nextArchivedSnapshotFrames - archivedFrameIndex) / sv_fps->integer;
    }

    if (archivedFrameIndex < 0) {
        archivedFrameIndex = 0;
        *archiveTime = 1000 * svs.nextArchivedSnapshotFrames / sv_fps->integer;
    }

    for (; archivedFrameIndex < svs.nextArchivedSnapshotFrames; archivedFrameIndex++) {
        cachedFrame = SV_GetCachedSnapshotInternal(archivedFrameIndex);
        if (cachedFrame)
            return cachedFrame;
    }

    *archiveTime = 0;
    return NULL;
}

/* Source: CoDUOMP.exe 0x004656c0..0x004656d1, recovered from an exporter
 * function-boundary gap.
 * Name and signature: exact same-module Mac symbol
 * SV_GetFollowPlayerState. The Windows internal register convention supplies
 * clientNum in ECX and playerStateOut in EAX before forwarding VM command 10. */
qboolean SV_GetFollowPlayerState(
    int32_t clientNum, playerState_t *playerStateOut)
{
    return VM_Call(sv_gameVM, GAME_GET_FOLLOW_PLAYER_STATE, clientNum, playerStateOut);
}

/* Source: CoDUOMP.exe 0x004656e0..0x00465738.
 * Name: exact same-module Mac symbol SV_GetCurrentClientInfo. The active-state
 * gate is read from the engine client slot; player state and client state are
 * then obtained through game-VM commands 10 and 19 respectively. */
qboolean SV_GetCurrentClientInfo(
    int32_t clientNum, playerState_t *playerStateOut,
    clientState_t *clientInfoOut)
{
    const clientState_t *currentClientState;

    if (svs.clients[clientNum].state != CS_ACTIVE)
        return qfalse;

    if (SV_GetFollowPlayerState(
            clientNum, playerStateOut) == qfalse) {
        return qfalse;
    }

    currentClientState = SV_GetClientState(clientNum);
    memcpy(
        clientInfoOut, currentClientState,
        sizeof(*clientInfoOut));
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00465740..0x0046592c.
 * Name: exact same-module Mac symbol SV_GetArchivedClientInfo. Cached player
 * states retain their original snapshot clock, so every nonzero absolute
 * timestamp proven by the machine code is rebased to current server time
 * after the record copy. deltaTime itself is adjusted unconditionally. */
qboolean SV_GetArchivedClientInfo(
    int32_t clientNum, int32_t *archiveTime,
    playerState_t *playerStateOut,
    clientState_t *clientInfoOut)
{
    int32_t timeDelta;
    int32_t clientIndex;

    serverCachedSnapshotFrame_t *const cachedFrame =
        SV_GetCachedSnapshot(archiveTime);
    if (cachedFrame == NULL) {
        if (*archiveTime <= 0) {
            return SV_GetCurrentClientInfo(
                clientNum, playerStateOut, clientInfoOut);
        }
        return qfalse;
    }

    timeDelta = svs.time - cachedFrame->messageTime;
    for (clientIndex = 0;
         clientIndex < cachedFrame->numClients;
         ++clientIndex) {
        int32_t hudIndex;

        const serverCachedSnapshotClient_t *const cachedClient =
            &svs.cachedSnapshotClients[
                (cachedFrame->firstClient + clientIndex) %
                    SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
        if (cachedClient->snapshot.clientNum != clientNum)
            continue;
        if (cachedClient->playerStateValid == qfalse)
            return qfalse;

        *playerStateOut = cachedClient->playerState;
        memcpy(
            clientInfoOut, &cachedClient->snapshot,
            sizeof(*clientInfoOut));

        if (playerStateOut->commandTime != 0)
            playerStateOut->commandTime += timeDelta;
        if (playerStateOut->pmTime != 0)
            playerStateOut->pmTime += timeDelta;
        if (playerStateOut->foliageSoundTime != 0)
            playerStateOut->foliageSoundTime += timeDelta;
        if (playerStateOut->fatigueSoundTime != 0)
            playerStateOut->fatigueSoundTime += timeDelta;
        if (playerStateOut->lastJumpCommandTime != 0)
            playerStateOut->lastJumpCommandTime += timeDelta;
        if (playerStateOut->viewHeightLerpTime != 0)
            playerStateOut->viewHeightLerpTime += timeDelta;
        if (playerStateOut->motionState.shellshock.time != 0) {
            playerStateOut->motionState.shellshock.time +=
                timeDelta;
        }

        for (hudIndex = 0;
             hudIndex < PLAYERSTATE_HUD_ELEM_COUNT;
             ++hudIndex) {
            hudElem_t *const hud =
                &playerStateOut->hudArchival[hudIndex];
            if (hud->timerValue != 0)
                hud->timerValue += timeDelta;
            if (hud->fadeStartTime != 0)
                hud->fadeStartTime += timeDelta;
            if (hud->scaleStartTime != 0)
                hud->scaleStartTime += timeDelta;
            if (hud->moveStartTime != 0)
                hud->moveStartTime += timeDelta;
        }

        playerStateOut->deltaTime += timeDelta;
        return qtrue;
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x00465930..0x00465d31.
 * Name: exact same-module Mac symbol SV_BuildClientSnapshot. The current
 * player state always supplies the view origin and followed-player state;
 * archive mode changes only the entity/client records selected for this
 * outgoing snapshot and rebases the four proven entity timestamps. */
void SV_BuildClientSnapshot(client_t *client)
{
    snapshotEntityNumbers_t visibleEntities;
    int32_t clientNum;
    int32_t archiveTime;
    serverCachedSnapshotFrame_t *archiveFrame;
    int32_t archiveTimeDelta;
    const playerState_t *gamePlayerState;
    int32_t clientEntityNum;
    vec3_t viewOrigin;
    int32_t visibleIndex;
    int32_t archivedClientIndex;

    clientSnapshot_t *const snapshotFrame =
        &client->snapshotFrames[
            client->netchan.outgoingSequence &
                (SERVER_CLIENT_SNAPSHOT_FRAME_COUNT - 1)];
    snapshotFrame->numEntities = 0;
    snapshotFrame->numClients = 0;

    if (client->gentity == NULL || client->state == CS_ZOMBIE)
        return;

    snapshotFrame->firstEntity =
        svs.nextEntityStateSnapshot;
    snapshotFrame->firstClient =
        svs.nextClientSnapshot;
    if (sv.state != SS_GAME)
        return;

    visibleEntities.count = 0;

    clientNum = (int32_t)(client - svs.clients);
    archiveTime = SV_GetClientArchiveTime(clientNum);
    archiveFrame = SV_GetCachedSnapshot(&archiveTime);
    SV_SetClientArchiveTime(clientNum, archiveTime);

    archiveTimeDelta = archiveFrame != NULL
            ? svs.time - archiveFrame->messageTime
            : 0;

    gamePlayerState = SV_GameClientNum(clientNum);
    snapshotFrame->playerState = *gamePlayerState;

    clientEntityNum = snapshotFrame->playerState.psClientNum;
    if (clientEntityNum < 0 ||
        clientEntityNum >= MAX_GENTITIES) {
        Com_Error(
            ERR_DROP,
            "\x15" "SV_BuildClientSnapshot: bad gEnt");
    }

    viewOrigin[0] = snapshotFrame->playerState.psOrigin[0];
    viewOrigin[1] = snapshotFrame->playerState.psOrigin[1];
    viewOrigin[2] = snapshotFrame->playerState.psOrigin[2] +
        snapshotFrame->playerState.viewHeightCurrent;
    AddLeanToPosition(
        viewOrigin,
        snapshotFrame->playerState.viewAngles[1],
        snapshotFrame->playerState.leanFraction,
        16.0f, 20.0f);

    if (archiveFrame == NULL) {
        int32_t visibleIndex;
        int32_t snapshotClientNum;

        SV_AddEntitiesVisibleFromPoint(
            viewOrigin, clientEntityNum, &visibleEntities);

        for (visibleIndex = 0;
             visibleIndex < visibleEntities.count;
             ++visibleIndex) {
            const sharedEntity_t *const gentity =
                SV_GentityNum(
                    visibleEntities.entityRefs[visibleIndex]);
            serverSnapshotEntity_t *const destination =
                &svs.entityStateSnapshots[
                    svs.nextEntityStateSnapshot %
                        svs.numEntityStateSnapshots];
            *destination = gentity->entityState;

            ++svs.nextEntityStateSnapshot;
            if (svs.nextEntityStateSnapshot >=
                SV_SNAPSHOT_COUNTER_WRAP_LIMIT) {
                Com_Error(
                    ERR_FATAL,
                    "\x15" "svs.nextSnapshotEntities wrapped");
            }
            ++snapshotFrame->numEntities;
        }

        /* Retail 0x00465b19 walks the client parameter's own slot. */
        for (snapshotClientNum = 0, client = svs.clients;
             snapshotClientNum < sv_maxclients->integer;
             ++snapshotClientNum, ++client) {
            clientState_t *destination;

            if (client->state < CS_CONNECTED) {
                continue;
            }

            destination = &svs.clientSnapshots[
                    svs.nextClientSnapshot %
                        svs.numClientSnapshots];
            *destination =
                *SV_GetClientState(snapshotClientNum);

            ++svs.nextClientSnapshot;
            if (svs.nextClientSnapshot >=
                SV_SNAPSHOT_COUNTER_WRAP_LIMIT) {
                Com_Error(
                    ERR_FATAL,
                    "\x15" "svs.nextSnapshotClients wrapped");
            }
            ++snapshotFrame->numClients;
        }
        return;
    }

    SV_AddCachedEntitiesVisibleFromPoint(
        archiveFrame->numEntities,
        archiveFrame->firstEntity,
        viewOrigin, clientEntityNum,
        &visibleEntities, snapshotFrame);

    for (visibleIndex = 0;
         visibleIndex < visibleEntities.count;
         ++visibleIndex) {
        const archivedEntity_t *const archivedEntity =
            &svs.cachedSnapshotEntities[
                (archiveFrame->firstEntity +
                 visibleEntities.entityRefs[visibleIndex]) %
                    SERVER_CACHED_SNAPSHOT_ENTITY_COUNT];
        serverSnapshotEntity_t *const destination =
            &svs.entityStateSnapshots[
                svs.nextEntityStateSnapshot %
                    svs.numEntityStateSnapshots];
        *destination = archivedEntity->state;

        if (destination->pos.trTime != 0)
            destination->pos.trTime += archiveTimeDelta;
        if (destination->apos.trTime != 0)
            destination->apos.trTime += archiveTimeDelta;
        if (destination->time != 0)
            destination->time += archiveTimeDelta;
        if (destination->time2 != 0)
            destination->time2 += archiveTimeDelta;

        ++svs.nextEntityStateSnapshot;
        if (svs.nextEntityStateSnapshot >=
            SV_SNAPSHOT_COUNTER_WRAP_LIMIT) {
            Com_Error(
                ERR_FATAL,
                "\x15" "svs.nextSnapshotEntities wrapped");
        }
        ++snapshotFrame->numEntities;
    }

    for (archivedClientIndex = 0;
         archivedClientIndex < archiveFrame->numClients;
         ++archivedClientIndex) {
        const serverCachedSnapshotClient_t *const archivedClient =
            &svs.cachedSnapshotClients[
                (archiveFrame->firstClient +
                 archivedClientIndex) %
                    SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
        clientState_t *const destination =
            &svs.clientSnapshots[
                svs.nextClientSnapshot %
                    svs.numClientSnapshots];
        *destination = archivedClient->snapshot;

        ++svs.nextClientSnapshot;
        if (svs.nextClientSnapshot >=
            SV_SNAPSHOT_COUNTER_WRAP_LIMIT) {
            Com_Error(
                ERR_FATAL,
                "\x15" "svs.nextSnapshotClients wrapped");
        }
        ++snapshotFrame->numClients;
    }
}
#endif

#if !defined(SERVER_SNAPSHOT_ARCHIVE_C_PIECE) || SERVER_SNAPSHOT_ARCHIVE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00466160..0x00466bc7.
 * Name: exact same-module Mac symbol SV_ArchiveSnapshot. A live current-server
 * cache frame supplies the delta baseline; otherwise this frame is serialized
 * in full and retained in the entity/client/frame cache rings. Both forms are
 * then copied into the long-lived circular archive byte buffer. */
void SV_ArchiveSnapshot(void)
{
    /* coduo_lnxded 0x08098e10: the delta archive is written from inside the
     * cached-frame search (continue/break tests), the full archive follows
     * the loop, and every entity is written against its sv.svEntities
     * baseline through a client-pointer walk and VectorCopy bounds. */
    int32_t e;
    sharedEntity_t *ent;
    archivedEntity_t archEnt;
    svEntity_t *svEnt;
    int32_t i;
    client_t *cl;
    archivedSnapshotFrameIndex_t *archivedFrame;
    int32_t wrappedFirstByte;
    int32_t firstCopyBytes;
    playerState_t ps;
    serverCachedSnapshotFrame_t *frame;
    int32_t oldestCachedFrame;
    int32_t minimumArchivedFrame;
    serverCachedSnapshotClient_t *cachedClient;
    archivedEntity_t *cachedEntity;
    int32_t numClients;
    int32_t numOldClients;
    int32_t clientNum;
    int32_t oldClientIndex;
    int32_t oldClientNum;
    msg_t msg;
    uint8_t msgBuffer[SV_ARCHIVE_MESSAGE_BUFFER_SIZE];

    if (sv.state != SS_GAME)
        return;
    if (!svs.archiveEnabled)
        return;

    MSG_Init(&msg, msgBuffer, sizeof(msgBuffer));

    oldestCachedFrame = svs.nextCachedSnapshotFrames - SERVER_CACHED_SNAPSHOT_FRAME_COUNT;
    if (oldestCachedFrame < 0)
        oldestCachedFrame = 0;
    minimumArchivedFrame = svs.nextArchivedSnapshotFrames - sv_fps->integer;

    for (i = svs.nextCachedSnapshotFrames - 1; i >= oldestCachedFrame; i--) {
        frame = &svs.cachedSnapshotFrames[i % SERVER_CACHED_SNAPSHOT_FRAME_COUNT];
        if (frame->archivedFrameIndex < minimumArchivedFrame)
            continue;
        if (frame->decodedFromDelta)
            continue;
        if (frame->firstEntity < svs.nextCachedSnapshotEntities - SERVER_CACHED_SNAPSHOT_ENTITY_COUNT)
            break;
        if (frame->firstClient < svs.nextCachedSnapshotClients - SERVER_CACHED_SNAPSHOT_CLIENT_COUNT)
            break;

        MSG_WriteBit0(&msg);
        MSG_WriteLong(&msg, frame->archivedFrameIndex);
        MSG_WriteLong(&msg, svs.time);

        numClients = sv_maxclients->integer;
        numOldClients = frame->numClients;
        cachedClient = NULL;
        clientNum = 0;
        oldClientIndex = 0;
        while (clientNum < numClients || oldClientIndex < numOldClients) {
            if (clientNum < numClients && svs.clients[clientNum].state < CS_CONNECTED) {
                clientNum++;
                continue;
            }

            if (oldClientIndex >= numOldClients) {
                oldClientNum = SV_ARCHIVE_CLIENT_SORT_END;
            } else {
                cachedClient = &svs.cachedSnapshotClients[(frame->firstClient + oldClientIndex) % SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
                oldClientNum = cachedClient->snapshot.clientNum;
            }

            if (clientNum == oldClientNum) {
                MSG_WriteDeltaClient(&msg, &cachedClient->snapshot, SV_GetClientState(clientNum), qtrue);
                if (SV_GetFollowPlayerState(clientNum, &ps)) {
                    MSG_WriteBit1(&msg);
                    MSG_WriteDeltaPlayerstate(&msg, &cachedClient->playerState, &ps);
                } else {
                    MSG_WriteBit0(&msg);
                }
                oldClientIndex++;
                clientNum++;
                continue;
            }

            if (clientNum < oldClientNum) {
                MSG_WriteDeltaClient(&msg, NULL, SV_GetClientState(clientNum), qtrue);
                if (SV_GetFollowPlayerState(clientNum, &ps)) {
                    MSG_WriteBit1(&msg);
                    MSG_WriteDeltaPlayerstate(&msg, NULL, &ps);
                } else {
                    MSG_WriteBit0(&msg);
                }
                clientNum++;
                continue;
            }

            if (clientNum > oldClientNum)
                oldClientIndex++;
        }
        MSG_WriteBit0(&msg);

        for (e = 0; e < sv.num_entities; e++) {
            ent = SV_GentityNum(e);
            if (!ent->linked)
                continue;
            if (ent->svFlags & SVF_NOCLIENT)
                continue;
            svEnt = SV_SvEntityForGentity(ent);
            if (!(ent->svFlags & SVF_VISIBILITY_BYPASS_MASK) && !svEnt->numClusters && !ent->soundTime)
                continue;

            archEnt.state = ent->entityState;
            archEnt.svFlags = ent->svFlags;
            if (ent->soundTime)
                archEnt.svFlags |= SVF_LOOPED_FX;
            archEnt.singleClient = ent->singleClient;
            VectorCopy(ent->absMin, archEnt.absmin);
            VectorCopy(ent->absMax, archEnt.absmax);
            MSG_WriteDeltaArchivedEntity(&msg, &sv.svEntities[ent->entityState.number].baseline, &archEnt, qtrue);
        }
        goto archive;
    }

    MSG_WriteBit1(&msg);
    MSG_WriteLong(&msg, svs.time);

    frame = &svs.cachedSnapshotFrames[svs.nextCachedSnapshotFrames % SERVER_CACHED_SNAPSHOT_FRAME_COUNT];
    frame->archivedFrameIndex = svs.nextArchivedSnapshotFrames;
    frame->numEntities = 0;
    frame->firstEntity = svs.nextCachedSnapshotEntities;
    frame->numClients = 0;
    frame->firstClient = svs.nextCachedSnapshotClients;
    frame->decodedFromDelta = qfalse;
    frame->messageTime = svs.time;

    for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++) {
        if (cl->state < CS_CONNECTED)
            continue;
        cachedClient = &svs.cachedSnapshotClients[svs.nextCachedSnapshotClients % SERVER_CACHED_SNAPSHOT_CLIENT_COUNT];
        cachedClient->snapshot = *SV_GetClientState(i);
        MSG_WriteDeltaClient(&msg, NULL, &cachedClient->snapshot, qtrue);
        cachedClient->playerStateValid = SV_GetFollowPlayerState(i, &cachedClient->playerState);
        if (cachedClient->playerStateValid) {
            MSG_WriteBit1(&msg);
            MSG_WriteDeltaPlayerstate(&msg, NULL, &cachedClient->playerState);
        } else {
            MSG_WriteBit0(&msg);
        }
        svs.nextCachedSnapshotClients++;
        if (svs.nextCachedSnapshotClients >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
            Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotClients wrapped");
        frame->numClients++;
    }
    MSG_WriteBit0(&msg);

    for (e = 0; e < sv.num_entities; e++) {
        ent = SV_GentityNum(e);
        if (!ent->linked)
            continue;
        if (ent->svFlags & SVF_NOCLIENT)
            continue;
        svEnt = SV_SvEntityForGentity(ent);
        if (!(ent->svFlags & SVF_VISIBILITY_BYPASS_MASK) && !svEnt->numClusters && !ent->soundTime)
            continue;

        cachedEntity = &svs.cachedSnapshotEntities[svs.nextCachedSnapshotEntities % SERVER_CACHED_SNAPSHOT_ENTITY_COUNT];
        cachedEntity->state = ent->entityState;
        cachedEntity->svFlags = ent->svFlags;
        if (ent->soundTime)
            cachedEntity->svFlags |= SVF_LOOPED_FX;
        cachedEntity->singleClient = ent->singleClient;
        VectorCopy(ent->absMin, cachedEntity->absmin);
        VectorCopy(ent->absMax, cachedEntity->absmax);
        MSG_WriteDeltaArchivedEntity(&msg, &sv.svEntities[ent->entityState.number].baseline, cachedEntity, qtrue);
        svs.nextCachedSnapshotEntities++;
        if (svs.nextCachedSnapshotEntities >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
            Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotEntities wrapped");
        frame->numEntities++;
    }

    svs.nextCachedSnapshotFrames++;
    if (svs.nextCachedSnapshotFrames >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
        Com_Error(ERR_FATAL, "\x15" "svs.nextCachedSnapshotFrames wrapped");

archive:
    MSG_WriteBits(&msg, SV_SNAPSHOT_ENTITY_END_NUMBER, SV_SNAPSHOT_ENTITY_NUMBER_BITS);

    archivedFrame = &svs.archivedSnapshotFrames[svs.nextArchivedSnapshotFrames % SERVER_ARCHIVED_SNAPSHOT_FRAME_COUNT];
    archivedFrame->firstByte = svs.nextArchivedSnapshotBuffer;
    archivedFrame->byteCount = msg.cursize;

    wrappedFirstByte = svs.nextArchivedSnapshotBuffer % SERVER_ARCHIVED_SNAPSHOT_BUFFER_SIZE;
    svs.nextArchivedSnapshotBuffer += msg.cursize;
    if (svs.nextArchivedSnapshotBuffer >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
        Com_Error(ERR_FATAL, "\x15" "svs.nextArchivedSnapshotBuffer wrapped");

    firstCopyBytes = SERVER_ARCHIVED_SNAPSHOT_BUFFER_SIZE - wrappedFirstByte;
    if (msg.cursize <= firstCopyBytes) {
        memcpy(&svs.archivedSnapshotBuffer[wrappedFirstByte], msg.data, msg.cursize);
    } else {
        memcpy(&svs.archivedSnapshotBuffer[wrappedFirstByte], msg.data, firstCopyBytes);
        memcpy(svs.archivedSnapshotBuffer, msg.data + firstCopyBytes, msg.cursize - firstCopyBytes);
    }

    svs.nextArchivedSnapshotFrames++;
    if (svs.nextArchivedSnapshotFrames >= SV_SNAPSHOT_COUNTER_WRAP_LIMIT)
        Com_Error(ERR_FATAL, "\x15" "svs.nextArchivedSnapshotFrames wrapped");
}
#endif
