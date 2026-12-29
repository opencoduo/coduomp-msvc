// Source: uo_cgame_mp_x86.dll 0x3001e7f0..0x3001e951
//
// CG_EntityEffects — Q3 cg_ents.c shape (cent in EAX under LTCG). Plays the
// entity's looping sound alias (CS_SOUNDS + clientSound) at its origin, offset by
// the inline-model midpoint for a brush model; each arm makes its own call and
// MSVC merges the tails. Then adds the constant light: the signed packed word is
// unpacked as in Q3 (r/g/b scaled by 1/255, float literal 0x3b808081; intensity
// = top byte * 4 as an int) through trap_R_AddLightToScene.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_EntityEffects(centity_t *cent)
{
    vec3_t origin;

    if (cent->currentState.clientSound) {
        if (cent->currentState.solid == SOLID_BMODEL) {
            const float *mid = cgs.inlineModelMidpoints[cent->currentState.itemIndex];

            origin[0] = cent->lerpOrigin[0] + mid[0];
            origin[1] = cent->lerpOrigin[1] + mid[1];
            origin[2] = cent->lerpOrigin[2] + mid[2];
            CG_PlaySoundAliasByName(cent->currentState.number, origin,
                                    CG_ConfigString(CS_SOUNDS + cent->currentState.clientSound));
        } else {
            CG_PlaySoundAliasByName(cent->currentState.number, cent->lerpOrigin,
                                    CG_ConfigString(CS_SOUNDS + cent->currentState.clientSound));
        }
    }

    if (cent->currentState.constantLight) {
        int cl;

        cl = cent->currentState.constantLight;
        trap_R_AddLightToScene(cent->lerpOrigin, ((cl >> 24) & 0xFF) * 4, (cl & 0xFF) * (1.0f / 255.0f),
                               ((cl >> 8) & 0xFF) * (1.0f / 255.0f), ((cl >> 16) & 0xFF) * (1.0f / 255.0f));
    }
}
