// Source: uo_cgame_mp_x86.dll 0x30021660..0x30021851
//
// CG_Vehicle — the ET_VEHICLE (currentState.eType 12, shared with 13)
// arm of CG_ProcessEntity's dispatch (0x30022170, jump-table slot 12/13 == 0x300221e3
// -> CALL 0x30021660). It does two things for one vehicle client entity:
//   (1) builds and submits its animated DObj render model (an RT_MODEL refEntity_t
//       tagged RF_DOBJ_MODEL|RF_LIGHTING_ORIGIN), and
//   (2) draws a team-gated HUD head icon over the vehicle's occupant.
// It is proven to be
// the client vehicle centity render handler by the call graph: CG_ProcessEntity
// (0x30022170) routes eType 12/13 here (EAX=cent, kept in EBX), and the body mirrors
// the eType-0 handler CG_General (0x3001e430) almost line for line — same EF_NODRAW
// gate, same CG_PreProcess_GetDObj, same CG_DOBJ_GET_HANDLE acquire, same
// zero-fill-and-fill refEntity_t submitted via trap_R_AddRefEntityToScene — then adds
// the vehicle-specific head-icon draw. `CG_Vehicle` is the caller-observed
// name already recorded in client_recovered.h for 0x30021660; adopted here.
//
// ABI: cent arrives in EBX (register argument; the dispatcher keeps cent there across
// its whole switch and never reloads it before the CALL). The /GS stack cookie
// (__security_cookie @0x30081650 snapshotted into the frame on entry, verified via
// __security_check_cookie @0x30061639 on exit) and the AND ESP,~7 frame alignment are
// i386 calling-convention detail, recorded here and expressed as plain C. Plain RET
// (the register arg needs no caller cleanup).
//
// CONSTANTS (dumped exact, not guessed):
//   0x3007bdd0 = 0x42000000 = 32.0f   (lightingOrigin Z lift; FADD at 0x30021711)
//   0x3007bd94 = 0x3a83126f = 0.001f  (ms->seconds; FMUL at 0x3002173c)
//   0x2080     = RF_DOBJ_MODEL (0x2000) | RF_LIGHTING_ORIGIN (0x80)  (renderfx)
//   0x3ff = ENTITYNUM_NONE-family sentinel; 0x25 = CG_HEADICON_CONFIGSTRING_BASE (37);
//   0x64 = 100 (fixed yaw arg); 0x3f800000 = 1.0f (alphaScale arg); 3 = TEAM_SPECTATOR.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include <string.h>
#include "math/vector_macros.h"


/* Config-string base added to cent->currentState.iHeadIcon before the CG_ConfigString lookup
 * that yields the head-icon shader name (ADD ECX,0x25 at 0x30021812). Same +37 base
 * used by CG_PlayerSprites (0x30032ac0) and the sibling builder at 0x300217ef. */
enum { CG_HEADICON_CONFIGSTRING_BASE = 37 };

/* Vertical lift (world units) applied to the DObj model's lighting origin: the entity
 * origin plus 32 units in Z. 0x3007bdd0 == 32.0f. */
#define CG_VEHICLE_LIGHTING_ORIGIN_ZLIFT 32.0f

/* ms -> seconds scale for the model's shaderTime (age of the effect). 0x3007bd94
 * == 0.001f. */
#define CG_MS_TO_SECONDS 0.001f

/* Fixed yaw passed to the vehicle head-icon sprite (PUSH 0x64 at 0x30021833). */
enum { CG_VEHICLE_HEADICON_YAW = 100 };

void CG_Vehicle(centity_t *cent /* EBX */)
{
    refEntity_t ent;
    entityState_t *s1;
    struct DObj_s *dobj;
    int32_t vehicleClient;
    int32_t team;
    const char *iconName;
    qhandle_t material;

    s1 = &cent->currentState;

    if (s1->eFlags & EF_NODRAW)
        return;

    CG_PreProcess_GetDObj(s1->number, s1->eType, cgs.gameModels[s1->modelIndex]);

    dobj = trap_GetDObj(s1->number);
    if (!dobj)
        return;

    memset(&ent, 0, sizeof(ent));
    VectorCopy(cent->lerpOrigin, ent.origin);
    VectorCopy(cent->lerpOrigin, ent.oldorigin);
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.lightingOrigin[0] = cent->lerpOrigin[0];
    ent.lightingOrigin[1] = cent->lerpOrigin[1];
    ent.lightingOrigin[2] = cent->lerpOrigin[2] + CG_VEHICLE_LIGHTING_ORIGIN_ZLIFT;
    ent.shaderTime = (cg.time - cent->miscTime) * CG_MS_TO_SECONDS;
    ent.renderfx = RF_DOBJ_MODEL | RF_LIGHTING_ORIGIN;
    ent.dobj = dobj;
    ent.owner = cent;
    ent.reType = RT_MODEL;

    trap_R_AddRefEntityToScene(&ent);

    vehicleClient = s1->vehicleEntityNum;
    if (vehicleClient == ENTITYNUM_NONE)
        return;
    if (vehicleClient == cg.snap->ps.psClientNum)
        return;
    if ((cg.snap->ps.entityStateFlags & EF_IN_VEHICLE) && cg.snap->ps.viewLockedEntityNum == s1->number)
        return;
    if (!bgs.clientinfo[vehicleClient].infoValid)
        return;
    if (!bgs.clientinfo[cg_entities[vehicleClient].currentState.clientNum].infoValid)
        return;
    if (!bgs.clientinfo[cg.snap->ps.psClientNum].infoValid)
        return;

    team = bgs.clientinfo[cg.snap->ps.psClientNum].team;
    if (!s1->iHeadIcon)
        return;
    if (s1->headIconTeam && team != TEAM_SPECTATOR && s1->headIconTeam != team)
        return;

    iconName = CG_ConfigString(s1->iHeadIcon + CG_HEADICON_CONFIGSTRING_BASE);
    material = trap_R_RegisterShader(iconName, 5);
    if (material)
        CG_CEntityFloatSprite(cent, material, CG_VEHICLE_HEADICON_YAW, 0, 0, 1.0f);
}
