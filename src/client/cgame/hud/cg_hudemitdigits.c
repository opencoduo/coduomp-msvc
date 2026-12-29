// Source: uo_cgame_mp_x86.dll 0x30031300..0x3003150e

#include "compat/coduo_layout.h"
#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "reference_static_assert.h"

/*
 * CG_DrawPlayerHealth (0x30031300) — HUD number element of the CG_R_TEXT_PAINT emit family
 * (siblings CG_DrawSelectedPlayerHealth 0x30030f10, CG_DrawPlayerLocation 0x30031280).
 * It draws ONE per-client integer HUD value into a caller-supplied rect, EITHER as a
 * single icon shader stretched to the whole rect (icon mode, hIcon != 0) OR — when no
 * icon is supplied — as a run of bitmap digit glyphs (cgs.media.numberShaders[]) laid out
 * left-to-right, one stretch-pic per character.
 *
 * VALUE SOURCE (0x30031310..0x30031351):
 *   clientNum = cg.snap->ps.psClientNum;                                  // MOV [cg.snap+0xe0]
 *   if (clientNum == cg.clientNum) {                                 // CMP ..,[0x30459144]
 *       value = cg.snap->ps.stats[STAT_HEALTH];          // live local value (+0x128)
 *   } else {
 *       state = &bgs.clientinfo[clientNum];                      // IMUL 0x4d0; ADD 0x305e1f34
 *       if (state->infoValid == 0) return;                     // TEST/JZ -> exit
 *       value = state->health;                                  // cached remote-client health (+0x3c)
 *   }
 *   if (value < 0) value = 0;                                        // TEST EDI,EDI; JGE; XOR EDI,EDI
 * When the drawn element belongs to the local player its value is taken live from the
 * current snapshot; for any other bound client it comes from the cached per-client
 * bgs.clientinfo[] slot (and an empty slot draws nothing).
 *
 * Register-argument ABI (non-default; proven from the sole call site at 0x300322ae):
 *   ECX = hIcon      // -> EBX; icon shader handle, 0 selects digit mode
 *   EDX = color      // trap_R_SetColor(color) in icon mode (raw dword forwarded)
 * plus two cdecl stack words (caller cleans 8 = two dwords, ADD ESP,8 at 0x300322c5):
 *   arg0 = rect      // LEA ECX,[ESP+0x10] at the call site: a rectDef_t {x,y,w,h} (-> ESI)
 *   arg1 = charScale // float; per-digit advance = charScale*20, glyph height = charScale*32
 * The Q3 TA owner-draw order (rect, scale, color, shader) gives LTCG this
 * assignment; with hIcon first it passes rect in ECX instead.
 *
 * The /GS stack canary (MOV EAX,[__security_cookie] at 0x30031303, __security_check_cookie
 * 0x30061639 at both exits), the EBX/ESI/EDI/EBP save-restore, and the plain RET
 * (caller-cleaned cdecl) are i386 calling-convention details with no source meaning.
 *
 * Named CG_DrawPlayerHealth from the Mac cgame call set, and
 * trap 54/72/73 keep the honest CG_R_TEXT_PAINT / trap_R_* names like the rest of the family.
 */

/* Layout guards proving the machine-code offsets/stride this function relies on
 * (verified at 4-byte i386 pointer width). */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_54, sizeof(clientInfo_t) == 0x4d0); /* "bgs.clientinfo element stride" */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_55, offsetof(clientInfo_t, infoValid) == 0x00); /* "infoValid +0x00" */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_56, offsetof(clientInfo_t, health) == 0x3c); /* "health +0x3c" */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_57, offsetof(snapshot_t, ps.psClientNum) == 0xe0); /* "cg.snap->ps.psClientNum +0xe0" */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_58, CODUO_ARRAY_OFFSET(snapshot_t, ps.stats, STAT_HEALTH) == 0x128); /* "cg.snap->ps.stats[STAT_HEALTH] +0x128" */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_60, offsetof(rectDef_t, x) == 0x0); /* "rectDef_t.x +0x0" */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_61, offsetof(rectDef_t, y) == 0x4); /* "rectDef_t.y +0x4" */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_62, offsetof(rectDef_t, w) == 0x8); /* "rectDef_t.w +0x8" */
REFERENCE_STATIC_ASSERT(cg_hudemitdigits_63, offsetof(rectDef_t, h) == 0xc); /* "rectDef_t.h +0xc" */

/* HUD digit cell size in 640x480 units, scaled by charScale. */
#define CG_HUD_DIGIT_WIDTH  20.0f
#define CG_HUD_DIGIT_HEIGHT 32.0f
enum {
    CG_HUD_HEALTH_FIELD_WIDTH = 3
};

void CG_DrawPlayerHealth(const rectDef_t *rect, float charScale, const vec4_t color, qhandle_t hIcon)
{
    int value;

    if (cg.snap->ps.psClientNum != cg.clientNum) {
        if (!bgs.clientinfo[cg.snap->ps.psClientNum].infoValid) {
            return;
        }
        value = bgs.clientinfo[cg.snap->ps.psClientNum].health;
    } else {
        value = cg.snap->ps.stats[STAT_HEALTH];
    }
    if (value < 0) {
        value = 0;
    }

    if (hIcon) {
        trap_R_SetColor(color);
        CG_DrawPic(rect->x, rect->y, rect->w, rect->h, hIcon);
        trap_R_SetColor(NULL);
        return;
    }

    trap_R_SetColor(color);
    /* Mac CG_DrawPlayerHealth calls CG_DrawField (width 3, drawn, left-aligned); LTCG inlines it. */
    CG_DrawField(rect->x, rect->y, CG_HUD_HEALTH_FIELD_WIDTH, value, charScale * CG_HUD_DIGIT_WIDTH, charScale * CG_HUD_DIGIT_HEIGHT, qtrue, qtrue);
}

