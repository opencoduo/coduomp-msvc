#include "../module/ui_functions.h"

enum {
    UI_HANDICAP_MINIMUM = 5,
    UI_HANDICAP_MAXIMUM = 100,
    UI_HANDICAP_STEP = 5
};


// Source: uo_ui_mp_x86.dll 0x400099e0..0x40009a9d
// Exact same-module PPC symbol: UI_DrawHandicap.
void UI_DrawHandicap(const rectDef_t *rect, int32_t font, float scale,
                     const vec4_t color, int32_t textStyle)
{
    int h, i;

    h = Com_Clamp(UI_HANDICAP_MINIMUM, UI_HANDICAP_MAXIMUM, trap_Cvar_VariableValue("handicap"));
    i = 20 - h / UI_HANDICAP_STEP;
    trap_R_Text_Paint(rect->x, rect->y, font, scale, color, ui_handicapLabels[i], 0, 0, textStyle);
}
