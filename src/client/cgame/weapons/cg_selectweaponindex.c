#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30047390..0x300473f6
//
// Role: CG_FinishWeaponChange — commit a weapon selection by writing the
// "cg_weaponSelect" cvar to the requested weapon index, and, unless the request
// merely re-selects the currently-held weapon's alt-weapon, also assert the
// "cl_run" cvar. Called from the weapon-selection command cluster: the
// "weaponselect" console handler (0x3003ac90) and the next/prev/slot iterators
// (0x300475f0, 0x30047820, 0x300478a0, 0x30047960), each of which loads a weapon
// index from the per-slot byte table at 0x30483708 into EAX and the currently
// selected weapon index cg_weaponSelect.integer (0x3044034c) into ECX before the call.
//
// ABI (non-default register convention, proven from all five call sites, e.g.
// 0x3004788e MOVSX EAX,[..+0x30483708] then 0x30047885 MOV ECX,[0x3044034c]):
// the requested weapon index arrives in EAX and the current weapon index in ECX;
// there are no stack arguments and the callee ends in a plain RET (cdecl-clean of
// the callee's own pushed call args). Expressed here with EAX first / ECX second.
//
// The behavior (take a weapon index, write
// it to cg_weaponSelect) matches the same-module PPC name CG_FinishWeaponChange,
// which is adopted with the reservation that the id-to-name binding rests on
// call-graph/behavior, not a recovered symbol table.
//
// Struct: bg_weaponInfos[i] is a weaponInfo_t*; +0x36c is altWeapon (int32_t),
// corroborated against the recovered server weaponInfo_s (+0x36c altWeapon).
void CG_FinishWeaponChange(int32_t weapon, int32_t currentWeapon)
{
    qboolean isAlt;
    /* 0x30047392 MOV EDX,[0x304831b0] (cg.time) / 0x30047398 MOV
     * [0x3048ae44],EDX: snapshot the current game time as the weapon-(re)select
     * timestamp cg.weaponSelectTime, which the selected-weapon-name HUD overlay
     * (0x3002ec10 and siblings) reads as CG_FadeColor's startMsec to fade the
     * name out ~1800 ms after a switch. (Resolved during that overlay's
     * reconstruction; the mechanical owner=vectordistance2d label was a
     * first-touch artifact.) */
    cg.weaponSelectTime = cg.time;

    /* 0x30047390 CMP ECX,EAX / 0x3004739e JZ 0x300473f5: re-selecting the weapon
     * that is already current is a no-op. */
    if (currentWeapon == weapon) {
        return;
    }

    /* isAlt: is the requested weapon the alt-weapon of the currently-held one?
     * 0x300473a0..0x300473b4: weapon 0 is never an alt-weapon; otherwise
     * CMP EAX,[bg_weaponInfos[currentWeapon]+0x36c]. The value is materialized
     * as MOV ESI,1 / JMP / XOR ESI,ESI, the shape of a booleanized &&. */
    isAlt = weapon && weapon == BG_GetInfoForWeapon(currentWeapon)->altWeapon;

    /* 0x300473bf..0x300473d8: trap_Cvar_Set("cg_weaponSelect", va("%i", weapon)).
     * va formats the requested index; the two pushed calls share one combined
     * `ADD ESP,0x14` cleanup (5 dwords: va's 2 args + the trap's id/name/value). */
    trap_Cvar_Set("cg_weaponSelect", va("%i", weapon));

    /* 0x300473db TEST ESI,ESI / 0x300473de JNZ 0x300473f5: only when this was
     * not an alt-weapon re-selection.
     * 0x300473e0..0x300473f2: trap_Cvar_Set("cl_run", "1"). */
    if (!isAlt) {
        trap_Cvar_Set("cl_run", "1");
    }
}
