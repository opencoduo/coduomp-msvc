// Source: uo_cgame_mp_x86.dll 0x300343e0..0x300346bf
//
// CG_Player (role name) — the eType == ET_PLAYER (== 1) arm of the cgame per-entity
// render dispatcher. The dispatcher (jump table at 0x30022228, indexed by
// currentState.eType at 0x30022186) reaches this function through its index-1 slot
// (0x3002219f: MOV ECX,EBX / CALL 0x300343e0), so the subject centity arrives in ECX
// (register-argument client ABI). Index 2 (0x300221aa) is CG_Corpse
// (0x300346c0), this handler's immediate sibling; the two share the DObj model-render
// idiom. This function drives a live player's DObj model: it updates model-part effects,
// runs mounted/turret and view-weapon passes, builds and submits the player model
// refEntity to the render scene, adds the head icon, and — for a flamethrower-carrying
// player — emits flame chunks from the "tag_flash" bone.
// This function
// performs NO pmove/noclip movement: there is no usercmd, no pml.forward/right/up basis,
// no velocity integration, no friction, and no trace/clip. It is a client-render handler
// (DObj handle traps 0xa5, refEntity submit trap 0x3d, head-icon and effect passes). Named by behavior + call-graph position (the
// ET_PLAYER slot of the eType dispatch table); exact CoD source symbol unproven.
// MOV EAX,[__security_cookie] at entry and CALL __security_check_cookie
//     (0x30061639) at every exit are MSVC /GS canary bookkeeping (i386 detail, not
//     source-level), so they are not modeled.
//   * cent arrives in ECX (MOV ESI,ECX). modelInfo = &cent->corpseModelInfo (cent+0xf4),
//     the player's DObj model-info record (entityState_t); LEA EBP,[ESI+0xf4].
//   * Several callees take register arguments (EBX/EAX/ESI/EDX). Where the machine code
//     leaves pushed stack args uncleaned across two calls it is a calling-convention
//     detail; the source-level arguments are what is expressed below.
//
// x87: every FLD/FST/FADD is single-precision (DWORD ptr). The world-Z component of the
// origin is carried through an int register (its raw bits, EDX) into re.origin[2] and
// re.oldorigin[2], so it is copied bit-exact; only the lighting-origin Z is arithmetic.
//
// Light-bias .rdata float constants (dumped EXACTLY via objdump -s -j .rdata, NOT
// inferred from a neighbor): 0x3007bdc4 = 12.0f, 0x3007be04 = 20.0f, 0x3007bdd0 = 32.0f.
// The map here is 0x40->12, 0x20->20, else->32 (FADDs at 0x30034574/0x30034581/
// 0x30034589). The corpse handler (0x300347ba/0x300347c6/0x300347ce) uses the SAME
// map against the same three addresses -- an earlier note here claimed it swapped
// 20/32, which was read from that file's own (transposed) source rather than from
// the bytes; both were corrected on the 2026-07-16 float-rounding pass.

#include "../client_recovered.h"
#include "../globals.h"
#include "math/vector_macros.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "reference_static_assert.h"


/* Layout guards for the offsets/strides this function relies on (4-byte i386 pointer
 * width). centity_t / entityState_t / refEntity_t field offsets are
 * asserted next to their definitions in the shared headers; here we assert only the
 * few this file dereferences by name and that contain no pointer (safe at both ABIs),
 * plus the pointer-containing ones under a 32-bit guard. */
REFERENCE_STATIC_ASSERT(player_entity_58, offsetof(entityState_t, eFlags) == 0x08); /* "modelInfo.eFlags +0x08" */
REFERENCE_STATIC_ASSERT(player_entity_60, offsetof(entityState_t, clientNum) == 0x94); /* "modelInfo.clientNum +0x94" */
REFERENCE_STATIC_ASSERT(player_entity_62, offsetof(entityState_t, weapon) == 0xcc); /* "modelInfo.weapon +0xcc" */
REFERENCE_STATIC_ASSERT(player_entity_64, offsetof(entityState_t, fTorsoHeight) == 0xe8); /* "modelInfo.fTorsoHeight +0xe8" */
REFERENCE_STATIC_ASSERT(player_entity_66, offsetof(clientInfo_t, viewPitch) == 0x3e8); /* "animState.viewPitch +0x3e8" */
REFERENCE_STATIC_ASSERT(player_entity_67, offsetof(clientInfo_t, viewYaw) == 0x3ec); /* "animState.viewYaw +0x3ec" */
REFERENCE_STATIC_ASSERT(player_entity_68, offsetof(clientInfo_t, viewRoll) == 0x3f0); /* "animState.viewRoll +0x3f0" */
/* weaponInfo_t contains pointer fields (name +0x04, secondaryDisplayName +0x78), so
 * weaponType (+0x7c) is only at that offset at 4-byte i386 pointer width. */
REFERENCE_STATIC_ASSERT(player_entity_71, offsetof(weaponInfo_t, weaponType) == 0x7c); /* "weaponInfo_t.weaponType +0x7c" */
REFERENCE_STATIC_ASSERT(player_entity_72, offsetof(struct centity_s, corpseModelInfo) == 0xf4); /* "cent.modelInfo +0xf4" */
REFERENCE_STATIC_ASSERT(player_entity_73, offsetof(struct centity_s, lerpOrigin) == 0x208); /* "cent.lerpOrigin +0x208" */
REFERENCE_STATIC_ASSERT(player_entity_74, offsetof(struct centity_s, lerpAngles) == 0x214); /* "cent.lerpAngles +0x214" */
REFERENCE_STATIC_ASSERT(player_entity_75, offsetof(snapshot_t, ps.playerStateFlags) == 0x18); /* "cg.snap.ps.playerStateFlags +0x18" */
REFERENCE_STATIC_ASSERT(player_entity_77, offsetof(snapshot_t, ps.psClientNum) == 0xe0); /* "cg.snap.clientNum +0xe0" */

/* The player DObj model-part table is bgs.clientinfo[] at 0x305e1f34 with a
 * 0x4d0 clientInfo_t stride. BG_PlayerAnimation and the view-angle reads operate
 * directly on that shared record. */

/* Light-bias flag bits selecting the lighting-origin Z bias (.rdata float pool, exact
 * addresses dumped): 0x40 -> +12.0f (0x3007bdc4), 0x20 -> +20.0f (0x3007be04),
 * else -> +32.0f (0x3007bdd0). */
#define CG_PLAYER_LIGHTOFS_FLAG40 ((uint32_t)0x40)
#define CG_PLAYER_LIGHTOFS_FLAG20 ((uint32_t)0x20)

void CG_Player(centity_t *cent)
{
    entityState_t *es;
    clientInfo_t *ci;
    int clientNum;
    int renderfx;
    DObj *obj;
    refEntity_t re;
    float shadowPlane;
    DObjSkelMat tagMat;
    vec3_t flameAngles;

    es = &cent->corpseModelInfo;
    if (es->eFlags & (EF_NODRAW | EF_DEAD))
        return;

    clientNum = es->clientNumBits;
    obj = trap_GetDObj(es->numberBits);
    if (!obj)
        return;

    memset(&re, 0, sizeof(re));
    ci = &bgs.clientinfo[clientNum];
    re.shaderRGBA[0] = 255;
    re.shaderRGBA[1] = 255;
    re.shaderRGBA[2] = 255;
    re.shaderRGBA[3] = 255;

    BG_PlayerAnimation(es, ci);

    if (es->eFlags & EF_FORCED_STANCE_MASK)
        CG_PlayerTurretPositionAndBlend(cent);

    if ((es->eFlags & EF_IN_VEHICLE) && !(es->eFlags & EF_DEAD)) {
        if (!CG_PlayerVehiclePositionAndBlend(cent)) {
            CG_AddPlayerWeapon(&re, NULL, cent, qtrue, 0);
            return;
        }
    }

    AnglesToAxis(cent->lerpAngles, re.axis);
    CG_PlayerSprites(cent);
    CG_PlayerSplash(cent);

    renderfx = 0;
    if ((cg.snap->ps.playerStateFlags & PSF_PLAYER_ENTITY_MASK) && es->numberBits == cg.snap->ps.psClientNum &&
        !cg.renderingThirdPerson)
        renderfx = RF_THIRD_PERSON;
    if (cg.screenReadyState)
        renderfx &= ~RF_THIRD_PERSON;
    if (es->eFlags & EF_IN_VEHICLE)
        renderfx &= ~RF_THIRD_PERSON;

    VectorCopy(cent->lerpOrigin, re.origin);
    VectorCopy(re.origin, re.lightingOrigin);
    renderfx |= RF_LIGHTING_ORIGIN;
    re.lightingOrigin[2] += es->fTorsoHeight;
    if (es->eFlags & CG_PLAYER_LIGHTOFS_FLAG40)
        re.lightingOrigin[2] += 12.0f;
    else if (es->eFlags & CG_PLAYER_LIGHTOFS_FLAG20)
        re.lightingOrigin[2] += 20.0f;
    else
        re.lightingOrigin[2] += 32.0f;

    re.reType = RT_MODEL;
    re.dobj = obj;
    re.owner = cent;
    re.renderfx = renderfx | RF_DOBJ_MODEL;
    VectorCopy(re.origin, re.oldorigin);
    trap_R_AddRefEntityToScene(&re);

    CG_PlayerShadow(&shadowPlane, cent);

    if (!(es->eFlags & EF_DEAD))
        CG_AddPlayerWeapon(&re, NULL, cent, qtrue, 0);

    if (!cg.renderingThirdPerson && clientNum == cg.snap->ps.psClientNum)
        return;
    if (!(es->eFlags & EF_FIRING))
        return;
    if (BG_GetInfoForWeapon(es->weaponIndex)->weaponType != WEAPTYPE_GAS)
        return;

    obj = trap_GetDObj(es->numberBits);
    if (!obj)
        return;
    if (!CG_DObjGetWorldTagMatrix(cent, obj, cg_muzzleFlashTagName, &tagMat))
        return;

    flameAngles[0] = ci->viewPitch;
    flameAngles[1] = ci->viewYaw;
    flameAngles[2] = ci->viewRoll;
    CG_FireFlameChunks(flameAngles, cent, tagMat.origin, 1.8f, 1, 0);
}
