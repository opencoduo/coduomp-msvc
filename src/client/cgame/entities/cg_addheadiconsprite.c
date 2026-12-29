// Source: uo_cgame_mp_x86.dll 0x30032910..0x30032ac0
//
// CG_PlayerFloatSprite (role name) — Q3 CG_PlayerFloatSprite shape: submit one
// RT_SPRITE refEntity over an entity's head (cent in ESI under LTCG; shader,
// height and scaleByDist on the stack; /GS unit). The sprite sits 18 units above
// the "Bip01 Head" tag when the entity has a DObj and the tag resolves, else 72
// units above its origin, raised by height. With scaleByDist the radius grows
// with the distance to the view origin (dist/256 + 0.2, at least 0.6) and the
// sprite is lifted by 8 * scale - 8. RF_THIRD_PERSON hides it in the local
// player's own first-person view. Called from CG_PlayerSprites (0x30032ac0).

#include <math.h>
#include <string.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"


void CG_PlayerFloatSprite(centity_t *entity, int32_t sfxOrShaderHandle,
                          int32_t iconScale, int32_t attenuateByDistance)
{
    int rf;
    refEntity_t ent;
    vec3_t origin;
    DObjSkelMat tagMat;
    DObj *dobj;
    float dist;
    float scale;
    float radius;

    if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && entity->currentState.number == cg.snap->ps.psClientNum
        && !cg.renderingThirdPerson)
        rf = RF_THIRD_PERSON;
    else
        rf = 0;

    dobj = trap_GetDObj(entity->currentState.number);
    if (dobj && CG_DObjGetWorldTagMatrix(entity, dobj, "Bip01 Head", &tagMat)) {
        VectorCopy(tagMat.origin, origin);
        origin[2] = iconScale + origin[2] + 18.0f;
    } else {
        VectorCopy(entity->lerpOrigin, origin);
        origin[2] = iconScale + origin[2] + 72.0f;
    }

    if (attenuateByDistance) {
        float dx = origin[0] - cg.refdef.vieworg[0];
        float dy = origin[1] - cg.refdef.vieworg[1];
        float dz = origin[2] - cg.refdef.vieworg[2];

        dist = sqrt(dx * dx + dy * dy + dz * dz);
        scale = dist * (1.0f / 256.0f) + 0.2f;
        if (scale < 0.6f)
            scale = 0.6f;
        origin[2] += 8.0f * scale - 8.0f;
        radius = scale * 6.66f;
    } else {
        radius = 6.66f;
    }

    memset(&ent, 0, sizeof(ent));
    VectorCopy(origin, ent.origin);
    ent.radius = radius;
    ent.radius2 = radius;
    ent.spriteShaderHandle = sfxOrShaderHandle;
    ent.reType = RT_SPRITE;
    ent.renderfx = rf;
    ent.shaderRGBA[0] = 0xff;
    ent.shaderRGBA[1] = 0xff;
    ent.shaderRGBA[2] = 0xff;
    ent.shaderRGBA[3] = 0xff;

    trap_R_AddRefEntityToScene(&ent);
}
