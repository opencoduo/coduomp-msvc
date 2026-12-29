// Source: uo_cgame_mp_x86.dll 0x3001fbb0..0x3001fcf1
//
// CG_DObjSetLocalTagInternal — write one DObj local-tag rot/trans slot from Euler
// angles + an origin. The
// resolved name is the same-module PPC name CG_DObjSetLocalTagInternal (cgame_mp),
// corroborated by the call graph: BG_Player_DoControllers (0x30005730) resolves
// a bone index via trap CG_DOBJ_GET_BONE_INDEX (0xb2), binds a rot/trans slot via
// trap 0xa2/0xa3, then calls here to fill the slot.
//
// Register/stack ABI (internal __usercall), proven from the caller at 0x300057b2:
//   EAX = self (entity), pushed as the single arg to trap 0xa1
//   ECX = rotTransIndex (bone's bound rot/trans slot; << 5 = *0x20 stride)
//   EBX = angles (const vec3_t*, NULL => identity quaternion)
//   one stack arg (loaded via MOV EBP,[ESP+0x50]) = origin (const vec3_t*)
// Non-default frame: SUB ESP,0x48 prologue; caller-cleaned; no return value used
// (the machine code leaves EAX = origin[2] at exit but the callers ignore it).
//
// The three per-axis quaternions are LTCG inlines of YawToQuaternion,
// PitchToQuaternion and RollToQuaternion (0x4bb20/0x4bad0/0x4bb70).
//
// EBX is a live input register that the function never saves/restores — it is a
// register-passed parameter, not a callee-saved local.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdint.h>
#include <string.h>
#include "math/vector_macros.h"

void CG_DObjSetLocalTagInternal(void *self, const vec3_t angles, const vec3_t origin, int rotTransIndex)
{
    DObjAnimMat *mat;
    vec4_t yawQuat;
    vec4_t pitchQuat;
    vec4_t rollQuat;
    vec4_t tempQuat;

    mat = (DObjAnimMat *)trap_DObjGetRotTransArray(self) + rotTransIndex;
    if (angles) {
        YawToQuaternion(angles[1], yawQuat);
        PitchToQuaternion(angles[0], pitchQuat);
        RollToQuaternion(angles[2], rollQuat);
        QuatMultiply(pitchQuat, yawQuat, tempQuat);
        QuatMultiply(rollQuat, tempQuat, mat->quat);
    } else {
        mat->quat[0] = 0.0f;
        mat->quat[1] = 0.0f;
        mat->quat[2] = 0.0f;
        mat->quat[3] = 1.0f;
    }

    /* The local-tag producer starts a fresh contribution: zero weight at
     * +0x10, followed by origin XYZ at +0x14..+0x1c. */
    mat->accumulatedWeight = 0.0f;
    VectorCopy(origin, mat->translation);
}
