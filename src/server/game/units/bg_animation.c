/* Retail game bg animation translation unit (0x200011b0..0x20005a20), module units in retail address order. */
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself; the game units include them in retail order. */
#define BG_UNIT_PIECES
/* BG_Player_DoControllers spells "tag_origin" as a literal (retail game
 * .rdata 0x2006f53c, in the unit's first string run), not a named array. */
#define BG_ORIGIN_TAG_NAME "tag_origin"
#include "bg/bg_animation.h"

/* Unit-local animation state: retail .bss 0x2008d0b4..0x200a89a3.
 * These declarations precede every use and give the definitions in
 * bg_animation_script_data.c and animation.c internal linkage here;
 * the explicit-zero globals bgAnimStaticTable and bgAnimScriptLoaded (retail
 * 0x2010ed30, 0x2010ed34; explicit-zero globals keep definition order) are
 * defined here. A static bgAnimStaticTable changes BG_FinalizePlayerAnims'
 * code, so both stay global. A unit's .bss is ordered by a hash of the symbol
 * names: RTCW bg_animation.c's parser names
 * (parseEvent .. defineStrings) reproduce retail's order, and
 * s_runtimeAnimations is a spelling that does (the original is unknown). */
#define bgAnimParseCurrentEvent parseEvent
#define bgAnimConditionAliases defineStr
#define bgAnimParseCurrentAnimGroup parseMovetype
#define bgAnimConditionAliasCounts numDefines
#define bgAnimConditionAliasBits defineBits
#define bgAnimConditionAliasStringUsed defineStringsOffset
#define bgAnimConditionAliasStringBuffer defineStrings
#define bgRuntimeAnimations s_runtimeAnimations
static bg_anim_event_t bgAnimParseCurrentEvent;
static bg_indexed_string_t bgAnimConditionAliases[ANIM_COND_COUNT * BG_ANIM_CONDITION_VALUE_COUNT];
static bg_anim_move_type_t bgAnimParseCurrentAnimGroup;
static int32_t bgAnimConditionAliasCounts[ANIM_COND_COUNT];
static bg_condition_bits_t bgAnimConditionAliasBits[ANIM_COND_COUNT * BG_ANIM_CONDITION_VALUE_COUNT];
static char bgAnimScriptFileBuffer[BG_ANIM_SCRIPT_FILE_BUFFER_SIZE];
static int32_t bgAnimConditionAliasStringUsed;
static char bgAnimConditionAliasStringBuffer[BG_ANIM_CONDITION_ALIAS_STRING_BUFFER_SIZE];
bg_static_animation_table_t *bgAnimStaticTable = NULL;
int32_t bgAnimScriptLoaded = 0;
static bg_runtime_animation_t *bgRuntimeAnimations;
static int32_t *bgRuntimeAnimationCount;

/* Retail defines the script tables at the top of the unit: their strings end
 * the unit's .rdata run (0x20070bbc..0x20070f3b); bgAnimParseSectionStrings
 * precedes BG_AnimParseAnimScript. */
#include "bg/bg_animation_script_data.c"
#include "bg/bg_animation_lookup.c"
#include "bg/bg_animation_errors.c"
#include "bg/bg_animation_string_lookup.c"
#include "bg/bg_copy_string_into_buffer.c"
#include "bg/bg_init_weapon_strings.c"
#include "bg/bg_load_anim_for_index.c"
#include "bg/bg_setup_anim_note_types.c"
#include "bg/bg_animation_finalize.c"
#include "bg/bg_parse_condition_bits.c"
#include "bg/bg_parse_conditions.c"
#include "bg/bg_parse_commands.c"
#include "bg/bg_animation_parse_sections.c"
#include "bg/bg_animation_script_parser.c"
#include "bg/bg_animation_conditions.c"
#include "bg/bg_animation_first_valid.c"
#include "bg/bg_animation_execution.c"
#include "bg/bg_animation_condition_values.c"
#include "bg/bg_animation_event_lookup.c"
#include "bg/bg_animation_player_conditions.c"
#include "bg/bg_animation_stance.c"
#include "bg/bg_animation_slots.c"
#pragma optimize("p", on)
#include "bg/bg_player_angles.c"
#pragma optimize("", on)
/* Retail game .rdata 0x2006f580: the named 50.0f crouch maxs height (cgame
 * twin 0x300715c8). PM_CheckDuck and the client/prediction stance traces store
 * it by name, so in cgame the later 50.0 literals (CG_Tracer, the turret view)
 * read this object; game pools 50.0 before that use (the original name is
 * unknown). The unit's first named const definition places every unit's named
 * const group in the unit's reverse-order .rdata run, here between
 * BG_AnimPlayerConditions' and BG_PlayerAngles' literals, as retail. */
const float bg_crouchMaxsZ = 50.0f;
#include "bg/bg_anim_player_conditions.c"
#include "server/game/animation.c"
#pragma optimize("p", on)
#include "bg/bg_player_controllers.c"
#pragma optimize("", on)
#include "bg/bg_animation_controller_lerp.c"
#include "bg/bg_player_controller_apply.c"
#include "bg/bg_player_animation.c"
#include "server/game/bg_update_player_dobj.c"
#include "bg/bg_animation_tree_lookup.c"
#include "bg/bg_load_anim_tree_instances.c"
