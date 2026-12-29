// Source: uo_cgame_mp_x86.dll 0x3001bfe0..0x3001c0f8

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>

void CG_Draw2D(void)
{
    int32_t pmType;

    /* Entry guards. */
    if (cg.levelShot != 0) {
        return; /* bare RET at 0x3001c0f6 — no fade-overlay tail */
    }
    if (cg.lockedViewFace != 0) {
        return; /* bare RET at 0x3001c0f6 */
    }
    if (cg.screenReadyState != 0 ||
        cg_draw2D.integer == 0) {
        CG_DrawFlashFade(); /* fade-overlay tail at 0x3001c0f1 */
        return;
    }

    /* Always-run pre-pass. */
    CG_ScreenFade();
    CG_DrawFlashDamage();
    CG_DrawDamageDirectionIndicators(); /* 0x3001a980 (was provisionally CG_DrawScreenBlend) */

    pmType = cg.snap->ps.pmType; /* MOV EAX,[cg.snap]; MOV EAX,[EAX+0x10] */

    if (pmType == PM_TYPE_INTERMISSION) {
        CG_DrawIntermission();
        return; /* direct RET at 0x3001c037 — skips the fade-overlay tail */
    }

    if (pmType == PM_TYPE_SPECTATOR) {
        CG_DrawSpectator();
        CG_DrawCrosshairNames();
        CG_DrawChatMessages();
        if (cg_drawStatus.integer != 0) {
            /* JMP 0x3001c08c: draw hud elements only, skip Menu_PaintAll +
             * lagometer, then continue into the scoreboard block. */
            CG_DrawHudElems();
        }
        /* else JZ 0x3001c091: skip the overlay/hud-elem block entirely and fall
         * straight into the scoreboard block below. */
    } else if (pmType < PM_TYPE_DEAD) {
        /* alive/playing states 0..3 (PM_TYPE_NORMAL..PM_TYPE_UFO). */
        CG_DrawCrosshair();
        CG_DrawCrosshairNames();
        if (cg_drawStatus.integer != 0) {
            CG_DrawWeaponSelect();
        }
        /* fall through to the common tail below. */
        CG_DrawChatMessages(); /* 0x3001c074 */
        if (cg_drawStatus.integer != 0) {
            Menu_PaintAll();
            CG_DrawTimedMenus();
            CG_DrawHudElems();
        }
    } else {
        /* dead states (psPmType >= 6): JGE straight to the common tail. */
        CG_DrawChatMessages(); /* 0x3001c074 */
        if (cg_drawStatus.integer != 0) {
            Menu_PaintAll();
            CG_DrawTimedMenus();
            CG_DrawHudElems();
        }
    }

    /* Scoreboard block (0x3001c091). */
    if (!CG_DrawScoreboard()) {
        CG_DrawSpectatorMessage();
        CG_DrawFollow();
    }
    CG_DrawVote();
    CG_DrawMatchTimeout();  /* 0x3001bbd0, reconstructed: match-timeout/paused overlay */
    CG_DrawLagometer();
    CG_DrawPerformanceWarnings();
    CG_DrawDebugOverlays();   /* 0x3001b360: was mis-named CG_DrawScoresHud; developer info-overlay dispatcher */
    CG_DrawUpperRight();

    if (!CG_DrawScoreboard()) { /* second call, 0x3001c0c2 */
        CG_DrawCenterString();
        CG_DrawGameMessages();
        CG_DrawBoldGameMessages();
        CG_DrawMiniConsole();
        CG_DrawSubtitles();
        CG_DrawSay(); /* inlined trap(0x1e, 100) at 0x3001c0e4 */
    }

    CG_DrawFlashFade(); /* fade-overlay tail at 0x3001c0f1 */
}
