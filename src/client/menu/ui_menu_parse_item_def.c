/* MenuParse_itemDef: retail cgame ui_shared (split from ui_keyword_dispatch.c). */
#include "ui_parse.h"

#include "qcommon/q_string.h"
#include "ui_memory.h"
#include "ui_menu_globals.h"
#include "ui_runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

qboolean MenuParse_itemDef(menuDef_t *menu, int32_t sourceHandle)
{
    if (menu->itemCount < MAX_MENUITEMS) {
        menu->items[menu->itemCount] = UI_Alloc(sizeof(itemDef_t));
        Item_Init(menu->items[menu->itemCount], menu->loadMode);
        if (!Item_Parse(sourceHandle, menu->items[menu->itemCount])) {
            return qfalse;
        }
        Item_InitControls(menu->items[menu->itemCount]);
        menu->items[menu->itemCount++]->parent = menu;
    }
    return qtrue;
}
