/* Retail cgame cg_info translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x30134cf8 (.data); refs=58 width=4; first=0x3001c13b.
 * cg_updateScreenActive — the synchronous-redraw reentry latch. CG_DrawActive
 * (0x3001c120) returns immediately if this is nonzero (JNZ 0x3001c47d), otherwise
 * sets it to 1 for the duration of its levelshot/progress-bar draw and DECs it back
 * on exit (0x3001c14f / 0x3001c324). The sibling loading-screen updater at
 * 0x3002a530 uses the identical set-1/DEC bracket, so it guards against a
 * trap_UpdateScreen (CG_UPDATE_SCREEN) callback re-entering the loading draw. */
int32_t cg_updateScreenActive = 0;
#include "client/cgame/functions/recovered_medium_leaves.c"
#include "client/cgame/hud/cg_drawinformation.c"
