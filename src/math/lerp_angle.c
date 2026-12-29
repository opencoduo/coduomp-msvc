#include "q_math.h"



/*
 * All six examined LerpAngle bodies retain the same working binary32
 * target, two single-wrap tests, and final multiply/add graph:
 *
 *   CoDUOMP.exe                 0x00433ba0
 *   uo_cgame_mp_x86.dll        0x3004bd00
 *   uo_ui_mp_x86.dll           0x40003cd0
 *   uo_game_mp_x86.dll         0x20018d50
 *   coduo_lnxded               0x08069deb
 *   game.mp.uo.i386.so         RVA 0x0003db20
 *
 * The four Windows bodies are instruction-identical apart from constant
 * addresses.  The Linux bodies use FUCOMPP instead of the Windows FCOMP/status
 * tests and run under PC=64 rather than PC=53, but preserve the arithmetic,
 * branch results, and store order.  The comparison opcode is a lowering
 * detail; the reference uses the period compiler's native x87 evaluation.
 * The result is explicitly narrowed to binary32 before return in every body.
 */
float LerpAngle(float from, float to, float fraction)
{
    float target = to;

    if (to - from > 180.0f) {
        target = to - 360.0f;
    }

    if (target - from < -180.0f) {
        target += 360.0f;
    }

    /* Preserve the original separate FMUL then FADD operation graph.  On an
     * x87 target the expression remains subject to the ambient PC=53/PC=64
     * control word; the return value is rounded to binary32. */
    from = (target - from) * fraction + from;
    return from;
}
