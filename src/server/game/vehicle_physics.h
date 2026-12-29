#ifndef VEHICLE_PHYSICS_H
#define VEHICLE_PHYSICS_H

#include "recovered_game.h"

#define VEH_MAX_SCR_VEHICLES 64
#define VEH_PHYSICS_FRAME_SECONDS      0.05f

struct vehicle_ground_trace_s {
    trace_t trace;                 /* DAT_001035e0 */
    qboolean hit;                  /* DAT_00103610 */
    qboolean walkable;             /* DAT_00103614 */
};


void VEH_ClipVelocity(const vec3_t in, const vec3_t normal, vec3_t out);
qboolean VEH_SlideMove(gentity_t *ent, qboolean gravity, int *touchEnts, int maxTouchEnts);

#endif
