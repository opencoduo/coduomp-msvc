#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x3003a410..0x3003a5a8
//
// CG_VoiceChat — client handler for a server-sent voice-chat command. It reads
// the console tokens of the command via trap_Argv (cgame_syscall(0xd / CG_ARGV, n,
// g_textScratchBuffer, 1024)), Q_atoi's the numeric fields (three of them into a
// vec3_t origin, the rest as ints), and forwards the decoded message to the
// voice-chat display routine CG_VoiceChatLocal (0x3003a250) — unless a category filter is
// enabled and the message is one of the "insult"/"taunt"/"praise"/"gauntlet"
// categories, in which case it is suppressed.
//
// The behavior — argv parsing of a
// voice-chat wire command, the voice-chat category strings kill_insult/taunt/
// death_insult/kill_gauntlet/praise, and the tail-call into CG_VoiceChatLocal (the
// voice-chat display sibling that itself calls CG_GetTranslatedVoiceChatString) —
// fixes this as the voice-chat command parser. The three call sites in
// CG_ServerCommand (0x3003aec8/0x3003aee7/0x3003af06) each push a distinct `mode`
// literal 0/1/2 before calling, so `mode` selects the broadcast/team/target variant.
//
// Callees:
//   trap_Argv(n, buf, len) -> cgame_syscall(0xd, ...)   copy console token n into buf
//   Q_atoi(str)            -> CALL 0x3005b6ce (JMP-thunk to 0x3005b646)  parse int
//   CG_VoiceChatLocal(...)      -> CALL 0x3003a250 (fastcall, ECX=&msg)       display
//
// Token reads and roles (each into the shared 1024-byte g_textScratchBuffer at
// 0x300da488, re-read every time; the argv indices are the literal PUSH values):
//   argv[1] -> Q_atoi -> int  (EBX)             -- field1 (kept in a callee-saved reg)
//   argv[2] -> Q_atoi -> int  (EBP)             -- field2 (kept in a callee-saved reg)
//   argv[3] -> Q_atoi -> int (local+4)          -- color (the '^'+%c chat-line char)
//   argv[5] -> Q_atoi -> FILD/FSTP -> float     -- origin[0]
//   argv[6] -> Q_atoi -> FILD/FSTP -> float     -- origin[1]
//   argv[7] -> Q_atoi -> FILD/FSTP -> float     -- origin[2]
//   argv[4] -> (string, NOT atoi'd; left in g_textScratchBuffer) -- voiceChatString
//
// origin is a genuine packed vec3_t: the three FSTP destinations resolve (after
// anchoring the frame at the proven RET epilogue) to three consecutive dwords
// (origin[1] = origin[0]+4, origin[2] = origin[0]+4). argv[4] is read LAST, so
// g_textScratchBuffer still holds its string for both the category comparisons and
// the CG_VoiceChatLocal call.
//
// Category filter (0x3003a50e..0x3003a581): if cg_noTaunt.integer
// (0x30421c0c) is nonzero, the argv[4] string in g_textScratchBuffer is compared (via
// REP CMPSB, i.e. memcmp over each category name's full stored length including its
// trailing NUL, ECX = 12/6/13/14/7) against "kill_insult", "taunt", "death_insult",
// "kill_gauntlet" and "praise". A match on any one skips the display and returns. When
// the flag is zero the comparisons are bypassed and the message is always displayed.
// (The REP CMPSB blocks zero EAX/EDX first, but that scratch value is dead afterward —
// only the compare's ZF is tested by the JZ; modeled as memcmp()==0.)
//
// The display call (0x3003a583..0x3003a59d): CG_VoiceChatLocal takes ECX = &origin
// (local+8, the three FSTP targets) and five caller-cleaned stack args: mode,
// voiceOnly (EBX=argv[1]), clientNum (EBP=argv[2]), color ([ESP+0x14] = local+4,
// stored by 0x3003a483 MOV [ESP+0x60],EAX right after the argv[3] atoi at
// 19 outstanding pushes, 0x4c bytes) and the argv[4] string. The FILD at 0x3003a4a3 loads
// the argv[5] atoi result, so origin = (argv[5], argv[6], argv[7]) as in the
// RTCW/ET "vchat" wire order.
//
// ABI: cdecl; `mode` is the single incoming stack arg (callers `add esp,4`; the mode
// value is also re-passed to CG_VoiceChatLocal as its first stack arg). No return value.

#include <stdlib.h>

void CG_VoiceChat(int32_t mode)
{
    const char *cmd;
    int clientNum, color;
    qboolean voiceOnly;
    vec3_t origin;

    voiceOnly = atoi(CG_Argv(1));
    clientNum = atoi(CG_Argv(2));
    color = atoi(CG_Argv(3));

    origin[0] = atoi(CG_Argv(5));
    origin[1] = atoi(CG_Argv(6));
    origin[2] = atoi(CG_Argv(7));

    cmd = CG_Argv(4);

    if (cg_noTaunt.integer != 0) {
        if (!strcmp(cmd, "kill_insult") || !strcmp(cmd, "taunt") ||
            !strcmp(cmd, "death_insult") || !strcmp(cmd, "kill_gauntlet") ||
            !strcmp(cmd, "praise")) {
            return;
        }
    }

    CG_VoiceChatLocal(origin, mode, voiceOnly, clientNum, color, cmd);
}
