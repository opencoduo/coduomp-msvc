/* Retail ui ui_shared translation unit: the module units in retail address order. */
#include "client/ui/module/ui_globals.h"
#include "client/menu/ui_menu_globals.h"
#include "client/ui/bindings/ui_memory_config.h"

/* Explicit-zero .bss keeps definition order (retail 0x401c46b8..0x401c46f3,
 * Quake 3 ui_shared.c order; inHandleKey is Menu_HandleKey's inHandler). */
ui_captureFunc_t captureFunc = NULL;
void *captureData = NULL;
itemDef_t *captureItem = NULL;
displayContextDef_t *DC = NULL;
int32_t g_waitingForKey = 0;
int32_t g_editingField = 0;
itemDef_t *g_bindItem = NULL;
itemDef_t *g_editItem = NULL;
int32_t menuCount = 0;
int32_t openMenuCount = 0;
int32_t debugMode = 0;
int32_t lastListBoxClickTime = 0;
int32_t strPoolIndex = 0;
int32_t strHandleCount = 0;
int32_t inHandleKey = 0;

/* COMMON: ui_shared's group with itemParseKeywordHash, g_nameBind1/2 and
 * menuParseKeywordHash (ui_keyword_tables.c, ui_bindings.c). */
menuDef_t Menus[MAX_MENUS];
menuDef_t *menuStack[MAX_OPEN_MENUS];

#include "client/ui/memory/ui_memory_storage.c"

/* Quake 3 ui_shared.c's g_bindCount (`sizeof(g_bindings) / sizeof(bind_t)`):
 * unreferenced, retail .rdata 0x4003265c (cgame keeps its own in
 * q_math_color_tail.c). */
const int g_bindCount = 55;
#include "client/menu/ui_memory.c"
#include "client/ui/memory/string_report.c"
#include "client/menu/ui_string_init.c"
#include "client/menu/ui_pc_source_warning.c"
#include "client/menu/ui_color.c"
#include "client/menu/ui_parse.c"
#include "client/menu/ui_gradient_bar_paint.c"
#include "client/menu/ui_window_init.c"
#include "client/menu/ui_window_paint.c"
#include "client/menu/ui_geometry.c"
#include "client/menu/ui_menu_post_parse.c"
#include "client/menu/ui_menu_clear_focus.c"
#include "client/menu/ui_is_visible.c"
#include "client/menu/ui_menu_queries.c"
#include "client/menu/ui_script_visual_commands.c"
#include "client/menu/ui_menu_find_item_by_name.c"
#include "client/menu/ui_script_set_team_color.c"
#include "client/menu/ui_menu_visibility.c"
#include "client/menu/ui_menus_remove_from_stack.c"
#include "client/menu/ui_menus_menu_is_in_stack.c"
#include "client/menu/ui_menu_run_close_script.c"
#include "client/menu/ui_script_show.c"
#include "client/ui/menu/script_fade.c"
#include "client/menu/ui_script_fade_out.c"
#include "client/menu/ui_script_menu_navigation.c"
#include "client/menu/ui_motion.c"
#include "client/menu/ui_script_set_focus.c"
#include "client/menu/ui_script_cvar_commands.c"
#include "client/menu/ui_script_list_commands.c"
#include "client/menu/ui_script_dispatch.c"
#include "client/menu/ui_item_enable_cvar.c"
#include "client/menu/ui_item_set_focus.c"
#include "client/menu/ui_runtime.c"
#include "client/menu/ui_item_listbox_geometry.c"
#include "client/menu/ui_item_slider.c"
#include "client/menu/ui_item_list_box_over_lb.c"
#include "client/menu/ui_focus.c"
#include "client/menu/ui_item_ownerdraw_key.c"
#include "client/menu/ui_item_listbox_key.c"
#include "client/menu/ui_item_yesno.c"
#include "client/menu/ui_item_multi.c"
#include "client/menu/ui_item_textfield_key.c"
#include "client/menu/ui_capture.c"
#include "client/menu/ui_item_slider_handle_key.c"
#include "client/menu/ui_item_handle_key.c"
#include "client/menu/ui_item_action.c"
#include "client/menu/ui_menu_set_prev_cursor_item.c"
#include "client/menu/ui_menu_stack.c"
#include "client/menu/ui_key.c"
#include "client/menu/ui_item_corrected_text_rect.c"
#include "client/menu/ui_menu_handle_key.c"
#include "client/menu/ui_to_window_coords.c"
#include "client/menu/ui_item_text_extents.c"
#include "client/menu/ui_item_text_color.c"
#include "client/menu/ui_item_text_autowrap.c"
#include "client/menu/ui_item_text_wrap.c"
#include "client/menu/ui_item_text.c"
#include "client/menu/ui_item_textfield_paint.c"
#include "client/menu/ui_item_yes_no_paint.c"
#include "client/menu/ui_item_multi_paint.c"
#include "client/menu/ui_bindings.c"
#include "client/menu/ui_item_slider_paint.c"
#include "client/menu/ui_item_bind_paint.c"
#include "client/menu/ui_common_leaves.c"
#include "client/menu/ui_item_bind_key.c"
#include "client/menu/ui_adjust_from640.c"
#pragma optimize("p", on)
#include "client/menu/ui_item_model.c"
#pragma optimize("", on)
#include "client/menu/ui_item_asset_paint.c"
#include "client/menu/ui_item_listbox_paint.c"
#include "client/menu/ui_item_ownerdraw_paint.c"
#include "client/menu/ui_item_paint.c"
#include "client/menu/ui_menu_init.c"
#include "client/menu/ui_menu_get_focused_item.c"
#include "client/menu/ui_menu_feeder_scroll.c"
#include "client/menu/ui_menu_feeder_selection.c"
#include "client/menu/ui_menus_any_full_screen_visible.c"
#include "client/menu/ui_item_init.c"
#include "client/menu/ui_menu_handle_mouse_move.c"
#include "client/menu/ui_menu_paint.c"
#include "client/menu/ui_item_validate_type_data.c"
#include "client/menu/ui_keyword_hash.c"
#include "client/menu/ui_keyword_tables.c"
#include "client/menu/ui_item_parse_name.c"
#include "client/menu/ui_item_parse_textfile.c"
#include "client/menu/ui_item_parse_group.c"
#include "client/menu/ui_item_parse_model_animplay.c"
#include "client/menu/ui_item_parse_rect.c"
#include "client/menu/ui_item_parse_origin.c"
#include "client/menu/ui_item_parse_style.c"
#include "client/menu/ui_item_parse_columns.c"
#include "client/menu/ui_parse_direct_handlers.c"
#include "client/menu/ui_item_parse_cvarstrlist.c"
#include "client/menu/ui_item_parse_cvarfloatlist.c"
#include "client/menu/ui_parse_color_range.c"
#include "client/menu/ui_item_parse_add_color_range_rel.c"
#include "client/menu/ui_item_setup_keyword_hash.c"
#include "client/menu/ui_item_post_parse.c"
#include "client/menu/ui_menu_parse_font.c"
#include "client/menu/ui_menu_parse_name.c"
#include "client/ui/menu/menu_parse_visible.c"
#include "client/menu/ui_menu_parse_on_open.c"
#include "client/menu/ui_menu_parse_item_def.c"
#include "client/menu/ui_menu_parse_exec_key.c"
#include "client/menu/ui_keyword_dispatch.c"
#include "client/ui/menu/menu_count.c"
#include "client/menu/ui_menu_paint_all.c"
#include "client/ui/menu/display_dispatch.c"
#include "client/menu/ui_menu_get_at_point.c"
#include "client/menu/ui_display_mouse.c"
#include "client/menu/ui_display_cursor.c"
#include "client/menu/ui_display_key.c"
#include "client/menu/ui_content_cache.c"
