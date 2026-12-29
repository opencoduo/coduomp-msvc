#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x400079d0..0x400079f9
// Role name: UI_AdjustFrom640; exact x/y screen-scale fields and four pointer
// arguments distinguish this early UI rendering helper.
void UI_AdjustFrom640(float *x, float *y, float *width, float *height)
{
    /* Retail (0x79d0) reads the module's own display context, not DC. */
    *x *= uiInfo.uiDC.xscale;
    *y *= uiInfo.uiDC.yscale;
    *width *= uiInfo.uiDC.xscale;
    *height *= uiInfo.uiDC.yscale;
}
