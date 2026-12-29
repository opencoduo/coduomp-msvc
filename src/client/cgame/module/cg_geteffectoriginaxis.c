// Source: uo_cgame_mp_x86.dll 0x3002ae70..0x3002aed8

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_GetEntityOrientation — fill an origin and axis for an entity index (sole
 * caller 0x3002b085 in the builtin dispatcher): cg_entities[index].lerpOrigin
 * and the axis built from its lerpAngles. Retail inlines AnglesToAxis
 * (0x3004c200) here under LTCG. The original performs no range check. Name is
 * provisional-by-role.
 */
void CG_GetEntityOrientation(int32_t effectIndex, vec3_t outOrigin, axis_t outAxis)
{
    outOrigin[0] = cg_entities[effectIndex].lerpOrigin[0];
    outOrigin[1] = cg_entities[effectIndex].lerpOrigin[1];
    outOrigin[2] = cg_entities[effectIndex].lerpOrigin[2];
    AnglesToAxis(cg_entities[effectIndex].lerpAngles, outAxis);
}
