// Source: uo_cgame_mp_x86.dll 0x3001edb0..0x3001f114
//
// CG_Missile — a CG_ProcessEntity render handler (eType-dispatch arm index 4, whose
// trampoline at 0x300221c0 calls this function; the same 16-entry jump table at
// 0x30022228 routes eType 0 to CG_General (0x3001e430) and eType 3 to CG_Item
// (0x3001e680)). Given a client entity (centity_t *cent in EBX, /GS frame), it
// renders this weapon's muzzle/laser effect:
//   * plays the weapon's flash local sound,
//   * registers two muzzle-effect resources and, when both are live, emits a
//     view-facing beam through trap_MSS_PlayBlendedSoundAliases whose alpha fades with how edge-on the
//     laser direction is to the muzzle->camera line and with muzzle->camera distance,
//   * refreshes the entity's DObj anim tree,
//   * adds the muzzle-flash dynamic light,
//   * builds and submits one RT_MODEL refEntity_t, and
//   * plays the "tag_origin" effect exactly once via CG_PLAY_EFFECT_ON_TAG.
//
// The Mac cgame
// symbol CG_Missile shares the four distinctive recovered direct callees and has
// the corresponding weapon/sound calls. Together with the eType-4 dispatch role,
// that cross-architecture fingerprint resolves the source name.
//
// Register/stack ABI (proven from the bytes, expressed as plain C per the contract):
//   * cent arrives in EBX (register arg); no stack args; plain RET.
//   * /GS frame: snapshot __security_cookie (0x30081650) into the frame on entry and
//     verify via __security_check_cookie (0x30061639) on exit — not source-level;
//     omitted from the body.
//   * VectorNormalize (0x30049700) takes its vec3 pointer in ESI (register arg).
//   * CG_PreProcess_GetDObj (0x30021ea0) takes cent->currentState.number in ESI plus its
//     two stack args (eType, animTreeParam), caller-cleaned; the cleanup is folded
//     into the ADD ESP,0x10 after the following trap-0xa5 call.
//   * AnglesToAxis (0x3004c200) takes out-axis in EAX and source angles in EDX.
//
// Constants (exact .rdata/.data values, dumped with objdump -s):
//   0x30487a90/94/98 = cg.refdef.vieworg vec3 (client view/camera origin).
//   0x3007c144 = 4000.0f, 0x3007c140 = -4000.0f, 0x3007c13c = 700.0f,
//   0x3007c138 = 1/700 (0.0014285714f), 0x3007c134 = 1/4000 (0.00025f),
//   0x3007bce0 = 1.0f, 0x3007bce8 = 0.5f, 0x3007bcec = 0.0f.

#include "../client_recovered.h"
#include "qcommon/fx_types.h"
#include "../globals.h"
#include "math/vector_macros.h"
#include <math.h>
#include <string.h>


/* Beam-alpha clamp limits and scale factors (0x3007c134..0x3007c144). Named by
 * their proven role in the muzzle->camera facing fade; kept file-local because they
 * are one-function tuning constants. */
enum { CG_LASER_MAX_LEN = 4000, CG_LASER_FADE_DIST = 700 };

void CG_Missile(centity_t *cent)
{
    entityState_t *s1;
    cgWeaponInfo_t *weapon;
    DObj *obj;
    refEntity_t ent;

    s1 = &cent->currentState;
    if (s1->eFlags & EF_NODRAW)
        return;

    if (s1->weapon > BG_GetNumWeapons())
        s1->weapon = 0;
    weapon = &cg_weapons[s1->weapon];

    if (weapon->projectileSound)
        CG_PlaySoundAliasByName(s1->number, cent->lerpOrigin, weapon->projectileSound);

    if (weapon->projectileSoundBlend1) {
        snd_alias_t *alias0;
        snd_alias_t *alias1;

        alias0 = trap_Com_PickSoundAlias(weapon->projectileSoundBlend1, cent->lerpOrigin);
        alias1 = trap_Com_PickSoundAlias(weapon->projectileSoundBlend2, cent->lerpOrigin);
        if (alias0 && alias1) {
            vec3_t toCamera;
            vec3_t dir;
            float dist;
            float dot;

            toCamera[0] = cg.refdef.vieworg[0] - cent->lerpOrigin[0];
            toCamera[1] = cg.refdef.vieworg[1] - cent->lerpOrigin[1];
            toCamera[2] = cg.refdef.vieworg[2] - cent->lerpOrigin[2];
            VectorCopy(s1->pos.trDelta, dir);
            dist = VectorNormalize(toCamera);

            if ((float)sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]) > 4000.0f) {
                VectorNormalize(dir);
                dir[0] = dir[0] * 4000.0f;
                dir[1] = dir[1] * 4000.0f;
                dir[2] = dir[2] * 4000.0f;
            }

            dot = dir[0] * toCamera[0] + dir[1] * toCamera[1] + dir[2] * toCamera[2];
            if (dot < -4000.0f)
                dot = -4000.0f;
            else if (dot > 4000.0f)
                dot = 4000.0f;
            if (dist < 700.0f)
                dot = dot * dist * (1.0f / 700.0f);

            trap_MSS_PlayBlendedSoundAliases(alias0, alias1, (dot * (1.0f / 4000.0f) + 1.0f) * 0.5f, s1->number,
                                             cent->lerpOrigin, 0);
        }
    }

    CG_PreProcess_GetDObj(s1->number, s1->eType, weapon->clipModelHandle);

    obj = trap_GetDObj(s1->number);
    if (!obj)
        return;

    if (weapon->projectileDLight != 0)
        trap_R_AddLightToScene(cent->lerpOrigin, weapon->projectileDLight, weapon->flashLightR, weapon->flashLightG,
                               weapon->flashLightB);

    /* Create the render entity. */
    memset(&ent, 0, sizeof(ent));
    VectorCopy(cent->lerpOrigin, ent.origin);
    VectorCopy(cent->lerpOrigin, ent.oldorigin);
    ent.renderfx = weapon->flashRenderFx | RF_NOSHADOW;
    AnglesToAxis(cent->lerpAngles, ent.axis);
    ent.dobj = obj;
    ent.owner = cent;
    ent.reType = RT_MODEL;
    trap_R_AddRefEntityToScene(&ent);

    if (weapon->projectileTrailEffect && !cent->laserEffectStarted) {
        sfx_bolt_info_t bolt;

        bolt.entityNum = s1->number;
        bolt.boneIndex = trap_FX_GetBoneIndex(s1->number, cg_originTagName);
        if (bolt.boneIndex >= 0)
            trap_FX_PlayEntityEffectID(weapon->projectileTrailEffect, cent->lerpOrigin, NULL, &bolt);
        cent->laserEffectStarted = 1;
    }
}
