/*
 * Retail cgame bg_pmove translation unit, module units in retail address order.
 * A C unit, as in game (/TP to). PM_Friction and
 * PM_WalkMove spell the root as the <math.h> sqrtf body does.
 */
/* The cgame headers carry C++11 layout checks; VC7.1 spellings first. */
#include "scripting/script_cpp_compat.h"
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself. */
#define BG_UNIT_PIECES

#ifdef __cplusplus
extern "C" {
#endif

/* bg_pmove's first .data object: retail 0x300840f0 precedes the
 * view-height tables and its "CG" literal ends the unit's .rdata run. */
/* Source: uo_cgame_mp_x86.dll 0x300840f0 (.data), directly after bg_itemlist's
 * zero sentinel record: an unreferenced pointer to the same "CG" literal as
 * PMDebugPrefix (game keeps the same object after its bg_itemlist at 0x200850f0,
 * pointing at "G"). No instruction reads it; the original name is unknown. */
const char *bg_moduleTag = "CG";

#include "client/cgame/bg_pmove_constants.c"
#include "bg/bg_pmove_helpers.c"
#include "bg/bg_trace.c"
#include "bg/bg_pmove_core.c"
#include "bg/bg_effective_stance.c"
#include "bg/bg_friction.c"
#include "bg/bg_accelerate.c"
#include "bg/bg_cmd_scale.c"
#include "bg/bg_cmd_scale_walk.c"
#pragma optimize("p", on)
#include "bg/bg_set_movement_dir.c"
#pragma optimize("", on)
#include "bg/bg_surface_events.c"
#include "bg/bg_jump_launch.c"
#include "bg/bg_jump.c"
#include "bg/bg_fly_move.c"
#include "bg/bg_air_move.c"
#include "bg/bg_walk_move.c"
#include "bg/bg_dead_move.c"
#include "bg/bg_noclip_move.c"
#pragma optimize("p", on)
#include "bg/bg_ufo_move.c"
#pragma optimize("", on)
#include "bg/bg_landing_surface_events.c"
#include "bg/bg_crash_land.c"
#include "bg/bg_ground_correct_all_solid.c"
#include "bg/bg_ground_trace_missed.c"
#include "bg/bg_ground_trace.c"
#include "bg/bg_water.c"
#include "bg/bg_viewheight_lerp_time.c"
#include "bg/bg_viewheight_table_lerp.c"
#include "bg/bg_viewheight_tables.c"
#include "bg/bg_viewheight_lerp.c"
#include "bg/bg_viewheight_adjust.c"
#pragma optimize("p", on)
#include "bg/bg_check_duck.c"
#pragma optimize("", on)
#include "bg/bg_footstep_events.c"
#include "bg/bg_footsteps.c"
#include "bg/bg_foliage.c"
#include "bg/bg_water_events.c"
#include "bg/bg_movement_timers.c"
#include "bg/bg_fatigue.c"
#include "bg/bg_lean.c"
#pragma optimize("p", on)
#include "bg/bg_prone_turned.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "bg/bg_update_view_angles.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "bg/bg_prone_pitch.c"
#pragma optimize("", on)
#include "bg/bg_prone_movement_override.c"
#include "bg/bg_movement_flags.c"
#include "bg/bg_check_ladder.c"
#pragma optimize("p", on)
#include "bg/bg_ladder.c"
#pragma optimize("", on)
#include "bg/bg_pmove_single.c"
/* bg_pmove.c state and movement cvars (in their own C unit as Quake 3; defined them in bg_slidemove while bg_pmove was /TP). */
pmove_t *pm;
pml_t pml;
vmCvar_t bg_viewheight_standing;
vmCvar_t bg_viewheight_crouched;
vmCvar_t bg_viewheight_prone;
vmCvar_t bg_ladder_yawcap;
vmCvar_t bg_prone_yawcap;
vmCvar_t bg_lmg_yawcap;
vmCvar_t bg_nofatigue;
vmCvar_t bg_foliagesnd_minspeed;
vmCvar_t bg_foliagesnd_maxspeed;
vmCvar_t bg_foliagesnd_slowinterval;
vmCvar_t bg_foliagesnd_fastinterval;
vmCvar_t bg_foliagesnd_resetinterval;
vmCvar_t bg_fallDamageMinHeight;
vmCvar_t bg_fallDamageMaxHeight;

#include "bg/bg_pmove_state.c"
#include "bg/bg_pmove_driver.c"
#include "bg/bg_movement_speed.c"
#include "bg/bg_rounding.c"

#ifdef __cplusplus
}
#endif
