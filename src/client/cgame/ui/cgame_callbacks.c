// Source: uo_cgame_mp_x86.dll display-context callbacks at the RVAs shown.
// Evidence: corresponding records.

#include <stdint.h>
#include <stddef.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "reference_static_assert.h"

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)

REFERENCE_STATIC_ASSERT(cgame_callbacks_10, offsetof(clientInfo_t, infoValid) == 0x00); /* "clientInfo_t.infoValid +0x00" */
REFERENCE_STATIC_ASSERT(cgame_callbacks_12, offsetof(clientInfo_t, name) == 0x0c); /* "clientInfo_t.name +0x0c" */
REFERENCE_STATIC_ASSERT(cgame_callbacks_14, offsetof(clientInfo_t, team) == 0x2c); 

/* 0x3001d270..0x3001d2ea, Quake 3 CG_GetColorForHealth without the armor
 * term.  The original register ABI receives value in ECX and color in EAX;
 * the divisions become FMULs by 1/33 (0x3007be20) and 1/30 (0x3007be1c). */
// Source RVA: 0x3001d270
void CG_HudColorForValue(int health, vec4_t hcolor)
{
    if (health <= 0) {
        VectorClear(hcolor);
        hcolor[3] = 1;
        return;
    }

    hcolor[0] = 1.0f;
    hcolor[3] = 1.0f;
    if (health >= 100) {
        hcolor[2] = 1.0f;
    } else if (health < 66) {
        hcolor[2] = 0;
    } else {
        hcolor[2] = (health - 66) / 33.0f;
    }

    if (health > 60) {
        hcolor[1] = 1.0f;
    } else if (health < 30) {
        hcolor[1] = 0;
    } else {
        hcolor[1] = (health - 30) / 30.0f;
    }
}

/* 0x3001d2f0..0x3001d376, Quake 3 CG_ColorForHealth: retail carries the
 * function above inlined with the snapshot health (our LTCG keeps the call). */
// Source RVA: 0x3001d2f0
void CG_GetHudEmitColor(vec4_t hcolor)
{
    int health = cg.snap->ps.stats[STAT_HEALTH];

    if (health <= 0) {
        VectorClear(hcolor);
        hcolor[3] = 1;
        return;
    }

    hcolor[0] = 1.0f;
    hcolor[3] = 1.0f;
    if (health >= 100) {
        hcolor[2] = 1.0f;
    } else if (health < 66) {
        hcolor[2] = 0;
    } else {
        hcolor[2] = (health - 66) / 33.0f;
    }

    if (health > 60) {
        hcolor[1] = 1.0f;
    } else if (health < 30) {
        hcolor[1] = 0;
    } else {
        hcolor[1] = (health - 30) / 30.0f;
    }
}
