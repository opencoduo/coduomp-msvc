/* GetPerpendicularViewVector, ProjectPointOntoVector: retail-order piece of vector_projection.c; vector_projection.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <stdint.h>
#include <string.h>

/*
 * Complete perpendicular-view/project-to-line cluster.  The Windows bodies
 * are byte-identical in all four authoritative images:
 *
 *   CoDUOMP.exe                 0x00432310, 0x004323c0
 *   uo_cgame_mp_x86.dll        0x3004a470, 0x3004a520
 *   uo_ui_mp_x86.dll           0x40002440, 0x400024f0
 *   uo_game_mp_x86.dll         0x200174c0, 0x20017570
 *
 * The Linux bodies agree between engine 0x08067758/0x08067806 and game RVAs
 * 0x0003b344/0x0003b402.  GetPerpendicularViewVector has the same value-level
 * graph on both platforms.  ProjectPointOntoVector differs: Windows stores
 * one z,y,x projection scalar as binary32; Linux recomputes an unspilled
 * x,y,z dot for each output lane.
 */
void GetPerpendicularViewVector(const vec3_t point, const vec3_t point1,
                                const vec3_t point2, vec3_t perpendicular)
{
    vec3_t direction1;

    direction1[0] = point[0] - point1[0];
    direction1[1] = point[1] - point1[1];
    direction1[2] = point[2] - point1[2];

    (void)VectorNormalize(direction1);

    {
        vec3_t direction2;

        direction2[0] = point[0] - point2[0];
        direction2[1] = point[1] - point2[1];
        direction2[2] = point[2] - point2[2];

        (void)VectorNormalize(direction2);
        CrossProduct(direction1, direction2, perpendicular);
        (void)VectorNormalize(perpendicular);
    }
}

void ProjectPointOntoVector(const vec3_t point, const vec3_t lineStart,
                            const vec3_t lineEnd, vec3_t projected)
{
    vec3_t pointDelta;
    vec3_t direction;

    pointDelta[0] = point[0] - lineStart[0];
    pointDelta[1] = point[1] - lineStart[1];
    pointDelta[2] = point[2] - lineStart[2];
    direction[0] = lineEnd[0] - lineStart[0];
    direction[1] = lineEnd[1] - lineStart[1];
    direction[2] = lineEnd[2] - lineStart[2];

    (void)VectorNormalize(direction);

    projected[0] = lineStart[0] +
        (pointDelta[0] * direction[0] + pointDelta[1] * direction[1] + pointDelta[2] * direction[2]) * direction[0];
    projected[1] = lineStart[1] +
        (pointDelta[0] * direction[0] + pointDelta[1] * direction[1] + pointDelta[2] * direction[2]) * direction[1];
    projected[2] = lineStart[2] +
        (pointDelta[0] * direction[0] + pointDelta[1] * direction[1] + pointDelta[2] * direction[2]) * direction[2];
}
