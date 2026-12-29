// Source: uo_cgame_mp_x86.dll 0x3001c120..0x3001c48c
//
// CG_DrawActive(stereoFrame_t stereoView) — the cgame per-frame top-level draw
// entry. It has two mutually exclusive halves keyed on whether a snapshot is
// installed (cg.snap):
//
//   * NO snapshot (cg.snap == NULL): the LOADING/CONNECT screen. Reentry-guarded
//     by cg_updateScreenActive, it clears the three "cl_serverload*" cvars the
//     server set, draws the current map's levelshot (or the "unknownmap" art)
//     full-screen via trap_R_DrawStretchPic, then draws a horizontal progress bar
//     whose fraction is trap(0x3f) / Q_atoi("com_expectedhunkusage") clamped to
//     1.0, and forces a synchronous present via trap_UpdateScreen (trap 0x19).
//
//   * snapshot present (cg.snap != NULL): the normal 3D view. It applies stereo
//     eye-separation to the view origin per `stereoView` (0=mono, 1=left*-0.5,
//     2=right*+0.5, else fatal "CG_DrawActive: Undefined stereoView"), sets the
//     refdef no-world bit per cg_skybox.integer, submits the scene with
//     trap_R_RenderScene (trap 0x45), restores the origin, advances the shell-shock
//     fade overlay, tiles the letterbox borders (CG_TileClear) and draws the 2D
//     HUD/screen (CG_Draw2D).
//
// This function does no PVS or entity-visibility
// work: it is a cgame CLIENT draw function, proven by the client-only cvars it
// resets ("cl_serverloadmap", "cl_serverloadgametype", "cl_serverloadwaiting"),
// the "levelshots/%s.tga" / "menu/art/unknownmap" shaders it registers, the
// cg.snap gate, the cg.refdef view-origin/stereo math, and above all the
// diagnostic string it emits on a bad stereo argument: "CG_DrawActive: Undefined
// stereoView". The role name CG_DrawActive is the id-Tech/CoD symbol that owns
// that exact error string. Its sole caller (0x30042782) is a per-frame draw
// dispatcher that passes a value it earlier compared against 2 — the stereoView.
//
// i386/ABI facts recorded but NOT source-level behavior:
//   * /GS stack cookie: __security_cookie (0x30081650) is snapshotted into the
//     frame on entry ([ESP+0x5c]) and verified by __security_check_cookie
//     (0x30061639, ECX = saved cookie) on each return. Omitted from the body.
//   * Both RET paths clean nothing (RET, not RET imm): the single stereoView
//     argument sits above the return address and is caller-cleaned (the caller
//     does ADD ESP,0x14 covering this push plus others).

#include "../globals.h"
#include "../client_recovered.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "math/vector_macros.h"

#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

/* Defined in recovered_small_forwarders.c (retail 0x3001c100); LTCG inlines it here. */

/* stereoFrame_t: which eye this frame renders (id-Tech stereoFrame_t). The switch
 * at 0x3001c339 dispatches 0/1/2 and treats anything else as an error. */
enum {
    STEREO_CENTER = 0,  /* mono: no eye separation                                */
    STEREO_LEFT   = 1,  /* left eye:  origin += (cg_stereoSeparation.value * -0.5) * right */
    STEREO_RIGHT  = 2   /* right eye: origin += (cg_stereoSeparation.value *  0.5) * right */
};

/*
 * CG_DrawActive (0x3001c120): Q3 cg_draw.c shape with UO's skybox flag. With no
 * snapshot it draws the loading screen through CG_DrawInformation(qfalse); LTCG
 * inlines that call here (0x3001c13b..0x3001c324), with the two levelshot
 * trap_R_RegisterShaderNoMip calls inlined inside it and CG_DrawInformation
 * kept as their recursive call.
 */
void CG_DrawActive(int32_t stereoView)
{
    float separation;
    vec3_t baseOrg;

    // optionally draw the info screen instead
    if (!cg.snap) {
        CG_DrawInformation(qfalse);
        return;
    }

    switch (stereoView) {
    case STEREO_CENTER:
        separation = 0;
        break;
    case STEREO_LEFT:
        separation = -cg_stereoSeparation.value / 2;
        break;
    case STEREO_RIGHT:
        separation = cg_stereoSeparation.value / 2;
        break;
    default:
        separation = 0;
        CG_Error("CG_DrawActive: Undefined stereoView");
    }

    VectorCopy(cg.refdef.vieworg, baseOrg);
    if (separation != 0) {
        VectorMA(cg.refdef.vieworg, -separation, cg.refdef.viewaxis[1], cg.refdef.vieworg);
    }

    cg.refdef.rdflags |= RDF_SKYBOX_PORTAL_ACTIVE;
    if (!cg_skybox.integer) {
        cg.refdef.rdflags &= ~RDF_SKYBOX_PORTAL_ACTIVE;
    }

    trap_R_RenderScene(&cg.refdef);

    if (separation != 0) {
        VectorCopy(baseOrg, cg.refdef.vieworg);
    }

    CG_DrawSavedScreenBlend();
    CG_TileClear();
    CG_Draw2D();
}
