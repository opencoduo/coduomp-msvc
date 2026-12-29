#include "ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x400079c0..0x400079c1
// One-byte empty callback; the live vmMain/_UI_Refresh paths call 0x40010e30.
void UI_EmptyCallback_400079c0(qboolean overlay)
{
    (void)overlay;
}
