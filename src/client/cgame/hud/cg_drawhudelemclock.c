// Source: uo_cgame_mp_x86.dll 0x3002a000..0x3002a1c4

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "reference_static_assert.h"

#define CG_CLOCK_NEEDLE_SUFFIX "Needle"

#define CG_CLOCK_NEEDLE_SUFFIX_LENGTH \
    (sizeof(CG_CLOCK_NEEDLE_SUFFIX) - 1u)
#define CG_CLOCK_BASE_NAME_CAPACITY \
    (MAX_QPATH - CG_CLOCK_NEEDLE_SUFFIX_LENGTH)

REFERENCE_STATIC_ASSERT(cg_drawhudelemclock_18, MAX_QPATH > CG_CLOCK_NEEDLE_SUFFIX_LENGTH); /* "clock shader path cannot hold its Needle suffix" */

/*
 * CG_DrawHudElemClock (0x3002a000) — render a CLOCK / analog-timer HUD element:
 * a static clock-face shader plus a rotating "Needle" hand whose angle encodes
 * the element's remaining/elapsed time. This is the type-{8,9} branch of
 * CG_DrawSingleHudElem's draw dispatcher (0x3002a310); its sibling the type-3 branch
 * is CG_DrawHudElemShader (0x3002a1d0), which this function mirrors closely.
 *
 * The behavior is proven: it looks up a shader config-string by
 * elem->materialIndex, registers that name as the clock face AND the same name
 * with the literal suffix "Needle" appended as the hand, converts the element's
 * timer value into a rotation angle, then draws the face with CG_DrawPic and the
 * hand with CG_DrawRotatedPic. The name is anchored by the same-module PPC
 * cgame_mp.dll bank (CG_DrawHudElemClock) and matches the existing provisional
 * decl in client_recovered.h. The "Needle" data string at 0x300777d0
 * ("Needle\0", via objdump -s -j .rdata) is the decisive tell.
 *
 * ABI (__usercall, proven at the sole call site 0x3002a3a7 in CG_DrawSingleHudElem):
 *   ECX = cgAlignedDrawItem *item   (saved to ESI: 3002a01a MOV ESI,ECX)
 *   EDX = hudElem_t *elem           (saved to EBX: 3002a012 MOV EBX,EDX)
 * Plain RET, caller-cleaned. The prologue snapshots the /GS __security_cookie
 * (0x30081650) into the frame top and the epilogue verifies it via
 * __security_check_cookie (0x30061639) — a compiler artifact, plain C here.
 *
 * The interpolation helpers are __usercall(EAX=node, ESI=owner). Here node=elem
 * and owner=item, exactly as in CG_DrawHudElemShader:
 * CG_HudElemShaderWidth lerps the elem width track (+0x30/+0x3c) and its
 * sibling CG_HudElemShaderHeight lerps the height track (+0x34/+0x40); a zero
 * endpoint falls back to item->fontHeight (+0x28). See
 * src/client/cgame/hud/cg_hudelemshaderwidth.c and
 * src/client/cgame/hud/cg_hudelemshaderheight.c.
 */

/* The two size interpolators are __usercall(EAX=node, ESI=owner). At this call
 * site those registers carry a hud element and draw item. Their shared
 * declarations use the provisional offset-view tags in client_recovered.h;
 * casts at the calls document this caller's concrete views. */

/* Provenance for the item fields read here (char* members => guard to 32-bit ABI). */
REFERENCE_STATIC_ASSERT(cg_drawhudelemclock_61, offsetof(cgAlignedDrawItem, x) == 0x00); /* "item.x @ +0x00" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemclock_62, offsetof(cgAlignedDrawItem, y) == 0x04); /* "item.y @ +0x04" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemclock_63, offsetof(cgAlignedDrawItem, height) == 0x0c); /* "item.height @ +0x0c" */
#if defined(__SIZEOF_POINTER__) && __SIZEOF_POINTER__ == 4
REFERENCE_STATIC_ASSERT(cg_drawhudelemclock_65, offsetof(cgAlignedDrawItem, fontHeight) == 0x28); /* "item.fontHeight @ +0x28" */
REFERENCE_STATIC_ASSERT(cg_drawhudelemclock_67, offsetof(cgAlignedDrawItem, color) == 0x30); /* "item.color @ +0x30" */
#endif

#define CG_CLOCK_SHADER_SORT    5
/* Degrees per millisecond when no period is set: one revolution per minute. */
#define CG_CLOCK_DEFAULT_RATE   (360.0f / 60000.0f)

void CG_DrawHudElemClock(hudElem_t *elem, cgAlignedDrawItem *item)
{
    char shaderName[MAX_QPATH];
    qhandle_t hFace;
    qhandle_t hNeedle;
    int time;
    float angle;
    float w;
    float h;
    float y;

    if (!CG_ServerShaderName(elem->materialIndex, shaderName, CG_CLOCK_BASE_NAME_CAPACITY)) {
        return;
    }
    hFace = trap_R_RegisterShaderNoMip(shaderName, CG_CLOCK_SHADER_SORT);
    strcat(shaderName, CG_CLOCK_NEEDLE_SUFFIX);
    hNeedle = trap_R_RegisterShaderNoMip(shaderName, CG_CLOCK_SHADER_SORT);

    time = CG_GetHudElemTime(elem);
    /* Both arms call the inlined AngleNormalize360, as the Mac twin does; MSVC
     * folds the default rate into its 65536/360 product (0x3002a0ee). */
    if (elem->rotationPeriodMs) {
        angle = AngleNormalize360((float)time * 360.0f / (float)elem->rotationPeriodMs);
    } else {
        angle = AngleNormalize360((float)time * CG_CLOCK_DEFAULT_RATE);
    }

    /* Mac CG_DrawHudElemClock calls CG_HudElemAlignY (0x30029f30) after the
     * two size helpers; LTCG inlines it here. */
    w = CG_HudElemShaderWidth(elem, item);
    h = CG_HudElemShaderHeight(elem, item);
    y = CG_HudElemAlignY(elem, item, h);

    trap_R_SetColor(item->color);
    CG_DrawPic(item->x, y, w, h, hFace);
    CG_DrawRotatedPic(item->x, y, w, h, angle, hNeedle);
    trap_R_SetColor(NULL);
}
