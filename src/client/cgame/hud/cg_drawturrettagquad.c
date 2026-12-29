// Source: uo_cgame_mp_x86.dll 0x3001ccf0..0x3001ce35

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

/*
 * CG_DrawRotatedQuadPic (0x3001ccf0) — rotate four {x,y} corner offsets by
 * angleDegrees, scale them to real-screen pixels around (x, y) and draw the
 * quad with trap 0x4c (verts, shaderParams, hShader). One inlined BG_SinCos.
 */
#define CG_TURRETQUAD_PI 3.14159265f

/* Trap 76 wrapper (module/trap_r_drawquadpic.c, 0x3003e290); declared here until
 * client_recovered.h is next rebuilt. */

void CG_DrawRotatedQuadPic(float *cornerOffsets, float x, float y, const float *shaderParams, float angleDegrees,
                          int32_t hShader)
{
    float s;
    float c;
    float origin[2];
    float axis[2][2];
    float verts[8];

    BG_SinCos((angleDegrees * CG_TURRETQUAD_PI) / 180.0f, &s, &c);

    axis[0][0] = cgs.screenXScale * c;
    axis[0][1] = cgs.screenXScale * s;
    axis[1][0] = cgs.screenYScale * s;
    axis[1][1] = cgs.screenYScale * c;
    origin[0] = cgs.screenXScale * x;
    origin[1] = cgs.screenYScale * y;

    verts[0] = axis[0][0] * cornerOffsets[0] + origin[0] - axis[0][1] * cornerOffsets[1];
    verts[1] = axis[1][0] * cornerOffsets[0] + axis[1][1] * cornerOffsets[1] + origin[1];
    verts[2] = axis[0][0] * cornerOffsets[2] + origin[0] - axis[0][1] * cornerOffsets[3];
    verts[3] = axis[1][0] * cornerOffsets[2] + axis[1][1] * cornerOffsets[3] + origin[1];
    verts[4] = axis[0][0] * cornerOffsets[4] + origin[0] - axis[0][1] * cornerOffsets[5];
    verts[5] = axis[1][0] * cornerOffsets[4] + axis[1][1] * cornerOffsets[5] + origin[1];
    verts[6] = axis[0][0] * cornerOffsets[6] + origin[0] - axis[0][1] * cornerOffsets[7];
    /* The last origin add is its own statement: retail pushes hShader and the
     * params before storing verts[7] (0x3001ce12..0x3001ce20). */
    verts[7] = axis[1][0] * cornerOffsets[6] + axis[1][1] * cornerOffsets[7];
    verts[7] += origin[1];

    trap_R_DrawQuadPic(verts, shaderParams, hShader);
}

