// Sources: uo_cgame_mp_x86.dll 0x30008770..0x300089f0,
//          uo_game_mp_x86.dll  0x20008520..0x200087a0,
//          game.mp.uo.i386.so  RVA 0x00023af5..0x00023f62
//
// PM_CmdScale_Walk — the WALK-specific movement command-speed scaler, distinct from
// PM_CmdScale (0x30008690). PM_WalkMove (0x300091e0) is the sole caller: it copies
// pm->command into a stack scratch usercmd window and passes a pointer to
// it. This routine returns the fraction of full walk speed the current command asks
// for, after applying the per-axis (forward/back/strafe) walk scales, the stance
// (walk/run/sprint/prone/crouch) scale, the pmType free-move multipliers, the water-
// depth slowdown, the per-weapon walk scale, and the aim/zoom-walk reduction. Result
// is returned as a live x87 register value; the caller stores it to binary32 and
// cleans up with ADD ESP,4.
//
// The name PM_CmdScale_Walk is retained by the supporting Mac symbol bank and is
// re-derived here from the bytes: __cdecl, one pushed command-window pointer, reads
// command forwardmove(+0x14)/rightmove(+0x15), scales by ps->backSpeedScale
// (+0x59c) / ps->strafeSpeedScale (+0x598), and calls PM_GetViewHeightLerp — exactly
// the WALK member of the same-module PPC pmove cluster (PM_CmdScale_Walk + PM_CmdScale).
//
// Structure access: pm (0x30539850) is the BG pmove context; ps =
// pm->ps is the playerState. bg_weaponInfos[] is 0x30134cd8.
//
// Exact constants (objdump -s -j .rdata verified):
//   0x3007bce0 : float 1.0f          (water/lerp base, 1.0 - x forms)
//   0x3007bce8 : float 0.5f          (water-depth slowdown coefficient)
//   0x3007bcec : float 0.0f          (shared .rdata zero, sign/threshold compares)
//   0x3007be60 : float 127.0f        (movement-byte full-scale denominator)
//   0x3007be5c : float 3.0f          (pmType 2 spectator multiplier)
//   0x3007bddc : float 6.0f          (pmType 3 noclip multiplier)
//   0x3007bf80 : float 0.33333334f   (1/3; water-depth slowdown, waterlevel/6)
//   0x3007162c : float 0.4f          (aim/zoom-walk speed reduction)

#include "bg_pmove.h"

#include "bg_weapon.h"


#include <math.h>
#include <stdint.h>


#define PM_WALK_MOVE_FULLSCALE   127.0f /* .rdata 0x3007be60 */
#define PM_WALK_WATER_LEVELS     3.0f /* Division lowers to the 1/3 literal at cgame 0x3007bf80. */
#define PM_WALK_WATER_HALF       0.5f   /* .rdata 0x3007bce8 */

/*
 * The current viewheight (ps->viewHeightTarget / viewHeightTarget, +0xf4)
 * matched against the prone/crouched viewheight values selects the shared
 * effective stance when no viewheight lerp is in flight
 * (0x300088b2..0x300088d6 EBX selector).
 */
float PM_CmdScale_Walk(const usercmd_t *cmd)
{
    float forwardTerm, strafeTerm, moveMag, length, scale, lerp;
    int total, pmType, currentWeapon, proneViewheight, crouchedViewheight;
    int flags;
    effectiveStance_t stance;
    playerState_t *ps;
    const weaponInfo_t *wi;

    /*
     * Per-axis walk magnitudes (0x30008779..0x300087d9). Forward-move is scaled by
     * backSpeedScale only when moving backward (forwardmove < 0); otherwise it enters
     * the magnitude raw. Right-move is always scaled by strafeSpeedScale. The move
     * magnitude fed to the base-scale formula is the larger of the two absolute
     * per-axis terms.
     */
    /* forwardTerm is kept in st0 (FILD [;FMUL backSpeedScale]; FABS at
     * 0x3000878f..0x300087aa) and consumed by the FCOM at 0x300087c8 without a
     * store, using the period compiler's float excess precision. The movement
     * byte enters via FILD. strafeTerm IS stored (FSTP
     * [ESP+8] at 0x300087c4), so it stays float. moveMag = max(forwardTerm,
     * strafeTerm) is kept in st0 and later multiplied by speed (FMUL ST1 at
     * 0x30008803) unstored. */
    if (cmd->forwardmove < 0) {
        /* The negative-forward arm alone performs this first move/ps load. */
        /* 0x30008780 loads pm, followed by its player state. */
        forwardTerm = fabs((double)(cmd->forwardmove * pm->ps->backSpeedScale));
    } else {
        forwardTerm = fabs((double)(float)cmd->forwardmove);
    }
    /* 0x300087a6 reads cmd->rightmove as a fresh signed byte. */

    /* 0x300087ac/0x300087b2 reload the global move pointer and its ps for all
     * remaining player-state accesses, including after the negative arm above. */
    ps = pm->ps;
    strafeTerm = fabs((double)(cmd->rightmove * ps->strafeSpeedScale));

    moveMag = (forwardTerm > strafeTerm) ? forwardTerm : strafeTerm;

    /* No movement at all: return 0.0f (0x300087d9..0x300087f7 FLD 0.0f; RET). */
    if (moveMag == 0.0f) {
        return 0.0f;
    }

    /*
     * Base command scale = speed * moveMag / (sqrt(fwd^2 + rt^2) * 127)
     * (0x300087fc..0x30008830). Only the forward/right components form the
     * sum-of-squares here (no upmove, unlike PM_CmdScale). speed is FILD'd as a
     * signed int; the sum of squares is FILD'd as a signed int.
     */
    /* Both bytes reload after the zero-movement return (game 0x85a8/0x85af). */
    total = cmd->forwardmove * cmd->forwardmove + cmd->rightmove * cmd->rightmove;
    /* The compiler caches playerStateFlags (+0xc) for the sign/mask tests. */

    /* speed and total enter via bare FILD (0x300087fc/0x3000881a) and FSQRT
     * (0x30008822) is not stored (FSTP ST2 is register-to-register), so the base
     * scale remains live in x87 through the stance select below, then is
     * rounded at FSTP [ESP+8]. The period compiler retains this excess precision
     * for float locals; the final chain is returned raw (RET at 0x300089ef)
     * and every caller FSTPs it. */
    length = sqrt((double)(float)total);
    scale = (float)ps->speed * moveMag / (PM_WALK_MOVE_FULLSCALE * length);

    /* Windows saves this snapshot across both view-height calls. */
    flags = ps->playerStateFlags;

    /*
     * Stance scale selection (0x30008830..0x30008883). Force the walk scale when the
     * walk flag is set, or the player is leaning, or a "held" weapon (animState 0xd,
     * weaponClass 3) is active. Otherwise sprint or run.
     */
    if ((flags & PMF_WALKING) != 0 || ps->leanFraction != 0.0f ||
        (ps->weaponState == WEAPON_STATE_BREAKING_DOWN && BG_GetInfoForWeapon(ps->currentWeapon)->weaponClass == WEAPCLASS_LMG)) {
        scale *= ps->walkSpeedScale;   /* [ps+0x584] */
    } else if (flags & PMF_SPRINTING) {
        scale *= ps->sprintSpeedScale; /* [ps+0x58c] */
    } else {
        scale *= ps->runSpeedScale;    /* [ps+0x588] */
    }

    /* 0x30008886 FSTP float ptr [ESP+8]: the base*stance chain is rounded to float
     * and stored here, then reloaded (FLD [ESP+8]/[ESP+0x10]) by every branch
     * below. Subsequent multiplies consume that rounded home and then remain
     * live in x87 until the raw return. */

    /*
     * Free-move pmTypes get an extra fixed multiplier (0x30008883..0x300088ad). The
     * two comparisons are sequential and mutually exclusive; either one, when it
     * fires, jumps straight past the stance-lerp/water/weapon blending to the
     * aim-slowdown tail (0x300089ab), so the blending below applies only to ordinary
     * movement pmTypes.
     */
    pmType = ps->pmType; /* 0x30008883: one load feeds both CMPs. */
    if (pmType == PM_TYPE_NOCLIP) {
        scale *= 3.0f;   /* .rdata 0x3007be5c */
    } else if (pmType == PM_TYPE_UFO) {
        scale *= 6.0f;   /* .rdata 0x3007bddc */
    } else {
        /*
         * Prone<->crouch viewheight blending (0x300088b2..0x30008972). Determine the
         * current stance from the current viewheight, then either blend the prone and
         * crouched stance scales by the active viewheight lerp, or, if no lerp is in
         * flight, apply the flat stance scale.
         */
        /* The inlined stance helper compares viewHeightTarget (+0xf4) with
         * crouchViewHeight and proneViewHeight at 0x300088b8/0x300088c9. */
        stance = PM_GetEffectiveStance(pm->ps);

        /* The two call arguments are independent reloads after stance selection. */
        proneViewheight = pm->ps->proneViewHeight;       /* 0x300088d6 */
        crouchedViewheight = pm->ps->crouchViewHeight;   /* 0x300088dc */

        /* First probe the crouched->prone transition (from=crouched, to=prone). */
        lerp = PM_GetViewHeightLerp(crouchedViewheight, proneViewheight);
        if (lerp != 0.0f) {
            /* Active crouch->prone lerp: blend crouched into prone by lerp. */
            scale *= (lerp * ps->proneSpeedScale) +
                     ((1.0f - lerp) * ps->crouchSpeedScale);
        } else {
            /* Then probe the prone->crouch transition (from=prone, to=crouched). */
            lerp = PM_GetViewHeightLerp(proneViewheight, crouchedViewheight);
            if (lerp != 0.0f) {
                /* Active prone->crouch lerp: blend prone into crouched by lerp. */
                scale *= (lerp * ps->crouchSpeedScale) +
                         ((1.0f - lerp) * ps->proneSpeedScale);
            } else if (stance == EFFECTIVE_STANCE_PRONE) {
                scale *= ps->proneSpeedScale;    /* [ps+0x590] */
            } else if (stance == EFFECTIVE_STANCE_CROUCH) {
                scale *= ps->crouchSpeedScale; /* [ps+0x594] */
            }
            /* stance NONE with no lerp: leave scale unchanged. */
        }

        /*
         * Water-depth slowdown (0x30008972..0x300089a5). When submerged, reduce the
         * scale by half of a third of the waterlevel: scale *= 1 - waterlevel/6.
         * waterlevel 3 (head) halves the walk speed.
         */
        /* 0x30008972 reloads the global for waterlevel. */
        if (pm->waterlevel != 0) {
            /* waterlevel enters via bare FILD (0x3000898f) -- no (float) cast. */
            float waterFraction = (float)pm->waterlevel / PM_WALK_WATER_LEVELS;
            scale *= 1.0f - waterFraction * PM_WALK_WATER_HALF;
        }
    }

    /*
     * Per-weapon walk scale (0x300089ab..0x300089de). Apply the current weapon's
     * moveSpeedScale when a weapon is equipped (currentWeapon != 0), that scale is
     * positive, and the player is not sprinting.
     */
    currentWeapon = ps->currentWeapon;          /* 0x300089ab */
    wi = BG_GetInfoForWeapon(currentWeapon);
    if (currentWeapon != 0) {
        float moveSpeedScaleForCompare = wi->moveSpeedScale;
        if (moveSpeedScaleForCompare > 0.0f &&
            (flags & PMF_SPRINTING) == 0) {
            float moveSpeedScaleForMultiply = wi->moveSpeedScale; /* 0x300089d8 reload */
            scale *= moveSpeedScaleForMultiply;
        }
    }

    /*
     * Aim/zoom-walk reduction (0x300089de..0x300089ef). When the aim button is held
     * in the command window, walk at 40% speed.
     */
    if (cmd->wbuttons & PM_WBUTTON_WALK) {   /* [cmd+0x5] bit 0x4 */
        scale *= pm_shellshockScale;
    }

    return scale;
}
