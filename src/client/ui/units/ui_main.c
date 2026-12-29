/* Retail ui ui_main translation unit: the module units in retail address order. */
#include "client/ui/abi/ui_module_abi.h"
#include "client/ui/module/ui_functions.h"
#include "client/ui/module/ui_globals.h"

/* Unit storage. Initialized .data follows definition order and a data
 * initializer's literals sit with the functions around its definition
 * (reverse function order), so Quake 3's top-of-file tables are defined
 * here and the others just before their functions below, in retail .data
 * order (0x4003fddc..0x400405af). */
/* Source: uo_ui_mp_x86.dll data 0x4003fddc..0x4003fe0b. */
static const char *ui_monthReferences[12] = {
    "EXE_MONTH_ABV_JANUARY",
    "EXE_MONTH_ABV_FEBRUARY",
    "EXE_MONTH_ABV_MARCH",
    "EXE_MONTH_ABV_APRIL",
    "EXE_MONTH_ABV_MAY",
    "EXE_MONTH_ABV_JUN",
    "EXE_MONTH_ABV_JULY",
    "EXE_MONTH_ABV_AUGUST",
    "EXE_MONTH_ABV_SEPTEMBER",
    "EXE_MONTH_ABV_OCTOBER",
    "EXE_MONTH_ABV_NOVEMBER",
    "EXE_MONTH_ABV_DECEMBER"
};

/* Source: uo_ui_mp_x86.dll data 0x4003fe0c..0x4003fe17 (writable .data, as
 * Q3's netSources; UI_OwnerDrawWidth reads the same table). */
const char *netSources[] = {
    "EXE_LOCAL", "EXE_INTERNET", "EXE_FAVORITES"
};
/* Quake 3's numNetSources and numServerFilters: unreferenced (the code uses
 * the constants), kept in retail's named .rdata group (0x4003264c,
 * 0x40032658) around serverFilters. */
const int numNetSources = 3;

/* Quake 3's serverFilters, defined after netSources as in Quake 3 (its
 * literal sits with the top-of-file tables, retail 0x400349d8). */
const uiServerFilter_t ui_serverFilters[UI_SERVER_FILTER_COUNT] = {
    { "EXE_ALL", "" }
};
const int numServerFilters = UI_SERVER_FILTER_COUNT;

#define UI_CVAR_SLOT_0 ui_arenasFile
#define UI_CVAR_SLOT_1 ui_allowVote
#define UI_CVAR_SLOT_2 ui_allowVoteMapRestart
#define UI_CVAR_SLOT_3 ui_allowVoteMapRotate
#define UI_CVAR_SLOT_4 ui_allowVoteTypeMap
#define UI_CVAR_SLOT_5 ui_allowVoteMap
#define UI_CVAR_SLOT_6 ui_allowVoteGameType
#define UI_CVAR_SLOT_7 ui_allowVoteKick
#define UI_CVAR_SLOT_8 ui_allowVoteClientKick
#define UI_CVAR_SLOT_9 ui_allowVoteTempBanUser
#define UI_CVAR_SLOT_10 ui_allowVoteTempBanClient
#define UI_CVAR_SLOT_11 ui_brass
#define UI_CVAR_SLOT_12 ui_marks
#define UI_CVAR_SLOT_13 ui_server1
#define UI_CVAR_SLOT_14 ui_server2
#define UI_CVAR_SLOT_15 ui_server3
#define UI_CVAR_SLOT_16 ui_server4
#define UI_CVAR_SLOT_17 ui_server5
#define UI_CVAR_SLOT_18 ui_server6
#define UI_CVAR_SLOT_19 ui_server7
#define UI_CVAR_SLOT_20 ui_server8
#define UI_CVAR_SLOT_21 ui_server9
#define UI_CVAR_SLOT_22 ui_server10
#define UI_CVAR_SLOT_23 ui_server11
#define UI_CVAR_SLOT_24 ui_server12
#define UI_CVAR_SLOT_25 ui_server13
#define UI_CVAR_SLOT_26 ui_server14
#define UI_CVAR_SLOT_27 ui_server15
#define UI_CVAR_SLOT_28 ui_server16
#define UI_CVAR_SLOT_29 ui_dedicated
#define UI_CVAR_SLOT_30 ui_smallFont
#define UI_CVAR_SLOT_31 ui_bigFont
#define UI_CVAR_SLOT_32 ui_extraBigFont
#define UI_CVAR_SLOT_33 ui_cdkeychecked
#define UI_CVAR_SLOT_34 ui_selectedPlayer
#define UI_CVAR_SLOT_35 ui_netSource
#define UI_CVAR_SLOT_36 ui_menuFiles
#define UI_CVAR_SLOT_37 ui_gameType
#define UI_CVAR_SLOT_38 ui_joinGameType
#define UI_CVAR_SLOT_39 ui_netGameType
#define UI_CVAR_SLOT_40 ui_netGameTypeName
#define UI_CVAR_SLOT_41 ui_newScriptMenu
#define UI_CVAR_SLOT_42 ui_newScriptMenuIndex
#define UI_CVAR_SLOT_43 ui_scriptMenu
#define UI_CVAR_SLOT_44 ui_scriptMenuIndex
#define UI_CVAR_SLOT_45 ui_scriptMenuAllowResponse
#define UI_CVAR_SLOT_46 ui_waitingScriptMenu
#define UI_CVAR_SLOT_47 ui_waitingScriptMenuIndex
#define UI_CVAR_SLOT_48 ui_waitingScriptMenuNoMouse
#define UI_CVAR_SLOT_49 ui_mapIndex
#define UI_CVAR_SLOT_50 ui_currentMap
#define UI_CVAR_SLOT_51 ui_currentNetMap
#define UI_CVAR_SLOT_52 ui_browserMaster
#define UI_CVAR_SLOT_53 ui_browserGameType
#define UI_CVAR_SLOT_54 ui_browserSortKey
#define UI_CVAR_SLOT_55 ui_browserShowFull
#define UI_CVAR_SLOT_56 ui_browserShowEmpty
#define UI_CVAR_SLOT_57 ui_browserShowPassword
#define UI_CVAR_SLOT_58 ui_browserShowNoPassword
#define UI_CVAR_SLOT_59 ui_browserShowPure
#define UI_CVAR_SLOT_60 ui_browserShowDedicated
#define UI_CVAR_SLOT_61 ui_browserShowJeeps
#define UI_CVAR_SLOT_62 ui_browserShowTanks
#define UI_CVAR_SLOT_63 ui_browserMod
#define UI_CVAR_SLOT_64 ui_browserFriendlyfire
#define UI_CVAR_SLOT_65 ui_browserKillcam
#define UI_CVAR_SLOT_66 ui_browserShowPunkBuster
#define UI_CVAR_SLOT_67 ui_serverStatusTimeOut
#define UI_CVAR_SLOT_68 ui_cmd
#define UI_CVAR_SLOT_69 ui_isSpectator
#define UI_CVAR_SLOT_70 ui_hudAlpha
#define UI_CVAR_SLOT_71 ui_languagewarnings
#define UI_CVAR_SLOT_72 ui_languagewarningsaserrors

#define UI_CVAR_ENTRY(index_, name_, default_, flags_) \
    { &UI_CVAR_SLOT_##index_, (name_), (default_), (flags_) }

/* Source: uo_ui_mp_x86.dll data 0x4003fe18..0x400402a7. */
cvarTable_t ui_cvarTable[UI_MAX_CVARS] = {
    UI_CVAR_ENTRY(0, "g_arenasFile", "", CVAR_ROM | CVAR_INIT),
    UI_CVAR_ENTRY(1, "g_allowvote", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(2, "g_allowVoteMapRestart", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(3, "g_allowVoteMapRotate", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(4, "g_allowVoteTypeMap", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(5, "g_allowVoteMap", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(6, "g_allowVoteGameType", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(7, "g_allowVoteKick", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(8, "g_allowVoteClientKick", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(9, "g_allowVoteTempBanUser", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(10, "g_allowVoteTempBanClient", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(11, "cg_brass", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(12, "cg_marks", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(13, "server1", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(14, "server2", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(15, "server3", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(16, "server4", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(17, "server5", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(18, "server6", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(19, "server7", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(20, "server8", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(21, "server9", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(22, "server10", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(23, "server11", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(24, "server12", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(25, "server13", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(26, "server14", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(27, "server15", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(28, "server16", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(29, "ui_dedicated", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(30, "ui_smallFont", "0.25", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(31, "ui_bigFont", "0.4", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(32, "ui_extraBigFont", "0.55", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(33, "ui_cdkeychecked", "0", CVAR_ROM),
    UI_CVAR_ENTRY(34, "cg_selectedPlayer", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(35, "ui_netSource", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(36, "ui_menuFiles", "ui_mp/menus.txt", CVAR_NONE),
    UI_CVAR_ENTRY(37, "ui_gametype", "3", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(38, "ui_joinGametype", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(39, "ui_netGametype", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(40, "ui_netGametypeName", "", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(41, "ui_newScriptMenu", "", CVAR_ROM),
    UI_CVAR_ENTRY(42, "ui_newScriptMenuIndex", "-1", CVAR_ROM),
    UI_CVAR_ENTRY(43, "ui_scriptMenu", "", CVAR_ROM),
    UI_CVAR_ENTRY(44, "ui_scriptMenuIndex", "-1", CVAR_ROM),
    UI_CVAR_ENTRY(45, "ui_scriptMenuAllowResponse", "1", CVAR_ROM),
    UI_CVAR_ENTRY(46, "ui_waitingScriptMenu", "", CVAR_ROM),
    UI_CVAR_ENTRY(47, "ui_waitingScriptMenuIndex", "-1", CVAR_ROM),
    UI_CVAR_ENTRY(48, "ui_waitingScriptMenuNoMouse", "0", CVAR_ROM),
    UI_CVAR_ENTRY(49, "ui_mapIndex", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(50, "ui_currentMap", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(51, "ui_currentNetMap", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(52, "ui_browserMaster", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(53, "ui_browserGameType", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(54, "ui_browserSortKey", "4", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(55, "ui_browserShowFull", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(56, "ui_browserShowEmpty", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(57, "ui_browserShowPassword", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(58, "ui_browserShowNoPassword", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(59, "ui_browserShowPure", "1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(60, "ui_browserShowDedicated", "0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(61, "ui_browserShowJeeps", "-1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(62, "ui_browserShowTanks", "-1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(63, "ui_browserMod", "-1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(64, "ui_browserFriendlyfire", "-1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(65, "ui_browserKillcam", "-1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(66, "ui_browserShowPunkBuster", "-1", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(67, "ui_serverStatusTimeOut", "7000", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(68, "ui_cmd", "", CVAR_NONE),
    UI_CVAR_ENTRY(69, "ui_isSpectator", "1", CVAR_NONE),
    UI_CVAR_ENTRY(70, "cg_hudAlpha", "1.0", CVAR_ARCHIVE),
    UI_CVAR_ENTRY(71, "cl_languagewarnings", "0", CVAR_NONE),
    UI_CVAR_ENTRY(72, "cl_languagewarningsaserrors", "0", CVAR_NONE)
};

// Source: uo_ui_mp_x86.dll data 0x400402a8; value 73.
int32_t ui_cvarCount = UI_MAX_CVARS;

#undef UI_CVAR_ENTRY







/* Explicit-zero .bss keeps definition order (retail 0x401c46a4..0x401c46b7):
 * Quake 3's defaultMenu (GetMenuBuffer's failure result), UI_FeederItemText's
 * lastTime, then the key-event, active-menu and download-estimate state. */
static char *uiMenuTextFailureResult = NULL;
int32_t ui_cachedServerInfoTime = 0;
qboolean ui_bypassMouseInput = 0;
int32_t ui_activeMenu = 0;
int32_t ui_downloadEstimateIndex = 0;

/* COMMON (tentative definitions): retail's ui_main group, ordered by a hash of
 * the names. The cvars take their Quake 3 vmCvar_t
 * names. ui_serverFilterType and ui_new are vmCvar_t in retail (the code
 * reads .integer at +0xc; ui_new is UI_LoadMenus' flag, Quake 3 ui_new).
 * activeFontIdx is a spelling for Text_SetActiveFont's store whose original
 * name is unknown. ui_ctf_capturelimit, ui_spSkill, ui_initialized and
 * ui_debug are Quake 3 Team Arena cvars with no remaining reference: retail
 * keeps four unreferenced vmCvar_t in this block (0x401f9260, 0x401f9920,
 * 0x401fa100, 0x401fb660), and these names reproduce their hash slots. */
vmCvar_t ui_arenasFile;
vmCvar_t ui_allowVote;
vmCvar_t ui_allowVoteMapRestart;
vmCvar_t ui_allowVoteMapRotate;
vmCvar_t ui_allowVoteTypeMap;
vmCvar_t ui_allowVoteMap;
vmCvar_t ui_allowVoteGameType;
vmCvar_t ui_allowVoteKick;
vmCvar_t ui_allowVoteClientKick;
vmCvar_t ui_allowVoteTempBanUser;
vmCvar_t ui_allowVoteTempBanClient;
vmCvar_t ui_brass;
vmCvar_t ui_marks;
vmCvar_t ui_server1;
vmCvar_t ui_server2;
vmCvar_t ui_server3;
vmCvar_t ui_server4;
vmCvar_t ui_server5;
vmCvar_t ui_server6;
vmCvar_t ui_server7;
vmCvar_t ui_server8;
vmCvar_t ui_server9;
vmCvar_t ui_server10;
vmCvar_t ui_server11;
vmCvar_t ui_server12;
vmCvar_t ui_server13;
vmCvar_t ui_server14;
vmCvar_t ui_server15;
vmCvar_t ui_server16;
vmCvar_t ui_dedicated;
vmCvar_t ui_smallFont;
vmCvar_t ui_bigFont;
vmCvar_t ui_extraBigFont;
vmCvar_t ui_cdkeychecked;
vmCvar_t ui_selectedPlayer;
vmCvar_t ui_netSource;
vmCvar_t ui_menuFiles;
vmCvar_t ui_gameType;
vmCvar_t ui_joinGameType;
vmCvar_t ui_netGameType;
vmCvar_t ui_netGameTypeName;
vmCvar_t ui_newScriptMenu;
vmCvar_t ui_newScriptMenuIndex;
vmCvar_t ui_scriptMenu;
vmCvar_t ui_scriptMenuIndex;
vmCvar_t ui_scriptMenuAllowResponse;
vmCvar_t ui_waitingScriptMenu;
vmCvar_t ui_waitingScriptMenuIndex;
vmCvar_t ui_waitingScriptMenuNoMouse;
vmCvar_t ui_mapIndex;
vmCvar_t ui_currentMap;
vmCvar_t ui_currentNetMap;
vmCvar_t ui_browserMaster;
vmCvar_t ui_browserGameType;
vmCvar_t ui_browserSortKey;
vmCvar_t ui_browserShowFull;
vmCvar_t ui_browserShowEmpty;
vmCvar_t ui_browserShowPassword;
vmCvar_t ui_browserShowNoPassword;
vmCvar_t ui_browserShowPure;
vmCvar_t ui_browserShowDedicated;
vmCvar_t ui_browserShowJeeps;
vmCvar_t ui_browserShowTanks;
vmCvar_t ui_browserMod;
vmCvar_t ui_browserFriendlyfire;
vmCvar_t ui_browserKillcam;
vmCvar_t ui_browserShowPunkBuster;
vmCvar_t ui_serverStatusTimeOut;
vmCvar_t ui_cmd;
vmCvar_t ui_isSpectator;
vmCvar_t ui_hudAlpha;
vmCvar_t ui_languagewarnings;
vmCvar_t ui_languagewarningsaserrors;
vmCvar_t ui_serverFilterType;
vmCvar_t ui_new;
vmCvar_t ui_ctf_capturelimit;
vmCvar_t ui_spSkill;
vmCvar_t ui_initialized;
vmCvar_t ui_debug;
uiInfo_t uiInfo;
int32_t activeFontIdx;

#include "client/ui/module/ui_vm_main.c"
#include "client/ui/render/ui_asset_cache.c"
#include "client/ui/render/ui_drawsideswithsize.c"
#include "client/ui/render/text_font_selection.c"
#include "client/ui/module/ui_postgame.c"
#include "client/ui/render/ui_draw_centered_pic.c"
#include "client/ui/module/ui_refresh.c"
#include "client/ui/module/ui_lifecycle.c"
#include "client/ui/common/ui_load_menu_text_file.c"
#include "client/ui/menu/asset_parse.c"
#include "client/ui/menu/ui_get_font_info.c"
#include "client/ui/memory/ui_report.c"
#include "client/ui/menu/ui_parse_menu.c"
#include "client/ui/menu/load_script_menu.c"
#include "client/ui/menu/load_menu.c"
#include "client/ui/menu/ui_load_menus.c"
#include "client/ui/menu/ui_load.c"
/* Source: uo_ui_mp_x86.dll data 0x400402b0..0x40040303 (Quake 3's
 * handicapValues: 21 entries, 8-aligned; 0x400402ac is padding after
 * ui_cvarCount). Callers index backward from the final NULL slot at
 * 0x40040300. Writable .data in retail, so the pointers are not const. */
const char *ui_handicapLabels[21] = {
    "None", "95", "90", "85", "80", "75", "70", "65", "60",
    "55", "50", "45", "40", "35", "30", "25", "20", "15", "10",
    "5", NULL
};

#include "client/ui/state/ui_draw_handicap.c"
#include "client/ui/state/ui_draw_game_type.c"
#include "client/ui/state/ui_draw_net_game_type.c"
#include "client/ui/state/ui_draw_join_game_type.c"
#include "client/ui/state/ui_draw_preview_cinematic.c"
#include "client/ui/state/ui_draw_map_preview.c"
#include "client/ui/state/ui_validate_map_preview_selection.c"
#include "client/ui/state/ui_draw_net_source.c"
#include "client/ui/state/ui_draw_net_map_preview.c"
#include "client/ui/state/ui_draw_net_map_cinematic.c"
#include "client/ui/state/ui_draw_net_filter.c"
#include "client/ui/state/ui_display_names.c"
#define UI_HANDICAP_MAXIMUM UI_HANDICAP_MAXIMUM__ui_owner_draw_width
#define UI_HANDICAP_MINIMUM UI_HANDICAP_MINIMUM__ui_owner_draw_width
#define UI_HANDICAP_STEP UI_HANDICAP_STEP__ui_owner_draw_width
#include "client/ui/state/ui_owner_draw_width.c"
#undef UI_HANDICAP_MAXIMUM
#undef UI_HANDICAP_MINIMUM
#undef UI_HANDICAP_STEP
#include "client/ui/state/ui_build_player_list.c"
#include "client/ui/state/ui_draw_server_refresh_date.c"
#include "client/ui/state/ui_draw_server_refresh_totals.c"
#include "client/ui/state/ui_draw_key_bind_status.c"
#include "client/ui/state/ui_draw_gl_info.c"
#define UI_OWNERDRAW_GAMETYPE UI_OWNERDRAW_GAMETYPE__ui_owner_draw
#define UI_OWNERDRAW_HANDICAP UI_OWNERDRAW_HANDICAP__ui_owner_draw
#define UI_OWNERDRAW_KEY_STATUS UI_OWNERDRAW_KEY_STATUS__ui_owner_draw
#define UI_OWNERDRAW_NETSOURCE UI_OWNERDRAW_NETSOURCE__ui_owner_draw
#define UI_OWNERDRAW_REFRESH_DATE UI_OWNERDRAW_REFRESH_DATE__ui_owner_draw
#define UI_OWNERDRAW_REFRESH_TOTALS UI_OWNERDRAW_REFRESH_TOTALS__ui_owner_draw
#define UI_OWNERDRAW_SERVERFILTER UI_OWNERDRAW_SERVERFILTER__ui_owner_draw
#include "client/ui/state/ui_owner_draw.c"
#undef UI_OWNERDRAW_GAMETYPE
#undef UI_OWNERDRAW_HANDICAP
#undef UI_OWNERDRAW_KEY_STATUS
#undef UI_OWNERDRAW_NETSOURCE
#undef UI_OWNERDRAW_REFRESH_DATE
#undef UI_OWNERDRAW_REFRESH_TOTALS
#undef UI_OWNERDRAW_SERVERFILTER
#include "client/ui/state/ui_owner_draw_visible.c"
#define UI_HANDICAP_MAXIMUM UI_HANDICAP_MAXIMUM__ui_handicap_handle_key
#define UI_HANDICAP_MINIMUM UI_HANDICAP_MINIMUM__ui_handicap_handle_key
#define UI_HANDICAP_STEP UI_HANDICAP_STEP__ui_handicap_handle_key
#include "client/ui/input/ui_handicap_handle_key.c"
#undef UI_HANDICAP_MAXIMUM
#undef UI_HANDICAP_MINIMUM
#undef UI_HANDICAP_STEP
#include "client/ui/input/ui_game_type_handle_key.c"
#include "client/ui/input/ui_net_game_type_handle_key.c"
#include "client/ui/input/ui_join_game_type_handle_key.c"
#define UI_SERVER_REBUILD_FORCE UI_SERVER_REBUILD_FORCE__ui_net_source_handle_key
#include "client/ui/input/ui_net_source_handle_key.c"
#undef UI_SERVER_REBUILD_FORCE
#define UI_SERVER_REBUILD_FORCE UI_SERVER_REBUILD_FORCE__ui_net_filter_handle_key
#include "client/ui/input/ui_net_filter_handle_key.c"
#undef UI_SERVER_REBUILD_FORCE
#define UI_OWNERDRAW_GAMETYPE UI_OWNERDRAW_GAMETYPE__ui_owner_draw_handle_key
#define UI_OWNERDRAW_HANDICAP UI_OWNERDRAW_HANDICAP__ui_owner_draw_handle_key
#define UI_OWNERDRAW_JOINGAMETYPE UI_OWNERDRAW_JOINGAMETYPE__ui_owner_draw_handle_key
#define UI_OWNERDRAW_NETGAMETYPE UI_OWNERDRAW_NETGAMETYPE__ui_owner_draw_handle_key
#define UI_OWNERDRAW_NETSOURCE UI_OWNERDRAW_NETSOURCE__ui_owner_draw_handle_key
#define UI_OWNERDRAW_SERVERFILTER UI_OWNERDRAW_SERVERFILTER__ui_owner_draw_handle_key
#include "client/ui/input/ui_owner_draw_handle_key.c"
#undef UI_OWNERDRAW_GAMETYPE
#undef UI_OWNERDRAW_HANDICAP
#undef UI_OWNERDRAW_JOINGAMETYPE
#undef UI_OWNERDRAW_NETGAMETYPE
#undef UI_OWNERDRAW_NETSOURCE
#undef UI_OWNERDRAW_SERVERFILTER
#include "client/ui/state/ui_get_value.c"
#include "client/ui/browser/ui_servers_sort.c"
#include "client/ui/state/ui_load_mods.c"
#include "client/ui/state/ui_load_movies.c"
#include "client/ui/state/ui_load_demos.c"
#include "client/ui/state/ui_empty_callbacks.c"
#include "client/ui/menu/menu_named_item_mutation.c"
#include "client/ui/input/ui_check_exec_key.c"
#include "client/ui/state/ui_update.c"
#include "client/ui/state/ui_verify_language.c"
#include "client/ui/browser/ui_add_server_to_favorites.c"
#include "client/ui/browser/ui_update_display_servers.c"
#define UI_LANGUAGE_BUFFER_SIZE UI_LANGUAGE_BUFFER_SIZE__ui_run_menu_script
#include "client/ui/state/ui_run_menu_script.c"
#undef UI_LANGUAGE_BUFFER_SIZE
#include "client/ui/state/ui_getteamcolor.c"
#include "client/ui/state/ui_select_current_game_type.c"
#include "client/ui/state/ui_map_count_by_game_type.c"
#define UI_MAP_FEEDER UI_MAP_FEEDER__ui_select_current_map
#define UI_SERVERINFO_BUFFER_SIZE UI_SERVERINFO_BUFFER_SIZE__ui_select_current_map
#define UI_SERVERINFO_CONFIG_STRING UI_SERVERINFO_CONFIG_STRING__ui_select_current_map
#include "client/ui/state/ui_select_current_map.c"
#undef UI_MAP_FEEDER
#undef UI_SERVERINFO_BUFFER_SIZE
#undef UI_SERVERINFO_CONFIG_STRING
#include "client/ui/browser/ui_display_server_list.c"
#include "client/ui/browser/ui_clear_displayed_servers.c"
#include "client/ui/browser/ui_build_server_display_list.c"
typedef enum {
    UI_STATUS_VALUE_TEXT,
    UI_STATUS_VALUE_BOOLEAN,
    UI_STATUS_VALUE_FRIENDLY_FIRE
} uiStatusValueType_t;

/* Q3 serverStatusCvar_t with UO's value-display type. */
typedef struct {
    char *name, *altName;
    uiStatusValueType_t type;
} serverStatusCvar_t;

/* Source: uo_ui_mp_x86.dll data 0x40040308..0x40040433; NULL-terminated
 * (the loop at 0x4000ded0 stops on a null name). */
serverStatusCvar_t serverStatusCvars[] = {
    {"sv_hostname", "@EXE_SV_INFO_SERVERNAME", UI_STATUS_VALUE_TEXT},
    {"address", "@EXE_SV_INFO_ADDRESS", UI_STATUS_VALUE_TEXT},
    {"pswrd", "@EXE_SV_INFO_PASSWORD", UI_STATUS_VALUE_BOOLEAN},
    {"gamename", "@EXE_SV_INFO_GAMENAME", UI_STATUS_VALUE_TEXT},
    {"g_gametype", "@EXE_SV_INFO_GAMETYPE", UI_STATUS_VALUE_TEXT},
    {"sv_pure", "@EXE_SV_INFO_PURE", UI_STATUS_VALUE_BOOLEAN},
    {"mapname", "@EXE_SV_INFO_MAP", UI_STATUS_VALUE_TEXT},
    {"shortversion", "@EXE_SV_INFO_VERSION", UI_STATUS_VALUE_TEXT},
    {"protocol", "@EXE_SV_INFO_PROTOCOL", UI_STATUS_VALUE_TEXT},
    {"sv_maxping", "@EXE_SV_INFO_MAXPING", UI_STATUS_VALUE_TEXT},
    {"sv_minping", "@EXE_SV_INFO_MINPING", UI_STATUS_VALUE_TEXT},
    {"sv_maxrate", "@EXE_SV_INFO_MAXRATE", UI_STATUS_VALUE_TEXT},
    {"sv_floodprotect", "@EXE_SV_INFO_FLOODPROTECT",
     UI_STATUS_VALUE_BOOLEAN},
    {"sv_allowanonymous", "@EXE_SV_INFO_ALLOWANON", UI_STATUS_VALUE_TEXT},
    {"sv_maxclients", "@EXE_SV_INFO_MAXCLIENTS", UI_STATUS_VALUE_TEXT},
    {"sv_privateclients", "@EXE_SV_INFO_PRIVATECLIENTS",
     UI_STATUS_VALUE_TEXT},
    {"scr_friendlyFire", "@EXE_SV_INFO_FRIENDLY_FIRE",
     UI_STATUS_VALUE_FRIENDLY_FIRE},
    {"fs_game", "@EXE_SV_INFO_MOD", UI_STATUS_VALUE_TEXT},
    {"mod", "@MENU_MODS", UI_STATUS_VALUE_BOOLEAN},
    {"scr_killcam", "@EXE_SV_INFO_KILLCAM", UI_STATUS_VALUE_BOOLEAN},
    {"sv_punkbuster", "@PATCH_1_3_PUNKBUSTER", UI_STATUS_VALUE_BOOLEAN},
    {"scr_allow_jeeps", "@GMI_EXE_SV_INFO_ALLOW_JEEPS",
     UI_STATUS_VALUE_BOOLEAN},
    {"scr_allow_tanks", "@GMI_EXE_SV_INFO_ALLOW_TANKS",
     UI_STATUS_VALUE_BOOLEAN},
    {"g_timeoutsallowed", "@PATCH_1_5_SV_INFO_TIMEOUTSALLOWED",
     UI_STATUS_VALUE_TEXT},
    {NULL, NULL, UI_STATUS_VALUE_TEXT}
};

#include "client/ui/state/ui_sort_server_status_info.c"
#include "client/ui/state/ui_get_server_status_info.c"
#include "client/ui/common/stristr.c"
#include "client/ui/state/ui_build_find_player_list.c"
#include "client/ui/state/ui_build_server_status.c"
#include "client/ui/state/ui_feeder_count.c"
#include "client/ui/state/ui_selected_map.c"
#include "client/ui/browser/ui_pending_pings.c"
#include "client/ui/state/ui_feederadditem.c"
#include "client/ui/common/ui_file_text.c"
#define UI_SERVER_INFO_SIZE UI_SERVER_INFO_SIZE__ui_feeder_item_text
/* Source: uo_ui_mp_x86.dll data 0x40040434; Quake 3's lastColumn in
 * UI_FeederItemText. */
int32_t ui_cachedServerInfoColumn = -1;

#include "client/ui/state/ui_feeder_item_text.c"
#undef UI_SERVER_INFO_SIZE
#include "client/ui/state/ui_feeder_item_image.c"
#include "client/ui/browser/ui_sync_server_list_selection.c"
#define UI_SERVER_INFO_SIZE UI_SERVER_INFO_SIZE__ui_feeder_selection
#define UI_SERVER_STATUS_FEEDER UI_SERVER_STATUS_FEEDER__ui_feeder_selection
#include "client/ui/state/ui_feeder_selection.c"
#undef UI_SERVER_INFO_SIZE
#undef UI_SERVER_STATUS_FEEDER
#include "client/ui/state/ui_get_game_types_list.c"
#include "client/ui/module/ui_pause.c"
#include "client/ui/render/ui_cinematic.c"
#define UI_NO_CINEMATIC UI_NO_CINEMATIC__ui_init
#include "client/ui/module/ui_init.c"
#undef UI_NO_CINEMATIC
#include "client/ui/module/ui_key_event.c"
#include "client/ui/module/ui_input.c"
#include "client/ui/module/_ui_getactivemenu.c"
#include "client/ui/module/ui_set_active_menu.c"
#include "client/ui/module/ui_isfullscreen.c"
#include "client/ui/state/ui_download_format.c"
#include "client/ui/render/text_paint_center.c"
#define UI_BYTES_PER_KILOBYTE UI_BYTES_PER_KILOBYTE__ui_display_download_info
// Source: uo_ui_mp_x86.dll data 0x40040438..0x4004046f (external so the map names them).
char ui_downloadLabelDownloading[16] = "EXE_DOWNLOADING";
// 0x40040448
char ui_downloadLabelEstimatedTime[20] = "EXE_EST_TIME_LEFT";
// 0x4004045c
char ui_downloadLabelTransferRate[20] = "EXE_TRANS_RATE";

// Source: uo_ui_mp_x86.dll 0x40040470..0x400405af.
int32_t ui_downloadEstimates[UI_DOWNLOAD_ESTIMATE_SAMPLES] = {
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60,
    60, 60, 60, 60, 60, 60, 60, 60, 60, 60
};

#include "client/ui/state/ui_display_download_info.c"
#undef UI_BYTES_PER_KILOBYTE
#include "client/ui/module/ui_draw_connect_screen.c"
#include "client/ui/state/ui_cvars.c"
#include "client/ui/browser/ui_server_refresh_stop.c"
#define UI_NO_CURRENT_SERVER UI_NO_CURRENT_SERVER__ui_server_refresh
#define UI_SERVER_LIST_FEEDER UI_SERVER_LIST_FEEDER__ui_server_refresh
#define UI_SERVER_REBUILD_COUNT_CHANGED UI_SERVER_REBUILD_COUNT_CHANGED__ui_server_refresh
#define UI_SERVER_REBUILD_FINAL UI_SERVER_REBUILD_FINAL__ui_server_refresh
#include "client/ui/browser/ui_server_refresh.c"
#undef UI_NO_CURRENT_SERVER
#undef UI_SERVER_LIST_FEEDER
#undef UI_SERVER_REBUILD_COUNT_CHANGED
#undef UI_SERVER_REBUILD_FINAL
#define UI_ALL_SERVERS UI_ALL_SERVERS__ui_server_refresh_start
#include "client/ui/browser/ui_server_refresh_start.c"
#undef UI_ALL_SERVERS
#include "client/ui/common/ui_config_string.c"
#include "client/ui/localization/ui_safe_translate.c"
#include "client/math/client_rounding.c"
