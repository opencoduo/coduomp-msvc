/* Retail cgame cg_weapons translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
/* Source: uo_cgame_mp_x86.dll 0x301698c4 (.data); refs=1 width=4; first=0x3004622e; owner=item_listbox_paint.
 * Example: 3004622e   89 15 c4 98 16 30            MOV dword ptr [0x301698c4],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x301698c8 (.data); refs=1 width=4; first=0x30046234; owner=item_listbox_paint.
 * Example: 30046234   a3 c8 98 16 30               MOV [0x301698c8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x301698e0..0x3016a9e0 (.data).
 * Loader-zero storage emitted between cg_brassEffectOrigin and the voice-chat
 * tables (0x301698cc..0x301698df is COMMON alignment). No PE relocation,
 * initialized pointer, or instruction references any byte in this interval.
 * Preserve it as an explicitly inert aggregate; its original identity and field
 * subdivision have no observable behavior in this build. a COMMON of the
 * cg_weapons group, which places it after cg_brassEffectOrigin as retail. */
uint8_t ui_unreferencedAggregateStorage[4352];
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x301698c0 (.data); refs=3 width=4; first=0x30046228; owner=item_listbox_paint.
 * Example: 30046228   89 0d c0 98 16 30            MOV dword ptr [0x301698c0],ECX | 30047c99   68 c0 98 16 30               PUSH 0x301698c0 | 30047cfb   68 c0 98 16 30               PUSH 0x301698c0
 */
vec3_t cg_brassEffectOrigin;
/* Retail .bss 0x30134d0c: an unreferenced explicit-zero dword between
 * cg_view's cg_skyboxFogConfigured and the weapon-select latches below; the
 * original name and owner are unknown (kept here for the retail layout). */
int32_t cg_unreferenced_30134d0c = 0;
/* Source: uo_cgame_mp_x86.dll 0x30134d10 (.data); refs=3 width=4; first=0x30046e27; owner=cg_registergraphics.
 * Example: 30046e27   89 0d 10 4d 13 30            MOV dword ptr [0x30134d10],ECX | 30046ec8   39 05 10 4d 13 30            CMP dword ptr [0x30134d10],EAX | 30046ed0   a3 10 4d 13 30               MOV [0x30134d10],EAX
 */
int32_t cg_weaponSelectPreviousSlot = 0;
/* Source: uo_cgame_mp_x86.dll 0x30134d14 (.data); refs=4 width=4; first=0x30046e2d; owner=cg_registergraphics.
 * Example: 30046e2d   89 35 14 4d 13 30            MOV dword ptr [0x30134d14],ESI | 30046ed5   89 35 14 4d 13 30            MOV dword ptr [0x30134d14],ESI | 30046ee0   a1 14 4d 13 30               MOV EAX,[0x30134d14]
 */
int32_t cg_weaponSelectPreviousWeapon = 0;
/* Source: uo_cgame_mp_x86.dll 0x300dca18 (.data); refs=2 width=4; first=0x30045579; owner=cg_drawplayerstance.
 * Example: 30045579   39 2d 18 ca 0d 30            CMP dword ptr [0x300dca18],EBP | 3004558c   89 2d 18 ca 0d 30            MOV dword ptr [0x300dca18],EBP
 */
static int32_t cg_fakeTrajectoryEntity;
/* Source: uo_cgame_mp_x86.dll 0x300dca1c (.data); refs=18 width=4; first=0x30046e1d; owner=cg_registergraphics.
 * Example: 30046e1d   c7 05 1c ca 0d 30 00 00 00 00 MOV dword ptr [0x300dca1c],0x0 | 30046ef2   c7 05 1c ca 0d 30 00 00 80 3f MOV dword ptr [0x300dca1c],0x3f800000 | 30046efe   c7 05 1c ca 0d 30 00 00 80 bf MOV dword ptr [0x300dca1c],0xbf800000
 */
#define cg_weaponSelectTransition g_cg_weaponSelectTransition
static float g_cg_weaponSelectTransition;
/* Source: uo_cgame_mp_x86.dll 0x300dca20 (.data); refs=2 width=4; first=0x3004555b; owner=cg_drawplayerstance.
 * Example: 3004555b   8b 0d 20 ca 0d 30            MOV ECX,dword ptr [0x300dca20] | 30045587   a3 20 ca 0d 30               MOV [0x300dca20],EAX
 */
#define cg_fakeTrajectoryTime cg_fakeTrajectoryTime4
static int32_t cg_fakeTrajectoryTime4;
/* Source: uo_cgame_mp_x86.dll 0x30085eec (.data); refs=6 width=4; first=0x300463f5; owner=item_listbox_paint. */
const char *cg_muzzleTagNames[6] = {
    cg_muzzleFlashTagName, /* [0] 0x300772c0 */
    "tag_flash_11",        /* [1] 0x3007ac38 */
    "tag_flash_2",         /* [2] 0x3007ac2c */
    "tag_flash_22",        /* [3] 0x3007ac1c */
    "tag_altfire",         /* [4] 0x3007ac10 */
    "tag_secondary_flash", /* [5] 0x3007abfc */
};
/* Source: uo_cgame_mp_x86.dll 0x30085f04..0x30085f20 (.data). */
float cg_muzzleEffectBoundsAndBias[7] = {
    -4.0f, -4.0f, -4.0f, 4.0f, 4.0f, 4.0f, 0.0f
};
/* 0x30085efc and 0x30085f00 are cg_muzzleTagNames[4] and [5], not standalone
 * globals; their direct dword loads select tag_altfire/tag_secondary_flash. */
#include "client/cgame/weapons/cg_stopallweaponanims.c"
#include "client/cgame/weapons/cg_startweaponanim.c"
#include "client/cgame/weapons/cg_playadsanim.c"
#include "client/cgame/weapons/cg_processweaponnotetracks.c"
#include "client/cgame/weapons/cg_weaponrunxmodelanims.c"
#include "client/cgame/weapons/cg_resetweaponanimtrees.c"
#pragma optimize("p", on)
#include "client/cgame/weapons/cg_spawnrailcoresegment.c"
#pragma optimize("", on)
#include "client/cgame/weapons/cg_railtrail.c"
#include "client/cgame/weapons/cg_weapondobjhandle.c"
#include "client/cgame/weapons/cg_registerweapon.c"
#include "client/cgame/weapons/cg_refreshweapondobjmodelset.c"
#include "client/cgame/weapons/cg_refreshweaponinfosforconfigstring.c"
#include "client/cgame/weapons/cg_freeweapondobjhandles.c"
#include "client/cgame/weapons/cg_registeritemvisuals.c"
#include "client/cgame/weapons/cg_registeritems.c"
#include "client/cgame/weapons/cg_weaponsway_applyshellshock.c"
#include "client/cgame/functions/cg_calculateweaponposition_swaymovement.c"
#include "client/cgame/weapons/cg_calcweaponmovementangles.c"
#include "client/cgame/weapons/cg_applyweaponmovementangles.c"
#include "client/cgame/weapons/cg_spineffectpointtoworld.c"
#include "client/cgame/weapons/cg_calcadsviewoffset.c"
#include "client/cgame/weapons/cg_calcviewleankickoffset.c"
#include "client/cgame/weapons/cg_trackadszoomdirection.c"
#pragma optimize("p", on)
#include "client/cgame/weapons/cg_faketrajectoryeffects.c"
#pragma optimize("", on)
#include "client/cgame/weapons/cg_playfxonweapontag.c"
#include "client/cgame/weapons/cg_addplayerweapon.c"
#include "client/cgame/weapons/cg_perturbcamera.c"
#include "client/cgame/weapons/cg_addviewweapon.c"
#include "client/cgame/weapons/cg_drawweaponselectkeyhint.c"
#include "client/cgame/weapons/cg_drawweaponselect.c"
#include "client/cgame/weapons/cg_isweaponheld.c"
#include "client/cgame/weapons/cg_selectweaponindex.c"
#include "client/cgame/weapons/cg_altweapon_f.c"
#include "client/cgame/functions/cg_selectweapon.c"
#include "client/cgame/weapons/console_commands.c"
#include "client/cgame/weapons/cg_outofammochange.c"
#include "client/cgame/weapons/cg_weaponslot_f.c"
#include "client/cgame/weapons/cg_selectfirstweaponinslot.c"
#include "client/cgame/weapons/cg_selectfirstweaponnotinslot.c"
#include "client/cgame/weapons/cg_cycleweap.c"
#include "client/cgame/weapons/cg_ejectweaponbrass.c"
#include "client/cgame/weapons/cg_fireweapon.c"
#include "client/cgame/weapons/cg_spawnscalefadesprite.c"
#include "client/cgame/weapons/cg_whizbysound.c"
#pragma optimize("p", on)
#include "client/cgame/weapons/cg_spawntracerline.c"
#pragma optimize("", on)
#include "client/cgame/weapons/cg_drawmovingtracerpoly.c"
#include "client/cgame/weapons/cg_spawnmovingtracer.c"
#include "client/cgame/weapons/cg_calcmuzzlepoint.c"
#include "client/cgame/weapons/cg_spawntracer.c"
#include "client/cgame/weapons/cg_bullethitevent.c"
#include "client/cgame/weapons/cg_modeleventfireweapon.c"
#include "client/cgame/weapons/cg_weaponupdateloopingsound.c"
