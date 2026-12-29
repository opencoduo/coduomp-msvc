// Sources: uo_cgame_mp_x86.dll 0x30057020..0x30057210 and
//          uo_ui_mp_x86.dll    0x40018b80..0x40018d70.
// Their normalized instruction streams are identical.
//
// Item_Bind_HandleKey — the ui_shared.c key/mouse handler for an ITEM_TYPE_BIND
// control (a "press a key to bind this action" row). Two phases:
//
//   1. Arm: if the mouse cursor (DC->cursorx/cursory, +0xf4/+0xf8) is inside the
//      item's window.rect and the UI is not already capturing (g_waitingForKey == 0),
//      then a *down* press of K_MOUSE1 (0xc8) or K_ENTER (0xd) arms capture —
//      g_waitingForKey = 1 and g_bindItem = item (0x30134d38) — and returns qtrue.
//      A non-arming key inside the rect still returns qtrue (the item consumed it).
//
//   2. Reassign: once armed (g_waitingForKey != 0 and g_bindItem != NULL), the next
//      non-character key press (K_CHAR_FLAG 0x400 is ignored) is applied to the
//      g_bindings[] row named by the current item->cvar (+0x118), located with
//      BindingIDFromName(command):
//        - K_ESCAPE (0x1b): cancel — clear g_waitingForKey, return qtrue.
//        - key 0x60 (the console/grave key): ignored — return qtrue.
//        - K_BACKSPACE (0x7f): clear the binding. Machine code routes this by
//          setting the working key to -1 (only when the command already has a row)
//          and falling into the common finalize path, whose key == -1 branch unbinds
//          both keys of that row via DC->setBinding(oldKey, "").
//        - any other key: first strip this key from every *other* g_bindings[] row
//          (so a key is bound to at most one command), then place it into the target
//          row's bind1 (or bind2 if bind1 is taken; if both are taken it replaces
//          them, unbinding the displaced keys via setBinding("")).
//      All reassign paths finish with Controls_SetConfig() (write the table back +
//      "in_restart") and clear g_waitingForKey, then return qtrue.
//
// The function always returns qtrue (EAX == 1 on every RET).
//
// Identity is proven
// by (1) DC (0x30134d2c) driving cursorx/cursory + setBinding, (2) the g_bindings[]
// table (0x3008adc8 = &g_bindings[0].bind1) rewritten by index, (3) BindingIDFromName
// / Controls_SetConfig callees, and (4) the g_waitingForKey/g_bindItem capture pair.
// This is exactly Q3 ui_shared.c Item_Bind_HandleKey.
//
// 0x30074a0c is the empty string "" (dumped: objdump .rdata -> a zero-length C
// string at 0x30074a0c); setBinding(key, "") is the engine's "unbind this key" call.
//
// ABI (recorded, not modeled as attributes): item arrives in EDX, key in EAX
// (immediately copied to EBX), down in ECX — a fastcall-ish/inlined-callsite shape.
// BindingIDFromName takes its command in EDI (register arg), matching its own
// recovered ABI. Callee-saved EBX/ESI/EDI pushed/popped; returns qboolean in EAX.
// Modeled as normal C parameters until an i386 Windows build needs explicit
// calling-convention attributes.

#include "ui_runtime.h"

#include "ui_menu_globals.h"

extern displayContextDef_t *DC;

enum {
    BIND_KEY_ENTER = 13,
    BIND_KEY_ESCAPE = 27,
    BIND_KEY_CONSOLE = 96,
    BIND_KEY_BACKSPACE = 127,
    BIND_KEY_MOUSE1 = 200,
    BIND_KEY_CHARACTER_FLAG = 0x400
};


#define BIND_KEY_UNBOUND -1

/* Q3 ui_shared.c Item_Bind_HandleKey; backspace forces the unbind key into
 * the common finalize path, and g_bindItem is not cleared there. */
qboolean Item_Bind_HandleKey(itemDef_t *item, int32_t key, qboolean down)
{
    int id;
    int i;

    if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) && !g_waitingForKey) {
        if (down && (key == BIND_KEY_MOUSE1 || key == BIND_KEY_ENTER)) {
            g_bindItem = item;
            g_waitingForKey = qtrue;
        }
        return qtrue;
    } else {
        if (!g_waitingForKey || g_bindItem == NULL) {
            return qtrue;
        }

        if (key & BIND_KEY_CHARACTER_FLAG) {
            return qtrue;
        }

        switch (key) {
        case BIND_KEY_ESCAPE:
            g_waitingForKey = qfalse;
            return qtrue;

        case BIND_KEY_BACKSPACE:
            id = BindingIDFromName(item->cvar);
            if (id != BIND_KEY_UNBOUND) {
                key = BIND_KEY_UNBOUND;
            }
            break;

        case BIND_KEY_CONSOLE:
            return qtrue;
        }
    }

    if (key != BIND_KEY_UNBOUND) {
        for (i = 0; i < CONTROL_BINDING_COUNT; i++) {
            if (g_bindings[i].bind2 == key) {
                g_bindings[i].bind2 = BIND_KEY_UNBOUND;
            }

            if (g_bindings[i].bind1 == key) {
                g_bindings[i].bind1 = g_bindings[i].bind2;
                g_bindings[i].bind2 = BIND_KEY_UNBOUND;
            }
        }
    }

    id = BindingIDFromName(item->cvar);

    if (id != BIND_KEY_UNBOUND) {
        if (key == BIND_KEY_UNBOUND) {
            if (g_bindings[id].bind1 != BIND_KEY_UNBOUND) {
                DC->setBinding(g_bindings[id].bind1, "");
                g_bindings[id].bind1 = BIND_KEY_UNBOUND;
            }
            if (g_bindings[id].bind2 != BIND_KEY_UNBOUND) {
                DC->setBinding(g_bindings[id].bind2, "");
                g_bindings[id].bind2 = BIND_KEY_UNBOUND;
            }
        } else if (g_bindings[id].bind1 == BIND_KEY_UNBOUND) {
            g_bindings[id].bind1 = key;
        } else if (g_bindings[id].bind1 != key && g_bindings[id].bind2 == BIND_KEY_UNBOUND) {
            g_bindings[id].bind2 = key;
        } else {
            DC->setBinding(g_bindings[id].bind1, "");
            DC->setBinding(g_bindings[id].bind2, "");
            g_bindings[id].bind1 = key;
            g_bindings[id].bind2 = BIND_KEY_UNBOUND;
        }
    }

    Controls_SetConfig();
    g_waitingForKey = qfalse;

    return qtrue;
}
