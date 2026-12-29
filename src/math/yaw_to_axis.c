/* YawToAxis: retail-order piece of angle_vectors.c; angle_vectors.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * The YawToAxis wrapper is shared by all six images.  Its four Windows bodies
 * are instruction-identical apart from relocated calls and vec3_origin:
 * CoDUOMP.exe 0x004340f0, cgame 0x3004c250, UI 0x40004260, and game
 * 0x200192a0.  The Linux bodies at coduo_lnxded 0x0806a4cc and game module
 * RVA 0x0003e2c0 agree after accounting for PIC.  Linux emits the constant up
 * row before the three subtractions while the optimized Windows compiler
 * schedules those independent stores between them; the computed matrix and
 * all dependencies are identical.  Subtracting from vec3_origin, rather than
 * applying unary minus, retains the original signed-zero behavior.
 */
void YawToAxis(float yaw, axis_t axis)
{
    vec3_t right;

    YawVectors(yaw, axis[0], right);
    axis[2][0] = 0.0f;
    axis[2][1] = 0.0f;
    axis[2][2] = 1.0f;
    axis[1][0] = vec3_origin[0] - right[0];
    axis[1][1] = vec3_origin[1] - right[1];
    axis[1][2] = vec3_origin[2] - right[2];
}
