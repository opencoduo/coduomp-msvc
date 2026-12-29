// Source: uo_cgame_mp_x86.dll 0x300430a0..0x3004318c
//
// CG_RailTrail2 — allocate and initialize one rail-trail "core" segment
// as a fading local entity. The body allocates a localEntity_t via CG_AllocLocalEntity (the
// 236-byte / 0xec local-render object) and fills an embedded refEntity_t with the
// railCore shader as a two-point (origin/oldorigin) render entity.
//
// Register/stack ABI proven at the call sites (0x30043511, 0x3004351f, ... which
// set EBX/EDI via LEA and PUSH one pointer before each CALL, then ADD ESP,4):
//   - EBX          = `start`   : vec3 pointer -> refEntity.origin    (+0x94 of le)
//   - EDI          = `end`     : vec3 pointer -> refEntity.oldorigin (+0xa4 of le)
//   - [ESP+0xc]    = `colorRGB`: vec3 pointer (the single pushed cdecl arg) -> le->color
// The function does a plain RET (caller cleans the one stack arg). The EBX/EDI
// register-argument convention is not expressible in portable C without a
// non-portable attribute the build target does not require yet, so it is recorded
// here and the parameters are ordered (start, end, colorRGB).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * Q3 CG_RailTrail core segment. The unit is /Op: both int-to-float
 * conversions are stored as binary32 before the divides (0x430d5, 0x430f3).
 */
void CG_RailTrail2(const vec3_t colorRGB, const vec3_t start, const vec3_t end)
{
    localEntity_t *le;
    refEntity_t *re;

    if (cg_railTrailTime.integer <= 0) {
        return;
    }

    le = CG_AllocLocalEntity();
    re = &le->refEntity;

    le->leType = LE_FADE_RGB;
    le->endTime = cg.time + cg_railTrailTime.integer;
    le->lifeRate = 1.0f / cg_railTrailTime.integer;

    re->shaderTime = cg.time / 1000.0f;
    re->reType = RT_RAIL_CORE;
    re->spriteShaderHandle = cgs.media.railCoreShader;

    re->origin[0] = start[0];
    re->origin[1] = start[1];
    re->origin[2] = start[2];
    re->oldorigin[0] = end[0];
    re->oldorigin[1] = end[1];
    re->oldorigin[2] = end[2];

    le->color[0] = colorRGB[0];
    le->color[1] = colorRGB[1];
    le->color[2] = colorRGB[2];
    le->color[3] = 1.0f;

    AxisClear(re->axis);
}

