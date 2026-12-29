#ifndef SYSTEM_CPU_C_DECLS
#define SYSTEM_CPU_C_DECLS

#include "compat/coduo_compiler.h"
#include "q_shared.h"

#include "system_info.h"
#include "system_localization.h"
#include "system_process_lock.h"

#include <limits.h>
#include <math.h>
#include <stdlib.h>

#include <windows.h>

#ifndef SYS_DIALOG_RESULT_YES
#define SYS_DIALOG_RESULT_YES 6
#endif
enum {
    SYS_CPUID_VENDOR_LEAF = 0,
    SYS_CPUID_FEATURES_LEAF = 1,
    SYS_CPU_MEASUREMENT_MSEC = 250,
    SYS_BYTES_PER_MEGABYTE = 1024 * 1024,
    SYS_MIN_AVAILABLE_VIRTUAL_MEMORY = 128 * 1024 * 1024,
    SYS_PHYSICAL_MEMORY_CAP_MB = 1024,
    SYS_LOW_MEMORY_THRESHOLD_BYTES = 96 * 1024 * 1024,
    SYS_LOW_MEMORY_DIALOG_FLAGS = 52
};

/* Exact .rdata qword at 0x005b9bd0: 0x3fdfffffff000000. */
#define SYS_ROUND_HALF_BIAS 0.49999999906867743 /* 0x3fdfffffff000000 */

#endif /* SYSTEM_CPU_C_DECLS */

#if !defined(SYSTEM_CPU_C_PIECE) || SYSTEM_CPU_C_PIECE == 1

/* The CPU feature probes at 0x0046e0c0..0x0046e269 are unoptimized code:
 * EBP frames, cdecl calls and a reload of every operand. */
/* Source: CoDUOMP.exe 0x0046e150..0x0046e1b9.
 * Extended CPUID leaf 0x80000001 EDX bit 31 is 3DNow. */
/* Source: CoDUOMP.exe 0x0046e1c0..0x0046e1eb.
 * CPUID leaf 1 EDX bit 25 is SSE (Katmai New Instructions). */
/* Source: CoDUOMP.exe 0x0046e1f0..0x0046e21b.
 * CPUID leaf 1 EDX bit 23 is MMX. */
/* Source: CoDUOMP.exe 0x0046e220..0x0046e269.
 * and the
 * CPU-description switch at 0x0046bf76..0x0046c044.
 * Exact Windows source name is unavailable; the role name distinguishes this
 * feature classifier from the public Sys_GetProcessorId platform-id helper.
 * The enum values are proven by the switch table and its exact strings. */
/* Source: CoDUOMP.exe 0x00469960..0x0046998f.
 * Provisional role name: this Windows-only routine executes CPUID leaf 1,
 * tests EDX bit 25, and executes XORPS once before returning true. The Mac
 * binary has no corresponding SSE probe. Non-x86 targets must return false so
 * the renderer never selects its x86-specific SSE surface handlers. Retail
 * keeps it out of line (Sys_InitHardwareInfo calls it at 0x0046aab6). */

/* Source: CoDUOMP.exe 0x00468f50..0x00468f70.
 * Exact source name is unavailable because this Windows-only helper has no
 * direct call site and no same-module Mac counterpart. The x87 body adds the
 * exact double at 0x005b9bd0 before FISTP converts under the active rounding
 * mode. Masked invalid conversions produce INT32_MIN. */
int32_t Sys_RoundPositiveFloatToInt(float value)
{
    double bias = SYS_ROUND_HALF_BIAS;
    int32_t result;

    __asm fld value
    __asm fadd bias
    __asm fistp result

    return result;
}

/* Source: CoDUOMP.exe 0x00468f80..0x0046904f.
 * Role name: the sole caller stores the result as sys_cpuMHz and later prints
 * it as GHz after multiplying by 0.001. The Windows path preserves the
 * Sleep/QPC/RDTSC order and the original 250 ms observation interval. */
double Sys_GetCpuFrequencyMHz(void)
{
    LARGE_INTEGER frequency;
    LARGE_INTEGER counterStart;
    LARGE_INTEGER counterEnd;
    __int64 cyclesStart;
    __int64 cyclesEnd;
    double frequencyMHz;

    Sleep(0);
    cyclesStart = 0;
    cyclesEnd = 0;
    counterStart.QuadPart = 0;
    counterEnd.QuadPart = 0;
    QueryPerformanceFrequency(&frequency);
    /* 0x00468fc6..0x00468fd7 samples counterStart on both sides of the first
     * RDTSC; the second sample is the one used. */
    QueryPerformanceCounter(&counterStart);
    __asm rdtsc
    __asm mov dword ptr cyclesStart, eax
    __asm mov dword ptr cyclesStart + 4, edx
    QueryPerformanceCounter(&counterStart);
    Sleep(SYS_CPU_MEASUREMENT_MSEC);
    __asm rdtsc
    __asm mov dword ptr cyclesEnd, eax
    __asm mov dword ptr cyclesEnd + 4, edx
    QueryPerformanceCounter(&counterEnd);

    frequencyMHz = (double)((cyclesEnd - cyclesStart) * frequency.QuadPart) * 0.000001 /
                   (double)(counterEnd.QuadPart - counterStart.QuadPart);
    return frequencyMHz;
}

/* Source: CoDUOMP.exe 0x00469050..0x00469255.
 * Role name: the sole caller stores this value in the global printed as
 * "System memory is %i MB (capped at 1 GB)". Windows dynamically probes
 * GlobalMemoryStatusEx so the executable still runs on systems that only
 * provide GlobalMemoryStatus. */
int32_t Sys_GetPhysicalMemoryMB(void)
{
    typedef BOOL (WINAPI *global_memory_status_ex_t)(LPMEMORYSTATUSEX buffer);
    HMODULE kernel32;
    global_memory_status_ex_t getMemoryStatusEx;
    MEMORYSTATUSEX statusEx;
    MEMORYSTATUS status;
    int32_t sizeMB;

    /* Retail keeps a complete tail for each query: the 64-bit and 32-bit
     * byte counts convert differently. Megabytes are capped when the
     * rounded size falls short of the byte count (0x00469172,
     * 0x0046923a) or exceeds the cap. */
    kernel32 = GetModuleHandleA("kernel32.dll");
    if (kernel32) {
        getMemoryStatusEx = (global_memory_status_ex_t)GetProcAddress(kernel32, "GlobalMemoryStatusEx");
        if (getMemoryStatusEx) {
            statusEx.dwLength = sizeof(statusEx);
            getMemoryStatusEx(&statusEx);
            if (statusEx.ullAvailVirtual < SYS_MIN_AVAILABLE_VIRTUAL_MEMORY) {
                if (MessageBoxA(NULL, Sys_LocalizeString("WIN_LOW_MEMORY_BODY"), Sys_LocalizeString("WIN_LOW_MEMORY_TITLE"),
                                SYS_LOW_MEMORY_DIALOG_FLAGS) != SYS_DIALOG_RESULT_YES) {
                    Sys_DeleteProcessLockFile();
                    exit(0);
                }
            }
            sizeMB = Sys_RoundPositiveFloatToInt(statusEx.ullTotalPhys * (1.0f / SYS_BYTES_PER_MEGABYTE));
            if (sizeMB * (float)SYS_BYTES_PER_MEGABYTE < statusEx.ullTotalPhys || sizeMB > SYS_PHYSICAL_MEMORY_CAP_MB)
                sizeMB = SYS_PHYSICAL_MEMORY_CAP_MB;
            return sizeMB;
        }
    }

    status.dwLength = sizeof(status);
    GlobalMemoryStatus(&status);
    if (status.dwAvailVirtual < SYS_MIN_AVAILABLE_VIRTUAL_MEMORY) {
        if (MessageBoxA(NULL, Sys_LocalizeString("WIN_LOW_MEMORY_BODY"), Sys_LocalizeString("WIN_LOW_MEMORY_TITLE"),
                        SYS_LOW_MEMORY_DIALOG_FLAGS) != SYS_DIALOG_RESULT_YES) {
            Sys_DeleteProcessLockFile();
            exit(0);
        }
    }
    sizeMB = Sys_RoundPositiveFloatToInt(status.dwTotalPhys * (1.0f / SYS_BYTES_PER_MEGABYTE));
    if (sizeMB * (float)SYS_BYTES_PER_MEGABYTE < status.dwTotalPhys || sizeMB > SYS_PHYSICAL_MEMORY_CAP_MB)
        sizeMB = SYS_PHYSICAL_MEMORY_CAP_MB;
    return sizeMB;
}
#endif

#if !defined(SYSTEM_CPU_C_PIECE) || SYSTEM_CPU_C_PIECE == 2
#pragma optimize("", off)
qboolean Sys_DetectSSESupport(void)
{
    qboolean result = qfalse;

    __asm
    {
        mov     eax, 1
        cpuid
        xor     eax, eax
        test    edx, 0x2000000
        jz      done
        xorps   xmm0, xmm0
        mov     eax, 1
        mov     result, eax
done:
    }
    return result;
}


/* Source: CoDUOMP.exe 0x00469990. This unreferenced compiler leaf consists
 * only of RET. It has no direct code/data xrefs and no named Mac counterpart,
 * so its source identity remains honestly unresolved. */
#pragma optimize("", on)
void FUN_00469990(void)
{
}

/* Source: CoDUOMP.exe 0x004699a0. This unreferenced compiler leaf consists
 * only of RET. It has no direct code/data xrefs and no named Mac counterpart,
 * so its source identity remains honestly unresolved. */
void FUN_004699a0(void)
{
}
#endif

#if !defined(SYSTEM_CPU_C_PIECE) || SYSTEM_CPU_C_PIECE == 3
/* Original 0x0489d460: in the win_main unit's common group, between eventQue and eventTail. */
qboolean sysSseSupported;

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
qboolean Sys_LowPhysicalMemory(void)
{
    return sys_info.physicalMemoryMB <= SYS_LOW_MEMORY_THRESHOLD_BYTES
               ? qtrue
               : qfalse;
}
#endif

#if !defined(SYSTEM_CPU_C_PIECE) || SYSTEM_CPU_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0046e0c0..0x0046e107.
 * CPUID leaf wrapper. The 16-bit PUSHA/POPA (66 60 / 66 61) is the inline
 * assembler's encoding of PUSHA in 32-bit code. */
#pragma optimize("", off)
static void CPUID(int func, unsigned regs[4])
{
    unsigned regEAX, regEBX, regECX, regEDX;

    __asm pusha
    __asm mov eax, func
    __asm cpuid
    __asm mov regEAX, eax
    __asm mov regEBX, ebx
    __asm mov regECX, ecx
    __asm mov regEDX, edx
    __asm popa

    regs[0] = regEAX;
    regs[1] = regEBX;
    regs[2] = regECX;
    regs[3] = regEDX;
}


/* Source: CoDUOMP.exe 0x0046e110..0x0046e14a.
 * CPUID is available when EFLAGS.ID (bit 21) can be toggled. */
#pragma optimize("", on)
static qboolean IsPentium(void)
{
    __asm
    {
        pushfd
        pop     eax
        test    eax, 0x00200000
        jz      set21
        and     eax, 0xffdfffff
        push    eax
        popfd
        pushfd
        pop     eax
        test    eax, 0x00200000
        jz      good
        jmp     err
set21:
        or      eax, 0x00200000
        push    eax
        popfd
        pushfd
        pop     eax
        test    eax, 0x00200000
        jnz     good
        jmp     err
    }

err:
    return qfalse;
good:
    return qtrue;
}

#pragma optimize("", off)
static qboolean Is3DNOW(void)
{
    unsigned regs[4];
    char pstring[16];

    /* 0x0046e15e..0x0046e169 reads the vendor leaf into its own buffer
     * before querying the extended leaf range; the vendor string is unused. */
    CPUID(SYS_CPUID_VENDOR_LEAF, (unsigned *)pstring);
    CPUID(0x80000000, regs);
    if (regs[0] < 0x80000000)
        return qfalse;

    CPUID(0x80000001, regs);
    if (regs[3] & (1 << 31))
        return qtrue;

    return qfalse;
}

static qboolean IsKNI(void)
{
    unsigned regs[4];

    CPUID(SYS_CPUID_FEATURES_LEAF, regs);
    if (regs[3] & (1 << 25))
        return qtrue;

    return qfalse;
}

static qboolean IsMMX(void)
{
    unsigned regs[4];

    CPUID(SYS_CPUID_FEATURES_LEAF, regs);
    if (regs[3] & (1 << 23))
        return qtrue;

    return qfalse;
}

sysCpuClass_t Sys_DetectCpuClass(void)
{
    if (!IsPentium())
        return CPUID_INTEL_UNSUPPORTED;
    if (!IsMMX())
        return CPUID_INTEL_PENTIUM;
    if (Is3DNOW())
        return CPUID_AMD_3DNOW;
    if (IsKNI())
        return CPUID_INTEL_KATMAI;
    return CPUID_INTEL_MMX;
}

#pragma optimize("", on)
#endif
