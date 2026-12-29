#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30045480..0x30045543
//
// CG_CalculateWeaponPostion_PositionToADS — once-per-frame tracker that detects when the local
// player's aim-down-sight (ADS) transition *begins* and records its direction
// into cg.weaponPosition.adsZoomingIn, then advances cg.weaponPosition.prevAdsFraction for the next frame.
// That name implies formatting a timer into a "M:SS.t" string — this
// function has NO snprintf/format call, NO integer div/mod, NO strings, and no
// stack frame at all. It is pure x87 float comparisons over cgame ADS globals
// plus two dword stores. The name here is proven by the call graph: this is the
// sole writer of cg.weaponPosition.adsZoomingIn (0x30487954) and cg.weaponPosition.prevAdsFraction
// (0x30487950), and CG_GetWeapReticleZoom (0x30019520) reads cg.weaponPosition.adsZoomingIn to
// choose the weapon's adsZoomInFrac (+0x278) vs adsZoomOutFrac (+0x27c) when
// building the ADS overlay. Exact original CoD source symbol unproven; role name.
//
// ABI: no arguments (first instruction is a global load), no stack frame, plain
// RET (two RET sites). Returns void.
//
// x87 compare idiom used throughout: `FLD A ; FLD B ; FUCOMPP ; FNSTSW AX ;
// TEST AH,0x44 ; JNP t` is MSVC's ordered-equality test — the branch is taken
// (JNP) exactly when B == A and both are ordered (the 0x44 mask = C3|C2, whose
// popcount is even for {less, greater, unordered} => PF=1 => JNP not taken, and
// odd only for equal => PF=0 => JNP taken). A paired `JP t` is the negation
// (taken when B != A or unordered).

void CG_CalculateWeaponPostion_PositionToADS(void)
{
    qboolean zoomingIn;

    if (!BG_IsAimDownSightWeapon(cg.predictedPlayerState.currentWeapon)) {
        return;
    }

    /* The direction latches only on the first frame that leaves an endpoint. */
    if (cg.predictedPlayerState.adsFraction != 1.0f && cg.predictedPlayerState.adsFraction != 0.0f &&
        (cg.weaponPosition.prevAdsFraction == 1.0f || cg.weaponPosition.prevAdsFraction == 0.0f) &&
        cg.predictedPlayerState.adsFraction != cg.weaponPosition.prevAdsFraction) {
        /* Computed into a local first: retail materializes MOV EAX,1 / XOR
         * EAX,EAX and stores it, where a direct global assignment is
         * if-converted into a store of 1 plus a conditional store of 0. */
        zoomingIn = cg.predictedPlayerState.adsFraction >= cg.weaponPosition.prevAdsFraction;
        cg.weaponPosition.adsZoomingIn = zoomingIn;
    }

    cg.weaponPosition.prevAdsFraction = cg.predictedPlayerState.adsFraction;
}

