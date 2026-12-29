/* Retail game bg weapons translation unit (0x2000f7c0..0x20016230), module units in retail address order. */
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself; the game units include them in retail order. */
#define BG_UNIT_PIECES
/* The ammo and clip registries are unit-local statics in bg_weapon_files.c
 * (retail .bss 0x200a89a8..0x200a95b7). A unit's .bss is ordered by a
 * hash of the symbol names; these unit-local
 * spellings reproduce retail's order (the original names are unknown). */
#define bg_ammoClipNames bg_clipNames
#define bg_sharedAmmoCapNames bg_sharedAmmoCaps
#define bg_numAmmoClips bg_ammoClipCount
#define bg_numSharedAmmoCaps bg_sharedAmmoCapCount
#define bg_sharedAmmoCapSizes s_sharedAmmoCapSizes
#include "server/game/bg_weapons_data.c"
#include "bg/bg_weapon_names.c"
#include "bg/bg_bullet_spread.c"
#include "bg/bg_weapon_parse.c"
#include "server/game/bg_weapon_files.c"
#include "bg/bg_weapon_alloc.c"
#include "server/game/bg_weapon_files_load.c"
#include "bg/bg_weapon_setup.c"
#include "server/game/bg_weapon_files_info.c"
#include "bg/bg_weapon_registry.c"
#include "bg/bg_weapon_inventory.c"
#include "bg/bg_weapon_spread.c"
#include "bg/bg_ads.c"
#include "bg/bg_weapon_interrupt.c"
#include "bg/bg_weapon_ammo_registry.c"
#include "server/game/bg_weapon_files_ammo.c"
#include "bg/bg_weapon_reload.c"
#include "bg/bg_weapon_ammo.c"
#include "bg/bg_weapon_animation_state.c"
#include "bg/bg_weapon_rechamber.c"
#include "bg/bg_weapon_reload_begin.c"
#include "bg/bg_weapon_transition.c"
#include "bg/bg_weapon_reload_finish.c"
#include "bg/bg_weapon_deploy_check.c"
#include "bg/bg_weapon_reload_clip_only.c"
#define BG_AIM_SPREAD_POOLED
#include "bg/bg_aim_spread.c"
#undef BG_AIM_SPREAD_POOLED
#include "bg/bg_weapon_time_adjust.c"
#include "bg/bg_weapon_change_check.c"
#include "bg/bg_weapon_firing.c"
#include "bg/bg_weapon_driver.c"
#include "bg/bg_weapon_debug.c"
#include "bg/bg_bob.c"
#include "bg/bg_weapon_position_base.c"
#include "bg/bg_weapon_position_base_angles.c"
#include "bg/bg_weapon_position_idle.c"
#include "bg/bg_weapon_position_bob.c"
#include "bg/bg_weapon_position_damage.c"
#include "bg/bg_weapon_recoil_single.c"
#include "bg/bg_weapon_position_recoil.c"
#include "bg/bg_weapon_angles.c"
#include "bg/bg_view_damage.c"
#include "bg/bg_view_velocity.c"
#include "bg/bg_view_angles.c"
#include "bg/bg_weapon_sway.c"
#include "bg/bg_weapon_recoil.c"
