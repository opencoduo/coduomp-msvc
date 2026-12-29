#include "animation_private.h"

/*
 * All retained original bodies test the same byte-addressed skip bit, advance
 * through 0x20-byte DObjAnimMat records, and clear lanes in the exact order
 * quat XYZW, weight, translation ZYX:
 *
 *   CoDUOMP.exe                 0x00497a10..0x00497a5f
 *   coduo_lnxded               0x080baa8a..0x080bab1b
 *   CoD United Offensive MP    PEF file 0x000eff70..0x000effe3
 */
void XAnimClearData(DObjAnimMat *part)
{
    int numParts;
    int partIndex;

    numParts = xanim_animPartCount;
    for (partIndex = 0; partIndex < numParts; ++partIndex, ++part) {
        if (((const char *)xanim_ignoreBits)[partIndex >> 3] & (1 << (partIndex & 7))) {
            continue;
        }

        part->quat[0] = 0.0f;
        part->quat[1] = 0.0f;
        part->quat[2] = 0.0f;
        part->quat[3] = 0.0f;
        part->accumulatedWeight = 0.0f;
        part->translation[2] = 0.0f;
        part->translation[1] = 0.0f;
        part->translation[0] = 0.0f;
    }
}
