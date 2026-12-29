// Source: uo_cgame_mp_x86.dll 0x3002e8c0..0x3002ea14
//
// CG_AddMarks — age, fade, and re-submit every active mark-poly (decal) each
// frame. Walks the circular doubly-linked active list rooted at the
// cg_activeMarkPolys sentinel: marks whose lifetime has fully elapsed are
// unlinked and returned to cg_freeMarkPolys; the rest are re-emitted to the
// render scene via trap_R_AddPolyToScene, with their vertex colors faded during
// the final duration*0.15 ms of their life.
// It is
// REJECTED: this body does no skeleton/matrix work. It is the cgame mark aging
// pass, proven by (a) gating on cg_marks.integer exactly as CG_ImpactMark
// (0x3002e520) does, (b) traversing the cg_activeMarkPolys sentinel list and
// recycling nodes onto cg_freeMarkPolys, and (c) re-emitting each mark via
// trap(CG_R_ADDPOLYTOSCENE, markShader, numVerts, verts) — the exact re-emit the
// CG_R_ADDPOLYTOSCENE enum comment records for 0x3002e8c0. The name is the
// id-Tech CG_AddMarks, adopted by proven role.
//
// Machine-code facts proven for every behavior-affecting statement:
//   3002e8c0  EAX = cg_marks.integer; if (EAX == 0) return;   [empty prologue]
//   3002e8d1  ESI = cg_activeMarkPolys.nextMark (0x30412d44)
//   3002e8d7  if (ESI == &cg_activeMarkPolys) return;            [empty list]
// Per active mark mp (= ESI):
//   3002e8f0  duration = mp->duration (+0x170)  (saved into [ESP+0x14])
//   3002e8f6  markTime = mp->markTime (+0x8)
//   3002e8f9  EBP = mp->nextMark (+0x4)  (saved BEFORE any unlink so the walk
//             survives recycling this node)
//   3002e900  expiry = markTime + duration   (32-bit ADD)
//   3002e902  cg.time = cg.time (0x304831b0)
//   3002e908  CMP cg.time, expiry ; JLE fade  => expired iff (cg.time > expiry),
//             i.e. signed `if (cg.time > markTime + duration)`.
// Expired branch (0x3002e90c):
//   3002e90c  if (mp->prevMark == NULL)   [+0x0]
//   3002e916      CG_Error("CG_FreeLocalEntity: not active"); [string 0x30077908]
//   unlink from active list:
//   3002e923  mp->prevMark->nextMark = mp->nextMark;
//   3002e930  mp->nextMark->prevMark = mp->prevMark;
//   push onto free list:
//   3002e932  mp->nextMark = cg_freeMarkPolys;
//   3002e935  cg_freeMarkPolys = mp;
//   3002e93b  goto advance (skip render)
// Fade/render branch (0x3002e940):
//   3002e940  timeLeft = expiry - cg.time   (== markTime + duration - cg.time)
//   3002e946  ST = (float)timeLeft
//   3002e94a  ST = (float)duration ; FMUL 0.15f => fadeTime = duration*0.15f
//   3002e956  FCOMP timeLeft vs fadeTime ; TEST AH,0x5 ; JP  => fade only entered
//             when (timeLeft < fadeTime); otherwise draw at full color.
//   fade (timeLeft < fadeTime), x87 stack traced to balance:
//   3002e965  fadeAlpha = Q_rint( (timeLeft * mp->colors[3] * 255.0f)
//                                 / (duration*0.15f) );  [+0x20 = alpha]
//             stored as a byte into [ESP+0x14].
//   3002e977  if (mp->alphaFade != 0)  [+0x10]
//     alphaFade set: write only the alpha byte (fadeAlpha) into every vert's
//       modulate[3] (+0x4f, stride 0x20), for i in [0, mp->numVerts).
//     alphaFade clear (0x3002e99f): modulate R/G/B of every vert by fadeAlpha:
//       modulate[0] = Q_rint(fadeAlpha * mp->colors[0]);  [+0x14 red, byte +0x4c]
//       modulate[1] = Q_rint(fadeAlpha * mp->colors[1]);  [+0x18 grn, byte +0x4d]
//       modulate[2] = Q_rint(fadeAlpha * mp->colors[2]);  [+0x1c blu, byte +0x4e]
//   Re-emit (0x3002e9e7):
//   3002e9f5  cgame_syscall(CG_R_ADDPOLYTOSCENE, mp->markShader (+0xc),
//                           mp->numVerts (+0x28), &mp->verts (+0x30));  [ADD ESP,0x10]
//   Advance (0x3002e9fe): mp = EBP; if (mp != &cg_activeMarkPolys) loop.
//
// Q_rint takes its argument in the x87 ST0 register and returns the rounded int
// in EAX; only AL (the low byte) is stored, so each modulate byte is the rounded
// color wrapped to 8 bits by the byte store. The FCOMP/TEST AH,0x5/JP idiom is
// the id-Tech `a < b` float compare (C0 set iff ST0 < ST1). All 32-bit adds are
// natural signed cg.time arithmetic.

#include "client/cgame/client_recovered.h"


/* Q3 cg_marks.c shape: the fade window is the last 15% (0x7c018) of each
 * mark's own duration. */
void CG_AddMarks(void)
{
    int j;
    markPoly_t *mp, *next;
    int t;
    int fade;

    if (!cg_marks.integer) {
        return;
    }

    mp = cg_activeMarkPolys.nextMark;
    for (; mp != &cg_activeMarkPolys; mp = next) {
        // grab next now, so if the local entity is freed we
        // still have it
        next = mp->nextMark;

        // see if it is time to completely remove it
        if (cg.time > mp->markTime + mp->duration) {
            CG_FreeMarkPoly(mp);
            continue;
        }

        // fade all marks out with time
        t = mp->markTime + mp->duration - cg.time;
        if (t < mp->duration * 0.15f) {
            fade = t * mp->colors[3] * 255.0f / (mp->duration * 0.15f);
            if (mp->alphaFade) {
                for (j = 0; j < mp->numVerts; j++) {
                    mp->verts[j].modulate[3] = fade;
                }
            } else {
                for (j = 0; j < mp->numVerts; j++) {
                    mp->verts[j].modulate[0] = mp->colors[0] * fade;
                    mp->verts[j].modulate[1] = mp->colors[1] * fade;
                    mp->verts[j].modulate[2] = mp->colors[2] * fade;
                }
            }
        }

        trap_R_AddPolyToScene(mp->markShader, mp->numVerts, mp->verts);
    }
}

