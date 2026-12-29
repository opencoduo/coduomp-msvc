// Source: uo_cgame_mp_x86.dll 0x30032780..0x300327ec
//
// CG_KeyInterceptEvent — cgame VM key-event handler (vmMain command index 7, invoked as
// handler(key, down); key in EAX, down in ECX from the caller at 0x3002afeb).
// It processes only scoreboard scroll keys, and only while the scoreboard is
// showing and only on key-press; every other key/state returns qfalse (key not
// consumed).
//
// Machine-code facts proven:
//   30032780  TEST ECX,ECX / JZ  -> return qfalse when down == 0 (key-release).
//   30032784  MOV ECX,[cg.showScores] / TEST / JZ -> return qfalse when
//             the scoreboard is not showing.
//   3003278e..300327b6  CMP EAX against the up keycodes (0xce, 0xa4, 0xb8),
//             then the down keycodes (0xcd, 0xa3, 0xbe); any non-match returns qfalse.
//   300327b8  down keys -> CALL CG_ScrollScoreboardDown, then return qtrue.
//   300327c3  up keys   -> inline scroll-up:
//                 MOV EAX,[cg.scoreboardScrollPos]; TEST EAX,EAX; JLE done  (signed <= 0)
//                 SUB EAX,[cg_scoreboardScrollStep.integer]; store;
//                 JNS done  (signed: keep when result >= 0)
//                 else store 0; done -> return qtrue.

#include "client/cgame/client_recovered.h"

qboolean CG_KeyInterceptEvent(int32_t key, qboolean down)
{
    if (!down || !CG_ScoreboardDisplayed()) {
        return qfalse;
    }

    /* 0x3003278e..0x300327b6: the up keys are tested first; CG_ScrollScoreboardUp
     * (0x30037e30) is inlined, CG_ScrollScoreboardDown is called. */
    if (key == K_MWHEELUP || key == K_PGUP || key == K_KP_PGUP) {
        CG_ScrollScoreboardUp();
        return qtrue;
    }
    if (key == K_MWHEELDOWN || key == K_PGDN || key == K_KP_PGDN) {
        CG_ScrollScoreboardDown();
        return qtrue;
    }
    return qfalse;
}
