#ifndef SV_OPERATOR_COMMANDS_C_DECLS
#define SV_OPERATOR_COMMANDS_C_DECLS
#include "server.h"

#include "../animation/dobj.h"
#include "../client/debug_lines.h"
#include "../math/vector_math.h"
#include "qcommon/hunk.h"
#include "../physics/cm_trace.h"
#include "../scripting/script_runtime.h"
#include "../system_fatal.h"
#include "../ui/ui_module_loader.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#endif /* SV_OPERATOR_COMMANDS_C_DECLS */

#if !defined(SV_OPERATOR_COMMANDS_C_PIECE) || SV_OPERATOR_COMMANDS_C_PIECE == 1
/* Original server-static storage starts at 0x04907bc0; its clients member is
 * the pointer loaded from 0x04907bd0 by both player-selection helpers. */
serverStatic_t svs;
server_t sv;
cvar_t *sv_maxclients; /* original 0x0491ccd0 */
cvar_t *sv_gametype;    /* original 0x0491ccf4; Quake 3 server.h name (cvar "g_gametype"), its key fits the sv group order */
cvar_t *sv_mapname;    /* original 0x0491ccf8 */
cvar_t *sv_mapRotationCurrent; /* original 0x0491cd0c */
cvar_t *sv_allow_tanks;       /* original 0x0491cd14; name order-chosen (cvar "scr_allow_tanks"); */
cvar_t *sv_mapRotation;        /* original 0x0491cd44 */
cvar_t *sv_allow_jeeps;       /* original 0x0491cd4c; name order-chosen (cvar "scr_allow_jeeps"); */
cvar_t *sv_onlyVisibleClients; /* original 0x0491cd24 */
cvar_t *sv_kickBanTime;        /* original 0x0491cce4 */
cvar_t *sv_reconnectlimit;      /* original 0x0491cce0 */
cvar_t *sv_minPing;             /* original 0x0491cd18 */
cvar_t *sv_maxPing;             /* original 0x048a5670 */
cvar_t *sv_privateClients;      /* original 0x0491cccc */
cvar_t *sv_privatePassword;     /* original 0x0491cd20 */
cvar_t *sv_allowDownload;       /* original 0x0491ccec */
cvar_t *sv_maxRate;             /* original 0x0491cd00 */
cvar_t *sv_wwwDownload;         /* original 0x0491cd2c */
cvar_t *sv_wwwBaseURL;          /* original 0x0491cd38 */
cvar_t *sv_wwwDlDisconnected;   /* original 0x0491ccfc */
cvar_t *sv_pure;                /* original 0x04907bac */
cvar_t *sv_showCommands;        /* original 0x0491cd04 */
cvar_t *sv_floodProtect;        /* original 0x0491cce8 */
cvar_t *sv_hostname;            /* original 0x0491ccd4 */
cvar_t *sv_punkbuster;          /* original 0x0491cd48 */
cvar_t *sv_allowAnonymous;      /* original 0x0491ccdc */
cvar_t *sv_disableClientConsole; /* original 0x0491cd10 */
cvar_t *sv_serverid;            /* original 0x0491cd40 */
cvar_t *sv_rconPassword;           /* original 0x04907bb0; Quake 3 server.h name */
cvar_t *sv_fps;                 /* original 0x0491cd3c */
cvar_t *sv_timeout;             /* original 0x0491cd30 */
cvar_t *sv_zombietime;          /* original 0x0491cd1c */
cvar_t *sv_showloss;            /* original 0x0491ccd8 */
cvar_t *sv_padPackets;          /* original 0x0491cd34 */
cvar_t *sv_killserver;          /* original 0x0491ccf0 */
cvar_t *sv_packet_info;         /* original 0x0491cd08 */
cvar_t *sv_showAverageBPS;      /* original 0x0491cd28 */
int32_t sv_reconnectSequence = 0; /* original 0x0389fdb4 (region 2, declaration order) */
int32_t sv_serverId = 0;          /* original 0x0389fdb8 */
/* Original pointers begin at 0x048a5a98. */
/* Original 0x180-byte svEntity table begins at 0x048a7a98. */

/* Source: CoDUOMP.exe 0x0045a8b0..0x0045a8c4, recovered from an executable
 * gap after repairing the surrounding INT3 boundaries.
 * Name: same-module Mac symbol SV_DelayDropClient. The first pending reason
 * wins until the client lifecycle consumes or clears it. */
void SV_DelayDropClient(client_t *client, const char *dropReason)
{
    if (client->state != CS_ZOMBIE &&
        client->deferredDropReason == NULL) {
        client->deferredDropReason = dropReason;
    }
}
#endif

#if !defined(SV_OPERATOR_COMMANDS_C_PIECE) || SV_OPERATOR_COMMANDS_C_PIECE == 2
/* Quake 3 sv_game.c's `vm_t *gvm = NULL`: region 2 of the sv_game unit, 0x0389fdbc. */
vm_t *sv_gameVM = NULL;

/* Source: CoDUOMP.exe 0x005ca3a8..0x005ca4c7, writable .data with its one
 * reference at 0x0045d579. The table contains one min/max selector for each
 * axis of both endpoints of all 12 edges. */
int32_t iEdgePairs[12][2][3] = {
    {{0, 0, 0}, {1, 0, 0}}, {{0, 0, 0}, {0, 1, 0}},
    {{1, 1, 0}, {1, 0, 0}}, {{1, 1, 0}, {0, 1, 0}},
    {{0, 0, 1}, {1, 0, 1}}, {{0, 0, 1}, {0, 1, 1}},
    {{1, 1, 1}, {1, 0, 1}}, {{1, 1, 1}, {0, 1, 1}},
    {{0, 0, 0}, {0, 0, 1}}, {{1, 0, 0}, {1, 0, 1}},
    {{0, 1, 0}, {0, 1, 1}}, {{1, 1, 0}, {1, 1, 1}}
};

/* Source: CoDUOMP.exe 0x0045d460..0x0045d7da.
 * Name and entity argument: exact same-module Mac symbol
 * SV_XModelDebugBoxes. Retail draws server-owned lines without depth test
 * (pushes 1, 0, 0 for fromServer, duration, depthTest at 0x0045d6b6 and
 * 0x0045d76f). */
void SV_XModelDebugBoxes(int32_t entityNum)
{
    DObj *obj;
    XModelPartColl **partCollisions;
    DObjSkelMat *boneMatrix;
    vec4_t color;
    sharedEntity_t *ent;
    axis_t axis;
    int32_t numModels;
    int32_t modelIndex;
    /* The three initializers are dead; they name these locals before obj,
     * partCollisions and boneMatrix, so boneMatrix is the seventh local:
     * that orders the inlined 4x3 transform's first lane x,z,y and the
     * modelIndex/numModels/obj reloads after the part loop as retail
     * (0x0045d59b, 0x0045d68b, 0x0045d7b0). */
    int32_t partCount = 0;
    int32_t partIndex = 0;
    int32_t edgeIndex = 0;
    const XModelPartColl *coll;
    int32_t (*corner)[3];
    vec3_t localPoint;
    vec3_t modelPoint;
    vec3_t start;
    vec3_t end;

    /* Mac 0x139fb0 goes through the DObj accessors and the unit's own
     * LocalMatrixTransformVector43 (retail inlines them; 0x0045d410 has no
     * caller). */
    obj = Com_GetServerDObj(entityNum);
    partCollisions = CODUO_ALLOCA(DObjNumBones(obj) * sizeof(*partCollisions));
    DObjGetBoneInfo(obj, partCollisions);
    boneMatrix = DObjGetMatrixArray(obj, 0);
    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = 0.0f;
    ent = SV_GentityNum(entityNum);
    /* Inlined AnglesToAxis: 0x0045d4f9 calls AngleVectors and subtracts
     * right from the /Op 0.0 constant (0x0045d501). */
    AnglesToAxis(ent->currentAngles, axis);

    numModels = DObjGetNumModels(obj);
    for (modelIndex = 0; modelIndex < numModels; modelIndex++) {
        if (DObjIgnoreCollision(obj, modelIndex)) {
            continue;
        }

        partCount = XModelNumBones(DObjGetModel(obj, modelIndex));
        for (partIndex = 0; partIndex < partCount; partIndex++) {
            coll = *partCollisions;
            corner = iEdgePairs[0];
            /* A do-while: the constant first test of a for loop is one more
             * c2 temporary ahead of the transform's matrix element temporaries,
             * which puts lane 1 of both inlined transforms x,z,y; retail sums it
             * z,y,x (0x0045d5d9, 0x0045d6c8). The loop code is the same either
             * way (12-count down counter at [ebp+0x30]). */
            edgeIndex = 0;
            do {
                localPoint[0] = (&coll->mins)[(*corner)[0]][0];
                localPoint[1] = (&coll->mins)[(*corner)[1]][1];
                localPoint[2] = (&coll->mins)[(*corner)[2]][2];
                corner++;
                LocalMatrixTransformVector43(localPoint, boneMatrix, modelPoint);
                MatrixTransformVector(modelPoint, axis, start);
                VectorAdd(start, ent->currentOrigin, start);

                localPoint[0] = (&coll->mins)[(*corner)[0]][0];
                localPoint[1] = (&coll->mins)[(*corner)[1]][1];
                localPoint[2] = (&coll->mins)[(*corner)[2]][2];
                corner++;
                LocalMatrixTransformVector43(localPoint, boneMatrix, modelPoint);
                MatrixTransformVector(modelPoint, axis, end);
                VectorAdd(end, ent->currentOrigin, end);

                CL_AddDebugLine(start, end, color, qfalse, 0, qtrue);
            } while (++edgeIndex < 12);
            boneMatrix++;
            partCollisions++;
        }
    }
}
#endif
