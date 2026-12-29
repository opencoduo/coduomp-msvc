// Source: uo_cgame_mp_x86.dll 0x30005d70..0x30005df7
//
// BG_PlayerTouchesItem - evaluate an entity's position trajectory at a
// given time and report whether a reference point lies inside an axis-aligned
// box centred on that position (x,y in [-36,36], z in [-88,18]).
//
// REJECTED: this routine starts no animation
// and touches no weapon/pmove state. It calls BG_EvaluateTrajectory (identified
// by that callee's own "BG_EvaluateTrajectory: unknown trType: %i" diagnostic
// string) and performs three axis bounds tests. The provisional-by-role name
// BG_PlayerTouchesItem reflects the proven behavior; the exact original
// source name is unresolved (the sole caller 0x30035680 uses the result to gate
// setting entity flag 0x80, i.e. an interaction/proximity gate).
//
// ABI (custom register calling convention, proven from caller 0x30035680):
//   ESI = ps, ECX = item (EBX = &item->pos for BG_EvaluateTrajectory),
//   EAX = atTime, forwarded unchanged. Plain RET, no stack arguments.

#include <stddef.h>

#include "client/cgame/client_recovered.h"
#include "reference_static_assert.h"

REFERENCE_STATIC_ASSERT(cg_trajectorypointinbounds_32, offsetof(entityState_t, pos) == 0x0c); /* "item position trajectory must sit at +0x0c" */
REFERENCE_STATIC_ASSERT(cg_trajectorypointinbounds_34, offsetof(playerState_t, psOrigin) == 0x14); /* "reference point must sit at +0x14" */

/* Item pickup box around the evaluated item origin (binary32 operands of the
 * FCOM/FCOMP compares at 0x3007bfc0, 0x3007bfbc, 0x3007bf10, 0x3007bfb8). The
 * game module's BG_PlayerTouchesItem body has the same instruction stream. */
#define CG_ITEM_TOUCH_XY_RANGE 36.0f
#define CG_ITEM_TOUCH_Z_ABOVE 18.0f
#define CG_ITEM_TOUCH_Z_BELOW 88.0f

/* Each delta stays live on the x87 stack across both of its compares. */
qboolean BG_PlayerTouchesItem(const playerState_t *ps,
                                    const entityState_t *item,
                                    int32_t atTime)
{
    vec3_t origin;

    BG_EvaluateTrajectory(&item->pos, atTime, origin);

    if (ps->psOrigin[0] - origin[0] > CG_ITEM_TOUCH_XY_RANGE ||
        ps->psOrigin[0] - origin[0] < -CG_ITEM_TOUCH_XY_RANGE ||
        ps->psOrigin[1] - origin[1] > CG_ITEM_TOUCH_XY_RANGE ||
        ps->psOrigin[1] - origin[1] < -CG_ITEM_TOUCH_XY_RANGE ||
        ps->psOrigin[2] - origin[2] > CG_ITEM_TOUCH_Z_ABOVE ||
        ps->psOrigin[2] - origin[2] < -CG_ITEM_TOUCH_Z_BELOW) {
        return qfalse;
    }

    return qtrue;
}
