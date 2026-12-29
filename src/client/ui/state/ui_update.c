#include "../module/ui_functions.h"

enum {
    UI_RATE_HIGH_THRESHOLD = 5000,
    UI_RATE_MEDIUM_THRESHOLD = 4000,
    UI_COLOR_BITS_DEFAULT = 0,
    UI_COLOR_BITS_16 = 16,
    UI_COLOR_BITS_32 = 32,
    UI_LOD_BIAS_HIGH = 0,
    UI_LOD_BIAS_MEDIUM = 1,
    UI_LOD_BIAS_LOW = 2
};

// Source: uo_ui_mp_x86.dll 0x4000bc10..0x4000bee9
// Exact same-module PPC symbol: UI_Update.
void UI_Update(const char *name)
{
    int val = trap_Cvar_VariableValue(name);

    if (Q_stricmp(name, "ui_SetName") == 0) {
        trap_Cvar_Set("name", UI_Cvar_VariableString("ui_Name"));
    } else if (Q_stricmp(name, "ui_setRate") == 0) {
        float rate = trap_Cvar_VariableValue("rate");
        if (rate >= UI_RATE_HIGH_THRESHOLD) {
            trap_Cvar_Set("cl_maxpackets", "30");
            trap_Cvar_Set("cl_packetdup", "1");
        } else if (rate >= UI_RATE_MEDIUM_THRESHOLD) {
            trap_Cvar_Set("cl_maxpackets", "15");
            trap_Cvar_Set("cl_packetdup", "2");
        } else {
            trap_Cvar_Set("cl_maxpackets", "15");
            trap_Cvar_Set("cl_packetdup", "1");
        }
    } else if (Q_stricmp(name, "ui_GetName") == 0) {
        trap_Cvar_Set("ui_Name", UI_Cvar_VariableString("name"));
    } else if (Q_stricmp(name, "r_colorbits") == 0) {
        switch (val) {
        case UI_COLOR_BITS_DEFAULT:
            trap_Cvar_SetValue("r_depthbits", 0);
            trap_Cvar_SetValue("r_stencilbits", 0);
            break;
        case UI_COLOR_BITS_16:
            trap_Cvar_SetValue("r_depthbits", 16);
            trap_Cvar_SetValue("r_stencilbits", 0);
            break;
        case UI_COLOR_BITS_32:
            trap_Cvar_SetValue("r_depthbits", 24);
            break;
        }
    } else if (Q_stricmp(name, "r_lodbias") == 0) {
        switch (val) {
        case UI_LOD_BIAS_HIGH:
            trap_Cvar_SetValue("r_subdivisions", 4);
            break;
        case UI_LOD_BIAS_MEDIUM:
            trap_Cvar_SetValue("r_subdivisions", 12);
            break;
        case UI_LOD_BIAS_LOW:
            trap_Cvar_SetValue("r_subdivisions", 20);
            break;
        }
    } else if (Q_stricmp(name, "ui_mousePitch") == 0) {
        if (val == 0) {
            trap_Cvar_SetValue("m_pitch", 0.022f);
        } else {
            trap_Cvar_SetValue("m_pitch", -0.022f);
        }
    }
}
