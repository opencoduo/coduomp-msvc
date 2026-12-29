// Source: uo_cgame_mp_x86.dll 0x30034d40..0x30034eb2
//
// CG_Respawn (0x30034d40) — the second stage of the client's
// snapshot-transition, tail-JMP'd into from CG_SetInitialSnapshot
// (0x3003c9d0) and also called directly from the initial-snapshot install path in
// CG_ProcessSnapshots (0x3003d0cd, guarded by the "not yet initialized" test on
// cg.mapRestart). It resets the locally-predicted player state to
// the freshly installed snapshot and clears the per-life transient client view /
// weapon / HUD / effect state, then re-seeds the weaponSelect / stance / run cvars.
//
// Body, in order:
//   1. Clears the "initial snapshot processed" latch (g_data_..._304831bc = 0) so a
//      later stage re-runs its one-shot init (0x30039580 sets it back to 1).
//   2. REP MOVSD copies 0x1141 dwords (0x4504 bytes) out of the newly installed
//      snapshot's embedded playerState (cg.snap + 0xc, i.e. &cg.snap->ps)
//      into cg.predictedPlayerState (base 0x304831c4). This is the whole predicted
//      playerState reset — the same 0x1141-dword playerState block CG_ProcessSnapshots
//      itself MOVSDs on the ordinary path.
//   3. Caches cg.currentWeaponInfo = bg_weaponInfos[cg.predictedPlayerState.currentWeapon]
//      and latches cg.weaponSelectTime = cg.time so the weapon-select HUD starts fresh.
//   4. Zeroes a large scatter of transient cgame globals (usable-hint, fade-overlay,
//      damage-flash/kick, view-kick vel+angles, ADS scratch, the special-tag placement
//      scratch, the 4-slot camera-shake table cg.shakeSources, the ADS-view-error latch,
//      several mechanical scratch dwords) and sets g_data_..._30489ef4 = 1.
//   5. Re-seeds three engine cvars via trap_Cvar_Set (cgame_syscall CG_CVAR_SET, id 9):
//        cg_weaponSelect = va("%i", cg.snap->ps.currentWeapon)   (the just-installed weapon)
//        cl_stance       = "0"
//        cl_run          = "1"
//
// The address already has an established caller-observed name,
// CG_Respawn (client_recovered.h, referenced by CG_ProcessSnapshots
// / CG_SetInitialSnapshot reconstructions), which is retained. Many of the
// zeroed globals list this function as owner= only because it is their first toucher
// (it merely resets them here); their identities live at their own addresses.
//
// ABI: void(void). Callee-saved ESI/EDI are PUSH/POP'd around the body; the three
// trap calls and va() are all cdecl caller-cleaned (ADD ESP,0x2c at the end). No
// arguments, no return value. Plain RET.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "reference_static_assert.h"

// Offsets this function proves against the machine code (i386, 4-byte words):
REFERENCE_STATIC_ASSERT(cg_snapshottransitionstage2_51, offsetof(snapshot_t, ps.commandTime) == 0x0c); /* "predicted-state copy source = cg.snap + 0xc (embedded playerState)" */
REFERENCE_STATIC_ASSERT(cg_snapshottransitionstage2_53, offsetof(snapshot_t, ps.currentWeapon) == 0xe4); /* "cg.snap->ps.currentWeapon read at MOV EAX,[EDX+0xe4]" */

void CG_Respawn(void)
{
    weaponInfo_t *selectedWeapon;

    cg.mapRestart = qfalse;
    cg.predictedPlayerState = cg.snap->ps;

    selectedWeapon = BG_GetInfoForWeapon(cg.predictedPlayerState.currentWeapon);
    cg.weaponSelectTime = cg.time;
    cg.currentWeaponInfo = selectedWeapon;

    cg.usableHintKind = CURSOR_HINT_OFF;
    cg.overlayFadeStartTime = 0;
    cg.screenReadyState = 0;

    cg.weaponSwayViewAngles[0] = cg.weaponSwayViewAngles[1] = cg.weaponSwayViewAngles[2] = 0.0f;
    cg.weaponSwayAngles[0] = cg.weaponSwayAngles[1] = cg.weaponSwayAngles[2] = 0.0f;
    cg.weaponSwayOffset[0] = cg.weaponSwayOffset[1] = cg.weaponSwayOffset[2] = 0.0f;
    cg.viewKickAngles[0] = cg.viewKickAngles[1] = cg.viewKickAngles[2] = 0.0f;
    cg.viewKickVel[0] = cg.viewKickVel[1] = cg.viewKickVel[2] = 0.0f;
    cg.xyspeed = 0.0f;
    cg.vehicleViewReset = 1;
    memset(&cg.weaponPosition, 0, sizeof(cg.weaponPosition));
    cg.damageDirLatestServerTime = 0;
    cg.v_dmg_pitch = 0.0f;
    cg.v_dmg_roll = 0.0f;
    cg.weaponPositionBaseAngles[0] = cg.weaponPositionBaseAngles[1] = cg.weaponPositionBaseAngles[2] = 0.0f;
    cg.weaponRecoilAngles[0] = cg.weaponRecoilAngles[1] = cg.weaponRecoilAngles[2] = 0.0f;
    memset(cg.damageDirIndicators, 0, sizeof(cg.damageDirIndicators));
    memset(cg.shakeSources, 0, sizeof(cg.shakeSources));
    cg.adsViewErrorLatched = 0;
    cg.predictedError[0] = cg.predictedError[1] = cg.predictedError[2] = 0.0f;

    trap_Cvar_Set("cg_weaponSelect", va("%i", cg.snap->ps.currentWeapon));
    trap_Cvar_Set("cl_stance", g_str_zero);
    trap_Cvar_Set("cl_run", "1");
}
