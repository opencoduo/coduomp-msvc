// Source: uo_cgame_mp_x86.dll 0x30014ea0..0x3001518d
//
// BG_CalculateWeaponPosition_BasePosition_angles — derive the stance/sprint
// weapon-rotation target from horizontal speed, ease state->moveOffset toward it,
// and add the hip-fire portion of that offset to the running weapon angles.
// This function reads weaponInfo_t's sprint/stand/ducked/
// prone rotation vectors and smoothing rates. The same-module PPC bank contains
// BG_CalculateWeaponPosition_BasePosition_angles, and the isolated server
// weaponInfo_t layout explicitly identifies these fields as that routine's inputs.
//
// Original i386 ABI: state in EDX and angles as one caller-cleaned stack argument.

#include "bg_weapon_position.h"
#include "bg_bob.h"
#include "bg_bob_binding.h"
#include "bg_vehicle.h"
#include "bg_weapon.h"
#include "math/q_math.h"

#define WEAPON_ROT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define WEAPON_ROT_MAX(a, b) ((a) > (b) ? (a) : (b))

void BG_CalculateWeaponPosition_BasePosition_angles(
    pm_weapon_angle_state_t *state, vec3_t angles)
{
    playerState_t *ps = state->ps;
    const weaponInfo_t *weapon = BG_GetInfoForWeapon(ps->currentWeapon);
    float threshold;
    /* fraction is never spilled by the binary: both the speed fraction
     * (0x30014f17 FDIVP) and the ADS fade (0x3001513e..0x30015140) stay on
     * the x87 stack through their compares and multiplies. The original
     * compiler retains these native float locals in x87 registers. */
    float fraction;
    vec3_t target;
    int i;

    /* 0x30014ebb..0x30014ef2: select the speed threshold for sprint or stance. */
    if ((ps->playerStateFlags & PMF_SPRINTING) != 0) {
        threshold = weapon->sprintRotMinSpeed;
    } else if ((ps->entityStateFlags & EF_PRONE) != 0) {
        threshold = weapon->proneRotMinSpeed;
    } else if ((ps->entityStateFlags & EF_CROUCHING) != 0) {
        threshold = weapon->duckedRotMinSpeed;
    } else {
        threshold = weapon->standRotMinSpeed;
    }

    /* 0x30014ef2..0x30015013: the target is zero unless speed is above the
     * selected minimum and the weapon is not in state 5. Otherwise normalize
     * speed across [threshold, ps->speed], clamp to [0,1], and scale the selected
     * rotation vector. ADS removes this base-position rotation linearly. */
    if (state->speed > threshold &&
        ps->weaponState != WEAPON_STATE_RELOADING) {
        fraction = (state->speed - threshold) / (ps->speed - threshold);
        fraction = WEAPON_ROT_MIN(1.0f, WEAPON_ROT_MAX(0.0f, fraction));
        if ((ps->playerStateFlags & PMF_SPRINTING) != 0) {
            target[0] = weapon->sprintRot[0] * fraction;
            target[1] = weapon->sprintRot[1] * fraction;
            target[2] = weapon->sprintRot[2] * fraction;
        } else if ((ps->entityStateFlags & EF_PRONE) != 0) {
            target[0] = weapon->proneRot[0] * fraction;
            target[1] = weapon->proneRot[1] * fraction;
            target[2] = weapon->proneRot[2] * fraction;
        } else if ((ps->entityStateFlags & EF_CROUCHING) != 0) {
            target[0] = weapon->duckedRot[0] * fraction;
            target[1] = weapon->duckedRot[1] * fraction;
            target[2] = weapon->duckedRot[2] * fraction;
        } else {
            target[0] = weapon->standRot[0] * fraction;
            target[1] = weapon->standRot[1] * fraction;
            target[2] = weapon->standRot[2] * fraction;
        }
    } else {
        target[0] = target[1] = target[2] = 0.0f;
    }

    if (ps->adsFraction != 0.0f) {
        /* 0x30015028..0x3001502e: 1-ads stays in ST0 unrounded across the
         * three FMUL/FSTP pairs under native float evaluation. */
        float hipFraction = 1.0f - ps->adsFraction;
        target[0] *= hipFraction;
        target[1] *= hipFraction;
        target[2] *= hipFraction;
    }

    /* 0x30015050..0x30015108: ease each persistent moveOffset component toward
     * its target. Prone viewheight uses the prone rate; every other height uses
     * posRotRate. Each direction enforces a MINIMUM per-frame step of
     * +/-(0.1*frameTime) -- the FCOM at 0x300150af/0x300150db replaces delta
     * with the limit only when delta is SMALLER in magnitude -- and overshoot
     * past the target snaps to the target. */
    for (i = 0; i < 3; ++i) {
        float delta;
        float limit;

        if (state->moveOffset[i] == target[i]) {
            continue;
        }

        /* delta stays on the x87 stack unrounded from the FMUL chain at
         * 0x3001507b..0x30015092 through the FADD at 0x300150c0/0x300150ec;
         * only the limit is spilled to a float slot ([ESP+0x10]). */
        if (ps->viewHeightCurrent == ps->proneViewHeight) {
            delta = (target[i] - state->moveOffset[i]) * state->frameTime * weapon->posProneRotRate;
        } else {
            delta = (target[i] - state->moveOffset[i]) * state->frameTime * weapon->posRotRate;
        }

        /* 0x3001509e/0x300150a0: the direction branch keys on current vs
         * target (unordered joins the negative path, as `<` does here). */
        if (state->moveOffset[i] < target[i]) {
            limit = state->frameTime * 0.1f;      /* 0x3007bf6c, FSTP [ESP+0x10] */
            if (delta < limit) {
                delta = limit;                   /* 0x300150ba: min step up */
            }
            state->moveOffset[i] += delta;       /* FADD [ECX]; FST [ECX] */
            if (state->moveOffset[i] > target[i]) {
                state->moveOffset[i] = target[i]; /* 0x300150fb: overshoot snap */
            }
        } else {
            limit = state->frameTime * -0.1f;     /* 0x3007bf68 = -0.1f */
            if (delta > limit) {
                delta = limit;                   /* 0x300150e6: min step down */
            }
            state->moveOffset[i] += delta;
            if (state->moveOffset[i] < target[i]) {
                state->moveOffset[i] = target[i];
            }
        }
    }

    /* 0x3001510e..0x30015183: full contribution at hip, fade to zero over the
     * first half of ADS, and no contribution once adsFraction reaches 0.5. */
    if (ps->adsFraction != 0.0f) {
        /* 0x3001513e FADD ST0,ST0: the doubling is ads+ads (no 2.0 constant),
         * and the fade stays in ST0 unrounded across the three FMULs. */
        if (ps->adsFraction < 0.5f) {
            fraction = 1.0f - ps->adsFraction * 2.0f;
            angles[0] += state->moveOffset[0] * fraction;
            angles[1] += state->moveOffset[1] * fraction;
            angles[2] += state->moveOffset[2] * fraction;
        }
    } else {
        double angle = angles[0];
        angle += state->moveOffset[0];
        angles[0] = angle;
        angles[1] += state->moveOffset[1];
        angles[2] += state->moveOffset[2];
    }
}
