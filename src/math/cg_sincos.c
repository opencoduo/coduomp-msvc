/* CG_SinCos: retail-order piece of q_float_primitives.c;
 * q_float_primitives.c includes it in place unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

/*
 * The corresponding Windows binary64 bodies also agree instruction for
 * instruction: CoDUOMP.exe 0x00431080, cgame 0x300491e0, UI 0x400011b0, and
 * game 0x20016230.  Linux instead calls sin and cos separately, in that order,
 * at coduo_lnxded 0x0806b4f6 and game RVA 0x0003f47c.  Keep the complete
 * platform bodies because one FSINCOS reduction is observably different from
 * two libm calls for exceptional and very large inputs.
 */
void CG_SinCos(double angle, double *sinOut, double *cosOut)
{
    __asm {
        push eax
        push ecx
        fld angle
        fsincos
        mov ecx, cosOut
        mov eax, sinOut
        fstp qword ptr [ecx]
        fstp qword ptr [eax]
        pop ecx
        pop eax
    }
}
