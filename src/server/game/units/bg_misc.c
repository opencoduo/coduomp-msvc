/* Retail game bg_misc translation unit (0x20005a20..0x20007fe0), module units in retail address order. */
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself; the game units include them in retail order. */
#define BG_UNIT_PIECES
#include "server/game/bg_event_names.c"
#include "bg/bg_item_lookup.c"
#include "server/game/bg_item_touch.c"
#include "bg/bg_item_grab.c"
#include "bg/bg_trajectory.c"
#include "server/game/bg_player_state.c"
#include "bg/bg_predictable_events.c"
#include "bg/bg_player_state_to_entity_state.c"
#pragma optimize("p", on)
#include "bg/bg_player_state_to_entity_state_extrapolate.c"
#pragma optimize("", on)
#include "bg/bg_check_prone_valid.c"
#pragma optimize("p", on)
#include "bg/bg_prone_movement.c"
#pragma optimize("", on)
#include "server/game/bg_vehicle_pos_tag.c"
#include "bg/bg_vehicle.c"
