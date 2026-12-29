#include "ui_runtime.h"

#include <string.h>  /* memcpy */
#include "ui_menu_globals.h"

#include <math.h>    /* sin */
#include <stddef.h>  /* NULL */

extern displayContextDef_t *DC;
void Com_Printf(const char *format, ...);

// Sources: uo_cgame_mp_x86.dll 0x30056e10..0x3005700b and
//          uo_ui_mp_x86.dll    0x40018970..0x40018b6b.
// Their normalized instruction streams are identical.
//
// It is the
// Q3 ui_shared.c menu-item painter Item_Bind_Paint (0x30056e10): it validates the
// item's committed type against the exact bind-compatible set, paints the item's
// label via Item_Text_Paint, resolves the bound key name via BindingFromName, and
// draws that key text via DC->drawText. Callees / data prove the identity:
//   0x3002b420 = Com_Printf  (the "^1Menu Error: Expecting type: ITEM_TYPE_..."
//                diagnostic string @0x3007b7b8, listing exactly the accepted types)
//   0x30050110 = LerpColor    (focused-item color pulse)
//   0x30055fc0 = Item_Text_Paint (draws the item's label)
//   0x300568a0 = BindingFromName(item->cvar, 0), returning the value text.
//
// Register ABI: the item pointer arrives in EDI (caller-observed; matches the whole
// Item_*_Paint family, e.g. the sibling Item_Slider_Paint 0x30056c80). Expressed
// here as a normal C signature.
//
// Behavior decoded from the body:
//  1. 0x30056e10: switch on item->typeValidated (+0xcc). Accept only TEXT(0),
//     EDITFIELD(4), NUMERICFIELD(9), SLIDER(0xa), YESNO(0xb), BIND(0xd),
//     UPREDITFIELD(0xf). Anything else -> Com_Printf(error) and fall through.
//     (This is Item_ValidateTypeData's accepted set, echoed in the error text.)
//  2. 0x30056e46: maxChars = item->typeData ? ((editFieldDef_t*)typeData)->maxChars
//     (+0x18) : 0. Used later as the drawText glyph limit.
//  3. 0x30056e53: if item->cvar != NULL, touch it via DC->getCVarValue(cvar)
//     (return discarded with FSTP ST0) so the linked cvar is live before drawing.
//  4. Choose the value-text color:
//     - window.flags & WINDOW_HASFOCUS (0x2) set:
//         * if this item IS the one being rebound (item == g_bindItem, 0x30134d38):
//             from = {0.8, 0, 0, 0.8}  (the "press a key" red highlight)
//         * else:
//             from = 0.8 * parent->focusColor per component (0.8f @ 0x3007bdf0)
//         then t = (sin(realTime/75) + 1.0) * 0.5 (1.0 @ 0x3007bce0, 0.5 @ 0x3007bce8;
//         realTime/75 is the signed magic-number division 0x1b4e81b5 + SAR 3 of
//         DC->realTime, +0xec) and LerpColor(color, to=parent->focusColor,
//         from, t) writes the clamped pulse into color.
//     - else (unfocused): color = item->window.foreColor (+0x74).
//  5. If item->text != NULL: Item_Text_Paint(item) draws the label, then draw the
//     value text at x = textRect.x + textRect.w + 8.0 (8.0f @ 0x3007be08); the value
//     string is BindingFromName(item->cvar, 0).
//     If item->text == NULL: draw the literal "FIXME" (0x3007b540) at x = textRect.x
//     (no label, no +width offset). Either way:
//       DC->drawText(x, textRect.y, adjust=item->font, scale=item->textscale,
//                      color, text, style=0, limit=maxChars, font=item->textStyle).
//
// The "FIXME" placeholder in the no-text branch is a genuine artifact of the
// ORIGINAL ui_shared.c source (a bind item with no label had no value text wired
// up), preserved here as it appears in the machine code.

/* BindingFromName's result buffer (0x30168f80), drawn directly. */
extern char g_nameBind1[];

#define BIND_PULSE_DIVISOR 75
#define BIND_VALUE_TEXT_OFFSET 8

/* Q3 ui_shared.c Item_Bind_Paint; the pulse is (sin(t) + 1) * 0.5. */
void Item_Bind_Paint(itemDef_t *item)
{
    vec4_t newColor, lowLight;
    float value;
    int maxChars = 0;
    menuDef_t *parent = item->parent;
    editFieldDef_t *editPtr = Item_GetEditFieldDef(item);

    if (editPtr) {
        maxChars = editPtr->maxPaintChars;
    }

    value = (item->cvar) ? DC->getCVarValue(item->cvar) : 0;

    if (item->window.flags & WINDOW_HASFOCUS) {
        if (g_bindItem == item) {
            lowLight[0] = 0.8f;
            lowLight[1] = 0.0f;
            lowLight[2] = 0.0f;
            lowLight[3] = 0.8f;
        } else {
            lowLight[0] = parent->focusColor[0] * 0.8f;
            lowLight[1] = parent->focusColor[1] * 0.8f;
            lowLight[2] = parent->focusColor[2] * 0.8f;
            lowLight[3] = parent->focusColor[3] * 0.8f;
        }
        LerpColor(parent->focusColor, lowLight, newColor, ((float)sin(DC->realTime / BIND_PULSE_DIVISOR) + 1.0f) * 0.5f);
    } else {
        memcpy(&newColor, &item->window.foreColor, sizeof(vec4_t));
    }

    if (item->text) {
        Item_Text_Paint(item);
        BindingFromName(item->cvar, qfalse);
        DC->drawText(item->textRect.w + item->textRect.x + BIND_VALUE_TEXT_OFFSET, item->textRect.y, item->font,
                     item->textscale, newColor, g_nameBind1, 0, maxChars, item->textStyle);
    } else {
        DC->drawText(item->textRect.x, item->textRect.y, item->font, item->textscale, newColor, "FIXME", 0,
                     maxChars, item->textStyle);
    }
}
