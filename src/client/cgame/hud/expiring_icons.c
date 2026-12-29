// Source: uo_cgame_mp_x86.dll 0x3001b170..0x3001b2ab

#include "../client_recovered.h"
#include "../globals.h"
#include "qcommon/statmon_types.h"

/*
 * CG_DrawPerformanceWarnings (0x3001b170) — draws the engine's statmon icon list
 * (StatMon_GetStatsArray, trap CG_GET_EXPIRING_ICON_LIST) as 32x32 virtual-640
 * pictures, two per row on a 34-unit pitch starting at (2, 200). An expired
 * entry is not drawn but still consumes its grid slot.
 */

#define CG_EXPIRING_ICON_SIZE 32.0f
#define CG_EXPIRING_ICON_PITCH 34.0f
#define CG_EXPIRING_ICON_ROW_END 68.0f
#define CG_EXPIRING_ICON_LEFT 2.0f
#define CG_EXPIRING_ICON_TOP 200.0f

void CG_DrawPerformanceWarnings(void)
{
    int now;
    statmon_entry_t *list;
    int count;
    int i;
    float x;
    float y;

    now = trap_Milliseconds();
    trap_GetStatsArray(&list, &count);
    x = CG_EXPIRING_ICON_LEFT;
    y = CG_EXPIRING_ICON_TOP;
    for (i = 0; i < count; i++) {
        if (list[i].expireTime >= now) {
            CG_DrawPic(x, y, CG_EXPIRING_ICON_SIZE, CG_EXPIRING_ICON_SIZE, list[i].shaderHandle);
        }
        x += CG_EXPIRING_ICON_PITCH;
        if (x + CG_EXPIRING_ICON_SIZE > CG_EXPIRING_ICON_ROW_END) {
            x = CG_EXPIRING_ICON_LEFT;
            y += CG_EXPIRING_ICON_PITCH;
        }
    }
}
