// Source: uo_cgame_mp_x86.dll 0x3001cb60..0x3001ccef
//
// CG_DrawRotatedPic: scale a 640x480 rect to the screen (inlined
// CG_AdjustFrom640, written back into the argument slots), rotate its four
// corners about the rect centre by `angle` degrees (inlined BG_SinCos asm,
// 0x3001cbbe..0x3001cbd3) and draw the quad with trap 76 (CG_R_DRAW_ROTATED_QUAD)
// using the texcoord block at 0x30071874.
//
// The corner signs come from a constant {-1,-1},{1,-1},{1,1},{-1,1} table; retail
// .rdata keeps it right after the texcoords (0x30071894) with no reference, and
// the compiler folds every element into the FMUL 1.0f / -1.0f operands. Each
// x term uses the half width and each y term the half height for both the cosine
// and the sine products, as retail does.
//
// ABI: cdecl, six stack arguments (call sites 0x30016bb6, 0x30031d2e). The
// corner loop's folded `axis[1][1] * 1.0f` becomes an integer-register float
// copy (EDX, 0x3001cc26..0x3001cc9c); with EDX busy LTCG leaves hShader on the
// stack. The unrolled form freed EDX and LTCG passed hShader in it.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

#define CG_ROTATEDPIC_PI 3.14159265f

/* Source: uo_cgame_mp_x86.dll 0x30071874..0x30071893 (.rdata); refs=1; first=0x3001ccbd.
 * cg_rotatedPicShaderParams: the four (s, t) texcoord pairs CG_DrawRotatedPic
 * (0x3001cb60) hands by address (PUSH 0x30071874) to CG_R_DRAW_ROTATED_QUAD.
 * The following eight floats (0x30071894) are the unreferenced corner-sign table
 * cg_rotatedPicCornerSigns of cg_drawrotatedpic.c, not part of this object
 * (a 16-float model duplicated them).
 * Supersedes the mechanical single-dword export g_const_u32_00000000_30071874.
 */
const float cg_rotatedPicShaderParams[8] = {
     0.0f,  0.0f,  1.0f,  0.0f,
     1.0f,  1.0f,  0.0f,  1.0f,
};
static const float cg_rotatedPicCornerSigns[4][2] = {
    { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f }
};

void CG_DrawRotatedPic(float x, float y, float w, float h, float angle, int32_t hShader)
{
    float s;
    float c;
    float halfW;
    float halfH;
    float center[2];
    float axis[2][2];
    float verts[4][2];
    int i;

    CG_AdjustFrom640(&x, &y, &w, &h);
    BG_SinCos((angle * CG_ROTATEDPIC_PI) / 180.0f, &s, &c);

/* The cast gives retail's tail schedule: hShader is pushed before the
 * verts[3][0] subtraction (0x3001ccb2..0x3001ccd5). */
    halfW = (float)(w * 0.5f);
    halfH = h * 0.5f;
    center[0] = x + halfW;
    center[1] = halfH + y;

    axis[0][0] = c * halfW;
    axis[0][1] = halfW * s;
    axis[1][0] = halfH * s;
    axis[1][1] = halfH * c;

    for (i = 0; i < 4; i++) {
        verts[i][0] = axis[0][0] * cg_rotatedPicCornerSigns[i][0] + center[0] - axis[0][1] * cg_rotatedPicCornerSigns[i][1];
        verts[i][1] = axis[1][0] * cg_rotatedPicCornerSigns[i][0] + axis[1][1] * cg_rotatedPicCornerSigns[i][1] + center[1];
    }

    /* The Mac body calls its quad trap veneer here (retail 0x3e290). */
    trap_R_DrawQuadPic(verts[0], cg_rotatedPicShaderParams, hShader);
}
