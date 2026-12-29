// Source: uo_cgame_mp_x86.dll 0x30023b70..0x30023c22
//
// CG_FlameGetSizeRate (0x30023b70) — compute a flame chunk's per-frame
// size/expansion advance rate. The flame chunk `f` arrives in ESI (register-
// argument helper); there are no stack arguments and the float result is returned
// in ST(0). This caller-observed ABI is modeled as a normal cdecl float-returning
// function.
//
// An earlier pass modelled this on a
// provisional cg_adsAnimState_t as CG_ADSAnim_ComputeRate, but the machine code
// operates entirely on flameChunk_t fields: kind (+0x2c), ownerInfoIndex (+0x34,
// compared against cg.snap->ps.psClientNum), driftSpeed (+0x94), soundAmpRate (+0xb8),
// startSpeedBits (+0x5c) and the double life span endTime/spawnTime (+0x50/+0x48).
// Its callers are all flame-subsystem functions (0x30023d3a, 0x30025c73,
// 0x30027825, 0x30027c42 and four sites in CG_AddFlameChunks) passing a flame
// chunk. The struct and this declaration live in client_recovered.h (flameChunk_t
// / CG_FlameGetSizeRate).
//
// Callee 0x3006bb20 is the statically-linked MSVC float-stack CRT helper for
// pow(base, exponent): base arrives in ST(1), exponent in ST(0) (proven from the
// helper storing old-ST1 at [ESP] and old-ST0 at [ESP+8], and from sibling call
// sites that FLD a literal base then FLD a variable exponent, e.g. pow(10.0,x)
// and pow(0.1,x) in 0x3004d060). Expressed here as the source-level pow().

#include "client/cgame/client_recovered.h"
#include <math.h>

#define CG_FLAME_RATE_SCALE_MAX 1.0f
#define CG_FLAME_CLIENT_FLAG_COEF 0.0f
#define CG_FLAME_RATE_BIAS 0.8f
#define CG_FLAME_INPUT_SCALE 0.0011111111f

/* The +0x5c member is a float in retail (FLD DWORD [ESI+0x5c]); the shared
 * flameChunk_t still carries it as startSpeedBits. */
#define CG_FLAME_SIZE_MAX(f) (*(float *)&(f)->startSpeedBits)

float CG_FlameGetSizeRate(flameChunk_t *f /* ESI */)
{
    float scale;

    if (f->soundAmpRate < CG_FLAME_RATE_SCALE_MAX) {
        scale = f->soundAmpRate;
    } else {
        scale = CG_FLAME_RATE_SCALE_MAX;
    }

    /* Retail spills the size scale and speed as unaligned compiler temporaries. */
    return pow(CG_FLAME_RATE_SCALE_MAX - scale, 2.0) * (CG_FLAME_SIZE_MAX(f) / (f->endTime - f->spawnTime))
         + (CG_FLAME_SIZE_MAX(f) / (f->endTime - f->spawnTime))
           / ((f->kind > 1) ? 1.0
                            : pow(f->driftSpeed * CG_FLAME_INPUT_SCALE, 3.0) * 2
                              + ((f->ownerInfoIndex == cg.snap->ps.psClientNum) * CG_FLAME_CLIENT_FLAG_COEF + CG_FLAME_RATE_BIAS));
}
