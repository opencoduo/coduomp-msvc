#include "../globals.h"
#include "../client_recovered.h"

// Source: uo_cgame_mp_x86.dll 0x3003b670..0x3003b7d4
//
// CG_PerturbCamera — per-frame view-axis perturbation for the
// shellshock screen-blur effect. Runs during the refdef/view-setup pass (sole
// caller 0x300425de, immediately after the viewaxis is built at 0x3004c200) and
// rotates the current view axis (cg.refdef.viewaxis, stored as the three
// consecutive vec3 rows cg.refdef.viewaxis[0] / cg.refdef.viewaxis[1] /
// cg.refdef.viewaxis[2] at 0x30487a9c..0x30487bc) by a small orthonormal basis
// derived from the two screen-blur amounts cg.shellshockScreenBlurX/Y.
//
// NAME: the exact CoD source symbol is unproven. The role is proven from the
// machine code (reads cg.shellshockScreenBlurX/Y, builds a blur-tilt basis,
// MatrixMultiplies it into cg.refdef.viewaxis). The same-module PPC bank lists a
// CG_PerturbCamera in the shellshock family. Its cluster position and
// matching camera-axis behavior identify this Windows body with that symbol.
//
// Return: void. Both paths (the early-out and the work path) simply restore ESP
// (ADD ESP,0x48) and RET with no value set; no register carries a result. The
// prompt's "returns qboolean likely" is disproven by the bytes.
//
// Callee ABIs are re-derived from THIS call site:
//   - VectorNormalize(vec3_t v): v arrives in ESI (register arg); the returned
//     length is left in ST0 and discarded here by FSTP ST0. (0x30049700)
//   - MatrixMultiply(in1, in2, out): in1(lhs)=ECX, in2(rhs)=EAX, out=EDX; all
//     three are row-major float[3][3] (axis_t). (0x3004a5b0)

/* axis[2] starts as the up reference (0,0,1): retail stores it in the third
 * row's slots before the first normalize, then overwrites it with the final
 * cross product. */
void CG_PerturbCamera(void)
{
    axis_t axis;
    axis_t viewAxis;

    if (cg.shellshockScreenBlurX == 0.0f && cg.shellshockScreenBlurY == 0.0f) {
        return;
    }

    axis[0][0] = 1.0f;
    axis[0][1] = cg.shellshockScreenBlurX;
    axis[0][2] = cg.shellshockScreenBlurY;
    axis[2][0] = 0.0f;
    axis[2][1] = 0.0f;
    axis[2][2] = 1.0f;
    VectorNormalize(axis[0]);
    CrossProduct(axis[2], axis[0], axis[1]);
    VectorNormalize(axis[1]);
    CrossProduct(axis[0], axis[1], axis[2]);

    AxisCopy(cg.refdef.viewaxis, viewAxis);
    MatrixMultiply(axis, viewAxis, cg.refdef.viewaxis);
}
