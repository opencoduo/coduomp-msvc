#ifndef SERVER_STARTUP_C_DECLS
#define SERVER_STARTUP_C_DECLS
#include "server_startup.h"

#include "collision/collision_map_load.h"
#include "qcommon/com_parse.h"
#include "filesystem/filesystem.h"
#include "qcommon/game_module_abi_types.h"
#include "qcommon/game_state_types.h"
#include "qcommon/hunk.h"
#include "qcommon/net_text.h"
#include "qcommon/q_cvar.h"
#include "qcommon/q_memory.h"
#include "math/vector_macros.h"
#include "qcommon/q_string.h"
#include "server_client_release.h"
#include "server_client_message.h"
#include "server_configstrings.h"
#include "server_frame.h"
#include "server_game_data.h"
#include "server_game_lifecycle.h"
#include "server_master.h"
#include "server_operator_runtime.h"
#include "qcommon/server_runtime_types.h"
#include "server_snapshot_archive.h"
#include "server_snapshot_send.h"
#include "client/engine/client/cgame.h"
#include "client/engine/client/cinematic.h"
#include "animation/dobj.h"
#include "client/engine/platform/pbsdk.h"
#include "sound/alias/sound_alias.h"
#include "qcommon/vm_runtime.h"
#include "animation/xanim.h"
#include "animation/xmodel.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

enum {
    SERVER_MIN_CLIENTS = 1,
    SERVER_DEDICATED_ENTITY_SNAPSHOTS_PER_CLIENT = 2048,
    SERVER_LOCAL_ENTITY_SNAPSHOTS_PER_CLIENT = 256,
    SERVER_DEDICATED_CLIENT_SNAPSHOTS_PER_PAIR = 32,
    SERVER_LOCAL_CLIENT_SNAPSHOTS_PER_PAIR = 4,
    SERVER_LOADING_RECONNECT_DELAY_MSEC = 250,
    SERVER_ID_SPAWN_STEP = 16,
    SERVER_SYSTEMINFO_BUFFER_SIZE = 8192,
    SERVER_XMODEL_CHECK_FLAGS = CVAR_ARCHIVE | CVAR_LATCH,
    SERVER_GAMETYPE_FLAGS = CVAR_SERVERINFO | CVAR_LATCH
};

extern server_t sv;
extern serverStatic_t svs;
extern vm_t *sv_gameVM;
extern cvar_t *dedicated;
extern cvar_t *sv_maxclients;
extern cvar_t *sv_gametype;
extern cvar_t *sv_pure;
extern int32_t sv_serverId;
extern int32_t com_frameTime;

void Com_Error(errorParm_t code, const char *format, ...);
void Com_Printf(const char *format, ...);
void NET_Sleep(int32_t milliseconds);
#endif /* SERVER_STARTUP_C_DECLS */

#if !defined(SERVER_STARTUP_C_PIECE) || SERVER_STARTUP_C_PIECE == 1
/*
 * Complete server startup, resize, clear, and map-spawn subsystem shared by
 * the Windows client engine and Linux dedicated engine. The supporting Mac
 * client exports the same eight canonical function names.
 *
 * Function                    Windows       Linux
 * SV_CreateBaseline           0x0045f130    0x0809127f
 * SV_BoundMaxClients          0x0045f1e0    0x080913e2
 * SV_Startup                  0x0045f230    0x08091473
 * SV_ChangeMaxClients         0x0045f330    0x08091563
 * SV_SetExpectedHunkUsage     0x0045f5c0    0x08091824
 * SV_ClearServer              0x0045f760    0x0809193d
 * SV_InitCvar                 0x0045f9a0    0x08091afd
 * SV_SpawnServer              0x0045fa30    0x08091b72
 *
 * Client shutdown, checksum RNG/call order, runtime-pool realization and
 * signed-byte ctype dispatch are target-owned boundaries represented by
 * server_startup_services.h.
 */

/* Source: CoDUOMP.exe 0x0045f130..0x0045f1da.
 * Name: exact same-module Mac symbol SV_CreateBaseline. The baseline stores
 * the linked entity's absolute bounds at +0x124/+0x130, not its model-local
 * mins/maxs at +0x108/+0x114. */
void SV_CreateBaseline(void)
{
    int32_t entityNum;

    for (entityNum = 1;
         entityNum < sv.num_entities;
         ++entityNum) {
        sharedEntity_t *gentity = SV_GentityNum(entityNum);
        if (gentity->linked == qfalse) {
            continue;
        }

        gentity->entityState.number = entityNum;
        sv.svEntities[entityNum].baseline.state = gentity->entityState;
        sv.svEntities[entityNum].baseline.svFlags = gentity->svFlags;
        sv.svEntities[entityNum].baseline.singleClient = gentity->singleClient;
        VectorCopy(gentity->absMin, sv.svEntities[entityNum].baseline.absmin);
        VectorCopy(gentity->absMax, sv.svEntities[entityNum].baseline.absmax);
    }
}

/* Source: CoDUOMP.exe 0x0045f1e0..0x0045f22b.
 * Name: exact same-module Mac symbol SV_BoundMaxClients. */
void SV_BoundMaxClients(int32_t minimumClientCount)
{
    (void)Cvar_Get("sv_maxclients", "20", 0);
    sv_maxclients->modified = qfalse;

    if (sv_maxclients->integer < minimumClientCount) {
        Cvar_Set("sv_maxclients", va("%i", minimumClientCount));
    } else if (sv_maxclients->integer > MAX_CLIENTS) {
        Cvar_Set("sv_maxclients", va("%i", MAX_CLIENTS));
    }
}

/* Source: CoDUOMP.exe 0x0045f230..0x0045f328.
 * Name: exact same-module Mac symbol SV_Startup. Windows inlines
 * SV_BoundMaxClients(SERVER_MIN_CLIENTS). */
void SV_Startup(void)
{
    if (svs.initialized != qfalse) {
        Com_Error(ERR_FATAL,
                  "\x15" "SV_Startup: svs.initialized");
    }

    SV_BoundMaxClients(SERVER_MIN_CLIENTS);

    svs.clients = calloc(sv_maxclients->integer * sizeof(*svs.clients), 1);
    if (svs.clients == NULL) {
        Com_Error(ERR_FATAL,
                  "\x15" "SV_Startup: unable to allocate svs.clients");
    }

    if (dedicated->integer != 0) {
        svs.numEntityStateSnapshots =
            sv_maxclients->integer * SERVER_DEDICATED_ENTITY_SNAPSHOTS_PER_CLIENT;
        svs.numClientSnapshots =
            sv_maxclients->integer * sv_maxclients->integer *
            SERVER_DEDICATED_CLIENT_SNAPSHOTS_PER_PAIR;
    } else {
        svs.numEntityStateSnapshots =
            sv_maxclients->integer * SERVER_LOCAL_ENTITY_SNAPSHOTS_PER_CLIENT;
        svs.numClientSnapshots =
            sv_maxclients->integer * sv_maxclients->integer *
            SERVER_LOCAL_CLIENT_SNAPSHOTS_PER_PAIR;
    }

    svs.initialized = qtrue;
    (void)Cvar_Set("sv_running", "1");
}

/* Source: CoDUOMP.exe 0x0045f330..0x0045f5b1.
 * Name: exact same-module Mac symbol SV_ChangeMaxClients. The Windows compiler
 * inlines SV_BoundMaxClients, the two full-client copies/clears, and
 * Hunk_FreeTempMemory; the maintained source retains their owning calls. */
void SV_ChangeMaxClients(void)
{
    int oldMaxClients;
    int i;
    client_t *oldClients;
    int count;

    // get the highest client number in use
    count = 0;
    for (i = 0; i < sv_maxclients->integer; i++) {
        if (svs.clients[i].state >= CS_CONNECTED) {
            if (i > count)
                count = i;
        }
    }
    count++;

    oldMaxClients = sv_maxclients->integer;

    // never go below the highest client number in use
    SV_BoundMaxClients(count);
    // if still the same
    if (sv_maxclients->integer == oldMaxClients)
        return;

    oldClients = Hunk_AllocateTempMemoryInternal(count * sizeof(client_t));
    // copy the clients to hunk memory
    for (i = 0; i < count; i++) {
        if (svs.clients[i].state >= CS_CONNECTED)
            oldClients[i] = svs.clients[i];
        else
            Com_Memset(&oldClients[i], 0, sizeof(client_t));
    }

    // free old clients arrays
    free(svs.clients);

    // allocate new clients (retail 0x0045f49e: calloc(size, 1))
    svs.clients = calloc(sv_maxclients->integer * sizeof(client_t), 1);
    if (!svs.clients)
        Com_Error(ERR_FATAL, "\x15" "SV_Startup: unable to allocate svs.clients");
    Com_Memset(svs.clients, 0, sv_maxclients->integer * sizeof(client_t));

    // copy the clients over
    for (i = 0; i < count; i++) {
        if (oldClients[i].state >= CS_CONNECTED)
            svs.clients[i] = oldClients[i];
    }

    // free the old clients on the hunk
    Hunk_FreeTempMemory(oldClients);

    // allocate new snapshot entities
    if (dedicated->integer) {
        svs.numEntityStateSnapshots = sv_maxclients->integer * SERVER_DEDICATED_ENTITY_SNAPSHOTS_PER_CLIENT;
        svs.numClientSnapshots = sv_maxclients->integer * sv_maxclients->integer * SERVER_DEDICATED_CLIENT_SNAPSHOTS_PER_PAIR;
    } else {
        // we don't need nearly as many when playing locally
        svs.numEntityStateSnapshots = sv_maxclients->integer * SERVER_LOCAL_ENTITY_SNAPSHOTS_PER_CLIENT;
        svs.numClientSnapshots = sv_maxclients->integer * sv_maxclients->integer * SERVER_LOCAL_CLIENT_SNAPSHOTS_PER_PAIR;
    }
}

/* Source: CoDUOMP.exe 0x0045f5c0..0x0045f756.
 * Name: exact same-module Mac symbol SV_SetExpectedHunkUsage. The first
 * case-insensitive map-path match supplies the following token as the expected
 * hunk size; a missing file, key, or value restores the original -1 sentinel. */
void SV_SetExpectedHunkUsage(const char *mapBspPath)
{
    int32_t fileHandle;
    char *fileBuffer;
    char *parseData;
    const char *token;
    int32_t fileLength;

    fileLength = FS_FOpenFileByMode("hunkusage.dat", &fileHandle, FS_READ);
    if (fileLength >= 0) {
        fileBuffer = Z_MallocInternal(fileLength + 1);
        memset(fileBuffer, 0, fileLength + 1);
        FS_Read(fileBuffer, fileLength, fileHandle);
        FS_FCloseFile(fileHandle);

        parseData = fileBuffer;
        while (1) {
            token = Com_Parse(&parseData);
            if (!token || !token[0])
                break;

            if (!Q_strcasecmp(token, mapBspPath)) {
                token = Com_Parse(&parseData);
                if (token && token[0]) {
                    Cvar_Set("com_expectedhunkusage", token);
                    Z_FreeInternal(fileBuffer);
                    return;
                }
            }
        }
        Z_FreeInternal(fileBuffer);
    }

    Cvar_Set("com_expectedhunkusage", "-1");
}

/* Source: CoDUOMP.exe 0x0045f760..0x0045f7e1.
 * Name: exact same-module Mac symbol SV_ClearServer. */
void SV_ClearServer(void)
{
    int32_t i;

    for (i = 0; i < MAX_CONFIGSTRINGS; i++) {
        if (sv.configstrings[i])
            Z_FreeInternal(sv.configstrings[i]);
    }
    Com_Memset(&sv, 0, sizeof(sv));
}
#endif

#if !defined(SERVER_STARTUP_C_PIECE) || SERVER_STARTUP_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0045f9a0..0x0045fa2c.
 * Name: exact same-module Mac symbol SV_InitCvar. Besides normalizing the
 * gametype, the original walks the complete cvar list and clears the
 * script-set-serverinfo bit from every cvar. */
void SV_InitCvar(void)
{
    char *cursor;

    Q_strncpyz(sv.gametype,
               Cvar_VariableString("g_gametype"),
               sizeof(sv.gametype));

    for (cursor = sv.gametype;
         *cursor != '\0';
         ++cursor) {
        *cursor = tolower(*cursor);
    }

    (void)Cvar_Set("g_gametype", sv.gametype);
    Cvar_ClearScriptSetServerinfoFlags();
}

/* Source: CoDUOMP.exe 0x0045fa30..0x004604c2 and coduo_lnxded
 * 0x08091b72..0x080921f5. The common body retains the complete map-spawn
 * lifecycle. Only the five target boundaries documented above are adapters. */
void SV_SpawnServer(const char *serverName)
{
    int32_t i;
    client_t *cl;
    int32_t mapChecksum;
    char systemInfo[SERVER_SYSTEMINFO_BUFFER_SIZE];
    qboolean restarting;

    XModelEnforceExist(
        Cvar_Get("cl_xmodelcheck", "0", SERVER_XMODEL_CHECK_FLAGS)->integer);
    (void)Cvar_Get("g_gametype", "dm", SERVER_GAMETYPE_FLAGS);

    if (Cvar_VariableValue("sv_running") != 0.0f) {
        /* coduo_lnxded 0x08091bdd..0x08091cc4: the match-state result is kept
         * as returned, and the clients are walked through a cursor. */
        restarting = VM_Call(sv_gameVM, GAME_GET_MATCH_STATE);
        if (restarting) {
            Cvar_Set("g_gametype", sv.gametype);
        }

        for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++) {
            if (cl->state >= CS_PRIMED) {
                /* Retail 0x0045fb07..0x0045fb3d passes the formatted text
                 * itself as the packet format string. */
                NET_OutOfBandPrint(
                    NS_SERVER, cl->netchan.remoteAddress,
                    va("loadingnewmap\n%s\n%s", serverName,
                       sv_gametype->string));
            }
        }
        NET_Sleep(SERVER_LOADING_RECONNECT_DELAY_MSEC);
    } else {
        restarting = qfalse;
    }

    CL_MapLoading();
    CL_ShutdownAll();
    SV_ShutdownGameProgs();
    Com_Printf("------ Server Initialization ------\n");
    Com_Printf("Server: %s\n", serverName);
    CL_ShutdownCGame();
    CL_ShutdownUI();
    SV_ShutdownGameProgs();
    CIN_CloseAllVideos();

    Hunk_ClearToStart();
    VM_Clear();
    SV_ClearServer();
    FS_Shutdown(qtrue);
    FS_ClearPakReferences(qfalse);

    srand(Sys_Milliseconds());
    sv.gamestateChecksumFeed = ((rand() << 16) ^ rand()) ^ Sys_Milliseconds();
    FS_Restart(sv.gamestateChecksumFeed);
    FS_RefreshLookupCache();

    for (i = 0; i < MAX_CONFIGSTRINGS; i++) {
        sv.configstrings[i] = CopyStringInternal("");
    }

    if (Cvar_VariableValue("sv_running") == 0.0f) {
        /* Retail 0x0045fd80/0x0045fda6: Com_Restart already reinitializes
         * the DObj pools. */
        Com_Restart();
        SV_Startup();
    } else {
        /* Retail 0x0045fdb5..0x0045fed6 inlines only Com_InitDObj here. */
        Com_InitDObj();
        if (sv_maxclients->modified != qfalse) {
            SV_ChangeMaxClients();
        }
    }

    SV_InitCvar();
    svs.entityStateSnapshots = Hunk_AllocInternal(
        (size_t)svs.numEntityStateSnapshots *
        sizeof(*svs.entityStateSnapshots));
    svs.nextEntityStateSnapshot = 0;
    svs.clientSnapshots = Hunk_AllocInternal(
        (size_t)svs.numClientSnapshots * sizeof(*svs.clientSnapshots));
    svs.nextClientSnapshot = 0;
    SV_InitArchivedSnapshot();
    svs.snapFlagServerBit ^= SERVER_SNAPSHOT_RESTART_FLAG;

    Cvar_Set("nextmap", "map_restart");
    SV_SetExpectedHunkUsage(va("maps/mp/%s.bsp", serverName));
    Cvar_Set("cl_paused", "0");
    CM_LoadMap(va("maps/mp/%s.bsp", serverName), qfalse, &mapChecksum);
    Cvar_Set("mapname", serverName);

    /* Both retail bodies add through AL and then zero-extend it, so the
     * increment wraps at eight bits before the high-nibble repair. */
    sv_serverId = (uint8_t)(sv_serverId + SERVER_ID_SPAWN_STEP);
    if ((sv_serverId & SERVER_ID_HIGH_MASK) == 0) {
        sv_serverId += SERVER_ID_SPAWN_STEP;
    }
    Cvar_Set("sv_serverid", va("%i", sv_serverId));
    sv.serverId = com_frameTime;
    sv.state = SS_LOADING;
    Cvar_Set("sv_serverRestarting", "1");

    Com_LoadSoundAliases(va("maps/mp/%s.bsp", serverName),
                         SND_ALIAS_BANK_GAME);
    XAnimSetUser(XANIM_USER_SERVER);
    SV_InitGameProgs(restarting);

    for (i = 0; i < SERVER_RESTART_WARMUP_FRAMES; i++) {
        svs.realTime += SERVER_RESTART_WARMUP_MSEC;
        svs.time += SERVER_RESTART_WARMUP_MSEC;
        SV_RunFrame();
    }

    SV_CreateBaseline();

    for (i = 0; i < sv_maxclients->integer; i++) {
        if (svs.clients[i].state >= CS_CONNECTED) {
            const char *denied;

            denied = (const char *)VM_Call(sv_gameVM, GAME_CLIENT_CONNECT, i, svs.clients[i].scriptId);
            if (denied) {
                SV_DropClient(&svs.clients[i], denied);
            } else {
                svs.clients[i].state = CS_CONNECTED;
            }
        }
    }

    if (sv_pure->integer) {
        const char *const loadedPakChecksums = FS_LoadedPakChecksums();
        Cvar_Set("sv_paks", loadedPakChecksums);
        if (strlen(loadedPakChecksums) == 0) {
            Com_Printf("WARNING: sv_pure set but no PK3 files loaded\n");
        }
        Cvar_Set("sv_pakNames", FS_LoadedPakNames());
    } else {
        Cvar_Set("sv_paks", "");
        Cvar_Set("sv_pakNames", "");
    }
    Cvar_Set("sv_referencedPaks", FS_ReferencedPakChecksums());
    Cvar_Set("sv_referencedPakNames", FS_ReferencedPakNames());

    Q_strncpyz(systemInfo, Cvar_InfoString_Big(CVAR_SYSTEMINFO_SYNC_MASK),
               sizeof(systemInfo));
    cvar_modifiedFlags &= ~CVAR_SYSTEMINFO_SYNC_MASK;
    SV_SetConfigstring(CS_SYSTEMINFO, systemInfo);

    SV_SetConfigstring(CS_SERVERINFO,
                       Cvar_InfoString(CVAR_SERVERINFO_SYNC_MASK));
    cvar_modifiedFlags &= ~CVAR_SERVERINFO_SYNC_MASK;

    Cvar_SetConfigstringValues(CS_CONFIGVALUE_NAMES,
                               CS_CONFIGVALUE_COUNT,
                               CVAR_SYSTEMINFO_KEY_VALUE_SYNC_MASK);
    cvar_modifiedFlags &= ~CVAR_SYSTEMINFO_KEY_VALUE_SYNC_MASK;

    sv.state = SS_GAME;
    SV_Heartbeat_f();
    Cvar_Set("sv_serverRestarting", "0");
    Com_Printf("-----------------------------------\n");

    if (*Cvar_VariableString("sv_punkbuster") == '1')
        EnablePbSv();
    else
        DisablePbSv();
}

/* Source: CoDUOMP.exe 0x004604d0..0x004604e1, recovered from an executable
 * gap after repairing the missing function boundary.
 * Name: exact same-module Mac symbol set_sv_punkbuster. */
void set_sv_punkbuster(const char *value)
{
    Cvar_Set("sv_punkbuster", value);
}
#endif
