#include "ui_runtime.h"

#include "ui_menu_globals.h"
#include "ui_listbox_binding.h"

#include <stdint.h>

extern displayContextDef_t *DC;

// Sources: uo_cgame_mp_x86.dll 0x30053490..0x300539da and
//          uo_ui_mp_x86.dll    0x40014fe0..0x40015531.
// The operation graphs are identical after rebasing, except that UI
// additionally calls UI_SyncServerListSelection before Item_ListBox_MaxScroll
// (absent from cgame).
//
// Item_ListBox_HandleKey — Q3 ui_shared.c shape (if-chains on the key) with
// UO's mouse-wheel keys, vertical selection through item->cursorPos, and a
// selecting Home/End.
//
// ABI: item is in ECX, key in EAX, and force is the sole stack argument.

enum {
    LISTBOX_DOUBLE_CLICK_DELAY = 300
};

qboolean Item_ListBox_HandleKey(itemDef_t *item, int32_t key, qboolean force)
{
    listBoxDef_t *listPtr = Item_GetListBoxDef(item);
    int count = DC->feederCount(item->special);
    int max, viewmax;

    if (!listPtr) {
        return qfalse;
    }

    if (force || (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory) &&
                  (item->window.flags & WINDOW_HASFOCUS))) {
        MENU_LISTBOX_SYNC_SELECTION(item);
        max = Item_ListBox_MaxScroll(item);
        if (item->window.flags & WINDOW_HORIZONTAL) {
            viewmax = (item->window.rect.w / listPtr->elementWidth);
            if (key == K_LEFTARROW || key == K_KP_LEFTARROW) {
                if (!listPtr->notselectable) {
                    listPtr->cursorPos--;
                    if (listPtr->cursorPos < 0) {
                        listPtr->cursorPos = 0;
                    }
                    if (listPtr->cursorPos < listPtr->startPos) {
                        listPtr->startPos = listPtr->cursorPos;
                    }
                    if (listPtr->cursorPos >= listPtr->startPos + viewmax) {
                        listPtr->startPos = listPtr->cursorPos - viewmax + 1;
                    }
                    item->cursorPos = listPtr->cursorPos;
                    DC->feederSelection(item->special, item->cursorPos);
                } else {
                    listPtr->startPos--;
                    if (listPtr->startPos < 0) {
                        listPtr->startPos = 0;
                    }
                }
                return qtrue;
            }
            if (key == K_RIGHTARROW || key == K_KP_RIGHTARROW) {
                if (!listPtr->notselectable) {
                    listPtr->cursorPos++;
                    if (listPtr->cursorPos < listPtr->startPos) {
                        listPtr->startPos = listPtr->cursorPos;
                    }
                    if (listPtr->cursorPos >= count) {
                        listPtr->cursorPos = count - 1;
                    }
                    if (listPtr->cursorPos >= listPtr->startPos + viewmax) {
                        listPtr->startPos = listPtr->cursorPos - viewmax + 1;
                    }
                    item->cursorPos = listPtr->cursorPos;
                    DC->feederSelection(item->special, item->cursorPos);
                } else {
                    listPtr->startPos++;
                    if (listPtr->startPos >= count) {
                        listPtr->startPos = count - 1;
                    }
                }
                return qtrue;
            }
        } else {
            viewmax = (item->window.rect.h / listPtr->elementHeight);
            if (key == K_UPARROW || key == K_KP_UPARROW || key == K_MWHEELUP) {
                if (!listPtr->notselectable) {
                    item->cursorPos--;
                    if (item->cursorPos < 0) {
                        item->cursorPos = 0;
                    }
                    if (item->cursorPos < listPtr->startPos) {
                        listPtr->startPos = item->cursorPos;
                    }
                    if (item->cursorPos >= listPtr->startPos + viewmax) {
                        listPtr->startPos = item->cursorPos - viewmax + 1;
                    }
                    DC->feederSelection(item->special, item->cursorPos);
                } else {
                    listPtr->startPos--;
                    if (listPtr->startPos < 0) {
                        listPtr->startPos = 0;
                    }
                }
                return qtrue;
            }
            if (key == K_DOWNARROW || key == K_KP_DOWNARROW || key == K_MWHEELDOWN) {
                if (!listPtr->notselectable) {
                    item->cursorPos++;
                    if (item->cursorPos < listPtr->startPos) {
                        listPtr->startPos = item->cursorPos;
                    }
                    if (item->cursorPos >= count) {
                        item->cursorPos = count - 1;
                    }
                    if (item->cursorPos >= listPtr->startPos + viewmax) {
                        listPtr->startPos = item->cursorPos - viewmax + 1;
                    }
                    DC->feederSelection(item->special, item->cursorPos);
                } else {
                    listPtr->startPos++;
                    if (listPtr->startPos > max) {
                        listPtr->startPos = max;
                    }
                }
                return qtrue;
            }
        }
        // mouse hit
        if (key == K_MOUSE1 || key == K_MOUSE2) {
            if (item->window.flags & WINDOW_LB_LEFTARROW) {
                listPtr->startPos--;
                if (listPtr->startPos < 0) {
                    listPtr->startPos = 0;
                }
            } else if (item->window.flags & WINDOW_LB_RIGHTARROW) {
                // one down
                listPtr->startPos++;
                if (listPtr->startPos > max) {
                    listPtr->startPos = max;
                }
            } else if (item->window.flags & WINDOW_LB_PGUP) {
                // page up
                listPtr->startPos -= viewmax;
                if (listPtr->startPos < 0) {
                    listPtr->startPos = 0;
                }
            } else if (item->window.flags & WINDOW_LB_PGDN) {
                // page down
                listPtr->startPos += viewmax;
                if (listPtr->startPos > max) {
                    listPtr->startPos = max;
                }
            } else if (item->window.flags & WINDOW_LB_THUMB) {
                // Display_SetCaptureItem(item);
            } else {
                // select an item
                if (DC->realTime < lastListBoxClickTime && listPtr->doubleClick &&
                    item->cursorPos == listPtr->cursorPos) {
                    Item_RunScript(item, listPtr->doubleClick);
                }
                lastListBoxClickTime = DC->realTime + LISTBOX_DOUBLE_CLICK_DELAY;
                if (item->cursorPos != listPtr->cursorPos) {
                    /* listPtr->cursorPos is read at each use: retail loads it
                     * after the click-time store into EDX and copies it to
                     * ESI across the feederCount call. */
                    if (listPtr->cursorPos < DC->feederCount(item->special)) {
                        item->cursorPos = listPtr->cursorPos;
                    }
                    DC->feederSelection(item->special, item->cursorPos);
                }
            }
            return qtrue;
        }
        if (key == K_HOME || key == K_KP_HOME) {
            // home
            if (!listPtr->notselectable) {
                item->cursorPos = 0;
                listPtr->cursorPos = 0;
                listPtr->startPos = 0;
                DC->feederSelection(item->special, item->cursorPos);
            } else {
                listPtr->startPos = 0;
            }
            return qtrue;
        }
        if (key == K_END || key == K_KP_END) {
            // end
            if (!listPtr->notselectable) {
                item->cursorPos = count - 1;
                listPtr->cursorPos = count - 1;
                if (item->cursorPos >= listPtr->startPos + viewmax) {
                    listPtr->startPos = item->cursorPos - viewmax + 1;
                }
                DC->feederSelection(item->special, item->cursorPos);
            } else {
                listPtr->startPos = max;
            }
            return qtrue;
        }
        if (key == K_PGUP || key == K_KP_PGUP) {
            // page up
            if (!listPtr->notselectable) {
                listPtr->cursorPos -= viewmax;
                if (listPtr->cursorPos < 0) {
                    listPtr->cursorPos = 0;
                }
                if (listPtr->cursorPos < listPtr->startPos) {
                    listPtr->startPos = listPtr->cursorPos;
                }
                if (listPtr->cursorPos >= listPtr->startPos + viewmax) {
                    listPtr->startPos = listPtr->cursorPos - viewmax + 1;
                }
                item->cursorPos = listPtr->cursorPos;
                DC->feederSelection(item->special, item->cursorPos);
            } else {
                listPtr->startPos -= viewmax;
                if (listPtr->startPos < 0) {
                    listPtr->startPos = 0;
                }
            }
            return qtrue;
        }
        if (key == K_PGDN || key == K_KP_PGDN) {
            // page down
            if (!listPtr->notselectable) {
                listPtr->cursorPos += viewmax;
                if (listPtr->cursorPos < listPtr->startPos) {
                    listPtr->startPos = listPtr->cursorPos;
                }
                if (listPtr->cursorPos >= count) {
                    listPtr->cursorPos = count - 1;
                }
                if (listPtr->cursorPos >= listPtr->startPos + viewmax) {
                    listPtr->startPos = listPtr->cursorPos - viewmax + 1;
                }
                item->cursorPos = listPtr->cursorPos;
                DC->feederSelection(item->special, item->cursorPos);
            } else {
                listPtr->startPos += viewmax;
                if (listPtr->startPos > max) {
                    listPtr->startPos = max;
                }
            }
            return qtrue;
        }
    }
    return qfalse;
}
