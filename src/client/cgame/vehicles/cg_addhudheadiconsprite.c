// Source: uo_cgame_mp_x86.dll 0x300213c0..0x30021531
//
// CG_CEntityFloatSprite (0x300213c0) — build one camera-facing head-icon sprite
// refEntity_t at a client entity's interpolated origin and submit it to the render
// scene via trap_R_AddRefEntityToScene (cgame syscall id 0x3d). Called by
// CG_VehicleOwnerIcon (0x30021540) once per rotating-icon pulse phase.
// This body does
// no weapon-slot / clip-ammo / playerState work at all — it is a pure render-entity
// emitter that zeroes a stack refEntity_t, fills origin/radius/color, and hands it to
// the renderer. Resolved by behavior + call graph:
//   - trap id 0x3d through *cgame_syscall = trap_R_AddRefEntityToScene (one refEntity_t*);
//   - reType 4 = RT_SPRITE (camera-facing icon sprite);
//   - reads cg.snap (0x30459160), cg.refdef.vieworg (0x30487a90) and the view-follow
//     gate 0x304831c0 exactly like the sibling sprite builder CG_PlayerFloatSprite
//     (0x30032910); this is the head-tag-less variant that always uses cent+0x208.
// The existing caller-observed provisional decl in client_recovered.h already carries
// this exact signature; this file supersedes its "caller-observed only" status with the
// instruction-proven body.
//
// i386 details recorded but not modeled as source: the /GS stack cookie
// (__security_cookie @0x30081650 snapshotted on entry, verified via
// __security_check_cookie @0x30061639 on exit) and cdecl caller-cleanup (RET; the
// caller does ADD ESP,0x18 for the six 4-byte args).

#include <math.h>
#include <string.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

/* Q3 CG_PlayerFloatSprite shape, as in CG_PlayerFloatSprite (0x32910). */
void CG_CEntityFloatSprite(centity_t *cent, qhandle_t material, int32_t yaw,
                             int32_t drawFlag, int32_t secondaryAngle, float alphaScale)
{
    int rf;
    refEntity_t ent;
    vec3_t origin;
    float dist;
    float scale;
    float radius;

    if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && cent->currentState.number == cg.snap->ps.psClientNum
        && !cg.renderingThirdPerson)
        rf = RF_THIRD_PERSON;
    else
        rf = 0;

    VectorCopy(cent->lerpOrigin, origin);
    origin[2] = yaw + origin[2] + 72.0f;

    if (drawFlag) {
        float dx = origin[0] - cg.refdef.vieworg[0];
        float dy = origin[1] - cg.refdef.vieworg[1];
        float dz = origin[2] - cg.refdef.vieworg[2];

        dist = sqrt(dx * dx + dy * dy + dz * dz);
        scale = dist * (1.0f / 256.0f) + 0.2f;
        if (scale < 0.6f)
            scale = 0.6f;
        origin[2] += 8.0f * scale - 8.0f;
        radius = scale * 20.0f;
    } else {
        radius = 20.0f;
    }

    memset(&ent, 0, sizeof(ent));
    VectorCopy(origin, ent.origin);
    ent.radius = radius;
    ent.radius2 = radius;
    ent.reType = RT_SPRITE;
    ent.spriteShaderHandle = material;
    if (secondaryAngle)
        ent.rotation = secondaryAngle;
    ent.renderfx = rf;
    ent.shaderRGBA[0] = 0xff;
    ent.shaderRGBA[1] = 0xff;
    ent.shaderRGBA[2] = 0xff;
    ent.shaderRGBA[3] = alphaScale * 255.0f;

    trap_R_AddRefEntityToScene(&ent);
}
