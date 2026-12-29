/* Item_HandleKey: retail cgame ui_shared (split from ui_capture.c). */
#include "ui_runtime.h"
#include "ui_menu_globals.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>

qboolean Item_Slider_HandleKey(itemDef_t *item, int32_t key);
qboolean Item_YesNo_HandleKey(itemDef_t *item, int32_t key);
qboolean Item_Multi_HandleKey(itemDef_t *item, int32_t key);
qboolean Item_Bind_HandleKey(itemDef_t *item, int32_t key, qboolean down);

qboolean Item_HandleKey(itemDef_t *item, int32_t key, qboolean down)
{
    if (captureItem) {
        Item_StopCapture();
        captureItem = NULL;
        captureFunc = 0;
        captureData = NULL;
    } else {
        if (down && (key == K_MOUSE1 || key == K_MOUSE2 || key == K_MOUSE3)) {
            Item_StartCapture(item, key);
        }
    }

    if (!down) {
        return qfalse;
    }

    switch (item->type) {
    case ITEM_TYPE_BUTTON:
        return qfalse;
    case ITEM_TYPE_RADIOBUTTON:
        return qfalse;
    case ITEM_TYPE_CHECKBOX:
        return qfalse;
    case ITEM_TYPE_EDITFIELD:
    case ITEM_TYPE_NUMERICFIELD:
    case ITEM_TYPE_UPREDITFIELD:
        return qfalse;
    case ITEM_TYPE_COMBO:
        return qfalse;
    case ITEM_TYPE_LISTBOX:
        return Item_ListBox_HandleKey(item, key, qfalse);
    case ITEM_TYPE_YESNO:
        return Item_YesNo_HandleKey(item, key);
    case ITEM_TYPE_MULTI:
        return Item_Multi_HandleKey(item, key);
    case ITEM_TYPE_OWNERDRAW:
        return Item_OwnerDraw_HandleKey(item, key);
    case ITEM_TYPE_BIND:
        return Item_Bind_HandleKey(item, key, down);
    case ITEM_TYPE_SLIDER:
        return Item_Slider_HandleKey(item, key);
    default:
        return qfalse;
    }
}
