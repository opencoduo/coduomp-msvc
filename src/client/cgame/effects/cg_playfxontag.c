// Source: uo_cgame_mp_x86.dll 0x30022780..0x3002280b

#include "client/cgame/client_recovered.h"
#include "qcommon/fx_types.h"
#include "client/cgame/globals.h"

#include <stdint.h>
#include <string.h>

/*
 * CG_PlayFxOnTag (0x30022780)
 *
 * Plays a tag-bound effect described by an effect config string. The effect
 * spawner `self` (in EAX) selects a config string by self->currentState.eventParm (passed
 * separately in ECX by the dispatcher at 0x30022810, MOV ECX,[ESI+0xa4]);
 * cfgIndex = fxId + CS_FX. The config string's first two bytes encode
 * a small handle-table index and the rest is a tag name. The tag is resolved on
 * self->currentState.number via CG_RESOLVE_TAG; if it resolves, the indexed effect handle is
 * played at self->lerpOrigin via CG_PLAY_EFFECT_ON_TAG.
 *
 * Name: role name. The bad-index path
 * reuses CG_ConfigString's inlined CG_Error("CG_ConfigString: bad index:
 * %i", n) (string at 0x30077d90), which anchors the config-string lookup identity.
 * The Mac CG_PlayFxOnTag performs the corresponding config-string, bone-index,
 * and entity-effect play sequence, resolving the source name.
 *
 *   - ECX = fxId; ESI := ECX + 0x3e5 (CS_FX) = cfgIndex.
 *   - SUB ESP,8 reserves two stack dwords; the traps are cdecl and clean their own
 *     pushed args (ADD ESP,0xc / ADD ESP,0x14 after each call); RET (no immediate).
 *
 * Instruction-by-instruction facts:
 *   - 30022786 ADD ESI,0x3e5           cfgIndex = fxId + 997
 *   - 3002278f JS  (bad if cfgIndex<0) 30022797 JL 0x800 (skip error if <2048),
 *     else PUSH cfgIndex; PUSH "CG_ConfigString: bad index: %i"; CALL
 *     CG_Error (0x3002b300); the lookup still proceeds afterwards (matches
 *     CG_ConfigString's inlined behaviour).
 *   - 300227a7 MOV EAX,[ESI*4 + 0x30440a00]  offset = cgs.gameState.stringOffsets[cfgIndex]
 *   - 300227ae ADD EAX,0x30442a00            EAX = &cgs.gameState.stringData[offset] = cfg
 *   - 300227b3 MOVSX ECX,byte [EAX]          d0 = (signed char)cfg[0]
 *   - 300227b6 MOVSX EDX,byte [EAX+1]        d1 = (signed char)cfg[1]
 *   - 300227ba LEA ECX,[ECX+ECX*4]  (ECX*5)
 *   - 300227bd LEA ECX,[EDX+ECX*2]           biasedId = d1 + d0*10
 *   - 300227c0 MOV ESI,[ECX*4 + 0x30447ca4]  handle = cgs.effectDefs[id]
 *     because 0x304484e4 - 0x30447ca4 == 528*4 and biasedId == id + 48*11.
 *     Mac 0x1003451c..0x10034538 instead subtracts ASCII '0' explicitly.
 *   - 300227c7 MOV ECX,[EDI]                 objId = self->currentState.number
 *   - 300227c9 ADD EAX,2                      tagName = cfg + 2 (past the two id bytes)
 *   - PUSH tagName; PUSH objId; PUSH 0xe3; MOV [ESP+0x14],ECX (spill objId to
 *     local slot A); CALL cgame_syscall  => result = cgame_syscall(0xe3, objId, tagName)
 *   - 300227e2 MOV [ESP+0xc],EAX (local slot B = result); JL 0x30022805 if result<0
 *   - else LEA EDX,[ESP+8] (&slot A, holding objId); PUSH &slotA; PUSH 0; ADD
 *     EDI,0x208 (&self->lerpOrigin); PUSH &origin; PUSH handle; PUSH 0xe9; CALL
 *     cgame_syscall => cgame_syscall(0xe9, handle, &self->lerpOrigin, 0, &objIdSlot)
 *
 * Signedness: both config bytes are sign-extended (MOVSX), so a high-bit byte
 * contributes negatively to `id`; preserved with an explicit (signed char) read.
 * The id -> handle multiply and add are ordinary 32-bit integer arithmetic.
 */

void CG_PlayFxOnTag(centity_t *self, int fxId)
{
    const char *s;
    uint32_t handle;
    sfx_bolt_info_t boltInfo;

    /* The config string holds a two-digit effect id followed by the tag name. */
    s = CG_ConfigString(CS_FX + fxId);
    handle = cgs.effectDefs[(s[0] - '0') * 10 + s[1] - '0'];

    boltInfo.entityNum = self->currentState.number;
    boltInfo.boneIndex = trap_FX_GetBoneIndex(self->currentState.number, s + 2);
    if (boltInfo.boneIndex < 0) {
        return;
    }

    trap_FX_PlayEntityEffectID(handle, self->lerpOrigin, 0, &boltInfo);
}
