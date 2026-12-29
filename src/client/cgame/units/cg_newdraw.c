/* Retail cgame cg_newdraw translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x30134d04 (.data). cg_statBarDisplayFrac — the
 * smoothed/trailing fill fraction of the HUD stat bar (FLD/FST/FSUBR float).
 * Consumed only by CG_DrawPlayerBarHealth (0x3002f9d0). Zero-initialized. */
float cg_statBarDisplayFrac = 0.0f;
/* Source: uo_cgame_mp_x86.dll 0x300db888..0x300dbc88 (.data); 1024-byte result buffer.
 * cg_translatedLocationString — the static buffer CG_GetTranslatedLocationString
 * (0x300310b0) builds an untranslated location name into. */
static char cg_translatedLocationString[MAX_STRING_CHARS];
/* Source: uo_cgame_mp_x86.dll 0x30085d9c (.data): an unreferenced int initialised
 * to -1 between the number shader names and the stance-hint state. Quake 3
 * cg_draw.c opens with `int drawTeamOverlayModificationCount = -1;`, whose only
 * reader (the team overlay cvar check) CoD removed; the name follows Quake 3. */
int drawTeamOverlayModificationCount = -1;
/* Source: uo_cgame_mp_x86.dll 0x30085da0 (.data); refs=6 width=4; first=0x3002f005; owner=bullet_fire_extended.
 * cg_stanceHintChangeTime — cg.time (ms) at which the player's stance/snapshot flags
 * last changed; the animation windows key off (cg.time - this) against 0xbb8/0x7d0/
 * 0x3e8. Reset to -1 when no snapshot is present. Written/read by CG_DrawPlayerStance
 * (0x3002f005..0x3002f3e0).
 */
int32_t cg_stanceHintChangeTime = -1;
/* Source: uo_cgame_mp_x86.dll 0x30085da4 (.data); refs=8 width=1/4; first=0x3002f019; owner=bullet_fire_extended.
 * cg_stanceHintFlags — the latched stance flags word (predictedPlayerState snapshot
 * flags masked with 0x10003) used to pick the stance/fatigue icon and hint tables.
 * Bit 0x10000 = flash/sprint, 0x1 = prone, 0x2 = crouch. Written and bit-tested by
 * CG_DrawPlayerStance (0x3002f07a etc.).
 */
uint32_t cg_stanceHintFlags = 0xffffffffu;
/* Source: uo_cgame_mp_x86.dll 0x30085da8 (.data); refs=4 width=4; first=0x3002f074; owner=bullet_fire_extended.
 * cg_stanceHintExpireTime — cg.time (ms) until which the stance-change slide/hint
 * animation stays active; set to cg.time+1500 on a change, or -1 when suppressed
 * (0x304877c4 bit 0). Read/written by CG_DrawPlayerStance (0x3002f074..0x3002f0aa).
 */
int32_t cg_stanceHintExpireTime = -1;
/* Source: uo_cgame_mp_x86.dll 0x30085dac (.data). cg_statBarHoldSeed — the reset
 * value (1) for cg_statBarHoldTimer; read-only in CG_DrawPlayerBarHealth
 * (0x3002f9d0). */
int32_t cg_statBarHoldSeed = 1;
/* Source: uo_cgame_mp_x86.dll 0x30085db0 (.data). cg_statBarHoldTimer — the ms
 * countdown that holds the stat bar's trailing indicator before it decays; seeded
 * from cg_statBarHoldSeed and decremented by cg.frametime, floored at 0. */
int32_t cg_statBarHoldTimer = 1;
/* Source: uo_cgame_mp_x86.dll 0x30085db4 (.data). cg_statBarLastClientNum — the
 * local clientNum the stat bar's smoothing state is valid for; -1 until first use,
 * and a change snaps the trailing bar to the live value. */
int32_t cg_statBarLastClientNum = -1;
#include "client/cgame/hud/routehudstring.c"
#include "client/cgame/ui/cg_selectedplayerpublish.c"
#include "client/cgame/hud/cg_drawplayerammobackdrop.c"
#include "client/cgame/hud/cg_drawplayerweaponname.c"
#include "client/cgame/hud/cg_drawplayerweaponnameback.c"
#include "client/cgame/hud/cg_drawplayerweaponmodeicon.c"
#include "client/cgame/hud/cg_drawplayerstance.c"
#include "client/cgame/hud/cg_drawspinningpic.c"
#include "client/cgame/hud/cg_drawstatbarwithdecay.c"
#include "client/cgame/hud/cg_drawplayerbarhealthtitle.c"
#include "client/cgame/hud/cg_getshaderconfigstring.c"
#include "client/cgame/hud/cg_getobjectiveshaderfordir.c"
#include "client/cgame/hud/cg_drawobjectivepointers.c"
#include "client/cgame/hud/cg_drawhudslidepiccolor.c"
#include "client/cgame/hud/cg_drawcursorhint.c"
#include "client/cgame/hud/cg_drawplayerammovalue.c"
#include "client/cgame/hud/cg_hudemiticonorvalue.c"
#include "client/cgame/hud/cg_drawselectedplayername.c"
#include "client/cgame/hud/cg_gettranslatedlocationstring.c"
#include "client/cgame/hud/cg_drawselectedplayerlocation.c"
#include "client/cgame/hud/cg_drawplayerlocation.c"
#include "client/cgame/hud/cg_hudemitdigits.c"
#include "client/cgame/hud/cg_drawredscore.c"
#include "client/cgame/hud/cg_drawbluescore.c"
#include "client/cgame/hud/cg_emitlocalteambackground.c"
#include "client/cgame/functions/cg_drawareaholdable.c"
#include "client/cgame/hud/cg_ownerdrawvalue.c"
#include "client/cgame/ui/cg_ownerdrawvisible.c"
#include "client/cgame/hud/cg_drawareasystemchat.c"
#include "client/cgame/hud/cg_drawareateamchat.c"
#include "client/cgame/hud/cg_drawareachat.c"
#include "client/cgame/hud/cg_drawobituaryline.c"
#include "client/cgame/hud/cg_draw1stplace.c"
#include "client/cgame/hud/cg_draw2ndplace.c"
#include "client/cgame/functions/cg_gametypestring.c"
#include "client/cgame/hud/cg_drawgametype.c"
#include "client/cgame/hud/cg_drawjeepbody.c"
#include "client/cgame/hud/cg_drawtankbody.c"
#include "client/cgame/hud/cg_drawtankbarrel.c"
#include "client/cgame/hud/cg_drawtankpositionstatus.c"
#include "client/cgame/hud/cg_drawstretchpiccolor.c"
#define CG_PLAYER_AMMO_VALUE CG_PLAYER_AMMO_VALUE__cg_ownerdraw
#include "client/cgame/hud/cg_ownerdraw.c"
#undef CG_PLAYER_AMMO_VALUE
#include "client/cgame/functions/recovered_empty_callbacks.c"
#include "client/cgame/ui/cg_keyevent.c"
#include "client/cgame/ui/cg_clientnumfromname.c"
#include "client/cgame/ui/cg_openvoicemenu.c"
#include "client/cgame/functions/cg_runmenuscript.c"
#include "client/cgame/ui/cg_getteamcolor.c"
