// Source: uo_cgame_mp_x86.dll 0x300354b0..0x30035676

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * CG_InterpolatePlayerState(qboolean grabAngles)
 *
 * This function is
 * cgame code — it reads cg.snap/cg.nextSnap (0x30459160/0x30459164), the cgame
 * predicted-player globals, and the cgame usercmd traps — and its behaviour is the
 * stock Quake3/CoD CG_InterpolatePlayerState.
 *
 * It produces cg.predictedPlayerState for the current render frame:
 *
 *   1. Copies the incoming snapshot's playerState wholesale into
 *      cg.predictedPlayerState (MOVSD.REP of 0x1141 == 4417 dwords == 0x4504 bytes,
 *      the embedded playerState at cg.nextSnap + 0x0c). This is the classic
 *      `cg.predictedPlayerState = cg.nextSnap->ps;` copy.
 *
 *   2. Caches the current predicted weapon's weaponInfo_t record:
 *      cg.currentWeaponInfo = bg_weaponInfos[cg.predictedPlayerState.currentWeapon]
 *      (bg_weaponInfos base 0x30134cd8, index 0x3048329c, cache 0x30487980).
 *
 *   3. When `grabAngles` is set, fetches the most recent buffered usercmd via
 *      trap_GetCurrentCmdNumber (CG_GET_CURRENT_CMD_NUMBER 0x53) / trap_GetUserCmd
 *      (CG_GET_USER_CMD 0x54) into a local usercmd_t, then runs PM_UpdateViewAngles
 *      on cg.predictedPlayerState with that command, threading the trace/mark
 *      callback CG_TraceCapsule (0x30035390) as the `ctx` argument. This lets the
 *      view angles track the very latest input instead of the (older) snapshot's.
 *
 *   4. When the next snapshot is strictly ahead of the current one in server time,
 *      lerps the smoothly-interpolated view state between cg.snap and cg.nextSnap
 *      by the fraction
 *          t = (cg.time - cg.snap->serverTime)
 *              / (cg.nextSnap->serverTime - cg.snap->serverTime)
 *      writing bobCycle (wrap + truncating Q_rint), origin, velocity, viewangles
 *      (per-component short-way LerpAngle, only when NOT grabbing angles from the
 *      command), viewHeightCurrent, adsFraction, leanFraction, and the +0x628 ps scalar
 *      into the corresponding predicted/view globals.
 *
 * ABI: one stack argument `grabAngles` (read at [ESP+0x40] after SUB ESP,0x2c and
 * four register pushes == the first argument). Returns nothing; EBX/EBP/ESI/EDI are
 * callee-saved.
 *
 * Callees:
 *   - cgame_syscall (0x30085e9c): traps 0x53 (CG_GET_CURRENT_CMD_NUMBER) and 0x54
 *     (CG_GET_USER_CMD).
 *   - PM_UpdateViewAngles (0x3000c8e0): ps in EAX, cmd + ctx on the stack.
 *   - LerpAngle (0x3004bd00): shared short-way angle interpolation, (from,to,frac).
 *   - Q_rint (0x3006be3c == _ftol2): TRUNCATES toward zero (the FMUL result is
 *     converted with a plain (int) cast, reproduced faithfully below).
 */

void CG_InterpolatePlayerState(qboolean grabAngles)
{
    float f;
    int i;
    playerState_t *out;
    snapshot_t *prev;
    snapshot_t *next;

    out = &cg.predictedPlayerState;
    prev = cg.snap;
    next = cg.nextSnap;

    *out = next->ps;
    cg.currentWeaponInfo = (weaponInfo_t *)BG_GetInfoForWeapon(out->currentWeapon);

    if (grabAngles) {
        usercmd_t cmd;
        int cmdNum;

        cmdNum = trap_GetCurrentCmdNumber();
        trap_GetUserCmd(cmdNum, &cmd);
        PM_UpdateViewAngles(out, &cmd, CG_TraceCapsule);
    }

    if (next->serverTime <= prev->serverTime) {
        return;
    }

    f = (float)(cg.time - prev->serverTime) / (next->serverTime - prev->serverTime);

    i = next->ps.bobCycle;
    if (i < prev->ps.bobCycle) {
        i += 256;
    }
    out->bobCycle = prev->ps.bobCycle + (int)(f * (i - prev->ps.bobCycle));

    out->aimSpreadScale = prev->ps.aimSpreadScale + f * (next->ps.aimSpreadScale - prev->ps.aimSpreadScale);

    for (i = 0; i < 3; i++) {
        out->psOrigin[i] = prev->ps.psOrigin[i] + f * (next->ps.psOrigin[i] - prev->ps.psOrigin[i]);
        if (!grabAngles) {
            out->viewAngles[i] = LerpAngle(prev->ps.viewAngles[i], next->ps.viewAngles[i], f);
        }
        out->velocity[i] = prev->ps.velocity[i] + f * (next->ps.velocity[i] - prev->ps.velocity[i]);
    }

    out->viewHeightCurrent = prev->ps.viewHeightCurrent + f * (next->ps.viewHeightCurrent - prev->ps.viewHeightCurrent);
    out->leanFraction = prev->ps.leanFraction + f * (next->ps.leanFraction - prev->ps.leanFraction);
    out->adsFraction = prev->ps.adsFraction + f * (next->ps.adsFraction - prev->ps.adsFraction);
}
