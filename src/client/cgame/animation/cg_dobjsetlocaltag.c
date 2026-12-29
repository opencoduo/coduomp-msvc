// Source: uo_cgame_mp_x86.dll 0x3001fd00..0x3001fd4c

#include "../client_recovered.h"

/* Register ABI: self=EDI, tagName=EAX, angles=EBX; the partBits and origin
 * pointers are the two stack arguments at entry +4 and +8 respectively. */
qboolean CG_DObjSetLocalTag(struct DObj_s *self, const char *tagName,
                            const uint32_t partBits[4], const vec3_t angles,
                            const vec3_t origin)
{
    int boneIndex;

    boneIndex = trap_DObjGetBoneIndex(self, tagName);
    if (boneIndex < 0) {
        return qfalse;
    }
    if (!trap_DObjSetRotTransIndex(self, partBits, boneIndex)) {
        return qfalse;
    }
    CG_DObjSetLocalTagInternal(self, angles, origin, boneIndex);
    return qtrue;
}
