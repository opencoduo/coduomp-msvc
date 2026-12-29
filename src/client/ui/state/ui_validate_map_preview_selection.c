#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40009e60..0x40009ebf
// Role name: UI_ValidateMapPreviewSelection.
void UI_ValidateMapPreviewSelection(const rectDef_t *rect, qboolean netMap)
{
    int32_t mapIndex = netMap ? ui_currentNetMap.integer : ui_currentMap.integer;

    /* Retail (0x9e60) resets only above the map count. */
    if (mapIndex < 0 || mapIndex > uiInfo.mapCount) {
        if (netMap) {
            ui_currentNetMap.integer = 0;
            trap_Cvar_Set("ui_currentNetMap", "0");
        } else {
            ui_currentMap.integer = 0;
            trap_Cvar_Set("ui_currentMap", "0");
        }
    }
    UI_DrawMapPreview(rect, netMap);
}
