#include "q_math.h"



/*
 * The four Windows bodies are instruction-identical apart from relocated
 * constants: CoDUOMP.exe 0x00433660, cgame 0x3004b7c0, UI 0x40003790, and
 * game 0x20018810. The two Linux bodies at coduo_lnxded 0x0806977c and game
 * RVA 0x0003d3cf agree after accounting for PIC.
 *
 * Windows folds the squared magnitude as w*w + z*z + y*y + x*x. Linux folds
 * x*x + y*y + z*z + w*w and reuses the first two input lanes as the rounded
 * scaled-X/scaled-Y temporaries. The resulting formulas agree for ordinary
 * inputs, but the operation order and x87 precision differ observably. The
 * maintained platform bodies preserve both original graphs and their in-place
 * read-before-write behavior. This reference uses ordinary Win32 float locals.
 */
void ConvertQuatToMat(float quaternionAndMatrix[9])
{
    float xx;
    float yy;
    float zz;
    float scale;
    float xy;
    float xz;
    float xw;
    float yz;
    float yw;
    float zw;

    xx = quaternionAndMatrix[0] * quaternionAndMatrix[0];
    yy = quaternionAndMatrix[1] * quaternionAndMatrix[1];
    zz = quaternionAndMatrix[2] * quaternionAndMatrix[2];
    scale = xx + yy + zz + quaternionAndMatrix[3] * quaternionAndMatrix[3];

    if (scale != 0.0f) {
        scale = 2.0f / scale;
        xx *= scale;
        yy *= scale;
        zz *= scale;
        quaternionAndMatrix[0] *= scale;
        xy = quaternionAndMatrix[0] * quaternionAndMatrix[1];
        xz = quaternionAndMatrix[0] * quaternionAndMatrix[2];
        xw = quaternionAndMatrix[0] * quaternionAndMatrix[3];
        quaternionAndMatrix[1] *= scale;
        yz = quaternionAndMatrix[1] * quaternionAndMatrix[2];
        yw = quaternionAndMatrix[1] * quaternionAndMatrix[3];
        zw = quaternionAndMatrix[2] * quaternionAndMatrix[3] * scale;

        quaternionAndMatrix[0] = 1.0f - (yy + zz);
        quaternionAndMatrix[1] = xy + zw;
        quaternionAndMatrix[2] = xz - yw;
        quaternionAndMatrix[3] = xy - zw;
        quaternionAndMatrix[4] = 1.0f - (xx + zz);
        quaternionAndMatrix[5] = yz + xw;
        quaternionAndMatrix[6] = xz + yw;
        quaternionAndMatrix[7] = yz - xw;
        quaternionAndMatrix[8] = 1.0f - (xx + yy);
        return;
    }

    quaternionAndMatrix[0] = 1.0f;
    quaternionAndMatrix[1] = 0.0f;
    quaternionAndMatrix[2] = 0.0f;
    quaternionAndMatrix[3] = 0.0f;
    quaternionAndMatrix[4] = 1.0f;
    quaternionAndMatrix[5] = 0.0f;
    quaternionAndMatrix[6] = 0.0f;
    quaternionAndMatrix[7] = 0.0f;
    quaternionAndMatrix[8] = 1.0f;
}
