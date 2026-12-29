/* Item_Init: retail cgame ui_shared (split from ui_runtime.c). */
#include "ui_runtime.h"
#include "ui_memory.h"
#include "ui_parse.h"


#include <stddef.h>
#include <stdint.h>
#include <string.h>

void Item_Init(itemDef_t *item, int32_t loadMode)
{
    memset(item, 0, sizeof(*item));
    item->textscale = 0.55f;
    item->loadMode = loadMode;

    /* Window_Init is likewise inlined in both retained Item_Init bodies. */
    Window_Init(&item->window);
}
