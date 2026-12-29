// Complete math/transform leaves recovered from their exact x87 instruction flow.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x3001ffd0
/* A padded 4x4 (0x40-byte) skeleton-matrix point transform. LTCG inlines it
 * into both bone-bounds wireframe builders (0x30020020, 0x30020190), so the
 * retained copy has no caller. Same operation graph as
 * LocalMatrixTransformVector43 0x3004b570. */
void TransformPoint(const vec3_t in, const DObjSkelMat *m, vec3_t out)
{
    out[0] = in[0] * m->axis[0][0] + in[1] * m->axis[1][0] + in[2] * m->axis[2][0] + m->origin[0];
    out[1] = in[0] * m->axis[0][1] + in[1] * m->axis[1][1] + in[2] * m->axis[2][1] + m->origin[1];
    out[2] = in[0] * m->axis[0][2] + in[1] * m->axis[1][2] + in[2] * m->axis[2][2] + m->origin[2];
}
