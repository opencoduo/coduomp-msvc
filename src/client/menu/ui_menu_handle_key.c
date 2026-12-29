/* Menu_HandleKey: retail cgame ui_shared (split from ui_key.c). */
#include "ui_runtime.h"
#include "ui_menu_globals.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>

qboolean Item_Bind_HandleKey(itemDef_t *item, int32_t key, qboolean down);
qboolean Item_TextField_HandleKey(itemDef_t *item, int32_t key);

void Menu_HandleKey(menuDef_t *menu, int32_t key, qboolean down)
{
    int i;
    itemDef_t *item = NULL;

    Menu_HandleMouseMove(menu, DC->cursorx, DC->cursory);

    if (g_waitingForKey && down) {
        Item_Bind_HandleKey(g_bindItem, key, down);
        return;
    }

    if (g_editingField && down) {
        if (!Item_TextField_HandleKey(g_editItem, key)) {
            g_editingField = qfalse;
            g_editItem = NULL;
            return;
        } else if (key == K_MOUSE1 || key == K_MOUSE2 || key == K_MOUSE3) {
            g_editingField = qfalse;
            g_editItem = NULL;
            Display_MouseMove(NULL, DC->cursorx, DC->cursory);
        } else {
            return;
        }
    }

    if (menu == NULL) {
        return;
    }

    // see if the mouse is within the window bounds and if so is this a mouse click
    if (down && !(menu->window.flags & WINDOW_MODAL) && !Rect_ContainsPoint(&menu->window.rect, DC->cursorx, DC->cursory)) {
        if (!inHandleKey && (key == K_MOUSE1 || key == K_MOUSE2 || key == K_MOUSE3)) {
            inHandleKey = qtrue;
            Menus_HandleOOBClick(menu, key, down);
            inHandleKey = qfalse;
            return;
        }
    }

    // get the item with focus
    for (i = 0; i < menu->itemCount; i++) {
        if (menu->items[i]->window.flags & WINDOW_HASFOCUS) {
            item = menu->items[i];
        }
    }

    if (item != NULL) {
        if (Item_HandleKey(item, key, down)) {
            Item_RunScript(item, item->action);
            return;
        }
    }

    if (!down) {
        return;
    }

    // menu key scripts; onKey[MAX_KEYS - 1] runs for any key
    if (key > 0 && key <= MAX_KEYS - 1 && menu->onKey[key]) {
        itemDef_t it;
        it.parent = menu;
        Item_RunScript(&it, menu->onKey[key]);
        return;
    }
    if (menu->onKey[MAX_KEYS - 1]) {
        itemDef_t it;
        it.parent = menu;
        Item_RunScript(&it, menu->onKey[MAX_KEYS - 1]);
    }

    // default handling
    switch (key) {
    case K_F11:
        if (DC->getCVarValue("developer")) {
            debugMode ^= 1;
        }
        break;

    case K_F12:
        if (DC->getCVarValue("developer")) {
            DC->executeText(EXEC_APPEND, "screenshot\n");
        }
        break;

    case K_KP_UPARROW:
    case K_UPARROW:
    case K_LEFTARROW:
    case K_MWHEELUP:
        Menu_SetPrevCursorItem(menu);
        break;

    case K_ESCAPE:
        if (!g_waitingForKey && menu->onESC) {
            itemDef_t it;
            it.parent = menu;
            Item_RunScript(&it, menu->onESC);
        }
        break;

    case K_TAB:
    case K_KP_DOWNARROW:
    case K_DOWNARROW:
    case K_RIGHTARROW:
    case K_MWHEELDOWN:
        Menu_SetNextCursorItem(menu);
        break;

    case K_MOUSE1:
    case K_MOUSE2:
        if (item) {
            if (item->type == ITEM_TYPE_TEXT) {
                if (Rect_ContainsPoint(Item_CorrectedTextRect(item), DC->cursorx, DC->cursory)) {
                    Item_Action(item);
                }
            } else if (item->type == ITEM_TYPE_EDITFIELD || item->type == ITEM_TYPE_NUMERICFIELD || item->type == ITEM_TYPE_UPREDITFIELD) {
                if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory)) {
                    editFieldDef_t *editPtr = Item_GetEditFieldDef(item);
                    if (editPtr) {
                        editPtr->paintOffset = 0;
                    }
                    item->cursorPos = 0;
                    g_editingField = qtrue;
                    g_editItem = item;
                    DC->setOverstrikeMode(qtrue);
                }
            } else {
                if (Rect_ContainsPoint(&item->window.rect, DC->cursorx, DC->cursory)) {
                    Item_Action(item);
                }
            }
        }
        break;

    case K_KP_ENTER:
    case K_ENTER:
    case K_MOUSE3:
        if (item) {
            if (item->type == ITEM_TYPE_EDITFIELD || item->type == ITEM_TYPE_NUMERICFIELD || item->type == ITEM_TYPE_UPREDITFIELD) {
                item->cursorPos = 0;
                g_editingField = qtrue;
                g_editItem = item;
                DC->setOverstrikeMode(qtrue);
            } else {
                Item_Action(item);
            }
        }
        break;
    }
}
