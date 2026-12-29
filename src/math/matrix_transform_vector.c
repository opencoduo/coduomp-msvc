#include "q_math.h"



/*
 * MatrixInverseOrthogonal43 is likewise shared by every image.  Its four
 * Windows bodies are instruction-identical at CoDUOMP.exe 0x00432c70,
 * cgame 0x3004add0, UI 0x40002da0, and game 0x20017e20.  They transpose by
 * nine dword copies and use specialized Y,Z,X / Y,Z,X / Z,X,Y translation-dot
 * orders.  Linux coduo_lnxded 0x08068acc and game RVA 0x0003c6ec instead call
 * MatrixTranspose followed by MatrixTransformVector, giving X,Y,Z order for
 * all three translation lanes.  The helper calls below reproduce the Windows
 * inlining with /Op, including the positive-zero vec3_origin subtractions and
 * binary32 translated locals; different emitted call boundaries do not by
 * themselves establish different original source.
 */
void MatrixInverseOrthogonal43(const matrix43_t *input,
                               matrix43_t *output)
{
    vec3_t negativeTranslation;

    MatrixTranspose(input->axis, output->axis);

    negativeTranslation[0] = vec3_origin[0] - input->origin[0];
    negativeTranslation[1] = vec3_origin[1] - input->origin[1];
    negativeTranslation[2] = vec3_origin[2] - input->origin[2];

    MatrixTransformVector(negativeTranslation, output->axis, output->origin);
}
#ifndef Q_UNIT_PIECES
#include "math/matrix_transform_vector_2.c"
#endif

