/* PM_WaterEvents: the retail unit piece split from bg_water.c; bg_water.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#define PM_WATER_BOTTOM_EPSILON 1.0f

void PM_WaterEvents(void)
{
    if (pml.previousWaterLevel == 0 && pm->waterlevel != 0) {
        PM_AddEvent(EV_WATER_TOUCH);
    }
    if (pml.previousWaterLevel != 0 && pm->waterlevel == 0) {
        PM_AddEvent(EV_WATER_LEAVE);
    }
}

#undef PM_WATER_BOTTOM_EPSILON
