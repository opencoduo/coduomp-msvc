// Source: uo_cgame_mp_x86.dll 0x30040580..0x300407b1
//
// CG_CalcVehicleViewValues (0x30040580) — derive the local player's view/refdef
// angles while riding a vehicle/turret, by attaching to the vehicle centity's
// "tag_player" DObj bone, converting that world orientation to Euler angles,
// smoothing it against the previous frame, applying the engine's per-frame angle
// deltas, subtracting the ADS view-error wander, and committing the result into
// cg.predictedPlayerState.viewAngles. It is the angle-producing sibling of CG_CalcVehicleViewPos
// (0x30040810, which builds the vehicle view ORIGIN); the two share the identical
// entry gate (cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE and a valid
// cg.predictedPlayerState.viewLockedEntityNum) and the same vehicle centity, angle-delta int globals, and the
// CG_VEH_VIEW_ANGLE_DELTA (0xf7).
//
// The real ConvertQuatToMat is a different address (0x3004b7c0, reconstructed last
// batch — a leaf quaternion->matrix routine). This function converts NO quaternion:
// it reads the local player's predicted vehicle/entity state, resolves a DObj bone
// via cgame_syscall(CG_DOBJ_GET_HANDLE)/the "tag_player" world-matrix builder, runs
// the shared Matrix*/Axis*/Angles* math family, and writes the interpolated view
// angles. The symbolized Mac cgame places CG_CalcVehicleViewValues immediately
// beside CG_CalcVehicleViewPos, matching this Windows pair's order and roles.
//
// ABI: void(void). No arguments; callee-saved ESI is PUSH/POP'd around the body
// (SUB ESP,0x94 frame). Plain RET on every path.
//
// Register-argument ABI of the callees (proven at each call site and in their own
// reconstructions): CG_DObjGetWorldTagMatrix(self=ECX, tagName=EAX,
// entity=stack0, out=stack1) -> qboolean; MatrixTranspose(in=ECX, out=EAX);
// MatrixMultiply(in1=ECX, in2=EAX, out=EDX); AnglesToAxisNegRight(outAxis=EAX,
// angles=EDX); AxisToAngles(axis=ECX, angles=EAX); AnglesSubtract(a=ESI, b=EDX,
// out=ECX).
//
// Constants (exact .rdata dwords, objdump -s -j .rdata verified):
//   0x3007bcec = 0x00000000 = 0.0f          (FUCOMP sign compare of adsFraction)
//   0x3007bd5c = 0x3bb40000 = 0.0054931641f (SHORT2ANGLE = 360/65536; scales the
//                                            three FILD'd int angle-delta globals)
//   "tag_player" string @0x30072d68 (objdump: 74 61 67 5f 70 6c 61 79 65 72 00).
//
//   0x30040596 gate 2: cg.predictedPlayerState.viewLockedEntityNum == 0x3ff (no vehicle entity) -> return.
//   0x300405a6 vehicle = &cg_entities[cg.predictedPlayerState.viewLockedEntityNum] (IMUL *0x288 + base).
//   0x300405b4 dobjHandle = cgame_syscall(CG_DOBJ_GET_HANDLE, vehicle->number).
//   0x300405c4 require vehicle->currentState.stateFilter (+0x88) == 1, else return.
//   0x300405d6 require cg.predictedPlayerState.vehiclePosition != 2, else return.
//   0x300405e3 require dobjHandle != 0, else return.
//   0x300405eb build the "tag_player" bone world DObjSkelMat into worldMatrix;
//              CG_DObjGetWorldTagMatrix(self=vehicle, "tag_player", vehicle,
//              worldMatrix). On failure -> return.
//   0x30040606 CG_CalcEntityLerpPositions(vehicle) — refresh its interpolated
//              lerpAngles (+0x214) block.
//   0x3004060f tagAxis = AnglesToAxisNegRight(vehicle->lerpAngles) into
//              [ESP+0x10] — the vehicle tag orientation basis this frame.
//   0x3004061e second gate cluster (bail out to the "save axis" path if any fail):
//              flags & EF_IN_VEHICLE clear; cg.predictedPlayerState.viewLockedEntityNum == 0x3ff;
//              vehicle->currentState.stateFilter == 5; BG_AllowPlayerWeaponAtVehiclePos(
//              cg.predictedPlayerState.vehicleType, cg.predictedPlayerState.vehiclePosition) != 0;
//              cg.predictedPlayerState.currentWeapon == 0.
//   0x30040675 smoothing: if cg.vehicleViewReset, seed cg.vehicleViewPrevAxis =
//              transpose(tagAxis) and clear the latch.
//   0x30040696 smoothedAxis[ESP+0x58] = cg.vehicleViewPrevAxis * tagAxis;
//              then cg.vehicleViewPrevAxis = transpose(tagAxis).
//   0x300406b3 viewAxis[ESP+0x34] = AnglesToAxisNegRight(cg.predictedPlayerState.viewAngles).
//   0x300406c1 composed[ESP+0x10] = viewAxis * smoothedAxis.
//   0x300406d2 derived[ESP+0x4] = AxisToAngles(composed).
//   0x300406dd if adsFraction (cg.predictedPlayerState.adsFraction) == 0.0f, commit the
//              derived pitch: cg.predictedPlayerState.viewAngles[0] = derived[0].
//   0x300406fc if flags & EF_VEHICLE_ACTIVE (0x200000), commit the derived yaw:
//              cg.predictedPlayerState.viewAngles[1] = derived[1].
//   0x30040711 delta[i] = (float)(int32_t)angleDeltaGlobal[i] * SHORT2ANGLE.
//   0x3004074c delta = AnglesSubtract(cg.predictedPlayerState.viewAngles, delta)  (viewAngles-delta).
//   0x30040758 delta = AnglesSubtract(delta, cg.adsViewErrorAngles).
//   0x3004075d cgame_syscall(CG_VEH_VIEW_ANGLE_DELTA /*0xf7*/, &delta).
//   0x3004076c finalAxis[ESP+0x10] = AnglesToAxisNegRight? — NO: MatrixMultiply(
//              in1=[ESP+0x34]=viewAxis, in2=cg.vehicleViewPrevAxis, out=[ESP+0x10]).
//   0x3004077e derived[ESP+0x4] = AxisToAngles(finalAxis).  (angles written into
//              `delta`, the same [ESP+4] buffer, via EAX=ESI=&delta.)
//   0x30040787 cg.predictedPlayerState.viewAngles[2] = -derived[2] (FLD [ESP+0xc]; FCHS; FSTP).
//              return.
//   The mid-function bailouts (0x3004079b) transpose the current tagAxis into
//   cg.vehicleViewPrevAxis before returning, so the next frame has a reference basis.
//
// NOTE on the two derive->AxisToAngles blocks: both write their three Euler outputs
// into the SAME [ESP+4] scratch (`derived`). The first block's outputs are consumed
// immediately for the pitch/yaw commit and to seed `delta`; only the SECOND block's
// roll ([ESP+0xc]) survives to the final cg.predictedPlayerState.viewAngles[2] store. Modeled as one
// reused `derived` vec3 to match the byte-exact stack reuse.

#include <stddef.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* cg_entities[] — the DLL's centity array (stride 0x288 == sizeof centity_t),
 * base cg_entities (IMUL n,0x288 + 0x3048c6e0 at 0x300405a6). */

/* 0x3007bd5c = 0x3bb40000 = 360.0f / 65536.0f — the id-Tech SHORT2ANGLE (BAMS) scale
 * applied to the three FILD'd signed-int angle-delta globals. */
#define SHORT2ANGLE 0.0054931640625f

/* MAX_GENTITIES-1 sentinel: cg.predictedPlayerState.viewLockedEntityNum == 0x3ff means "no vehicle entity". */
enum { CG_EFFECT_ENTITY_NONE = 0x3ff };

/* The three contiguous per-frame view-angle delta inputs (signed ints, FILD'd then
 * scaled by SHORT2ANGLE). Owned across the vehicle-view family; two carry the
 * mechanical convertquattomat owner label, one is shared with pmovesingle. */


void CG_CalcVehicleViewValues(void)
{
    int32_t entityNum;
    centity_t *vehicle;
    DObj *dobj;
    DObjSkelMat tagMat;
    axis_t tagAxis;
    axis_t smoothedAxis;
    axis_t viewAxis;
    axis_t axis;
    vec3_t angles;

    if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)) {
        return;
    }
    entityNum = cg.predictedPlayerState.viewLockedEntityNum;
    if (entityNum == CG_EFFECT_ENTITY_NONE) {
        return;
    }

    vehicle = &cg_entities[entityNum];
    dobj = trap_GetDObj(vehicle->currentState.number);
    if (vehicle->currentState.stateFilter != 1) {
        return;
    }
    if (cg.predictedPlayerState.vehiclePosition == 2) {
        return;
    }
    if (!dobj) {
        return;
    }
    if (!CG_DObjGetWorldTagMatrix(vehicle, dobj, "tag_player", &tagMat)) {
        return;
    }

    CG_CalcEntityLerpPositions(vehicle);
    AnglesToAxis(vehicle->lerpAngles, tagAxis);

    if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) ||
        cg.predictedPlayerState.viewLockedEntityNum == CG_EFFECT_ENTITY_NONE ||
        vehicle->currentState.stateFilter == 5 ||
        BG_AllowPlayerWeaponAtVehiclePos(cg.predictedPlayerState.vehicleType, cg.predictedPlayerState.vehiclePosition) ||
        !cg.predictedPlayerState.currentWeapon) {
        MatrixTranspose(tagAxis, cg.vehicleViewPrevAxis);
        return;
    }

    if (cg.vehicleViewReset) {
        MatrixTranspose(tagAxis, cg.vehicleViewPrevAxis);
        cg.vehicleViewReset = 0;
    }

    MatrixMultiply(cg.vehicleViewPrevAxis, tagAxis, smoothedAxis);
    MatrixTranspose(tagAxis, cg.vehicleViewPrevAxis);

    AnglesToAxis(cg.predictedPlayerState.viewAngles, viewAxis);
    MatrixMultiply(viewAxis, smoothedAxis, axis);
    AxisToAngles(axis, angles);

    if (cg.predictedPlayerState.adsFraction == 0.0f) {
        cg.predictedPlayerState.viewAngles[0] = angles[0];
    }
    if (cg.predictedPlayerState.entityStateFlags & EF_VEHICLE_ACTIVE) {
        cg.predictedPlayerState.viewAngles[1] = angles[1];
    }

    angles[0] = cg.predictedPlayerState.deltaAngles[0] * SHORT2ANGLE;
    angles[1] = cg.predictedPlayerState.deltaAngles[1] * SHORT2ANGLE;
    angles[2] = cg.predictedPlayerState.deltaAngles[2] * SHORT2ANGLE;
    AnglesSubtract(cg.predictedPlayerState.viewAngles, angles, angles);
    AnglesSubtract(angles, cg.adsViewErrorAngles, angles);
    trap_SetViewAngles(angles);

    MatrixMultiply(viewAxis, cg.vehicleViewPrevAxis, axis);
    AxisToAngles(axis, angles);
    cg.predictedPlayerState.viewAngles[2] = -angles[2];
}
