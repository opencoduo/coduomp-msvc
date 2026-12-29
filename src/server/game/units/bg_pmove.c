/*
 * Retail game bg_pmove translation unit (0x20007fe0..0x2000e5f0), module units
 * in retail address order. A C unit (/TP to). PM_Friction and
 * PM_WalkMove spell the root as the <math.h> sqrtf body does,
 * ((float)sqrt((double)x)) (the overload itself left out-of-line bodies);
 * the other bodies pass explicit double arguments where C promotes them.
 */
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself; the game units include them in retail order. */
#define BG_UNIT_PIECES
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/* bg_pmove's first .data object (as cgame): uo_game_mp_x86.dll .data
 * 0x200850f0, directly after bg_itemlist's zero sentinel record, is an
 * unreferenced pointer to the same "G" literal as PMDebugPrefix (cgame keeps
 * "CG" at 0x300840f0); defined first here, its literal ends the unit's .rdata
 * run (retail 0x2006fd2c). Original name unknown. */
const char *bg_moduleTag = "G";
#include "server/game/bg_pmove_constants.c"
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
#include "server/game/bg_pmove_globals.c"
#include "bg/bg_pmove_state.c"
#include "bg/bg_pmove_driver.c"
#include "bg/bg_movement_speed.c"
#include "bg/bg_rounding.c"
#include "bg/bg_verify_prone_position.c"

#ifdef __cplusplus
}
#endif
