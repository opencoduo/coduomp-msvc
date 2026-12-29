/* Retail cgame cg_drawtools translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x30134ce0 (.data); refs=3 width=4; first=0x3001d3ce.
 * cg_hudSpinPrevTime — cg.time (ms) at which CG_UpdateCompassOrientation last advanced the
 * spinning HUD element. Signed ms time.
 * Example: 3001d3ce   a1 e0 4c 13 30               MOV EAX,[0x30134ce0] | 3001d41f   89 0d e0 4c 13 30            MOV dword ptr [0x30134ce0],ECX | 3001d6ab   89 0d e0 4c 13 30            MOV dword ptr [0x30134ce0],ECX
 */
int32_t cg_hudSpinPrevTime = 0;
/* Source: uo_cgame_mp_x86.dll 0x30134ce4 (.data); refs=3 width=4; first=0x3001d6ea; owner=veh_checkpushclients.
 * Example: 3001d6ea   a1 e4 4c 13 30               MOV EAX,[0x30134ce4] | 3001d72d   89 0d e4 4c 13 30            MOV dword ptr [0x30134ce4],ECX | 3001d94b   89 0d e4 4c 13 30            MOV dword ptr [0x30134ce4],ECX
 */
uint32_t cg_compassSpinPrevTime = (uint32_t)0x00000000u;
/* Source: uo_cgame_mp_x86.dll 0x300a84e8..0x300a84f4 (.data/.bss); the 4-float
 * static return buffer of CG_FadeColor (0x3001d200). RGB (0x300a84e8/ec/f0) are
 * set to 1.0 and alpha (0x300a84f4) to the computed fade fraction; the function
 * returns &cg_fadeColor[0] (EAX=0x300a84e8). Example: 3001d24b MOV [0x300a84e8],0x3f800000 (=1.0f) |
 * 3001d255 MOV EAX,0x300a84e8 | 3001d25a FSTP float ptr [0x300a84f4]. */
static vec4_t cg_fadeColor;
/* Source: uo_cgame_mp_x86.dll 0x3008516c..0x300851ac (.data): four separate
 * 16-byte colours (CG_ColorForTeam returns each address). Quake 3 keeps them as
 * CG_TeamColor's local statics red, blue, other and spectator; a single 64-byte
 * table would be 8-aligned (0x30085170), retail's 16-byte objects stay
 * 4-aligned. File scope here so the map names them for the comparator. */
vec4_t cg_teamColorRed = { 1.0f, 0.2f, 0.2f, 1.0f };
vec4_t cg_teamColorBlue = { 0.2f, 0.2f, 1.0f, 1.0f };
vec4_t cg_teamColorOther = { 1.0f, 1.0f, 1.0f, 1.0f };
vec4_t cg_teamColorSpectator = { 0.7f, 0.7f, 0.7f, 1.0f };
#include "client/cgame/ui/math_pool_helpers.c"
#include "client/cgame/functions/cg_adjustfrom640.c"
#include "client/cgame/hud/cg_fillrect.c"
#include "client/cgame/hud/cg_drawrotatedquadpic.c"
#include "client/cgame/hud/cg_filledbar.c"
#include "client/cgame/hud/cg_drawfilledbarstyled.c"
#include "client/cgame/hud/cg_drawsides.c"
#include "client/cgame/hud/cg_drawtopbottom.c"
#include "client/cgame/hud/cg_drawrect.c"
#include "client/cgame/hud/cg_drawpic.c"
#include "client/cgame/hud/cg_drawstretchpic.c"
#include "client/cgame/hud/cg_drawrotatedpic.c"
#include "client/cgame/hud/cg_drawturrettagquad.c"
#include "client/cgame/hud/cg_emittrap54drawscaled.c"
#include "client/cgame/hud/draw_big_string.c"
#include "client/cgame/hud/cg_trap54drawstyle4.c"
#include "client/cgame/hud/draw_small_string.c"
#include "client/cgame/hud/cg_trap54drawstyle5.c"
#include "client/cgame/hud/cg_tileclearbox.c"
#include "client/cgame/hud/cg_tileclear.c"
#include "client/cgame/hud/cg_fadecolor.c"
#include "client/cgame/ui/cgame_callbacks.c"
#include "client/cgame/hud/cg_configstring11modified.c"
#pragma optimize("p", on)
#include "client/cgame/hud/cg_updatehudspinangle.c"
#pragma optimize("", on)
#include "client/cgame/hud/cg_updatecompassorientation.c"
#include "client/cgame/effects/cg_debugbox.c"
#pragma optimize("p", on)
#include "client/cgame/effects/cg_debugcircle.c"
#pragma optimize("", on)
#include "client/cgame/effects/cg_debugcircleex.c"
#include "client/cgame/functions/cg_colorforteam.c"
