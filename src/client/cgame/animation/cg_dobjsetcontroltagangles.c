// Source: uo_cgame_mp_x86.dll 0x3001fd50..0x3001fd9c

#include "../client_recovered.h"

/* The Mac CG_DObjSetControlTagAngles is the same thin bone-index,
 * control-rot/trans-index, and local-tag setter. */

/* Register ABI: self=EDI, tagName=EAX, angles=EBX; partBits is the sole stack
 * argument at entry +4. */
qboolean CG_DObjSetControlTagAngles(struct DObj_s *self, const char *tagName,
                              const uint32_t partBits[4], const vec3_t angles)
{
    int boneIndex;

    boneIndex = trap_DObjGetBoneIndex(self, tagName);
    if (boneIndex < 0) {
        return qfalse;
    }
    if (!trap_DObjSetControlRotTransIndex(self, partBits, boneIndex)) {
        return qfalse;
    }
    CG_DObjSetLocalTagInternal(self, angles, vec3_origin, boneIndex);
    return qtrue;
}
