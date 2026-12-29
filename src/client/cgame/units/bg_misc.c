/* Retail cgame bg_misc translation unit: the module units in retail address order. */
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself. */
#define BG_UNIT_PIECES
#include "client/cgame/globals.h"

/* bg_misc's COMMON object (as game bg_player_state.c). */
bg_t bg;

/* The unit's initialized data (retail .data 0x30082428..0x300840f0):
 * event names first, as game (bg_event_names.c), bg_itemlist after the
 * vehicle offsets. */
/* The complete animation-script parser tables now have one source in
 * src/bg/bg_animation_script_data.c. */
/* Source: uo_cgame_mp_x86.dll 0x30082774 (.data). */
const char *const *cg_eventNamesPtr = cg_eventNames;
/* Source: uo_cgame_mp_x86.dll 0x30082774 (.data); refs=6 width=4; first=0x30022874; owner=cmd_callvote_f.
 * Example: 30022874   8b 15 74 27 08 30            MOV EDX,dword ptr [0x30082774] | 30022b5e   8b 0d 74 27 08 30            MOV ECX,dword ptr [0x30082774] | 30022b9a   a1 74 27 08 30               MOV EAX,[0x30082774]
 */
/* Source: uo_cgame_mp_x86.dll 0x30082428..0x30082774 (.data). */
const char *cg_eventNames[EV_MAX_EVENTS] = {
#include "qcommon/entity_event_names.inc"
};


#include "bg/bg_item_lookup.c"
#include "client/cgame/animation/cg_trajectorypointinbounds.c"
#include "bg/bg_item_grab.c"
#include "bg/bg_trajectory.c"
#include "client/cgame/animation/constrainvectortowardforward.c"
#include "bg/bg_predictable_events.c"
#include "bg/bg_player_state_to_entity_state.c"
#pragma optimize("p", on)
#include "bg/bg_player_state_to_entity_state_extrapolate.c"
#pragma optimize("", on)
#include "bg/bg_check_prone_valid.c"
#pragma optimize("p", on)
#include "bg/bg_prone_movement.c"
#pragma optimize("", on)
#include "client/cgame/prediction/cg_getridertagname.c"
#include "bg/bg_vehicle.c"
