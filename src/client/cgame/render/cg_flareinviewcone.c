// Source: uo_cgame_mp_x86.dll 0x3001e510..0x3001e676
//
// CG_FlareInViewCone (provisional-by-role name; exact CoD source symbol
// unresolved). Boolean predicate: given a moving effect entity (its position
// trajectory) and the current view (origin + view angles), decide whether the
// effect's evaluated world position is (a) within 255 world units of the view
// point and (b) inside a forward-facing view cone whose half-angle *widens with
// distance*. Returns qtrue when both hold, qfalse otherwise. This is the classic
// id-Tech/CoD corona / lens-flare visibility gate (a flare is drawn only when it
// lies ahead of the eye, within range, and its angular offset from the view
// forward is small enough for the current range).
// The name was
// a pure size match (win 0x166 vs corpus 0x165), which the recovery rules forbid.
//
// Custom REGISTER ABI (matches the sibling trajectory helpers in this module):
//   ECX = entity object (its position trajectory_t is embedded at +0x0c)
//   EDI = playerState_t (psOrigin at +0x14, viewAngles at +0xe8,
//         viewHeightCurrent at +0xf8)
//   EAX = atTime (forwarded untouched into BG_EvaluateTrajectory)
// Plain-ish frame: SUB ESP,0x4c then PUSH EBX/ESI; body [ESP+..] offsets are
// relative to the post-push stack pointer. RET (no stack args; callee-register
// ABI). Expressed as source-shaped C below; the register plumbing is an ABI
// detail, not source behavior.

#include "client/cgame/client_recovered.h"

qboolean CG_FlareInViewCone(const centity_t *entity /* ECX */,
                            const playerState_t *ps /* EDI */,
                            int32_t atTime /* EAX */)
{
    vec3_t origin;
    vec3_t eye;
    vec3_t dir;
    vec3_t forward;
    float dist;
    float dot;
    float threshold;

    BG_EvaluateTrajectory(&entity->currentState.pos, atTime, origin);

    eye[0] = ps->psOrigin[0];
    eye[1] = ps->psOrigin[1];
    eye[2] = ps->psOrigin[2];
    eye[2] += ps->viewHeightCurrent;
    dir[0] = eye[0] - origin[0];
    dir[1] = eye[1] - origin[1];
    dir[2] = eye[2] - origin[2];

    dist = VectorNormalize(dir);
    if (dist > 255.0f) {
        return qfalse;
    }

    AngleVectors(ps->viewAngles, forward, NULL, NULL);
    dot = forward[0] * dir[0] + forward[1] * dir[1] + forward[2] * dir[2];
    threshold = -0.94f - (float)(dist * (1.0f / 255.0f)) * 0.057f;
    if (dot > threshold) {
        return qfalse;
    }
    return qtrue;
}
