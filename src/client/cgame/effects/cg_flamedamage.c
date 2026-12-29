// Source: uo_cgame_mp_x86.dll 0x300265c0..0x300268d7
//
// CG_FlameDamage (0x300265c0) — client flame-damage proximity + line-of-sight
// test for one flame source against the LOCAL player. Given a flame source world position
// `flamePos`, its owner client number, a base radius, and the owning flame chunk, decide
// whether the local player (described by the current snapshot cg.snap) is close enough to,
// and in line of sight of, the flame; if so, latch the once-per-frame flame-damage flag and
// send a throttled flame-damage command to the server for the local player's client number.
// This function does 3D world math over cg.snap (predicted player origin at +0x20,
// player bounds psFlameTraceA/B at +0x568/+0x574, clientNum at +0xe0), calls VectorDistance
// (0x300495b0), the CRT sqrt helper sqrt_f (0x3006bee0), the projection trace
// CG_Trace (0x30035310) and the flame-damage command sender CG_FlameUpdateClientDamageClient
// (0x300291c0), and drives cg_flameTime / cg_flameInfo[].activeUntil /
// cg_flameDamageBestPos / cg_flameDamageTakenThisFrame. The Mac CG_FlameDamage
// shares the distance and trace callees and performs the corresponding local-client
// damage update, resolving the source name.
//
// ABI (proven from the sole call site 0x3002698c):
//   EDI (register)   = flamePos      -> LEA EDI,[caller+0xd8] : pointer to a vec3 world pos
//   [ESP+0x64] arg0  = ownerClientNum-> caller pushes [caller+0x38]; kept in EBP; compared to
//                      cg.snap->ps.psClientNum and forwarded to CG_FlameUpdateClientDamageClient as painId
//   [ESP+0x68] arg1  = radiusBase    -> caller pushes [caller+0xe4] (a float, FLD [ESP+0x68])
//   [ESP+0x6c] arg2  = chunk         -> caller pushes its own EBP (a flameChunk_t *); only
//                      chunk->lifeFraction (+0xe8, a float) is read here (FLD [EAX+0xe8])
// The function ends with `ADD ESP,0x5c ; RET` (no RET imm): the three stack dwords are
// caller-cleaned (cdecl for the stack portion). EBP/ESI/EBX are callee-saved.
//
// FLOAT CONSTANTS (exact .rdata dumps, not inferred from neighbours):
//   0x3007bcec = 0.0f            (zero-vector test)
//   0x3007162c = 0.4f            (radiusBase * 0.4)
//   0x3007bce8 = 0.5f            (radius halved for the local player's own flame)
//   0x3007c0a0 = 14.0f  (also MOV 0x41600000) (radius floor)
//   0x3007c098 = 0.4   (double) (chunk->lifeFraction self-damage gate)
//   0x3007bce0 = 1.0f            (z-clamp epsilon at the bounds edges)
//   0x3f800000 = 1.0f            (trace fraction == far-end test, compared as int bits)

#include "reference_client_crt.h"
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
#include "math/vector_macros.h"

#include <math.h>

/* Under /Op the intrinsic selects the CRT x87 entry _CIsqrt. */
#pragma intrinsic(sqrt)

#define CG_FLAME_DAMAGE_TRACE_MASK 0x2802031
#define CG_FLAME_DAMAGE_TRACE_NO_SKIP -1
#define CG_FLAME_DAMAGE_RADIUS_SCALE 0.4f
#define CG_FLAME_DAMAGE_MIN_RADIUS 14.0f
#define CG_FLAME_SELF_DAMAGE_MIN_LIFE 0.4

void CG_FlameDamage(int32_t ownerClientNum, const vec3_t flamePos, float radiusBase, const flameChunk_t *chunk)
{
    float radius;
    vec3_t point;
    vec3_t diff;
    vec3_t closest;
    float dist;
    trace_t trace;

    if (cg_flameDamageTakenThisFrame) {
        return;
    }
    if (flamePos[0] == 0.0f && flamePos[1] == 0.0f && flamePos[2] == 0.0f) {
        return;
    }

    radius = radiusBase * CG_FLAME_DAMAGE_RADIUS_SCALE;
    if (cg.snap->ps.psClientNum == ownerClientNum) {
        radius *= 0.5f;
    }
    if (radius < CG_FLAME_DAMAGE_MIN_RADIUS) {
        radius = CG_FLAME_DAMAGE_MIN_RADIUS;
    }

    if (cg_flameInfo[cg.snap->ps.psClientNum].activeUntil >= cg_flameTime) {
        return;
    }
    if (cg_flameTime == cg_flameDamageBestPosTime && VectorDistance(flamePos, cg_flameDamageBestPos) < radius) {
        return;
    }
    VectorCopy(flamePos, cg_flameDamageBestPos);

    /* Clamp the flame position into the local player's bounds. */
    point[0] = flamePos[0] - cg.snap->ps.psOrigin[0];
    /* Retail schedules the time latch between point[0]'s FSUB and FSTP. */
    cg_flameDamageBestPosTime = cg_flameTime;
    point[1] = flamePos[1] - cg.snap->ps.psOrigin[1];
    point[2] = flamePos[2] - cg.snap->ps.psOrigin[2];
    if (point[0] > cg.snap->ps.playerMaxs[0]) {
        point[0] = cg.snap->ps.playerMaxs[0];
    }
    if (point[0] < cg.snap->ps.playerMins[0]) {
        point[0] = cg.snap->ps.playerMins[0];
    }
    if (point[1] > cg.snap->ps.playerMaxs[1]) {
        point[1] = cg.snap->ps.playerMaxs[1];
    }
    if (point[1] < cg.snap->ps.playerMins[1]) {
        point[1] = cg.snap->ps.playerMins[1];
    }
    if (point[2] > cg.snap->ps.playerMaxs[2]) {
        point[2] = cg.snap->ps.playerMaxs[2];
    }
    if (point[2] < cg.snap->ps.playerMins[2]) {
        point[2] = cg.snap->ps.playerMins[2];
    }
    closest[0] = point[0] + cg.snap->ps.psOrigin[0];
    closest[1] = point[1] + cg.snap->ps.psOrigin[1];
    closest[2] = point[2] + cg.snap->ps.psOrigin[2];

    if (cg.snap->ps.psClientNum == ownerClientNum && !(chunk->lifeFraction > CG_FLAME_SELF_DAMAGE_MIN_LIFE)) {
        return;
    }

    diff[0] = closest[0] - flamePos[0];
    diff[1] = closest[1] - flamePos[1];
    diff[2] = closest[2] - flamePos[2];
    dist = sqrt(diff[2] * diff[2] + diff[1] * diff[1] + diff[0] * diff[0]);
    if (!(dist < radius)) {
        return;
    }

    /* Trace from the flame to the player's origin column, at the flame height
     * kept inside the player's vertical bounds. */
    VectorCopy(cg.snap->ps.psOrigin, point);
    point[2] = flamePos[2];
    if (point[2] - cg.snap->ps.psOrigin[2] > cg.snap->ps.playerMaxs[2] - 1.0f) {
        point[2] = cg.snap->ps.playerMaxs[2] + cg.snap->ps.psOrigin[2] - 1.0f;
    } else if (point[2] - cg.snap->ps.psOrigin[2] < cg.snap->ps.playerMins[2] + 1.0f) {
        point[2] = cg.snap->ps.playerMins[2] + cg.snap->ps.psOrigin[2] + 1.0f;
    }

    CG_Trace(&trace, flamePos, NULL, NULL, point, CG_FLAME_DAMAGE_TRACE_NO_SKIP, CG_FLAME_DAMAGE_TRACE_MASK);
    if (trace.fraction == 1.0f || trace.entityNum == cg.snap->ps.psClientNum) {
        CG_FlameUpdateClientDamageClient(cg.snap->ps.psClientNum, ownerClientNum);
        cg_flameDamageTakenThisFrame = 1;
    }
}

