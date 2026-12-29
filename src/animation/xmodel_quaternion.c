#include "xmodel.h"


/*
 * XModel quaternion-to-axis expansion.
 *
 * Windows authority: CoDUOMP.exe 0x0049ce40..0x0049cf67.
 * Linux authority: coduo_lnxded 0x080c4eb4..0x080c5084.
 *
 * The inputs, output slots, zero-length fallback, and matrix result agree.
 * The original compilers selected different x87 operation graphs and spill
 * points, so the complete behavior bodies remain separate.  Windows retains
 * length, scale, xx/yy/zz, xy, and zw in PC=53 x87 registers.  Linux stores
 * length, scale, all scaled squares, and all pair products as binary32 under
 * the server PC=64 policy before forming the output expressions.
 */

/* Declared inline: its only caller, XModelGetBasePose, keeps the call yet is
 * generated without this body's register-kill information (retail reloads
 * `mov ecx,esi` before every call, 0x0049f017), which an LTCG inline candidate
 * that is finally not inlined produces. */
inline void XModelExpandQuatToAxis(float *quat)
{
    float xx;
    float yy;
    float zz;
    float lenSq;
    float scale;
    float xs;
    float ys;
    float xy;
    float xz;
    float xw;
    float yz;
    float yw;
    float zw;

    xx = quat[0] * quat[0];
    yy = quat[1] * quat[1];
    zz = quat[2] * quat[2];
    lenSq = xx + yy + zz + quat[3] * quat[3];
    if (lenSq != 0.0f) {
        scale = 2.0f / lenSq;
        xx *= scale;
        yy *= scale;
        zz *= scale;
        xs = quat[0] * scale;
        xy = xs * quat[1];
        xz = xs * quat[2];
        xw = xs * quat[3];
        ys = quat[1] * scale;
        yz = ys * quat[2];
        yw = ys * quat[3];
        zw = quat[3] * quat[2] * scale;

        quat[0] = 1.0f - (yy + zz);
        quat[1] = xy + zw;
        quat[2] = xz - yw;
        quat[4] = xy - zw;
        quat[5] = 1.0f - (xx + zz);
        quat[6] = yz + xw;
        quat[8] = xz + yw;
        quat[9] = yz - xw;
        quat[10] = 1.0f - (xx + yy);
    } else {
        quat[0] = 1.0f;
        quat[1] = 0.0f;
        quat[2] = 0.0f;
        quat[4] = 0.0f;
        quat[5] = 1.0f;
        quat[6] = 0.0f;
        quat[8] = 0.0f;
        quat[9] = 0.0f;
        quat[10] = 1.0f;
    }
}
