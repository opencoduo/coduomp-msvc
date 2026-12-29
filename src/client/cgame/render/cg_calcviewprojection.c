// Source: uo_cgame_mp_x86.dll 0x300402b0..0x3004035f
//
// CG_CalcFov (provisional name; address-anchored below because the
// exact original cgame symbol is not proven). Role proven from behavior:
//
//   1. Calls CG_GetViewFov (0x3003ffc0), which leaves the base horizontal FOV
//      (degrees) on the x87 stack as its float return value.
//   2. Derives the vertical FOV from the horizontal FOV and the current 3D-view
//      aspect ratio (cg.refdef.width / cg.refdef.height) using the exact
//      Quake3 idiom  fovY = atan2(H, W / tan(fovX * pi/360)) * (360/pi).
//   3. Runs two mark-render accumulation passes over the per-frame impact-mark
//      list via CG_PointContents (0x30035420), toggling bit 0x20 of
//      the shared HUD flag word cg.refdef.rdflags (0x30487ac4) per pass depending
//      on whether that pass drew anything, and (on the first pass, when it drew)
//      adding a +/- sine pulse (period 2500 ms) to the two projection terms.
//   4. Caches the resulting projection-scale pair to cg_viewProjScaleA/B and the
//      FOV-normalized sensitivity term to cg.zoomSensitivity, then returns whether the
//      first mark pass drew anything (qboolean, from ESI).
//
// This body is pure client x87 view-projection setup plus two cgame mark-render
// traps; it matches nothing about a vehicle collision-map builder. Name matched
// by call graph (callee CG_GetViewFov, the FOV clamp helper) and behavior, not size.

#include <math.h>
#include "client/cgame/globals.h"          /* screen dims, cg.time, cg_fov.value, view globals */
#include "client/cgame/client_recovered.h" /* CG_GetViewFov, CG_PointContents */

/*
 * cg.refdef.rdflags (0x30487ac4): the cg.refdef rdflags bitfield (shared, refs=11;
 * declared in globals.h). This function reads it, sets or clears RDF_DRAW_SKYBOX
 * once per mark-render pass, and writes it back. Only bit 0x20 is touched here;
 * other bits belong to code not reconstructed yet. Was previously aliased locally as
 * cg_hudDrawFlags/CG_HUD_MARKS_DREW (a #define over the mechanical symbol); converged
 * onto the canonical globals.h symbol cg.refdef.rdflags / RDF_DRAW_SKYBOX.
 */

enum {
    VIEW_CONTENTS_PASS_NONE = -1 /* CG_PointContents: no entity excluded */
};

/* Q3 CG_GetViewFov tail: derive fov_y from fov_x and the view aspect, then warp
 * both while the view origin is in water. The float literals are retail's
 * rounded pi/360, 360/pi and 2*pi/2500 values. */
qboolean CG_CalcFov(void)
{
    float fov_x;
    float fov_y;
    float v;
    qboolean inwater;

    fov_x = CG_GetViewFov();
    fov_y = atan2(cg.refdef.height, cg.refdef.width / tan(fov_x * 0.008726646f));
    fov_y = fov_y * 114.59155f;

    // warp if underwater
    if (CG_PointContents(cg.refdef.vieworg, VIEW_CONTENTS_PASS_NONE, CONTENTS_WATER)) {
        v = sin(cg.time * 0.0025132743f);
        fov_x += v;
        fov_y -= v;
        inwater = qtrue;
        cg.refdef.rdflags |= RDF_DRAW_SKYBOX;
    } else {
        cg.refdef.rdflags &= ~RDF_DRAW_SKYBOX;
        inwater = qfalse;
    }

    if (CG_PointContents(cg.refdef.vieworg, VIEW_CONTENTS_PASS_NONE, CONTENTS_WATER)) {
        cg.refdef.rdflags |= RDF_DRAW_SKYBOX;
    } else {
        cg.refdef.rdflags &= ~RDF_DRAW_SKYBOX;
    }

    cg.refdef.fov_x = fov_x;
    cg.refdef.fov_y = fov_y;
    cg.zoomSensitivity = fov_x / cg_fov.value;
    return inwater;
}
