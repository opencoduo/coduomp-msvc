// Source: uo_cgame_mp_x86.dll 0x30031e20..0x30031f6d

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>

/*
 * CG_DrawTankBarrel — the world-tag member of the
 * 0x30031cb0..0x30032042 HUD-tag draw family. Where the fixed-rect siblings
 * (CG_DrawJeepBody 0x30031cb0 / CG_DrawTankBody 0x30031d50 /
 * CG_DrawTankPositionStatus 0x30031f70) draw a tag quad at a rect corner, this one
 * draws a turret icon at the currently-processed vehicle entity's *world*
 * "tag_turret" bone position: it resolves the DObj bone world matrix, projects the
 * tag matrix to Euler angles, and submits a rotated icon quad via the trap-0x4c draw.
 *
 * There is no item lookup, no type validation, and no item struct
 * access anywhere in the body; the function gates on the SAME predicted-player
 * entityStateFlags bits and the SAME entity->currentState.eType == 12 (ET_VEHICLE) / stateFilter
 * gates as its proven HUD-tag-draw siblings, then does DObj tag resolution + 2D
 * projection + a trap-0x4c rotated-quad draw. It is byte-structurally the world-tag
 * cousin of those siblings. The Mac CG_DrawTankBarrel performs the corresponding
 * DObj world-tag, matrix-to-angles, color, and rotated-quad sequence, resolving
 * the source name.
 *
 * ---- Register / stack ABI (frame base E = ESP after `SUB ESP,0x58`; retaddr at E+0x58) ----
 *   EDI = rect, a float[4] {x,y,w,h}  (register argument; read at [EDI], [EDI+4],
 *         [EDI+8], [EDI+0xc]; never loaded from a stack slot in this body).
 *   ECX = stateFilter to match (register argument). When 0 the stateFilter compare
 *         is skipped (TEST ECX,ECX; JZ 0x30031e6b).
 *   [E+0x5c] = arg0 = hShader  (forwarded as the last arg of the trap-0x4c draw)
 *   [E+0x60] = arg1 = color    (const float rgba[4]; passed to trap_R_SetColor)
 * ESI holds the entity pointer across the body (PUSH ESI at 0x30031e3e / POP ESI at
 * 0x30031f68); EBX holds the DObj handle (PUSH EBX at 0x30031e6d / POP EBX at
 * 0x30031f67). Non-cleaned callee argument pushes (AngleSubtract's two dwords, the
 * trap-0x48 arg, the five trap-0x4c args, and the final trap-0x48 pair) are all
 * folded into the single `ADD ESP,0x28` at 0x30031f64 before the register restores.
 *
 * ---- Gates (each failure exits via the shared epilogue) ----
 *   0x30031e28  TEST flags,0x100000 ; JZ  end   -> EF_IN_VEHICLE must be set
 *   0x30031e33  TEST flags,0x400000 ; JNZ end   -> EF_VEHICLE_ALLOW_WEAPON must be clear
 *   0x30031e51  CMP  entity->currentState.eType,0xc ; JNZ    -> eType == 12 (ET_VEHICLE)
 *   0x30031e5b  TEST ECX,ECX ; JZ  ; CMP entity->currentState.stateFilter,ECX ; JNZ
 *                                              -> filter==0 || entity->currentState.stateFilter==filter
 *   0x30031e7f  TEST EBX,EBX ; JZ            -> DObj handle (trap 0xa5) must be nonzero
 *   0x30031ea2  TEST EAX,EAX ; JZ           -> tag world-matrix lookup must succeed
 *
 * entity = &cg_entities[cg.predictedPlayerState.viewLockedEntityNum] via IMUL 0x288 + base 0x3048c6e0
 * (cg_entities modeled through the existing centity_t view of that base array).
 *
 * ---- slidX float chain (0x30031ecc..0x30031ee5), the shared HUD slide idiom ----
 *   FLD cg_hudCompassSize.value(0x3048c4a8); FSUB 1.0f(0x3007bce0);
 *   FMUL 112.0f(0x3007c1e0); FADD rect[0]([EDI]) -> slidX (stored at E+0x8).
 *
 * ---- corner-offset quad (0x30031ee9..0x30031f30) ----
 * A four-corner {x,y} offset table for the icon quad, built from rect[2] (w) and
 * rect[3] (h) with the .rdata scale constants 0.5f(0x3007bce8), 0.25f(0x3007be58),
 * 0.75f(0x3007be38). The FPU stack is reused so each of the four corners repeats the
 * two half/quarter offsets:
 *   c[0] = -(w*0.5f)   c[1] =  (h*0.25f)     (FST +0x2c / MOV +0x48 <- +0x14; FSTP +0x34)
 *   c[2] = -(w*0.5f)   c[3] = -(h*0.75f)     (FSTP +0x30; FST +0x38)
 *   c[4] =  (w*0.5f)   c[5] = -(h*0.75f)     (FSTP +0x3c; FSTP +0x40)
 *   c[6] =  (w*0.5f)   c[7] =  (h*0.25f)     (FSTP +0x44; +0x34 already holds h*0.25f)
 * The buffer's base (E+0x18) is handed to the draw callee via LEA EDX,[ESP+0x40].
 *
 * ---- draw sequence ----
 *   0x30031f34  trap_R_SetColor(color)                         (via wrapper 0x3003e0d0)
 *   0x30031f55  CG_DrawRotatedQuadPic(&corners, slidX, rect[1],
 *                    cg_turretTagShaderParams, angleResult, hShader)   (trap 0x4c)
 *   0x30031f5e  trap_R_SetColor(NULL)                          (reset draw color)
 */

/* eType value that enables the HUD entity tag: ET_VEHICLE (12), proven by the
 * CMP [entity+0x4],0xc gate and shared with the tag-family siblings. */
enum { CG_TAG_ENTITY_ETYPE = 12 };

#define CG_TANKBARREL_SLIDE 112.0f

/* NOT_FROM_ORIGINAL_SOURCE: layout carrier for the unidentified, unreferenced
 * .rdata dword 0x30071a38 (value 0xb8) before cg_turretTagShaderParams. It puts
 * the turret table at 4 mod 8, so the 8-aligned cg_scoreboardColumns keeps
 * retail's 4-byte gap at 0x30071a5c: the column loops fold
 * cg_scoreboardColumns-0xc into a displacement that lands 0x18 into the turret
 * table (0x30036e22, 0x300373ea). */
const int cgame_compat_rdata_30071a38 = 0xb8;
/* Source: uo_cgame_mp_x86.dll 0x30071a3c..0x30071a5c (.rdata); refs=1; first=0x30031f4a.
 * Example: 30031f4a   68 3c 1a 07 30               PUSH 0x30071a3c
 * Bytes (little-endian): 3f800000 3f800000 3f800000 00000000 00000000 00000000
 * 00000000 3f800000 = four texture-coordinate pairs {{1,1},{1,0},{0,0},{0,1}}.
 * CG_DrawTankBarrel hands the table to the trap-0x4c draw callee at 0x3001ccf0;
 * original RE_DrawQuadPic copies all four pairs at 0x004f0468..0x004f04cb. The
 * dword at 0x30071a5c is alignment padding before the next datum at 0x30071a60.
 */
const float cg_turretTagShaderParams[8] = {
    1.0f, 1.0f,
    1.0f, 0.0f,
    0.0f, 0.0f,
    0.0f, 1.0f
};
REFERENCE_STATIC_ASSERT(globals_269, sizeof(cg_turretTagShaderParams) == sizeof(vec2_t) * 4u); /* "turret tag must provide one texture coordinate per vertex" */
void CG_DrawTankBarrel(const rectDef_t *rect, int32_t stateFilter, int32_t hShader, const float *color)
{
    centity_t *cent;
    DObj *dobj;
    DObjSkelMat tagMatrix;
    vec3_t tagAngles;
    float yaw;
    float x;
    float halfW;
    float quarterH;
    float corners[8];

    if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)) {
        return;
    }
    if (cg.predictedPlayerState.entityStateFlags & EF_VEHICLE_ALLOW_WEAPON) {
        return;
    }
    cent = &cg_entities[cg.predictedPlayerState.viewLockedEntityNum];
    if (cent->currentState.eType != CG_TAG_ENTITY_ETYPE) {
        return;
    }
    if (stateFilter && cent->currentState.stateFilter != stateFilter) {
        return;
    }
    dobj = trap_GetDObj(cent->currentState.number);
    if (!dobj) {
        return;
    }
    CG_CalcEntityLerpPositions(cent);
    if (!CG_DObjGetWorldTagMatrix(cent, dobj, cg_vehicleTurretTagName, &tagMatrix)) {
        return;
    }
    Axis4ToAngles(&tagMatrix, tagAngles);
    yaw = AngleSubtract(cg.refdefViewAngles[1], tagAngles[1]);
    x = (cg_hudCompassSize.value - 1.0f) * CG_TANKBARREL_SLIDE + rect->x;

    halfW = rect->w * 0.5f;
    corners[0] = -halfW;
    /* 0x30031f03: quarterH gets its own frame slot; corners[7] is copied
     * from it through an integer register. */
    quarterH = rect->h * 0.25f;
    corners[1] = quarterH;
    corners[2] = -halfW;
    corners[3] = -(rect->h * 0.75f);
    corners[4] = halfW;
    corners[5] = -(rect->h * 0.75f);
    corners[6] = halfW;
    corners[7] = quarterH;

    trap_R_SetColor(color);
    CG_DrawRotatedQuadPic(corners, x, rect->y, cg_turretTagShaderParams, yaw, hShader);
    trap_R_SetColor(NULL);
}
