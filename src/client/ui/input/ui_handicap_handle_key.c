#include "../module/ui_functions.h"

enum {
    UI_HANDICAP_MINIMUM = 5,
    UI_HANDICAP_MAXIMUM = 100,
    UI_HANDICAP_STEP = 5
};

// Source: uo_ui_mp_x86.dll 0x4000b210..0x4000b2c7
// Exact same-module PPC symbol: UI_Handicap_HandleKey.
qboolean UI_Handicap_HandleKey(int32_t flags, float *special, int32_t key)
{
    if (key == K_MOUSE1 || key == K_MOUSE2 || key == K_ENTER || key == K_KP_ENTER) {
        int h;

        /* Retail (0xb210) inlines the clamp, converts with _ftol2 and wraps
         * below zero (not below the minimum) to the maximum. */
        h = Com_Clamp(UI_HANDICAP_MINIMUM, UI_HANDICAP_MAXIMUM, trap_Cvar_VariableValue("handicap"));
        if (key == K_MOUSE2) {
            h -= UI_HANDICAP_STEP;
        } else {
            h += UI_HANDICAP_STEP;
        }
        if (h > UI_HANDICAP_MAXIMUM) {
            h = UI_HANDICAP_MINIMUM;
        } else if (h < 0) {
            h = UI_HANDICAP_MAXIMUM;
        }
        trap_Cvar_Set("handicap", va("%i", h));
        return qtrue;
    }
    return qfalse;
}
