// Source: uo_cgame_mp_x86.dll 0x3002ac20..0x3002acf2

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>

/*
 * CG_AddScaleFade — the leType == LE_SCALE_FADE (case 1) local-entity render
 * handler dispatched by CG_AddLocalEntities (0x3002ad00). Register ABI: the
 * localEntity_t * arrives in ESI (the dispatch loop holds the current node in
 * ESI), exactly like its siblings CG_AddFadeRGB (case 0, 0x3002abc0) and
 * CG_AddMovingTracer (case 2, 0x3002ab00). No stack args, no return value.
 *
 * It was matched only by byte size (win 0xd2 ~ corpus 0xd4), which the naming
 * rules forbid, and it is contradicted by the machine code: this function does no
 * pmove / weapon / prone state work. It reads a localEntity_t fade trajectory,
 * packs a faded alpha into the embedded refEntity, computes a growing radius, and
 * distance-culls or renders the sprite. The adopted name CG_AddScaleFade comes
 * from the same-module PPC bank (cgame_mp!CG_AddScaleFade), which lists the three
 * local-entity handlers in source order CG_AddScaleFade / CG_AddFadeRGB /
 * CG_AddMovingTracer — the same trio the Windows client dispatches from
 * CG_AddLocalEntities (this is the one still unnamed), corroborated field-for-field
 * by the behavior below (life-fraction fade of the alpha channel, an expanding
 * radius, and a view-distance cull), the canonical Quake3 CG_AddScaleFade.
 *
 * Fade/round math is identical in shape to the sibling CG_AddFadeRGB (0x3002abc0):
 *   P = (float)(le->endTime - cg.time) * le->lifeRate              (0x3002ac2f-0x3002ac36)
 * Only the ALPHA channel is packed here (CG_AddFadeRGB packs all four):
 *   le->refEntity.shaderRGBA[3] = (uint8_t)_ftol2(P * le->color[3] * 255.0f)
 *   (FLD ST0 copy of P kept in ST1; the alpha branch multiplies the copy)
 *   (0x3002ac39-0x3002ac49; the surviving P is popped at 0x3002ac66).
 *
 * Instruction-level proof of every statement:
 *   3002ac21  ECX = cg.time                         [uint32 global 0x304831b0]
 *   3002ac27  EAX = le->endTime          (int32 @ +0x10)
 *   3002ac2a  EAX = EAX - ECX            (endTime - cg.time), 32-bit wrap
 *   3002ac2f  FILD [ESP]                 -> P0 = (float) of that signed int32
 *   3002ac33  EDI = &le->refEntity       (LEA ESI+0x50; live through the tail)
 *   3002ac36  FMUL le->lifeRate          (float @ +0x14)  => P (ST0)
 *   3002ac39  FLD ST0                     ST0=P, ST1=P (keep a copy)
 *   3002ac3b  FMUL le->color[3]          (float @ +0x48, alpha multiplier)
 *   3002ac3e  FMUL 255.0f                (float const 0x3007bd64)
 *   3002ac44  CALL _ftol2 (0x3006be3c)   truncate ST0 -> EAX; pops its ST0 arg (ST1=P survives)
 *   3002ac49  MOV [EDI+0x6f],AL          refEntity.shaderRGBA[3] = low byte
 *
 *   3002ac4c  TEST le->leFlags,0x1       (LEF_SCALE_FADE_NO_RADIUS)
 *   3002ac50  JNZ 0x3002ac66             if bit set, skip the radius write
 *     3002ac52  FLD 1.0f                 (const 0x3007bce0)  ST0=1.0, ST1=P
 *     3002ac58  FSUB ST0,ST1             ST0 = 1.0 - P
 *     3002ac5a  FMUL le->radius          (float @ +0x4c)
 *     3002ac5d  FADD 8.0f                (const 0x3007be08)
 *     3002ac63  FSTP [EDI+0x7c]          refEntity.radius = (1 - P) * le->radius + 8
 *   3002ac66  FSTP ST0                   pop the surviving P (x87 stack now empty)
 *
 *   -- view-distance of the sprite from the camera --
 *   3002ac68  FLD refEntity.origin[0] (EDI+0x44)
 *   3002ac6b  FSUB cg.refdef.vieworg[0] (0x30487a90)     => dx
 *   3002ac71  FLD refEntity.origin[1] (EDI+0x48)
 *   3002ac74  FSUB cg.refdef.vieworg[1] (0x30487a94)     => dy
 *   3002ac7a  FLD refEntity.origin[2] (EDI+0x4c)
 *   3002ac7d  FSUB cg.refdef.vieworg[2] (0x30487a98)     => dz
 *   3002ac83-93  dist = sqrt(dx*dx + dy*dy + dz*dz)     (FLD/FMUL/FADDP x2, FSQRT)
 *   3002ac95-99  FSTP ST3/FSTP ST0/FSTP ST0            drop the dx/dy/dz temporaries
 *   3002ac9b  FCOMP le->radius (ESI+0x4c) ; FNSTSW AX ; TEST AH,5 ; JP 0x3002ace3
 *             After FCOMP, TEST AH,5 masks C0|C2; JP (parity) is taken iff
 *             dist >= le->radius (or unordered): dist < radius sets C0 alone
 *             (one masked bit => PF=0 => fall through); dist >= radius clears both
 *             (PF=1 => jump). So render when dist >= radius, free when dist < radius.
 *
 *   -- dist < radius: sprite has shrunk below its threshold -> free it --
 *   -- (inlined CG_FreeLocalEntity(le), identical to CG_AddLocalEntities' path) --
 *   3002aca5  CMP le->prev,0 ; JNZ           if le->prev == 0 report list-integrity error
 *   3002acaa  PUSH "CG_FreeLocalEntity: not active" ; CALL CG_Error ; ADD ESP,4
 *   3002acb7  EAX = cg_numLocalEntities   [0x30134cfc]
 *   3002acbc  EDX = le->next ; ECX = le->prev
 *   3002acc1  le->prev->next = le->next
 *   3002acc4  ECX = le->prev ; EDX = cg_freeLocalEntities [0x30537d80]
 *   3002accc  DEC EAX ; cg_numLocalEntities = EAX
 *   3002acd2  EAX = le->next ; le->next->prev = le->prev
 *   3002acd7  le->next = cg_freeLocalEntities ; cg_freeLocalEntities = le
 *   3002ace2  RET
 *
 *   -- dist >= radius: still visible -> submit to the render scene --
 *   3002ace3  PUSH EDI(&refEntity) ; PUSH 0x3d ; CALL [cgame_syscall] ; ADD ESP,8
 *             => trap_R_AddRefEntityToScene(&le->refEntity)
 *   3002acf1  RET
 */
void CG_AddScaleFade(localEntity_t *le)
{
    refEntity_t *re;
    float c;
    vec3_t delta;
    float len;

    re = &le->refEntity;

    // fade / grow time
    c = ((int32_t)le->endTime - cg.time) * le->lifeRate;

    re->shaderRGBA[3] = c * le->color[3] * 255.0f;
    if (!(le->leFlags & LEF_SCALE_FADE_NO_RADIUS)) {
        re->radius = (1.0f - c) * le->radius + 8.0f;
    }

    // if the view would be "inside" the sprite, kill the sprite
    // so it doesn't add too much overdraw
    delta[0] = re->origin[0] - cg.refdef.vieworg[0];
    delta[1] = re->origin[1] - cg.refdef.vieworg[1];
    delta[2] = re->origin[2] - cg.refdef.vieworg[2];
    len = sqrt(delta[2] * delta[2] + delta[1] * delta[1] + delta[0] * delta[0]);
    if (len < le->radius) {
        CG_FreeLocalEntity(le);
        return;
    }

    trap_R_AddRefEntityToScene(re);
}
