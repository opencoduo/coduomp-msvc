// Source: uo_cgame_mp_x86.dll 0x30008190..0x300081d1
//
// Rider/seat attach-tag-name accessor: index -> tag string.
//
// Retail builds a seven-entry local table of string literals on the stack
// (seven MOV immediates into [ESP+0..0x18]) and returns table[index], with
// `index` in EAX under LTCG. The original performs no range check.
// `BG_GetVehiclePosTag` describes the proven role (map a
// rider/seat slot index to its model-attach tag name); the original symbol is
// unproven.

#include "client/cgame/globals.h"

/*
 * Rider/seat attach-tag-name table, indexed by seat slot.
 *
 *   0 -> "*unused*"              (empty / no rider)
 *   1 -> "tag_player"            (driver / primary)
 *   2 -> "tag_secondary_player"
 *   3 -> "tag_passenger"
 *   4 -> "tag_passenger2"
 *   5 -> "tag_passenger3"
 *   6 -> "tag_passenger4"
 */
const char *BG_GetVehiclePosTag(int index)
{
    const char *tagNames[7];

    tagNames[0] = "*unused*";
    tagNames[1] = "tag_player";
    tagNames[2] = bg_secondaryPlayerTagName;
    tagNames[3] = "tag_passenger";
    tagNames[4] = "tag_passenger2";
    tagNames[5] = "tag_passenger3";
    tagNames[6] = "tag_passenger4";

    return tagNames[index];
}
