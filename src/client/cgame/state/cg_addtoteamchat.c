// Source: uo_cgame_mp_x86.dll 0x30039390..0x300394f6
//
// CG_AddToTeamChat(const char *str)
//
// Appends one team-chat message to the team-chat scroll ring
// (globals.h: teamChatMsgs / teamChatMsgTimes / teamChatPos / teamChatLastPos),
// stripping/normalizing Quake3 "^x" color codes and word-wrapping long lines at
// TEAMCHAT_WIDTH. When a line wraps, the active color code is re-emitted at the
// start of the continuation line so the color carries across.
//
// The
// size-based CG_Corpse guess is rejected.
//
// ABI: the string argument arrives in ECX (register / __fastcall-style first
// arg); the function takes no stack arguments and returns with a plain RET.
// This is recorded here rather than via a calling-convention attribute per the
// workflow's ABI guidance.
//
//  - cg_chatTime.integer <=0 (signed JLE) also flushes the ring and returns.
//  - ring index is (teamChatPos % chatHeight) via CDQ/IDIV (signed), line stride
//    TEAMCHAT_LINE_BYTES (IMUL ..,0x10f).
//  - wrap trigger is len > TEAMCHAT_WIDTH-1 (CMP EBP,0x59 / JLE), i.e. len >= 90.
//  - color-string test: str[0]=='^' && str[1]!=0 && str[1]!='^' &&
//    str[1] in ['0'..'9'] (CMP AL,0x30 JL / CMP AL,0x39 JG).
//  - lastColor tracks the most recent color char (MOVSX -> [ESP+0x10]); firstColor
//    ([ESP+0x14], init -1) is latched to the first color char only while still
//    negative (TEST/JGE). The wrap continuation re-emits "^<firstColor>^<lastColor>".

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* '^' color escape and the wrap-time line-width limit, proven by the loop's
 * `len > 89` compare (TEAMCHAT_WIDTH-1). */
enum {
    Q_COLOR_ESCAPE   = '^',   /* 0x5e */
    TEAMCHAT_WRAP_LEN = TEAMCHAT_WIDTH - 1  /* 89 = 0x59 */
};

void CG_AddToTeamChat(const char *str)
{
    int len;
    char *p, *ls;
    int lastcolor;
    int firstcolor;
    int chatHeight;

    if (cg_chatHeight.integer < TEAMCHAT_HEIGHT) {
        chatHeight = cg_chatHeight.integer;
    } else {
        chatHeight = TEAMCHAT_HEIGHT;
    }

    if (chatHeight <= 0 || cg_chatTime.integer <= 0) {
        /* Team chat disabled. */
        cgs.teamChatPos = cgs.teamLastChatPos = 0;
        return;
    }

    len = 0;

    p = cgs.teamChatMsgs[cgs.teamChatPos % chatHeight];
    *p = 0;

    /* The wrapped continuation re-emits the first color seen (-1 until one is
     * seen) followed by the latest color. */
    lastcolor = '7';
    firstcolor = -1;

    ls = NULL;
    while (*str) {
        if (len > TEAMCHAT_WRAP_LEN) {
            if (ls) {
                str -= (p - ls);
                str++;
                p -= (p - ls);
            }
            *p = 0;

            cgs.teamChatMsgTimes[cgs.teamChatPos % chatHeight] = cg.time;

            cgs.teamChatPos++;
            p = cgs.teamChatMsgs[cgs.teamChatPos % chatHeight];
            *p = 0;
            *p++ = Q_COLOR_ESCAPE;
            *p++ = firstcolor;
            *p++ = Q_COLOR_ESCAPE;
            *p++ = lastcolor;
            len = 0;
            ls = NULL;
        }

        if (str && *str == Q_COLOR_ESCAPE && str[1] && str[1] != Q_COLOR_ESCAPE && str[1] >= '0' && str[1] <= '9') {
            *p++ = Q_COLOR_ESCAPE;
            str++;
            lastcolor = *str;
            *p++ = *str++;
            if (firstcolor < 0) {
                firstcolor = lastcolor;
            }
            continue;
        }
        if (*str == ' ') {
            ls = p;
        }
        *p++ = *str++;
        len++;
    }
    *p = 0;

    cgs.teamChatMsgTimes[cgs.teamChatPos % chatHeight] = cg.time;
    cgs.teamChatPos++;

    if (cgs.teamChatPos - cgs.teamLastChatPos > chatHeight) {
        cgs.teamLastChatPos = cgs.teamChatPos - chatHeight;
    }
}
