/* CG_DrawSay: retail cgame cg_draw (split from cg_draw2d.c). */

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>

/*
 * CG_Draw2D (0x3001bfe0) — the cgame per-frame screen/HUD draw
 * dispatcher. Called once per rendered frame from the frame entry at 0x3001c440
 * (which first stores the view origin/angles to 0x30487a90.. and runs the
 * world/scene passes, then CALLs this at 0x3001c478). It gates on a few
 * render-state flags, then dispatches the on-screen 2D/HUD drawing based on the
 * local player's movement state cg.snap->ps.pmType (pmType_t).
 *
 * This
 * function fires no weapon and computes no bullet lead: it reads no weapon
 * definition, does no vector/x87 endpoint math, and instead reads cg.snap and a
 * set of screen-state gate flags and issues a fixed sequence of no-argument HUD
 * draw calls plus one cgame draw trap. It is a HUD/scene draw dispatcher keyed on
 * pmType. The Mac cgame symbol CG_Draw2D has the same set of all 14 recovered
 * direct game-function callees, including the HUD, scoreboard, vote, lagometer,
 * menu, and screen-fade draws. That cross-architecture call fingerprint resolves
 * the exact source name; the old exporter owner labels near 0x3005d8xx were only
 * mechanical first-toucher guesses.
 *
 * Entry guards (0x3001bfe1..0x3001c00f):
 *   - if cg.levelShot != 0  -> return immediately (bare RET,
 *     0x3001c0f6): no drawing and NOT even the fade-overlay tail. (JNZ 0x3001c0f6)
 *   - if cg.lockedViewFace != 0                -> same bare return. (JNZ 0x3001c0f6)
 *   - if cg.screenReadyState != 0    -> jump to the fade-overlay tail
 *     (0x3001c0f1: CG_DrawScreenFadeOverlay then return). (JNZ 0x3001c0f1)
 *   - if cg_draw2D.integer == 0    -> same fade-overlay tail; the flag
 *     must be SET to proceed to drawing. (JZ 0x3001c0f1)
 *
 * Always-run pre-pass once past the guards (0x3001c015..0x3001c01f):
 *   CG_ScreenFade(); CG_DrawFlashDamage(); CG_DrawScreenBlend();
 *
 * pmType dispatch (EAX = cg.snap->ps.pmType, MOV EAX,[cg.snap]; MOV EAX,[EAX+0x10]):
 *   - PM_TYPE_INTERMISSION (5): CG_DrawIntermission(); POP ECX; RET — this branch
 *     returns directly, skipping the fade-overlay tail. (0x3001c02f..0x3001c037)
 *   - PM_TYPE_SPECTATOR (4): CG_DrawSpectator(); CG_DrawSpectatorHud();
 *     CG_DrawChatMessages(); then the scoreboard gate: if
 *     cg_drawStatus.integer == 0 jump straight to the scoreboard tail
 *     at 0x3001c091 (skipping the overlay/hud-elem block), else jump to
 *     CG_DrawHudElems() at 0x3001c08c (skipping Menu_PaintAll + lagometer).
 *     (0x3001c038..0x3001c055)
 *   - alive/playing states (psPmType < 6, i.e. 0..3 after 4 and 5 are handled;
 *     CMP 6 / JGE): CG_DrawCrosshair(); CG_DrawSpectatorHud(); and if the
 *     scoreboard gate is set, CG_DrawWeaponSelect(). Falls through to the common tail.
 *     (0x3001c057..0x3001c072)
 *   - dead states (psPmType >= 6): JGE skips straight to the common tail.
 *
 * Common tail from 0x3001c074:
 *   CG_DrawChatMessages(); then if cg_drawStatus.integer != 0:
 *     Menu_PaintAll(); CG_DrawLagometer(); (fall into) CG_DrawHudElems();
 *   else jump past those to the scoreboard block. (The SPECTATOR branch's
 *   0x3001c08c entry lands on CG_DrawHudElems() only; its 0x3001c091 entry lands
 *   just after, on the scoreboard block.)
 *
 * Scoreboard block from 0x3001c091:
 *   if (!CG_DrawScoreboard()) { CG_ResetScreenFadeA(); CG_ResetScreenFadeB(); }
 *   CG_DrawCrosshair(); CG_DrawMatchTimeout(); CG_DrawObjectiveHud();
 *   CG_DrawTimerHud(); CG_DrawDebugOverlays(); CG_DrawWeaponStance();
 *   if (!CG_DrawScoreboard()) {              // called a SECOND time, 0x3001c0c2
 *       CG_DrawSpawnOverlay();
 *       CG_DrawGameMessages(); CG_DrawBoldGameMessages();
 *       CG_DrawMiniConsole();  CG_DrawSubtitles();
 *       cgame_syscall(CG_NOTIFY_PLAYER_SPAWNED, 100);      // trap(0x1e, 100), 0x3001c0e4
 *   }
 *   // when the 2nd CG_DrawScoreboard() returns nonzero, JNZ jumps to the tail
 *   // (0x3001c0f1), skipping the just-spawned overlay + fade elements + trap.
 *
 * Fade-overlay tail (0x3001c0f1): CG_DrawScreenFadeOverlay(); then POP ECX; RET.
 * Reached by every non-fully-suppressed path (the 3rd/4th guards and the end of
 * the full draw), but NOT by the two bare-return suppress guards nor the
 * intermission branch.
 *
 * ABI: no incoming source arguments. The prologue PUSH ECX / epilogue POP ECX is a
 * 4-byte scratch reservation (the compiler's stack alignment for the sole outgoing
 * trap-arg push pair), not a source-level value; the function returns void.
 * Every callee here is invoked with a bare CALL (no argument setup, no post-call
 * ADD ESP) and its return is used only where noted (the two CG_DrawScoreboard
 * calls), so each is modeled as void f(void) except CG_DrawScoreboard (qboolean).
 * The callee identities are documented in client_recovered.h.
 */

/* 0x3001b160, Mac symbol CG_DrawSay: trap 30 draws the engine's chat-input
 * line (say/say_team prompt) at y = 100. CG_Draw2D inlines it at 0x3001c0e4. */
void CG_DrawSay(void)
{
    trap_DrawSay(100);
}
