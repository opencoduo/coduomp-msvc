// Source: uo_cgame_mp_x86.dll 0x30032da0..0x30032fd2

#include "client/cgame/client_recovered.h"
#include "math/vector_macros.h"

/*
 * CG_PlayerSplash (0x30032da0) — draw the flat "water-line" shadow decal on
 * the water surface underneath a player/vehicle entity that is standing in water.
 * There is NO matrix arithmetic here (no 3x3/4x4 FMUL/FADD
 * accumulation); the body issues cgame system calls (point-contents probes, a trace,
 * and trap_R_AddPolyToScene) and builds a screen-flat textured quad. The prior
 * caller-observed provisional name "CG_AddPlayerHeatEffect" is likewise a guess and is
 * superseded by this behavioral name. It is the water sibling of CG_PlayerShadow
 * (0x30032c20): same shadow-mode gate, but it uses the separately registered
 * `wake` material and targets a horizontal water surface instead of the ground.
 *
 * Register ABI (proven from the CG_Player caller at 0x300344df, which leaves `cent`
 * live in ESI): ESI = cent (centity_t *, an incoming register arg). No stack args;
 * the EAX result is unused by the caller. /GS-guarded (frame cookie saved from
 * __security_cookie [0x30081650] and checked by __security_check_cookie (0x30061639)
 * before RET).
 *
 * Gating global cg_shadows.integer (0x3044fdec) is the shadow-mode flag
 * (idTech cg_shadows): the whole effect is skipped when it is zero.
 *
 * Behaviour, proven step by step from the machine code:
 *   1. If shadow mode (0x3044fdec) == 0 -> nothing.                       (30032db2 TEST;JZ)
 *   2. Point-contents probe 24u BELOW the entity origin:
 *        cgame_syscall(CG_CM_POINT_CONTENTS, &{wa[0],wa[1],wa[2]-24}, 0)  (30032dbf..30032dec)
 *      Require the returned contents mask to have CONTENTS_WATER (0x20) SET, i.e. the
 *      point below the entity is in water; else nothing.                  (30032df5 TEST AL,0x20;JZ)
 *   3. Point-contents probe 32u ABOVE the entity origin:
 *        cgame_syscall(CG_CM_POINT_CONTENTS, &{wa[0],wa[1],wa[2]+32}, 0)  (30032dfd..30032e2a)
 *      Require the returned mask to have (CONTENTS_WATER|CONTENTS_SOLID = 0x21) CLEAR,
 *      i.e. the point above is open air (not underwater, not inside a brush); else
 *      nothing.                                                           (30032e33 TEST AL,0x21;JNZ)
 *      (2)+(3) together detect that the entity straddles a water surface.
 *   4. Trace 0x26 (CG_CM_BOX_TRACE) from the above-point down to the below-point to locate
 *      the exact water-surface hit:
 *        cgame_syscall(CG_CM_BOX_TRACE, &trace, &above, &below, 0, 0, 0, 0x20) (30032e3b..30032e54)
 *      If trace.fraction == 1.0 (reached the far end without a surface hit) -> nothing.
 *                                                                         (30032e5a..30032e6e)
 *   5. Build a 64x64 (+-32 in X and Y) axis-aligned HORIZONTAL quad on the surface,
 *      all four corners at the trace hit Z (trace.endpos[2], copied as a raw dword so
 *      every vertex shares the identical surface height), textured with the unit UVs
 *      (0,0)/(0,1)/(1,1)/(1,0) and colored opaque white (modulate = 0xffffffff):
 *        v0 = { ex-32, ey-32, ez }  st (0,0)
 *        v1 = { ex-32, ey+32, ez }  st (0,1)
 *        v2 = { ex+32, ey+32, ez }  st (1,1)
 *        v3 = { ex+32, ey-32, ez }  st (1,0)
 *      where (ex,ey,ez) = trace.endpos.                                   (30032e74..30032f37)
 *   6. Submit the quad:
 *        cgame_syscall(CG_R_ADDPOLYTOSCENE, cgs.media.wake, 4, verts)
 *                                                                         (30032f3e..30032fbc)
 *
 * .rdata / immediate constants (dumped exact via objdump -s -j .rdata):
 *   0x3007bdd4 = 24.0f   (below-probe Z drop)
 *   0x3007bdd0 = 32.0f   (above-probe Z rise AND the +-32 quad half-extent)
 *   0x3007bcf8 = 1.0     (double; trace.fraction "no-hit" sentinel)
 *   0x3f800000 = 1.0f    (unit texcoord)
 *   0xff bytes           (packed RGBA 0xffffffff = opaque white per vertex)
 *
 * Callee (provisional decl; reuse name only, arity/types re-derived from these bytes):
 *   cgame_syscall (indirect through [0x30085e9c]).
 *
 * The two point-contents probes use CG_CM_POINT_CONTENTS (0x24): the same id CG_Player's mark
 * pipeline (0x30035420) issues as a point-query; here it returns the CONTENTS_* mask of
 * the probed point. The trailing 0x20 handle passed to the trace matches the shape at
 * the other CG_CM_BOX_TRACE sites.
 */

void CG_PlayerSplash(centity_t *cent)
{
    vec3_t start, end;
    trace_t trace;
    int contents;
    polyVert_t verts[4];

    if (!cg_shadows.integer)
        return;

    VectorCopy(cent->lerpOrigin, end);
    end[2] -= 24.0f;

    /* If the feet are not in water, do not make a mark. */
    contents = trap_CM_PointContents(end, 0);
    if (!(contents & CONTENTS_WATER))
        return;

    VectorCopy(cent->lerpOrigin, start);
    start[2] += 32.0f;

    /* If the head is not out of the water, do not make a mark. */
    contents = trap_CM_PointContents(start, 0);
    if (contents & (CONTENTS_SOLID | CONTENTS_WATER))
        return;

    /* Trace down to find the surface. */
    trap_CM_BoxTrace(&trace, start, end, 0, 0, 0, CONTENTS_WATER);

    if (trace.fraction == 1.0)
        return;

    /* Create a mark polygon. */
    VectorCopy(trace.endpos, verts[0].xyz);
    verts[0].xyz[0] -= 32.0f;
    verts[0].xyz[1] -= 32.0f;
    verts[0].st[0] = 0;
    verts[0].st[1] = 0;
    verts[0].modulate[0] = 255;
    verts[0].modulate[1] = 255;
    verts[0].modulate[2] = 255;
    verts[0].modulate[3] = 255;

    VectorCopy(trace.endpos, verts[1].xyz);
    verts[1].xyz[0] -= 32.0f;
    verts[1].xyz[1] += 32.0f;
    verts[1].st[0] = 0;
    verts[1].st[1] = 1;
    verts[1].modulate[0] = 255;
    verts[1].modulate[1] = 255;
    verts[1].modulate[2] = 255;
    verts[1].modulate[3] = 255;

    VectorCopy(trace.endpos, verts[2].xyz);
    verts[2].xyz[0] += 32.0f;
    verts[2].xyz[1] += 32.0f;
    verts[2].st[0] = 1;
    verts[2].st[1] = 1;
    verts[2].modulate[0] = 255;
    verts[2].modulate[1] = 255;
    verts[2].modulate[2] = 255;
    verts[2].modulate[3] = 255;

    VectorCopy(trace.endpos, verts[3].xyz);
    verts[3].xyz[0] += 32.0f;
    verts[3].xyz[1] -= 32.0f;
    verts[3].st[0] = 1;
    verts[3].st[1] = 0;
    verts[3].modulate[0] = 255;
    verts[3].modulate[1] = 255;
    verts[3].modulate[2] = 255;
    verts[3].modulate[3] = 255;

    trap_R_AddPolyToScene(cgs.media.wakeMarkShader, 4, verts);
}
