// Source: uo_cgame_mp_x86.dll 0x30019370..0x3001951c

#include "../client_recovered.h"
#include "../globals.h"

#include <math.h>

/*
 * CG_CalcCrosshairPosition (0x30019370) — project the forward vector of the
 * cached {pitch, yaw} pair onto screen offsets from the view centre. Inlined
 * AngleVectors (forward only); offsets are zero when the direction is behind
 * the view or either fov is not positive. Each tangent is rounded to float.
 */
#define CG_PROJDIR_DEG2RAD 0.017453292f
#define CG_PROJDIR_HALF_W  320.0f
#define CG_PROJDIR_HALF_H  240.0f
#define CG_PROJDIR_DOT(a, b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])

void CG_CalcCrosshairPosition(float *outX, float *outY)
{
    vec3_t angles;
    vec3_t dir;
    float dist;

    angles[0] = cg.effectProjAnglePitch;
    angles[1] = cg.effectProjAngleYaw;
    AngleVectors(angles, dir, NULL, NULL);
    dist = CG_PROJDIR_DOT(dir, cg.refdef.viewaxis[0]);
    if (dist <= 0.0f || cg.refdef.fov_x <= 0.0f || cg.refdef.fov_y <= 0.0f) {
        *outX = 0.0f;
        *outY = 0.0f;
        return;
    }
    *outX = CG_PROJDIR_DOT(dir, cg.refdef.viewaxis[1])
          / ((float)tan(cg.refdef.fov_x * 0.5f * CG_PROJDIR_DEG2RAD) * dist) * -CG_PROJDIR_HALF_W;
    *outY = CG_PROJDIR_DOT(dir, cg.refdef.viewaxis[2])
          / ((float)tan(cg.refdef.fov_y * 0.5f * CG_PROJDIR_DEG2RAD) * dist) * -CG_PROJDIR_HALF_H;
}
