/* Retail cgame bg_animation translation unit: the module units in retail address order. */
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself. */
#define BG_UNIT_PIECES
#include "bg/bg_animation.h"

/* Unit-local animation state: retail .bss 0x3008bf34..0x300a7823, as
 * game (units/bg_animation.c): RTCW bg_animation.c's parser names and
 * s_runtimeAnimations reproduce retail's name-hashed order; bgAnimStaticTable
 * and bgAnimScriptLoaded are the unit's explicit-zero globals (retail
 * 0x30134cc8, 0x30134ccc). bgs is the unit's COMMON object. */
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
bgs_t bgs;

/* Retail defines the script tables at the top of the unit: their strings end
 * the unit's .rdata run (0x3007298c..); bgAnimParseSectionStrings precedes
 * BG_AnimParseAnimScript (as game; cgame). */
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
/* Retail .rdata 0x300715c8: the named 50.0f crouch maxs height that starts the
 * named const group. PM_CheckDuck and the prediction stance trace store
 * it by name (the original name is unknown). CG_Tracer reads it by name
 * and is its first compiled user, so the turret view's 50.0 literal reads
 * this object. */
const float bg_crouchMaxsZ = 50.0f;
#include "bg/bg_anim_player_conditions.c"
#include "client/cgame/functions/recovered_small_forwarders.c"
#include "client/cgame/functions/recovered_tiny_routing_leaves.c"
#include "client/cgame/functions/bg_dobjcreate.c"
#pragma optimize("p", on)
#include "bg/bg_player_controllers.c"
#pragma optimize("", on)
#include "bg/bg_animation_controller_lerp.c"
#include "bg/bg_player_controller_apply.c"
#include "bg/bg_player_animation.c"
#include "client/cgame/animation/cg_buildcorpsedobjmodels.c"
#include "bg/bg_animation_tree_lookup.c"
#include "bg/bg_load_anim_tree_instances.c"
