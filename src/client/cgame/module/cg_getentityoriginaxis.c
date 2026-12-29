// Source: uo_cgame_mp_x86.dll 0x3002adb0..0x3002ae70

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_GetDObjOrientation (provisional-by-role) — fill an origin and axis for an
 * entity index (sibling of CG_GetEntityOrientation at 0x3002ae70; called from
 * the arm at 0x3002b06c of the builtin dispatcher):
 *
 *   - [0, MAX_GENTITIES): cg_entities[index].lerpOrigin, and the axis built
 *     from its lerpAngles by AnglesToAxis (tail-jumped at 0x3002adea).
 *   - [MAX_GENTITIES, MAX_GENTITIES + 128): the single fixed placement
 *     cg.specialTagPlacement (0x3048b0e4), copied directly. The sub-index is
 *     only range-checked (signed JGE at 0x3002ae03); all 128 values return the
 *     same placement.
 *   - otherwise: no output.
 */
void CG_GetDObjOrientation(int32_t index, vec3_t outOrigin, axis_t outAxis)
{
    if (index >= 0 && index < MAX_GENTITIES) {
        centity_t *entity = &cg_entities[index];

        outOrigin[0] = entity->lerpOrigin[0];
        outOrigin[1] = entity->lerpOrigin[1];
        outOrigin[2] = entity->lerpOrigin[2];
        AnglesToAxis(entity->lerpAngles, outAxis);
    } else if (index >= MAX_GENTITIES && index - MAX_GENTITIES < 128) {
        outOrigin[0] = cg.specialTagPlacement.origin[0];
        outOrigin[1] = cg.specialTagPlacement.origin[1];
        outOrigin[2] = cg.specialTagPlacement.origin[2];

        AxisCopy(cg.specialTagPlacement.axis, outAxis);
    }
}
