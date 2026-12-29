// Source: uo_cgame_mp_x86.dll 0x30021860..0x30021a2f

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>

/*
 * CG_SoundBlend (0x30021860) — play an entity's blended pair of looping
 * sound aliases (CS_SOUNDS + eventParm and CS_SOUNDS + loopedFxId, both picked at
 * the entity origin). Cent arrives in EBX under LTCG. Nothing plays at
 * intermission for an entity bound to another entity. The blend fraction lerps
 * from currentState.leanValue to nextState.leanAmount; a negative next value
 * selects the cyclic form, which lerps the fractional parts (clamped to 1 from
 * 0.99) and the whole parts separately and recombines -floor(whole) - frac. The
 * float locals spill across the CRT floor calls; floor/fabs take doubles. The
 * recombined floor is assigned to a float before the negate (the Mac body rounds
 * it with frsp), which also keeps retail's FSUB before the ADD ESP at 0x300219f0.
 */
void CG_SoundBlend(centity_t *cent)
{
    snd_alias_t *alias0;
    snd_alias_t *alias1;
    float lerp;
    float frac0;
    float frac1;
    float whole0;
    float whole1;
    float whole;

    if (!cent->currentState.eventParm)
        return;
    if (!cent->currentState.loopedFxId)
        return;
    if (cg.snap->ps.pmType == PM_TYPE_INTERMISSION && cent->currentState.vehicleEntityNum != ENTITYNUM_NONE)
        return;

    alias0 = trap_Com_PickSoundAlias(CG_ConfigString(CS_SOUNDS + cent->currentState.eventParm), cent->lerpOrigin);
    alias1 = trap_Com_PickSoundAlias(CG_ConfigString(CS_SOUNDS + cent->currentState.loopedFxId), cent->lerpOrigin);
    if (!alias0 || !alias1)
        return;

    if (cent->nextState.leanAmount < 0) {
        frac0 = fabs(cent->nextState.leanAmount) - floor(fabs(cent->nextState.leanAmount));
        frac1 = fabs(cent->currentState.leanValue) - floor(fabs(cent->currentState.leanValue));
        lerp = (frac0 - frac1) * cg.frameInterpolation + frac1;
        if (lerp >= 0.99f)
            lerp = 1.0f;
        whole0 = floor(fabs(cent->nextState.leanAmount));
        whole1 = floor(fabs(cent->currentState.leanValue));
        whole = floor((whole0 - whole1) * cg.frameInterpolation + whole1);
        lerp = -whole - lerp;
    } else {
        lerp = (cent->nextState.leanAmount - cent->currentState.leanValue) * cg.frameInterpolation
               + cent->currentState.leanValue;
    }

    trap_MSS_PlayBlendedSoundAliases(alias0, alias1, lerp, cent->currentState.number, cent->lerpOrigin, 0);
}
