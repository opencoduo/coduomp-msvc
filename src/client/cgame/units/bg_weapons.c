/* Retail cgame bg_weapons translation unit: the module units in retail address order. */
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself. */
#define BG_UNIT_PIECES
#include "bg/bg_weapon.h"

/* Unit-local ammo and clip registries: retail .bss
 * 0x300a7828..0x300a8437, as game (bg_weapon_files.c); these spellings
 * reproduce retail's name-hashed order (the original names are unknown).
 * bg_numWeapons and bg_weaponInfos are the unit's explicit-zero globals
 * (retail 0x30134cd4, 0x30134cd8); the weapon debug and bob cvars are its
 * COMMON group (retail 0x30538800..). */
#define bg_ammoClipNames bg_clipNames
#define bg_sharedAmmoCapNames bg_sharedAmmoCaps
#define bg_numAmmoClips bg_ammoClipCount
#define bg_numSharedAmmoCaps bg_sharedAmmoCapCount
#define bg_sharedAmmoCapSizes s_sharedAmmoCapSizes
static const char *bg_ammoTypeNames[MAX_AMMO_TYPES];
static int32_t bg_ammoTypeMax[MAX_AMMO_TYPES];
static int32_t bg_numAmmoTypes;
static const char *bg_sharedAmmoCapNames[MAX_AMMO_TYPES];
static int32_t bg_sharedAmmoCapSizes[MAX_AMMO_TYPES];
static int32_t bg_numSharedAmmoCaps;
static const char *bg_ammoClipNames[MAX_AMMO_TYPES];
static int32_t bg_ammoClipSizes[MAX_AMMO_TYPES];
static int32_t bg_numAmmoClips;
int bg_numWeapons = 0;
weaponInfo_t **bg_weaponInfos = NULL;
static const char *bg_weaponEmptyString;
vmCvar_t bg_debugWeaponAnim;
vmCvar_t bg_debugWeaponMessages;
vmCvar_t bg_debugWeaponState;
vmCvar_t bg_bobAmplitudeStanding;
vmCvar_t bg_bobAmplitudeDucked;
vmCvar_t bg_bobAmplitudeProne;
vmCvar_t bg_bobMax;

/* The unit's initialized data: retail .data 0x300842e0.., as game
 * (bg_weapons_data.c), then the debug latches after the parse tables. */
/* Source: uo_cgame_mp_x86.dll 0x300842e0 (.data); refs=2 width=4; first=0x30014a9a.
 * Example: 30014a9a   8b 15 e0 42 08 30            MOV EDX,dword ptr [0x300842e0] | 30014bd7   8b 15 e0 42 08 30            MOV EDX,dword ptr [0x300842e0]
 * Debug tag string pointer read as the "%s" of the shared " %i %s_" line prefix.
 * Static initializer holds .rdata 0x30074ab4 = "CG" (the cgame subsystem tag). */
const char *PMDebugPrefix = "CG";
/* Source: uo_cgame_mp_x86.dll 0x300842e4 (.data); refs=1 width=4; first=0x3000ffa0; owner=pm_setmovementdir. */
const char *bg_weaponDefsPath = "weapons/mp";

#include "bg/bg_weapon_names.c"
#include "bg/bg_bullet_spread.c"
#include "bg/bg_weapon_parse.c"
/* Source: uo_cgame_mp_x86.dll 0x30085164 (.data); refs=2 width=4; first=0x30014a8e.
 * Example: 30014a8e   39 35 64 51 08 30            CMP dword ptr [0x30085164],ESI | 30014ab4   89 35 64 51 08 30            MOV dword ptr [0x30085164],ESI
 * Last-logged weaponState cached by PM_Weapon_PrintWeaponState (0x30014a80).
 * Initialized to -1 (no state logged yet); written only by that logger. */
int32_t PMDebugLastWeaponState = -1;
/* Source: uo_cgame_mp_x86.dll 0x30085168 (.data); refs=1 width=4; first=0x30014bfe.
 * Example: 30014bfe   89 35 68 51 08 30            MOV dword ptr [0x30085168],ESI
 * Last-logged weapon-anim pose latched by PM_Weapon_PrintWeaponAnim (0x30014bd0),
 * write-only (never read back). Initialized to -1. The anim-pose twin of
 * PMDebugLastWeaponState; repaired from the mechanical uint32_t/owner label. */
uint32_t PMDebugLastWeaponAnim = (uint32_t)0xffffffffu;
#include "client/cgame/bg/cg_copystring.c"
#include "client/cgame/bg/cg_weaponinfosetstring.c"
#include "client/cgame/bg/cg_allocweaponinfo.c"
#include "client/cgame/bg/bg_parseweaponinfofiles.c"
#include "bg/bg_weapon_setup.c"
#include "client/cgame/functions/recovered_misc_tiny_leaves.c"
#include "client/cgame/bg/initweaponinfo.c"
#include "bg/bg_weapon_registry.c"
#include "bg/bg_weapon_inventory.c"
#include "bg/bg_weapon_spread.c"
#include "bg/bg_ads.c"
#include "bg/bg_weapon_interrupt.c"
#include "bg/bg_weapon_ammo_registry.c"
#include "client/cgame/functions/bg_weaponammo.c"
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
