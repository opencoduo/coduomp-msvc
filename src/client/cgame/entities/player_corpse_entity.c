// Source: uo_cgame_mp_x86.dll 0x300346c0..0x3003482f
//
// CG_Corpse (role name) — the ET_PLAYER_CORPSE arm of the cgame
// entity render dispatch (sole caller 0x300221aa pushes the centity). Rebuilds
// the corpse's DObj model set (BG_UpdatePlayerDObj, whose stack arguments
// are pushed before the nested DObj-handle trap), advances its animation
// (BG_PlayerAnimation), and submits a model refEntity lit from a point raised by
// the torso height plus a stance-selected offset (prone 12, crouch 20, else 32).
// The unit is built with /GS (cookie check around the refEntity_t).

#include "../client_recovered.h"

#include <string.h>
#include "math/vector_macros.h"


void CG_Corpse(centity_t *cent)
{
    entityState_t *es;
    clientInfo_t *ci;
    refEntity_t ent;
    struct DObj_s *dobj;

    es = &cent->corpseModelInfo;
    if (es->eFlags & EF_NODRAW)
        return;

    ci = &cgs.corpseInfo[es->numberBits - PLAYER_CLONE_ENTITYNUM_BASE];
    BG_UpdatePlayerDObj(trap_GetDObj(es->numberBits), es, ci, cent->corpseTagState);

    dobj = trap_GetDObj(es->numberBits);
    if (!dobj)
        return;

    memset(&ent, 0, sizeof(ent));
    ent.shaderRGBA[0] = 0xff;
    ent.shaderRGBA[1] = 0xff;
    ent.shaderRGBA[2] = 0xff;
    ent.shaderRGBA[3] = 0xff;

    BG_PlayerAnimation(es, ci);
    AnglesToAxis(cent->lerpAngles, ent.axis);

    VectorCopy(cent->lerpOrigin, ent.origin);
    VectorCopy(ent.origin, ent.lightingOrigin);
    ent.lightingOrigin[2] += es->fTorsoHeight;
    if (es->eFlags & EF_PRONE)
        ent.lightingOrigin[2] += 12.0f;
    else if (es->eFlags & EF_CROUCHING)
        ent.lightingOrigin[2] += 20.0f;
    else
        ent.lightingOrigin[2] += 32.0f;

    ent.reType = RT_MODEL;
    ent.dobj = dobj;
    ent.owner = cent;
    ent.renderfx = RF_LIGHTING_ORIGIN;
    VectorCopy(ent.origin, ent.oldorigin);

    trap_R_AddRefEntityToScene(&ent);
}
