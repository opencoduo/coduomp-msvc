#include "reference_static_assert.h"
#include "dobj.h"

#include "qcommon/q_memory.h"
#include "qcommon/qcommon_runtime_types.h"

#include <stdint.h>

int32_t com_skelTimeStamp;
/* Region-1 statics of the common unit. objBuf, objAlloced,
 * serverObjMap and clientObjMap are the later Call of Duty spellings; with them
 * and objHint (a choice for the last-allocated index) the name hash gives
 * retail's 0x00969228, 0x00969118, 0x00968918, 0x00981e90 and 0x00968910. */
static int32_t objHint;
static uint16_t serverObjMap[DOBJ_SERVER_HANDLE_COUNT];
static uint8_t objAlloced[DOBJ_ALLOC_STATE_BYTES];
static DObj objBuf[DOBJ_POOL_COUNT];
static uint16_t clientObjMap[DOBJ_CLIENT_HANDLE_COUNT];
extern qboolean comDObjInitialized; /* region 2 0x0389fd28, defined with the common.c globals (com_print.c) */

enum {
    DOBJ_CLIENT_OWNERSHIP = 1,
    DOBJ_SERVER_OWNERSHIP = 2,
    DOBJ_ANY_OWNERSHIP = DOBJ_CLIENT_OWNERSHIP | DOBJ_SERVER_OWNERSHIP
};

void Com_Error(errorParm_t code, const char *format, ...);

/*
 * Complete common DObj pool subsystem.  Windows CoDUOMP.exe retains the
 * accessors at 0x0043cf50..0x0043cf8b and the allocator/lifecycle cluster at
 * 0x0043cf90..0x0043d293.  Linux coduo_lnxded retains the same ten operations
 * at 0x08072593..0x08072a35.  Its former primary/secondary reconstruction
 * names correspond exactly to the original client/server tables: 1152 client
 * handles, 1024 server handles, and two ownership bits per 1024 pool slots.
 */

DObj *Com_GetClientDObj(int32_t entityNum)
{
    int16_t handle;

    /* Retail 0x0043cf50 has no entity-number range check. */
    handle =
        (int16_t)clientObjMap[entityNum];
    return handle != 0 ? &objBuf[handle] : NULL;
}

DObj *Com_GetServerDObj(int32_t entityNum)
{
    /* Two reads of the handle (one load after CSE, retail 0x0043cf70) make an
     * inlining caller bind entityNum to a variable rather than forward its own
     * load; SV_LinkEntity's local registers at 0x004674c5 depend on it. */
    return serverObjMap[entityNum] ? &objBuf[(int16_t)serverObjMap[entityNum]] : NULL;
}

int32_t Com_GetFreeDObjIndex(void)
{
    int32_t slot;

    /* Retail loads the state byte and tests it against an int mask
     * (0x0043cfa8..0x0043cfba). */
    for (slot = objHint + 1;
         slot < DOBJ_POOL_COUNT; ++slot) {
        if (!(objAlloced[slot >> 2] & (DOBJ_ANY_OWNERSHIP << ((slot & 3) * 2)))) {
            objHint = slot;
            return slot;
        }
    }

    for (slot = 1; slot <= objHint; ++slot) {
        if (!(objAlloced[slot >> 2] & (DOBJ_ANY_OWNERSHIP << ((slot & 3) * 2)))) {
            objHint = slot;
            return slot;
        }
    }

    Com_Error(ERR_DROP, "\x15" "No free DObjs");
    return 0;
}

void Com_ClientDObjCreate(const DObjModel *models, uint16_t modelCount,
                          XAnimTree *runtimeTree,
                          int32_t entityNum, uint16_t gameId)
{
    int32_t slot;

    slot = Com_GetFreeDObjIndex();

    objAlloced[slot >> 2] |= DOBJ_CLIENT_OWNERSHIP << ((slot & 3) * 2);
    clientObjMap[entityNum] = (uint16_t)slot;
    DObjCreate(models, modelCount, runtimeTree, &objBuf[slot], gameId);
}

void Com_ServerDObjCreate(const DObjModel *models, uint16_t modelCount,
                          XAnimTree *runtimeTree,
                          int32_t entityNum, uint16_t gameId)
{
    int32_t slot;

    slot = Com_GetFreeDObjIndex();

    objAlloced[slot >> 2] |= DOBJ_SERVER_OWNERSHIP << ((slot & 3) * 2);
    serverObjMap[entityNum] = (uint16_t)slot;
    DObjCreate(models, modelCount, runtimeTree, &objBuf[slot], gameId);
}

void Com_SafeClientDObjFree(int32_t entityNum,
                            qboolean releaseRuntimeTree)
{
    int32_t slot;

    slot =
        (int16_t)clientObjMap[entityNum];

    if (slot == 0) {
        return;
    }

    clientObjMap[entityNum] = 0;
    objAlloced[slot >> 2] &= ~(DOBJ_CLIENT_OWNERSHIP << ((slot & 3) * 2));
    if (!(objAlloced[slot >> 2] & (DOBJ_ANY_OWNERSHIP << ((slot & 3) * 2)))) {
        DObjFree(&objBuf[slot], releaseRuntimeTree);
    }
}

void Com_SafeServerDObjFree(int32_t entityNum,
                            qboolean releaseRuntimeTree)
{
    int32_t slot;

    slot =
        (int16_t)serverObjMap[entityNum];

    if (slot == 0) {
        return;
    }

    serverObjMap[entityNum] = 0;
    objAlloced[slot >> 2] &= ~(DOBJ_SERVER_OWNERSHIP << ((slot & 3) * 2));
    if (!(objAlloced[slot >> 2] & (DOBJ_ANY_OWNERSHIP << ((slot & 3) * 2)))) {
        DObjFree(&objBuf[slot], releaseRuntimeTree);
    }
}

void Com_MirrorServerDObjsToClient(void)
{
    int32_t entityNum;

    for (entityNum = 0;
         entityNum < DOBJ_SERVER_HANDLE_COUNT; ++entityNum) {
        int32_t slot;

        Com_SafeClientDObjFree(entityNum, qfalse);

        slot =
            (int16_t)serverObjMap[entityNum];
        clientObjMap[entityNum] = (uint16_t)slot;
        if (slot != 0) {
            objAlloced[slot >> 2] |= DOBJ_CLIENT_OWNERSHIP << ((slot & 3) * 2);
        }
    }
}

void Com_InitDObj(void)
{
    Com_Memset(objAlloced, 0, sizeof(objAlloced));
    Com_Memset(clientObjMap, 0,
               sizeof(clientObjMap));
    Com_Memset(serverObjMap, 0,
               sizeof(serverObjMap));
    objHint = 1;
    comDObjInitialized = qtrue;
}

void Com_ShutdownDObj(void)
{
    if (comDObjInitialized != qfalse) {
        comDObjInitialized = qfalse;
    }
}

REFERENCE_STATIC_ASSERT_MSG(animation_dobj_pool, __LINE__, sizeof(serverObjMap) == 0x800,
               "server DObj handle table size changed");
REFERENCE_STATIC_ASSERT_MSG(animation_dobj_pool, __LINE__, sizeof(objAlloced) == 0x100,
               "packed DObj allocation-state size changed");
REFERENCE_STATIC_ASSERT_MSG(animation_dobj_pool, __LINE__, sizeof(clientObjMap) == 0x900,
               "client DObj handle table size changed");
