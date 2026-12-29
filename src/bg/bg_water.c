#include "bg_pmove.h"

/*
 * Complete pmove water-state subsystem.  The Windows cgame/game bodies are
 * instruction-identical apart from relocations and dependency addresses:
 *
 *   uo_cgame_mp_x86.dll  PM_SetWaterLevel 0x3000a7a0
 *   uo_game_mp_x86.dll   PM_SetWaterLevel 0x2000a560
 *   uo_cgame_mp_x86.dll  PM_WaterEvents   0x3000c290
 *   uo_game_mp_x86.dll   PM_WaterEvents   0x2000c050
 *
 * Linux game retains the same three point-contents probes and transition
 * predicates at RVAs 0x00026cf1 and 0x0002a7b9. Windows adds the half-height
 * before the midpoint's origin/minimum terms; Linux adds it last. Both retain
 * the additions until each probe Z is stored as binary32 before the callback.
 * Stock playerMins[2] is zero, so this grouping difference does not alter the
 * probe. This reference uses ordinary float expressions; MSVC produces the
 * original Windows operand order.
 */

#define PM_WATER_BOTTOM_EPSILON 1.0f

void PM_SetWaterLevel(void)
{
    vec3_t point;
    int32_t contents;
    int32_t height;

    pm->waterlevel = 0;
    pm->watertype = 0;

    point[0] = pm->ps->psOrigin[0];
    point[1] = pm->ps->psOrigin[1];
    point[2] = pm->ps->psOrigin[2] + pm->ps->playerMins[2] + PM_WATER_BOTTOM_EPSILON;

    contents = pm->pointContents(point, pm->ps->psClientNum,
                                 CONTENTS_WATER);
    if (contents == 0) {
        return;
    }

    /* The subtraction remains live through the original truncating x87
     * conversion: Windows consumes _ftol2's low dword, while Linux uses a
     * signed-dword FISTP. The original Windows compiler supplies that
     * conversion directly from the ordinary integer cast. */
    height = (int32_t)(pm->ps->viewHeightCurrent - pm->ps->playerMins[2]);

    pm->watertype = (uint8_t)contents;
    pm->waterlevel = 1;

    point[2] = pm->ps->psOrigin[2] + pm->ps->playerMins[2] + height / 2;
    contents = pm->pointContents(point, pm->ps->psClientNum,
                                 CONTENTS_WATER);
    if (contents == 0) {
        return;
    }

    pm->waterlevel = 2;
    point[2] = pm->ps->psOrigin[2] + pm->ps->playerMins[2] + height;
    contents = pm->pointContents(point, pm->ps->psClientNum,
                                 CONTENTS_WATER);
    if (contents != 0) {
        pm->waterlevel = 3;
    }
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_water_events.c"
#endif


#undef PM_WATER_BOTTOM_EPSILON
