// Source: uo_cgame_mp_x86.dll 0x30042d30..0x30042f66
//
// CG_WeaponRunXModelAnims (0x30042d30)
// ------------------------------------
// Drive one weapon's first-person XModel overlay animation state for a single
// frame. Called once per frame (from the BG_PlayerStateToEntityState path at
// 0x30046641) with the local predicted player state `ps` and the weapon's
// cgWeaponInfo record `wi = &cg_weapons[ps->currentWeapon]`.
//
// NAME: the mechanical `# name CG_TransitionEntity` is a SIZE-MATCH guess (win size
// 0x236) with zero behavioral basis and is REJECTED. The correct name is proven
// by the Com_Printf format string PUSHed on the unknown-anim path (0x30042f45,
// address 0x3007abc4, dumped via objdump -s -j .rdata):
//     "CG_WeaponRunXModelAnims: Unknown weapon animation %i\n"
// (This is a different routine from CG_ResetPlayerEntity at 0x30034880.)
//
// ABI: __usercall — `ps` arrives in EDI (register), `wi` is the single cdecl
// stack arg (MOV EBX,[ESP+8]); plain RET, caller-cleaned. Proven from the caller
// at 0x30046633..0x30046646: it computes EAX = &cg_weapons[currentWeapon]
// (IMUL currentWeapon,0x1c4; ADD 0x30413580), sets EDI = EBX (= ps), PUSHes EAX,
// CALLs, then ADD ESP,4.
//
// Behavior:
//  1. animTree = cgame_syscall(CG_DOBJ_GET_TREE=0xb5, wi->viewDObjSelf)
//     -- resolve the weapon overlay DObj's runtime animation tree.
//  2. weaponInfo = bg_weaponInfos[ps->currentWeapon]   (the BG weaponInfo_t record).
//  3. Vehicle/mounted gate: if (ps->entityStateFlags & 0x106000) run only when the
//     player is in vehicle type 1, seat position 3; otherwise return (no run).
//  4. Compute useAdsAnim: default 0. If NOT (in WEAPON_STATE_RELOADING while
//     still inside the reload-transition window, i.e. ps->weaponTime -
//     weaponInfo->reloadLoopTime > 0), then set it from the PMF_ADS
//     (0x20) bit of ps->playerStateFlags.
//  5. ADS overlay: if the weapon has ADS enabled (weaponInfo->adsEnabled != 0)
//     and its weaponClass is neither 3 nor 8, cross-fade the ADS overlay via
//     CG_PlayADSAnim(useAdsAnim ? WEAPON_XANIM_ADS_UP :
//                               WEAPON_XANIM_ADS_DOWN, animTree).
//  6. Change gate: if ps->weaponAnim == wi->lastRunAnim the anim is unchanged
//     since last frame -> return without touching slots.
//  7. animState = ps->weaponAnim & ~ANIM_TOGGLEBIT (0x200). If animState > 0x14
//     the state is unknown: activate WEAPON_XANIM_IDLE, print the diagnostic,
//     and latch lastRunAnim. Otherwise switch on animState (jump table @0x30042f68):
//       - state 0 (idle): verify all 21 XModel anims are registered (trap 0xb8);
//         if any is missing, store lastRunAnim = -1 and return (retry next frame).
//         If all present: for the "held-weapon" classes (3 or 8) with the QUALIFY
//         flag set, activate WEAPON_XANIM_LMG_DEPLOYED; otherwise activate
//         WEAPON_XANIM_IDLE or WEAPON_XANIM_EMPTY_IDLE according to the clip.
//       - states 1..0x14: map to a fixed weapon-XAnim node via the switch and
//         push it active via CG_StartWeaponAnim.
//     Every non-deferred path finishes by latching wi->lastRunAnim = ps->weaponAnim.
//
// CG_StartWeaponAnim(weaponIndex, animTree, activeAnimIndex) activates one of the
// 21 ordinary weapon XAnim nodes using that node's animRates[] value. The animTree
// argument is the runtime tree from step 1 (EBX = ESI at the call sites).

#include "client/cgame/globals.h"          /* playerState_t, cgWeaponInfo_t, weaponInfo_t,
                                 bg_weaponInfos, cgame_syscall,
                                 cg_weaponRunXModelAnimsInvalidAnimFmt */
#include "client/cgame/client_recovered.h" /* CG_DOBJ_GET_TREE, CG_XANIM_HAS_FINISHED,
                                 CG_StartWeaponAnim, CG_PlayADSAnim,
                                 CG_WeaponRunXModelAnims, Com_Printf,
                                 PMF_ADS */

/* ps->entityStateFlags bits that force the vehicle/mounted animation path. Tested as a
 * single 0x106000 mask (TEST EAX,0x106000). Exact bit names unresolved. */
enum { CG_PS_MOUNTED_MASK = 0x106000 };

/* Vehicle position paired with VEHICLE_TYPE_4_WHEEL in the mounted gate. */
enum { CG_VEHICLE_SEAT_GUNNER = 3 };

void CG_WeaponRunXModelAnims(playerState_t *ps, cgWeaponInfo_t *wi)
{
    XAnimTree *animTree;
    const weaponInfo_t *weaponInfo;
    qboolean useAdsAnim;
    int animIndex;
    scr_anim_t anim;
    int adsAnim;

    animTree = trap_DObjGetTree(wi->viewDObjSelf);
    weaponInfo = BG_GetInfoForWeapon(ps->currentWeapon);
    useAdsAnim = qfalse;

    if ((ps->entityStateFlags & CG_PS_MOUNTED_MASK) &&
        !BG_AllowPlayerWeaponAtVehiclePos(ps->vehicleType, ps->vehiclePosition)) {
        return;
    }

    if (ps->weaponState == WEAPON_STATE_RELOADING && ps->weaponTime - weaponInfo->reloadLoopTime > 0) {
        useAdsAnim = qfalse;
    } else if (ps->playerStateFlags & PMF_ADS) {
        useAdsAnim = qtrue;
    }

    if (weaponInfo->adsEnabled && weaponInfo->weaponClass != WEAPCLASS_LMG
        && weaponInfo->weaponClass != WEAPCLASS_SPOTTER) {
        adsAnim = WEAPON_XANIM_ADS_UP;
        if (!useAdsAnim) {
            adsAnim = WEAPON_XANIM_ADS_DOWN;
        }
        CG_PlayADSAnim(adsAnim, animTree);
    }

    if (ps->weaponAnim == wi->lastRunAnim) {
        return;
    }

    switch (ps->weaponAnim & ~ANIM_TOGGLEBIT) {
    case PM_WEAPON_ANIM_IDLE:
        /* Wait until every overlay anim has finished; retry next frame. */
        for (animIndex = WEAPON_XANIM_IDLE; animIndex < WEAPON_XANIM_ADS_UP; animIndex++) {
            anim.animIndex = animIndex;
            if (!trap_XAnimHasFinished(animTree, anim)) {
                wi->lastRunAnim = -1;
                return;
            }
        }
        if ((weaponInfo->weaponClass == WEAPCLASS_LMG || weaponInfo->weaponClass == WEAPCLASS_SPOTTER)
            && (ps->playerStateFlags & PMF_ADS)) {
            CG_StartWeaponAnim(ps->currentWeapon, animTree, WEAPON_XANIM_LMG_DEPLOYED);
        } else if (!ps->clips[BG_ClipForWeapon(ps->currentWeapon)]) {
            CG_StartWeaponAnim(ps->currentWeapon, animTree, WEAPON_XANIM_EMPTY_IDLE);
        } else {
            CG_StartWeaponAnim(ps->currentWeapon, animTree, WEAPON_XANIM_IDLE);
        }
        break;
    case PM_WEAPON_ANIM_FIRE:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_FIRE);
        break;
    case PM_WEAPON_ANIM_FIRE_LASTSHOT:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_LAST_SHOT);
        break;
    case PM_WEAPON_ANIM_RECHAMBER:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_RECHAMBER);
        break;
    case PM_WEAPON_ANIM_ADS_FIRE:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_ADS_FIRE);
        break;
    case PM_WEAPON_ANIM_ADS_FIRE_LASTSHOT:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_ADS_LAST_SHOT);
        break;
    case PM_WEAPON_ANIM_ADS_RECHAMBER:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_ADS_RECHAMBER);
        break;
    case PM_WEAPON_ANIM_MELEE:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_MELEE);
        break;
    case PM_WEAPON_ANIM_LOWER:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_DROP);
        break;
    case PM_WEAPON_ANIM_SWITCH_RAISE:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_RAISE);
        break;
    case PM_WEAPON_ANIM_RELOAD:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_RELOAD);
        break;
    case PM_WEAPON_ANIM_RELOAD_EMPTY:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_RELOAD_EMPTY);
        break;
    case PM_WEAPON_ANIM_RELOAD_START:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_RELOAD_START);
        break;
    case PM_WEAPON_ANIM_RELOAD_END:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_RELOAD_END);
        break;
    case PM_WEAPON_ANIM_ALT_SWITCH_LOWER:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_ALT_DROP);
        break;
    case PM_WEAPON_ANIM_ALT_SWITCH_RAISE:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_ALT_RAISE);
        break;
    case PM_WEAPON_ANIM_SPECIAL_FIRE:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_HOLD_FIRE);
        break;
    case PM_WEAPON_ANIM_ADS_IN:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_LMG_DEPLOY);
        break;
    case PM_WEAPON_ANIM_ADS_OUT:
        CG_StartWeaponAnim(ps->currentWeapon, animTree,
                           WEAPON_XANIM_LMG_BREAKDOWN);
        break;
    default:
        /* The unnamed pose 1, PM_WEAPON_ANIM_DEPLOYED and out-of-range states
         * share the diagnostic at 0x30042f2a. */
        CG_StartWeaponAnim(ps->currentWeapon, animTree, WEAPON_XANIM_IDLE);
        Com_Printf(cg_weaponRunXModelAnimsInvalidAnimFmt, ps->weaponAnim & ~ANIM_TOGGLEBIT);
        break;
    }

    wi->lastRunAnim = ps->weaponAnim;
}
