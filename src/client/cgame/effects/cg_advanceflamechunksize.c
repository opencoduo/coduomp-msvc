// Source: uo_cgame_mp_x86.dll 0x30025c60..0x30025ccf
//
// CG_AdjustFlameSize (0x30025c60) — advance one flame chunk's radius
// (+0xe4) toward its target startSpeedBits (+0x5c) at a per-frame rate, then clamp
// it to the flame subsystem maximum (290.0).
//
// An earlier pass modelled this on a provisional
// cg_adsAnimState_t as CG_ADSAnim_AdvanceZoom, but the machine code operates on
// flameChunk_t: it advances radius (+0xe4) toward startSpeedBits (+0x5c), caches
// the rate into sizeRate (+0x64), stamps spawnTimeCopy (+0x68), and clamps to
// 290.0. The 290.0 clamp constant at 0x3007bebc and its siblings are the shared
// flame constants used across CG_AddFlameChunks; the callee rate helper is
// CG_FlameGetSizeRate (0x30023b70). All four call sites are inside
// CG_AddFlameChunks (0x30027d10) passing a flame chunk.
//
// Register ABI (non-default; proven from the four call sites in 0x30027d10,
// e.g. 0x30027ff7: PUSH EAX(time); MOV EAX,EBP(chunk); CALL; ADD ESP,4): the
// flame chunk pointer arrives in EAX; there is one caller-cleaned stack argument
// `flameTime` (a signed int32, fildl-loaded); the function ends in a plain RET.

#include "client/cgame/client_recovered.h"

#define CG_FLAME_SIZE_LIMIT 290.0f

/* The +0x5c member is a float in retail (FCOMP DWORD [ESI+0x5c] and a plain
 * dword copy into radius); the shared flameChunk_t carries it as startSpeedBits. */
#define CG_FLAME_SIZE_MAX(f) (*(float *)&(f)->startSpeedBits)

void CG_AdjustFlameSize(flameChunk_t *f /* EAX */, int32_t flameTime)
{
    if (f->radius < CG_FLAME_SIZE_MAX(f)) {
        f->sizeRate = (float)CG_FlameGetSizeRate(f);
        f->radius += f->sizeRate * ((flameTime - f->spawnTimeCopy) * f->soundAmpRate);
        if (f->radius > CG_FLAME_SIZE_MAX(f)) {
            f->radius = CG_FLAME_SIZE_MAX(f);
        }
    }

    if (f->radius > CG_FLAME_SIZE_LIMIT) {
        f->radius = CG_FLAME_SIZE_LIMIT;
    }
    f->spawnTimeCopy = flameTime;
}
