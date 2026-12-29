// Source: uo_cgame_mp_x86.dll 0x30044c10..0x30044cbe
//
// CG_CalculateWeaponPosition_Sway — the cgame-side weapon-sway entry point.
// That is REJECTED:
// this is not a predicate and returns nothing. The body reads the shell-shock
// sway time window and the active weapon's swayShellShockScale, eases a smoothstep
// envelope, and calls the weapon-sway core BG_CalculateWeaponPosition_Sway
// (0x30015ca0). The mechanical global owner label bg_smoothweaponswayvalue (on
// cg.predictedPlayerState.currentWeapon, first-touched here) and the same-module PPC
// BG_CalculateWeaponPosition_Sway family corroborate the weapon-sway identity.
// Name provisional by proven role; exact original source name unresolved.
//
// The smoothstep envelope, matching the machine code exactly:
//   remaining = cg.shellShockSwayStartTime + cg.shellShockSwayDuration - cg.time
//   if (remaining <= 0)             scale = 1.0f;                 // 0x30044c88
//   else {
//       duration = cg.shellShockSwayParams->duration;            // *(int*)0x3048bfdc
//       x = (remaining >= duration) ? 1.0f                       // JGE keeps FLD 1.0f
//                                   : remaining / duration;       // FILD/FIDIV (exact ints)
//       s = x * x * (3.0f - 2.0f * x);                           // smoothstep
//       scale = 1.0f + s * (weapon->swayShellShockScale - 1.0f);
//   x and s are carried in st0 (never stored), so they are long double locals; the
//   only float rounding is the FSTP DWORD store of `scale` at 0x30044c80.
//   }
// then BG_CalculateWeaponPosition_Sway(swayOut, scale, cg.frametime).
//
// The float constants are read from .rdata (exact addresses dumped, not inferred):
//   1.0f at 0x3007bce0, 3.0f at 0x3007be5c. The 2.0f*x term is the FADD ST0,ST1
//   idiom (x + x), so no separate 2.0f constant is loaded.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

/*
 * The weapon-sway core writes three fixed cgame output vectors, passed here as its
 * state/output pointers (EBP = 0x30487ad4 previous view angles, EDI =
 * 0x30487ae0 sway angles, EAX = 0x30487aec positional sway) alongside
 * ESI = &cg.predictedPlayerState (0x304831c4). Those three vectors
 * are still exported as the mechanical per-dword symbols g_data_cg_addscalefade_*:
 * resolving them to a single named typed object requires reconstructing both the
 * sway core (0x30015ca0) and its consumers. The previous-view vector at
 * 0x30487ad4 is the first pushed stack argument; the other two arrive in
 * registers (documented on BG_CalculateWeaponPosition_Sway's declaration).
 */

void CG_CalculateWeaponPosition_Sway(void)
{
    const weaponInfo_t *weapon;
    int32_t remaining;
    int32_t duration;
    float frac;
    float scale;

    weapon = BG_GetInfoForWeapon(cg.predictedPlayerState.currentWeapon);
    remaining = cg.shellShockSwayStartTime + cg.shellShockSwayDuration - cg.time;
    if (remaining > 0) {
        duration = cg.shellShockSwayParams->blurDivisor;
        frac = 1.0f;
        if (remaining < duration) {
            frac = (float)remaining / duration;
        }
        scale = (weapon->swayShellShockScale - 1.0f) * ((3.0f - (frac + frac)) * frac * frac) + 1.0f;
    } else {
        scale = 1.0f;
    }

    BG_CalculateWeaponPosition_Sway(&cg.predictedPlayerState, cg.weaponSwayViewAngles, cg.weaponSwayOffset, cg.weaponSwayAngles, scale, cg.frametime);
}
