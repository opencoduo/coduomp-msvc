/* BG_SinCos: retail-order piece of q_float_primitives.c;
 * q_float_primitives.c includes it in place unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

/*
 * All four Windows BG_SinCos bodies are instruction-identical:
 *
 *   CoDUOMP.exe             0x00431060
 *   uo_cgame_mp_x86.dll    0x30001190
 *   uo_ui_mp_x86.dll       0x40001190
 *   uo_game_mp_x86.dll     0x20001190
 *
 * The Linux engine and game helpers at 0x0806b4de and RVA 0x0003f464 retain
 * the same one-FSINCOS operation and cosine-then-sine binary32 stores.
 */
void BG_SinCos(float angle, float *sinOut, float *cosOut)
{
    __asm {
        push eax
        push ecx
        fld angle
        fsincos
        mov ecx, cosOut
        mov eax, sinOut
        fstp dword ptr [ecx]
        fstp dword ptr [eax]
        pop ecx
        pop eax
    }
}
