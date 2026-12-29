// Sources: uo_cgame_mp_x86.dll 0x30057680..0x300576cd and
//          uo_ui_mp_x86.dll    0x400191e0..0x4001922d

#include "ui_runtime.h"

extern displayContextDef_t *DC;

/* Draw an item's asset one pixel inside its rectangle on every side. */
void Item_Asset_Paint(itemDef_t *item)
{
    if (item == NULL) {
        return;
    }
    DC->drawHandlePic(item->window.rect.x + 1, item->window.rect.y + 1, item->window.rect.w - 2, item->window.rect.h - 2, item->asset);
}
