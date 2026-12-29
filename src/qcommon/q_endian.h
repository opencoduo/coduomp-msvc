#ifndef QCOMMON_Q_ENDIAN_H
#define QCOMMON_Q_ENDIAN_H

#include "q_shared_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int16_t BigShort(int16_t value);
int32_t BigLong(int32_t value);
qint64 BigLong64(qint64 value);
qint64 LittleLong64(qint64 value);
float BigFloat(float value);
int16_t ShortSwap(int16_t value);
int16_t ShortNoSwap(int16_t value);
int32_t LongSwap(int32_t value);
int32_t LongNoSwap(int32_t value);
qint64 Long64Swap(qint64 value);
qint64 Long64NoSwap(qint64 value);
float FloatSwap(float value);
float FloatNoSwap(float value);
void Swap_Init(void);

/* Little-endian targets convert with header statics, not Quake 3's q_shared.c wrappers (CoDUOMP.exe has no
 * global LittleShort/LittleLong/LittleFloat and never reads the _LittleShort/_LittleLong/_LittleFloat slots
 * Swap_Init fills). Every unit that uses one emits its own copy at the unit start, in this order, even though
 * LTCG inlines every call: retail cm_load 0x0041c3d0/0x0041c3e0/0x0041c3f0, xmodel 0x0049cd20/30/40, tr_bsp
 * 0x0050aaa0/b0/c0 (ret, ret, fld [esp+4]; ret). coduo_lnxded has the same per-unit statics (cm_load 0x0804bf96,
 * xmodel 0x080c4e86); the inlined calls are allocator candidates (CMod_LoadLeafCurvesAndTerrain 0x0041cd9a). */
static inline int16_t LittleShort(int16_t l)
{
    return l;
}

static inline int32_t LittleLong(int32_t l)
{
    return l;
}

static inline float LittleFloat(float l)
{
    return l;
}

#ifdef __cplusplus
}
#endif

#endif
