/* AdjustFrom640: retail cgame ui_shared (split from ui_common_leaves.c). */
#include "ui_runtime.h"

#include "ui_menu_globals.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

void AdjustFrom640(float *x, float *y, float *width, float *height)
{
    displayContextDef_t *display = DC;

    /* The original store order is alias-visible.  Each multiplication loads
     * two binary32 operands into x87 and stores its result to binary32 before
     * advancing to the next pointer. */
    *x = (float)((long double)*x * (long double)display->xscale);
    *y = (float)((long double)*y * (long double)display->yscale);
    *width = (float)((long double)*width * (long double)display->xscale);
    *height = (float)((long double)*height * (long double)display->yscale);
}
