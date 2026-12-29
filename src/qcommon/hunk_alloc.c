#ifndef HUNK_ALLOC_C_DECLS
#define HUNK_ALLOC_C_DECLS
#include "hunk.h"
#include "q_memory.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void Com_Error(errorParm_t code, const char *format, ...);
void Sys_OutOfMemory(void);
#endif /* HUNK_ALLOC_C_DECLS */

#if !defined(HUNK_ALLOC_C_PIECE) || HUNK_ALLOC_C_PIECE == 1
/*
 * Complete common hunk allocation cluster.  The Windows client and Linux
 * dedicated engine use the same cursor arithmetic, alignment, zeroing,
 * temporary header, and release behavior:
 *
 *   CoDUOMP.exe   0x00435d60..0x004360c5
 *   coduo_lnxded  0x0806c3d4..0x0806c7de
 *
 * The Linux fallback allocation/free callees at 0x0806bb38 and 0x0806bb25
 * are exactly malloc + out-of-memory handling + zeroing and free.  Keeping
 * those operations here therefore does not introduce a client/server split.
 * Canonical names follow the exact same-module Windows/Mac symbols; the
 * former Linux Hunk_Alloc* spellings described these same functions.
 * Capacity tests and totals add the low side first, as the Mac bodies do
 * (code-neutral under MSVC).
 */

/* CoDUOMP.exe 0x004360d0; coduo_lnxded 0x0806c7df.  Exact same-module Mac
 * symbol: Com_InitZoneMemory. */
void Com_InitZoneMemory(void)
{
}
#endif

#if !defined(HUNK_ALLOC_C_PIECE) || HUNK_ALLOC_C_PIECE == 2
/* CoDUOMP.exe 0x00435d60; coduo_lnxded 0x0806c3d4. */
void *Hunk_AllocInternal(int size)
{
    return Hunk_AllocAlignInternal(size, HUNK_ALIGNMENT);
}

/* CoDUOMP.exe 0x00435d70; coduo_lnxded 0x0806c3ef.  Retail advances the
 * cursors before the signed (JLE) capacity check and continues after
 * Com_Error. */
void *Hunk_AllocAlignInternal(int size, int alignment)
{
    uint8_t *buf;

    /* Retail decrements the alignment once before the hunk test (0x00435d78). */
    alignment--;
    if (!hunk_data) {
        Com_Error(ERR_FATAL, "\x15" "Hunk_AllocAlign: Hunk memory system not initialized");
    }

    hunk_high.permanent = (hunk_high.permanent + size + alignment) & ~alignment;
    buf = hunk_data + s_hunkTotal - hunk_high.permanent;
    hunk_high.temp = hunk_high.permanent;
    if (hunk_low.temp + hunk_high.permanent > s_hunkTotal) {
        Com_Meminfo_f();
        Com_Error(ERR_DROP, "\x15" "Hunk_AllocAlign failed on %i", size);
    }

    hunk_used = hunk_low.permanent + hunk_high.permanent;
    memset(buf, 0, size);
    return buf;
}

/* CoDUOMP.exe 0x00435e10; coduo_lnxded 0x0806c4b7.  Retail advances the
 * cursor before the signed (JLE) capacity check and returns the block even
 * after Com_Error. */
void *Hunk_AllocateTempMemoryHighInternal(int size)
{
    hunk_high.temp = (hunk_high.temp + size + HUNK_TEMP_ALIGNMENT - 1) & ~(HUNK_TEMP_ALIGNMENT - 1);
    if (hunk_low.temp + hunk_high.temp > s_hunkTotal) {
        Com_Meminfo_f();
        Com_Error(ERR_DROP, "\x15" "Hunk_AllocateTempMemoryHigh: failed on %i", size);
    }

    return hunk_data + s_hunkTotal - hunk_high.temp;
}

/* CoDUOMP.exe 0x00435e60; coduo_lnxded 0x0806c522. */
void Hunk_ClearTempMemoryHigh(void)
{
    hunk_high.temp = hunk_high.permanent;
}

/* CoDUOMP.exe 0x00435e70; coduo_lnxded 0x0806c531. */
void *Hunk_AllocLowInternal(int size)
{
    return Hunk_AllocLowAlignInternal(size, HUNK_ALIGNMENT);
}

/* CoDUOMP.exe 0x00435e80; coduo_lnxded 0x0806c54c. */
void *Hunk_AllocLowAlignInternal(int size, int alignment)
{
    uint8_t *buf;

    alignment--;
    hunk_low.permanent = (hunk_low.permanent + alignment) & ~alignment;
    buf = hunk_data + hunk_low.permanent;
    hunk_low.permanent += size;
    hunk_low.temp = hunk_low.permanent;
    if (hunk_low.permanent + hunk_high.temp > s_hunkTotal) {
        Com_Meminfo_f();
        Com_Error(ERR_DROP, "\x15" "Hunk_AllocLowAlign failed on %i", size);
    }

    hunk_used = hunk_low.permanent + hunk_high.permanent;
    memset(buf, 0, size);
    return buf;
}

/* CoDUOMP.exe 0x00435f00; coduo_lnxded 0x0806c5f1. */
void Hunk_CommitTempMemory(void)
{
    hunk_low.permanent = hunk_low.temp;
}

/* CoDUOMP.exe 0x00435f10; coduo_lnxded 0x0806c600.  Without a hunk the
 * block comes from an inlined Z_Malloc (malloc, Sys_OutOfMemory, Com_Memset
 * 0x004362a0). */
void *Hunk_AllocateTempMemoryInternal(int size)
{
    void *buf;
    hunk_temp_header_t *hdr;
    int prevTemp;

    if (!hunk_data) {
        /* Mac Hunk_AllocateTempMemoryInternal and Hunk_FreeTempMemory call Z_MallocInternal and Z_FreeInternal
         * (retail Z_FreeInternal 0x00435520 has no caller: both inline). The dependency places CIN_DrawCinematic's
         * 0.21875f in the pass after R_SaveGameShot's (0x005b9e4c). */
        return Z_MallocInternal(size);
    }

    prevTemp = hunk_low.temp;
    hunk_low.temp = (hunk_low.temp + HUNK_TEMP_ALIGNMENT - 1) & ~(HUNK_TEMP_ALIGNMENT - 1);
    size += sizeof(hunk_temp_header_t);
    hdr = (hunk_temp_header_t *)(hunk_data + hunk_low.temp);
    hunk_low.temp += size;
    if (hunk_low.temp + hunk_high.temp > s_hunkTotal) {
        Com_Meminfo_f();
        Com_Error(ERR_DROP, "\x15" "Hunk_AllocateTempMemory: failed on %i, needs %i", size, hunk_low.temp + hunk_high.temp - s_hunkTotal);
    }

    hdr->sizeDelta = hunk_low.temp - prevTemp;
    hdr->magic = HUNK_TEMP_MAGIC;
    return hdr + 1;
}

/* CoDUOMP.exe 0x00435fc0; coduo_lnxded 0x0806c6d0. */
void *Hunk_ReallocateTempMemory(int size)
{
    hunk_low.temp = hunk_low.permanent + size;
    if (hunk_low.temp + hunk_high.temp > s_hunkTotal) {
        Com_Meminfo_f();
        Com_Error(ERR_DROP, "\x15" "Hunk_ReallocateTempMemory: failed on %i", size);
    }

    return hunk_data + hunk_low.permanent;
}

/* CoDUOMP.exe 0x00436010; coduo_lnxded 0x0806c724. */
void Hunk_ClearToMarkTemp(void)
{
    hunk_low.temp = hunk_low.tempMark;
}

/* CoDUOMP.exe 0x00436020; coduo_lnxded 0x0806c733. */
void Hunk_SetMarkTemp(void)
{
    hunk_low.tempMark = hunk_low.temp;
}

/* CoDUOMP.exe 0x00436030; coduo_lnxded 0x0806c742. */
void Hunk_FreeTempMemory(void *buf)
{
    hunk_temp_header_t *hdr;

    if (!hunk_data) {
        Z_FreeInternal(buf);
        return;
    }

    hdr = (hunk_temp_header_t *)buf - 1;
    if (hdr->magic != HUNK_TEMP_MAGIC) {
        Com_Error(ERR_FATAL, "\x15" "Hunk_FreeTempMemory: bad magic");
    }

    hdr->magic = HUNK_TEMP_FREED_MAGIC;
    hunk_low.temp -= hdr->sizeDelta;
}

/* CoDUOMP.exe 0x00436080; coduo_lnxded 0x0806c79d. */
void Hunk_ClearTempMemory(void)
{
    if (hunk_data != NULL) {
        hunk_low.temp = hunk_low.permanent;
    }
}

/* CoDUOMP.exe 0x004360a0; coduo_lnxded 0x0806c7b5. */
size_t Hunk_ConvertTempToPermLowInternal(void)
{
    const size_t oldLowUsed = hunk_low.permanent;
    hunk_low.permanent = hunk_low.temp;
    return oldLowUsed;
}

/* CoDUOMP.exe 0x004360c0; coduo_lnxded 0x0806c7d2. */
void Hunk_SetLowUsedInternal(size_t lowUsed)
{
    hunk_low.permanent = lowUsed;
}

/* Source: CoDUOMP.exe 0x004360d0. This unreferenced compiler leaf consists
 * only of RET. It has no direct code/data xrefs and no named Mac counterpart,
 * so its source identity remains honestly unresolved. */
void FUN_004360d0(void)
{
}
#endif

#if !defined(HUNK_ALLOC_C_PIECE) || HUNK_ALLOC_C_PIECE == 3
/* CoDUOMP.exe 0x0043d350; coduo_lnxded 0x08072a66.  Exact same-module Mac
 * symbol: Hunk_AllocXAnimCreateTree. */
void *Hunk_AllocXAnimCreateTree(size_t size)
{
    return Hunk_AllocLowInternal(size);
}

/* CoDUOMP.exe 0x0043d360; coduo_lnxded 0x08072a79.  Exact same-module Mac
 * symbol: Hunk_AllocXModelPrecache. */
void *Hunk_AllocXModelPrecache(size_t size)
{
    return Hunk_AllocInternal(size);
}

/* CoDUOMP.exe 0x0043d370; coduo_lnxded 0x08072a8c.  Exact same-module Mac
 * symbol: Hunk_AllocXModelPrecacheMesh. */
void *Hunk_AllocXModelPrecacheMesh(size_t size)
{
    return Hunk_AllocInternal(size);
}
#endif
