
#include "q_cpu.h"

/* Source: CoDUOMP.exe 0x00488350..0x00488354 and coduo_lnxded
 * 0x080b0876..0x080b0890. Name and no-argument return type: exact Mac client
 * symbol rdtsc. Both authoritative i386 bodies execute RDTSC and return EAX,
 * the low counter word. Windows preserves EDX (naked PUSH/RDTSC/POP/RET) while Linux leaves the high
 * counter word there; EDX is caller-clobbered in both cdecl ABIs, so that
 * instruction-level difference is outside the source contract. The body is a
 * plain (not naked) inline-assembly function returning EAX: retail inlines
 * the same PUSH/RDTSC/POP sequence into its callers (Scr_ExecThread
 * 0x0048f3ea, Scr_ExecEntThreadNum, Scr_AddExecThread, VM_Resume). */
#pragma warning(disable : 4035) /* the result is returned in EAX */
uint32_t rdtsc(void)
{
    __asm
    {
        push    edx
        rdtsc
        pop     edx
    }
}
#pragma warning(default : 4035)
