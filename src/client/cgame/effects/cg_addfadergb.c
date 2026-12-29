// Source: uo_cgame_mp_x86.dll 0x3002abc0..0x3002ac20

#include "client/cgame/client_recovered.h"

/*
 * CG_AddFadeRGB — the LE_FADE_RGB handler dispatched by CG_AddLocalEntities
 * (0x3002ad00, case leType==0). It reads cg.time, a per-entity end time
 * and fade rate, and an RGBA color, packs the faded color into the embedded
 * refEntity's shaderRGBA bytes, and submits the entity to the render scene.
 *
 * Machine-code facts proven for every statement below:
 *   3002abc1  ECX = cg.time                              [uint32 global 0x304831b0]
 *   3002abc7  EAX = le->endTime            (int32 @ +0x10)
 *   3002abca  EAX = EAX - ECX              (endTime - cg.time), 32-bit wrap
 *   3002abcf  FILD [ESP]                   -> (float) of that signed int32
 *   3002abd3  EDI = &le->refEntity         (LEA ESI+0x50)
 *   3002abd6  FMUL le->lifeRate            (float @ +0x14)
 *   3002abd9  FMUL 255.0f                  (float const 0x3007bd64) => P
 * For each channel i in 0..3:
 *   FLD ST0 ; FMUL le->color[i] ; CALL _ftol2(0x3006be3c) ; MOV [EDI+off],AL
 *   channel bytes: +0x6c(0x3c), +0x6d(0x40), +0x6e(0x44), +0x6f(0x48).
 * The last channel omits the FLD (it consumes the surviving P, balancing the x87
 * stack). _ftol2 takes its arg in ST0 and returns the truncated int in EAX; only AL
 * (the low byte) is stored, so each shaderRGBA byte is the converted color, wrapped
 * to 8 bits by the byte store.
 *   3002ac0e  PUSH EDI ; PUSH 0x3d ; CALL [cgame_syscall]  => trap_R_AddRefEntityToScene(&le->refEntity)
 *   3002ac1a  ADD ESP,8   (cdecl caller cleanup of the two pushed args)
 *
 * P = (float)(le->endTime - cg.time) * le->lifeRate * 255.0f is the normalized
 * remaining-life fraction scaled to color-byte range; multiplying by each color
 * component (in [0,1]) yields the faded 0..255 channel value.
 */
void CG_AddFadeRGB(localEntity_t *le)
{
    refEntity_t *re;
    float c;

    re = &le->refEntity;

    /* Q3 cg_localents.c shape; c stays on the x87 stack (no /Op). */
    c = ((int32_t)le->endTime - cg.time) * le->lifeRate;
    c *= 0xff;

    re->shaderRGBA[0] = le->color[0] * c;
    re->shaderRGBA[1] = le->color[1] * c;
    re->shaderRGBA[2] = le->color[2] * c;
    re->shaderRGBA[3] = le->color[3] * c;

    trap_R_AddRefEntityToScene(re);
}
