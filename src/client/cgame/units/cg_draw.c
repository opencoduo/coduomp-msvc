/* Retail cgame cg_draw translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* NOT_FROM_ORIGINAL_SOURCE: layout carrier for the unidentified, unreferenced
 * retail .rdata dword 0x30071850 (620) between the console command table and
 * cg_damageDirShaderParams: the named const group's cg_draw position. */
const int cgame_compat_rdata_30071850 = 620;
/* Source: uo_cgame_mp_x86.dll 0x30537ea0 (.data): lagometer (see lagometer_t in globals.h). */
lagometer_t lagometer;
/* Source: uo_cgame_mp_x86.dll 0x305384c0 (.data); refs=3 width=4; first=0x30030f3c.
 * RESOLVED: cg_hudEmitClientTable[] — index->clientNum table (see globals.h). Sized to
 * the 8-dword span before the next distinct symbol at 0x305384e0; exact extent unproven.
 * Example: 30030f3c   8b 04 85 c0 84 53 30         MOV EAX,dword ptr [EAX*0x4 + 0x305384c0] | 3003103b   8b 04 85 c0 84 53 30         MOV EAX,dword ptr [EAX*0x4 + 0x305384c0] | 3003120b   8b 04 85 c0 84 53 30         MOV EAX,dword ptr [EAX*0x4 + 0x305384c0]
 */
int32_t cg_hudEmitClientTable[8];
/* Source: uo_cgame_mp_x86.dll 0x305384e0..0x305385e0 (.data).
 * Static 256-byte trap-54 output/scratch buffer passed by address at 0x300319c8. */
char cg_hudEmitScratchBuffer[CG_HUD_STRING_BUFFER_SIZE];
/* Source: uo_cgame_mp_x86.dll 0x305385e0 (.data); refs=3 width=4; first=0x30030f2d.
 * RESOLVED: cg_hudEmitCount — active-entry count / cursor upper bound (see globals.h).
 * Example: 30030f2d   3b 05 e0 85 53 30            CMP EAX,dword ptr [0x305385e0] | 3003102c   3b 05 e0 85 53 30            CMP EAX,dword ptr [0x305385e0] | 300311fc   3b 05 e0 85 53 30            CMP EAX,dword ptr [0x305385e0]
 */
int32_t cg_hudEmitCount;
/* Source: uo_cgame_mp_x86.dll 0x30538600: first 0x100-byte trap string buffer. */
char cg_trapStringBuffer1[CG_HUD_STRING_BUFFER_SIZE];
/* Source: uo_cgame_mp_x86.dll 0x30538700: adjacent second trap string buffer. */
char cg_trapStringB[CG_HUD_STRING_BUFFER_SIZE];
/* Source: uo_cgame_mp_x86.dll 0x300a8438 (.data); the 32-slot rolling per-frame
 * elapsed-ms ring maintained/consumed by CG_DrawFPS (0x30018090).
 * Example: 300180d6 MOV [EDI*4 + 0x300a8438],ECX | 300180ea MOV EAX,0x300a843c
 */
static int32_t cg_statsFrameTimes[32];
/* Source: uo_cgame_mp_x86.dll 0x300a84b8 (.data); refs=2 width=4; first=0x3001a800.
 * Resolved: last engine-milliseconds tick at which CG_DrawFlashFade (0x3001a7c0)
 * advanced the cgs.scrFade screen-fade animator. Read at 0x3001a800, written at
 * 0x3001a887; deltaMs = trap_Milliseconds() - cg_screenFadeLastMs gates the fade
 * step.
 * Example: 3001a800   8b 15 b8 84 0a 30            MOV EDX,dword ptr [0x300a84b8] | 3001a887   89 0d b8 84 0a 30            MOV dword ptr [0x300a84b8],ECX
 */
#define cg_screenFadeLastMs s_cg_screenFadeLastMs
static int32_t s_cg_screenFadeLastMs;
/* Source: uo_cgame_mp_x86.dll 0x300a84bc (.data).
 * Example: 300180aa MOV EAX,[0x300a84bc] | 300180dd MOV [0x300a84bc],EAX
 */
#define cg_statsFrameCount cg_statsFrameCount2
static int32_t cg_statsFrameCount2;
/* Source: uo_cgame_mp_x86.dll 0x300a84c0 (.data); previous-frame trap_Milliseconds
 * snapshot used by CG_DrawFPS; owner=cg_drawweapreticle rejected.
 * Example: 3001809d MOV EDX,[0x300a84c0] | 300180a5 MOV [0x300a84c0],EAX
 */
static int32_t cg_statsPrevTimeMs;
/* Source: uo_cgame_mp_x86.dll 0x300a84c4..0x300a84e4 (.data); the renderer
 * performance-counter block cg_rendererStats (renderer_frame_statistics_t) filled via
 * cgame_syscall(CG_R_TRACK_STATISTICS, &cg_rendererStats) and printed by CG_DrawFPS.
 */
#define cg_rendererStats cg_rendererStatsState
static renderer_frame_statistics_t cg_rendererStatsState;
#include "client/cgame/hud/cg_drawfieldwidth.c"
#include "client/cgame/hud/cg_drawfield.c"
#include "client/cgame/hud/cg_drawteambackground.c"
#include "client/cgame/hud/cg_drawscriptusage.c"
#include "client/cgame/hud/snapshot_debug.c"
#include "client/cgame/hud/cg_drawfps.c"
#include "client/cgame/hud/cg_drawdebugoverlays.c"
#include "client/cgame/hud/cg_drawteaminfo.c"
#include "client/cgame/functions/cg_addlagometerframeinfo.c"
#include "client/cgame/hud/cg_addlagometersnapshotinfo.c"
#include "client/cgame/hud/cg_drawdisconnect.c"
#include "client/cgame/hud/lagometer.c"
#include "client/cgame/hud/cg_prioritycenterprint.c"
#include "client/cgame/functions/cg_centerprint.c"
#include "client/cgame/hud/center_string.c"
#include "client/cgame/hud/cg_projectdamagedirtoscreen.c"
#include "client/cgame/hud/cg_calcadsoverlayfrac.c"
#include "client/cgame/hud/cg_drawweapreticle.c"
#include "client/cgame/hud/cg_drawweaponicon3d.c"
#include "client/cgame/hud/cg_drawcrosshair.c"
#include "client/cgame/hud/cg_scanforcrosshairentity.c"
#include "client/cgame/hud/cg_latchoverlaysource.c"
#include "client/cgame/hud/cg_drawcrosshairnames.c"
#include "client/cgame/hud/screen_fade.c"
#include "client/cgame/hud/cg_drawflashdamage.c"
#include "client/cgame/hud/cg_drawdamagedirectionindicators.c"
#include "client/cgame/hud/cg_voicemenutimeout.c"
#include "client/cgame/hud/cg_startfovfade.c"
#include "client/cgame/hud/cg_updatescreenfade.c"
#include "client/cgame/hud/cg_drawsoundoverlay.c"
#include "client/cgame/hud/cg_drawslidingfadeelement.c"
#include "client/cgame/hud/cg_drawscoreboardfadeelement.c"
#include "client/cgame/hud/cg_drawdebugfadeelement.c"
#include "client/cgame/hud/cg_drawfixedfadeelement.c"
#include "client/cgame/hud/cg_drawsay.c"
#include "client/cgame/hud/expiring_icons.c"
#include "client/cgame/hud/view_info.c"
#include "client/cgame/hud/info_screens.c"
#include "client/cgame/effects/cg_evaluatecamerashakesource.c"
#include "client/cgame/effects/cg_addcamerashake.c"
#include "client/cgame/effects/cg_calcviewshake.c"
#include "client/cgame/hud/cg_drawspectator.c"
#include "client/cgame/hud/cg_drawvote.c"
#include "client/cgame/hud/cg_drawmatchtimeout.c"
#include "client/cgame/hud/cg_drawintermission.c"
#include "client/cgame/hud/cg_drawspectatormessage.c"
#include "client/cgame/hud/following_message.c"
#include "client/cgame/hud/cg_draw2d.c"
#include "client/cgame/functions/updateshellshockoverlay.c"
#include "client/cgame/hud/cg_drawactive.c"
