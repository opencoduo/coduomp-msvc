/* Scr_SetObjectField: retail cgame cg_animtree (split from recovered_empty_callbacks.c). */

#include "client/cgame/client_recovered.h"

// 0x30016310 / 0x30016320: installed in scriptVmExports by Scr_FarHook.
// Source RVA: 0x30016310
void CGAME_ABI_CDECL Scr_SetObjectField(
    int32_t classNum, int32_t objectNum, int32_t fieldIndex)
{
    (void)classNum;
    (void)objectNum;
    (void)fieldIndex;
}
// Source RVA: 0x30016320
void CGAME_ABI_CDECL Scr_GetObjectField(
    int32_t classNum, int32_t objectNum, int32_t fieldIndex)
{
    (void)classNum;
    (void)objectNum;
    (void)fieldIndex;
}
