// Source: uo_cgame_mp_x86.dll 0x3001b7d0..0x3001bbb7
//
// CG_DrawVote -- draw either the active team-kill complaint prompt/status or the
// current server vote. Identity is proven by the cgs voteTime/voteYes/voteNo/
// voteString globals, the "vote yes"/"vote no" key binding queries, the complaint
// localization tokens, and the remaining-seconds calculation.

#include "../client_recovered.h"

#include <stdint.h>
#include <string.h>

#define PS_EFLAG_VOTE_KEYS_HIDDEN 0x10000

#define CG_VOTE_TEXT_X 8
#define CG_VOTE_TEXT_Y 200
#define CG_VOTE_TEXT_Y2 210
#define CG_VOTE_TEXT_SCALE 0.20833333f
#define CG_VOTE_TEXT_FONT 0
#define CG_VOTE_TEXT_STYLE 3
#define CG_VOTE_EXPIRED_GRACE_SECONDS (-2)

enum {
    /* Jump table @0x3001bbb8 indexes cgs.complaintClientNum+4: -1 -> "CGAME_COMPLAINTFILED"
     * (0x3001b8c4), -2 -> DISMISSED, -3 -> SERVERHOST, -4 -> "CGAME_SERVERHOSTTEAMKILLED"
     * (0x3001b8d9). */
    CG_COMPLAINT_STATUS_FILED = -1,
    CG_COMPLAINT_STATUS_DISMISSED = -2,
    CG_COMPLAINT_STATUS_SERVER_HOST = -3,
    CG_COMPLAINT_STATUS_HOST_TEAMKILL = -CG_COMPLAINT_STATUS_COUNT
};

/* RTCW MP CG_DrawVote with CoD's translated strings and CRT strncpy key copies. */
void CG_DrawVote(void)
{
    const char *s;
    const char *yes;
    const char *no;
    char str1[256], str2[256];
    float color[4] = { 1, 1, 0, 1 };
    int sec;
    char *binding;

    /* 0x3001b7f0: both the complaint and the vote text can show the current
     * yes/no bindings. Mac CG_DrawVote calls Q_strncpyz in each arm; LTCG
     * inlines it and merges the NUL stores. */
    if (cgs.complaintEndTime > cg.time || cgs.voteTime) {
        if (GetKeyBindingLocalizedString("vote yes", &binding)) {
            Q_strncpyz(str1, binding, sizeof(str1));
        } else {
            Q_strncpyz(str1, "vote yes", sizeof(str1));
        }
        if (GetKeyBindingLocalizedString("vote no", &binding)) {
            Q_strncpyz(str2, binding, sizeof(str2));
        } else {
            Q_strncpyz(str2, "vote no", sizeof(str2));
        }
    }

    if (cgs.complaintEndTime > cg.time) {
        /* Each status case translates its own token (Mac CG_DrawVote); the
         * four calls cross-jump at 0x3001b8de. A NULL translation falls
         * through to the team-kill prompt (je 0x3001b949). */
        s = NULL;
        switch (cgs.complaintClientNum) {
        case CG_COMPLAINT_STATUS_FILED:
            s = CG_SafeTranslateString("CGAME_COMPLAINTFILED");
            break;
        case CG_COMPLAINT_STATUS_DISMISSED:
            s = CG_SafeTranslateString("CGAME_COMPLAINTDISMISSED");
            break;
        case CG_COMPLAINT_STATUS_SERVER_HOST:
            s = CG_SafeTranslateString("CGAME_COMPLAINTSERVERHOST");
            break;
        case CG_COMPLAINT_STATUS_HOST_TEAMKILL:
            s = CG_SafeTranslateString("CGAME_SERVERHOSTTEAMKILLED");
            break;
        }
        if (s) {
            trap_R_Text_Paint(CG_VOTE_TEXT_X, CG_VOTE_TEXT_Y, CG_VOTE_TEXT_FONT, CG_VOTE_TEXT_SCALE, color, s, 0, 0,
                              CG_VOTE_TEXT_STYLE);
            return;
        }

        if (!bgs.clientinfo[cgs.complaintClientNum].infoValid) {
            return;
        }
        /* 0x3001b95f: the translated format is fetched before the client
         * number is reread for the name. */
        s = CG_SafeTranslateString("CGAME_COMPLAINTTEAMKILLFILE");
        s = va(s, bgs.clientinfo[cgs.complaintClientNum].name);
        trap_R_Text_Paint(CG_VOTE_TEXT_X, CG_VOTE_TEXT_Y, CG_VOTE_TEXT_FONT, CG_VOTE_TEXT_SCALE, color, s, 0, 0,
                          CG_VOTE_TEXT_STYLE);
        s = va(CG_SafeTranslateString("CGAME_PRESSYESNO"), str1, str2);
        trap_R_Text_Paint(CG_VOTE_TEXT_X, CG_VOTE_TEXT_Y2, CG_VOTE_TEXT_FONT, CG_VOTE_TEXT_SCALE, color, s, 0, 0,
                          CG_VOTE_TEXT_STYLE);
        return;
    }

    if (!cgs.voteTime) {
        return;
    }

    /* play a talk beep whenever it is modified */
    if (cgs.voteModified) {
        cgs.voteModified = qfalse;
        CG_PlayClientSoundAliasByName(cgs.media.talkSound);
    }

    sec = (cgs.voteTime - trap_Milliseconds()) / 1000;
    if (sec < 0) {
        if (sec < CG_VOTE_EXPIRED_GRACE_SECONDS) {
            return;
        }
        sec = 0;
    }

    /* 0x3001ba6f: the key-hint flag selects the tally format; the yes/no
     * labels are translated right to left as va arguments (CGAME_NO first).
     * Each arm paints its tally; the calls cross-jump at 0x3001bb8a. */
    if (cg.snap->ps.entityStateFlags & PS_EFLAG_VOTE_KEYS_HIDDEN) {
        s = va("%s(%i):%s", CG_SafeTranslateString("CGAME_VOTE"), sec, cgs.voteString);
        trap_R_Text_Paint(CG_VOTE_TEXT_X, CG_VOTE_TEXT_Y, CG_VOTE_TEXT_FONT, CG_VOTE_TEXT_SCALE, color, s, 0, 0,
                          CG_VOTE_TEXT_STYLE);
        no = CG_SafeTranslateString("CGAME_NO");
        yes = CG_SafeTranslateString("CGAME_YES");
        s = va("%s:%i, %s:%i", yes, cgs.voteYes, no, cgs.voteNo);
        trap_R_Text_Paint(CG_VOTE_TEXT_X, CG_VOTE_TEXT_Y2, CG_VOTE_TEXT_FONT, CG_VOTE_TEXT_SCALE, color, s, 0, 0,
                          CG_VOTE_TEXT_STYLE);
    } else {
        s = va("%s(%i):%s", CG_SafeTranslateString("CGAME_VOTE"), sec, cgs.voteString);
        trap_R_Text_Paint(CG_VOTE_TEXT_X, CG_VOTE_TEXT_Y, CG_VOTE_TEXT_FONT, CG_VOTE_TEXT_SCALE, color, s, 0, 0,
                          CG_VOTE_TEXT_STYLE);
        no = CG_SafeTranslateString("CGAME_NO");
        yes = CG_SafeTranslateString("CGAME_YES");
        s = va("%s(%s):%i, %s(%s):%i", yes, str1, cgs.voteYes, no, str2, cgs.voteNo);
        trap_R_Text_Paint(CG_VOTE_TEXT_X, CG_VOTE_TEXT_Y2, CG_VOTE_TEXT_FONT, CG_VOTE_TEXT_SCALE, color, s, 0, 0,
                          CG_VOTE_TEXT_STYLE);
    }
}
