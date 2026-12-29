#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>
#include "reference_static_assert.h"

// Source: uo_cgame_mp_x86.dll 0x3001e9f0..0x3001ec9e
//
// CG_mg42_DoControllers — the type-11 MG42/turret arm of
// CG_DoControllers (0x30021fe0). It resolves
// the part's DObj (cgame syscall CG_DOBJ_GET_HANDLE) and drives three local view
// tags on that model — "tag_aim", "tag_aim_animated", and "tag_flash" — from the
// part's per-frame interpolated angles, then resolves its runtime animation tree
// and issues one
// CG_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB_ALL overlay update.
// It is a pure
// size guess (win 0x2ae ~ matched 0x2b0) from the game_mp_uo server bank; server
// fire_artillery is a gentity spawner with signature
// `gentity_t *fire_artillery(gentity_t*, float*, int)`. This function lives in
// uo_cgame_mp_x86.dll, takes no gentity, spawns nothing, and instead issues cgame
// DObj tag traps (0xa5/0xb2/0xa3/0xb5) and a CG_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB_ALL overlay — it is a cgame
// render-side DObj controller. Its identity is fixed by the dispatcher
// (0x30021fe0), which routes part->currentState.eType == ET_TURRET (11) here. The Mac
// CG_mg42_DoControllers shares the aim-angle callees and drives the corresponding
// control tags and XAnim goal weight, resolving the source name.
//
// ---- ABI (proven from machine code / caller) ---------------------------------------
// The sole caller is CG_DoControllers (0x30022005: PUSH ECX; CALL; ADD ESP,4):
//   part    (ESI)  -- the centity, inherited in the shared ESI register
//                     (the dispatcher never reloads ESI, only PUSHes partBits in ECX).
//   partBits (stack, [ESP+0x2c] after the prologue) -- the DObj selection bitset the
//                     dispatcher passed through in ECX; forwarded verbatim as the middle
//                     argument of the CG_DOBJ_SET_CONTROL_ROT_TRANS_INDEX (0xa3) traps.
// Prologue SUB ESP,0x20 + PUSH EBX/EBP/EDI reserves the scratch angle slots and saves
// callee-saved regs; the RET at 0x3001ec9d + the caller's ADD ESP,4 are i386 cdecl
// stack cleanup, not source-level behavior. Returns void.
//
// ---- Local scratch layout (frame base S0 = ESP at entry, retaddr at [S0]) ----------
// The four aim-bound LerpAngles and the two/one aim/flash LerpAngles all land in a
// small block of scratch floats. Tracked absolute offsets from S0:
//   B[0] @ [S0-0x14]  B[1] @ [S0-0x10]   -- aim upper bounds (max)
//   A[0] @ [S0-0x1c]  A[1] @ [S0-0x18]   -- aim lower bounds (min)
//   C[0] @ [S0-0x0c]  C[1] @ [S0-0x08]   -- the working aim angles handed to the tags
//                       (as a 3-float vector {C[0], C[1], [S0-0x04]}, [S0-0x04] zeroed)
// The tag setters read &C[0] (LEA EBX,[ESP+0x24]) as the `angles` vec3 of
// CG_DObjSetLocalTag. Modeled here as plain local floats/vectors.

/* This handler receives a centity_t and the DObj selection bitset. Its
 * first 0xf4 bytes are currentState and +0xf4..+0x1e7 are nextState. The former
 * six-float runs are therefore current/next origin2 followed by angles2; +0xd8
 * and +0x1cc are current/next leanf. The wire-schema name of +0xe4 is
 * animMovetype, while the server turret producers use that slot specifically as
 * turretOverheatState. Keeping the two entityState_t views eliminates the false
 * abiGap runs and makes the logical field accesses valid when pointer-bearing
 * centity fields widen on 64-bit hosts. */
REFERENCE_STATIC_ASSERT(cg_mg42_docontrollers_58, offsetof(entityState_t, origin2) == 0x5c); /* "currentState.origin2 +0x5c" */
REFERENCE_STATIC_ASSERT(cg_mg42_docontrollers_59, offsetof(entityState_t, angles2) == 0x68); /* "currentState.angles2 +0x68" */
REFERENCE_STATIC_ASSERT(cg_mg42_docontrollers_60, offsetof(entityState_t, leanf) == 0xd8); /* "currentState.leanf +0xd8" */
REFERENCE_STATIC_ASSERT(cg_mg42_docontrollers_61, offsetof(entityState_t, turretOverheatState) == 0xe4); /* "currentState.turretOverheatState +0xe4" */
REFERENCE_STATIC_ASSERT(cg_mg42_docontrollers_63, offsetof(centity_t, nextState) + offsetof(entityState_t, origin2) == 0x150); /* "nextState.origin2 +0x150" */
REFERENCE_STATIC_ASSERT(cg_mg42_docontrollers_65, offsetof(centity_t, nextState) + offsetof(entityState_t, angles2) == 0x15c); /* "nextState.angles2 +0x15c" */
REFERENCE_STATIC_ASSERT(cg_mg42_docontrollers_67, offsetof(centity_t, nextState) + offsetof(entityState_t, leanf) == 0x1cc); /* "nextState.leanf +0x1cc" */
REFERENCE_STATIC_ASSERT(cg_mg42_docontrollers_69, offsetof(centity_t, lerpAngles) == 0x214); /* "cent.lerpAngles +0x214" */

/* Bit 9 (0x200) of currentState.eFlags is authored by the fixed-turret server
 * path while the turret fires and cleared when it stops. Win32 TEST CH,0x2 and
 * PowerPC rlwinm both prove this exact bit and role. */
enum { CG_MG42_STATE_FIRING = 0x200 };

/* Tree nodes built by CG_GetMG42Anims (0x3001e960). */
enum { CG_MG42_ANIM_ROOT, CG_MG42_ANIM_IDLE, CG_MG42_ANIM_FIRE };

/* 0x3001e9f0, Mac symbol CG_mg42_DoControllers: aim the turret bones. While
 * the local player is on this turret (first person), the yaw/pitch follow the
 * view angles clamped to the lerped arc limits; otherwise they follow the
 * networked angles2. The flash tag takes the lerped roll. The firing anim is
 * selected only for a firing, not overheated turret the player is not on. */

void CG_mg42_DoControllers(centity_t *cent, uint32_t *partBits)
{
    DObj *obj;
    int k;
    float mins[2];
    float maxs[2];
    vec3_t angles;
    XAnimTree *tree;
    scr_anim_t anim;
    scr_anim_t root;

    obj = trap_GetDObj(cent->currentState.number);

    if ((cg.predictedPlayerState.entityStateFlags & EF_ZOOM_FOV_MASK)
        && cg.predictedPlayerState.viewLockedEntityNum == cent->currentState.number && !cg.renderingThirdPerson) {
        maxs[0] = LerpAngle(cent->currentState.leanf, cent->nextState.leanf, cg.frameInterpolation);
        maxs[1] = LerpAngle(cent->currentState.origin2[0], cent->nextState.origin2[0], cg.frameInterpolation);
        mins[0] = LerpAngle(cent->currentState.origin2[1], cent->nextState.origin2[1], cg.frameInterpolation);
        mins[1] = LerpAngle(cent->currentState.origin2[2], cent->nextState.origin2[2], cg.frameInterpolation);
        for (k = 0; k < 2; k++) {
            angles[k] = AngleSubtract(cg.refdefViewAngles[k], cent->lerpAngles[k]);
            if (angles[k] > maxs[k]) {
                angles[k] = maxs[k];
            } else if (angles[k] < mins[k]) {
                angles[k] = mins[k];
            }
        }
    } else {
        angles[0] = LerpAngle(cent->currentState.angles2[0], cent->nextState.angles2[0], cg.frameInterpolation);
        angles[1] = LerpAngle(cent->currentState.angles2[1], cent->nextState.angles2[1], cg.frameInterpolation);
    }
    angles[2] = 0;

    CG_DObjSetControlTagAngles(obj, "tag_aim", partBits, angles);
    CG_DObjSetControlTagAngles(obj, "tag_aim_animated", partBits, angles);

    angles[0] = LerpAngle(cent->currentState.angles2[2], cent->nextState.angles2[2], cg.frameInterpolation);
    angles[1] = 0;
    CG_DObjSetControlTagAngles(obj, cg_muzzleFlashTagName, partBits, angles);

    tree = trap_DObjGetTree(obj);
    if (!((cg.predictedPlayerState.entityStateFlags & EF_ZOOM_FOV_MASK)
          && cg.predictedPlayerState.viewLockedEntityNum == cent->currentState.number && !cg.renderingThirdPerson)
        && (cent->currentState.eFlags & CG_MG42_STATE_FIRING) && !cent->currentState.turretOverheatState) {
        anim.animIndex = CG_MG42_ANIM_FIRE;
    } else {
        anim.animIndex = CG_MG42_ANIM_IDLE;
    }
    root.animIndex = CG_MG42_ANIM_ROOT;
    trap_XAnimSetCompleteGoalWeightKnobAll(tree, anim, root, 1.0f, 0.1f, 1.0f, 0, 0);
}
