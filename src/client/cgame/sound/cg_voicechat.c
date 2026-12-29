// Source: uo_cgame_mp_x86.dll 0x3003a250..0x3003a403
//
// CG_VoiceChatLocal (0x3003a250) — the voice-chat DISPLAY routine. Called (fastcall,
// ECX=&message) by CG_VoiceChat (0x3003a410) after it decodes an incoming
// server "vchat"/"vtchat"/"vttchat" command. Assembles a cgVoiceChatMsg_t descriptor
// and hands it to CG_PlayVoiceChat (0x30039ff0), which plays the voice sound, stamps
// the speaker's head-icon, and prints/appends the chat line.
//
// SIGNATURE (proven; the provisional arity/types were right, the field names wrong):
//   fastcall ECX = origin vec3 (read from +0x0/+0x4/+0x8);
//   five caller-cleaned (ADD ESP,0x14) cdecl stack args (entry-relative ESP0+4..+0x14):
//     mode            arg1  0/1/2 -> which display-string variant
//     voiceOnly       arg2  stored to cgVoiceChatMsg_t->voiceOnly
//     clientNum       arg3  speaker; range-clamped to [0,64), indexes the table
//     color           arg4  parser argv[5] int; printed via the second %c after '^'
//                           (RTCW CG_VoiceChatLocal signature lineage). All three
//                           mode blocks read it at [ESP+0x17c] one push deeper than
//                           the [ESP+0x17c] voiceChatString read at 0x3003a30a —
//                           same displacement, different ESP depth = arg4, not arg5.
//     voiceChatString arg5  the sound-alias token (picked + copied to msg.token)
//
// Machine-code facts preserved:
//   * clientNum clamp (0x3003a263..0x3003a279): if clientNum < 0 OR >= 0x40, use 0.
//   * ESI = clientNum * 0x4d0; the anim-state element is bgs.clientinfo[clientNum]
//     (base 0x305e1f34). Early-out to the epilogue when element.infoValid
//     ([ESI+0x305e1f34], +0x0) is 0 (0x3003a281..0x3003a289).
//   * alias-table select (0x3003a292..0x3003a2a2): default axis table
//     (cg_voiceChatTables[0] @ 0x3016a9e0); if infoValid != 0 AND element.team
//     ([ESI+0x305e1f60], +0x2c) == 1 keep axis, otherwise the allies table
//     (cg_voiceChatTables[1] @ 0x301b3b28). (The redundant TEST EAX,EAX / JZ that guards
//     the team compare is a compiler artifact of the shared infoValid test; the
//     JZ can never fire here because we already returned when infoValid==0.)
//   * CG_GetVoiceChat(table, voiceChatString, &sndA, &sndB, &pickedText) — EBX carries
//     the table base; the 3 outputs land in local ints. On qfalse (no matching alias)
//     jump to the epilogue (0x3003a2c6..0x3003a2c8).
//   * non-team gate (0x3003a2d5..0x3003a2e1): if mode != 1 (not a team message) AND
//     cg_teamChatsOnly.integer (0x3052edac) != 0, skip display (jump to epilogue).
//   * assemble the cgVoiceChatMsg_t (built on the stack, then relocated to the global
//     scratch at 0x303b3420 == &cg_voiceChatTables[8] via the MOVSD.REP of 0x52 dwords):
//       msg.soundName = sndA (0x3003a2e7/0x3003a2f6)  [dword; see type note below]
//       msg.icon      = sndB (0x3003a2eb/0x3003a2fc)
//       msg.voiceOnly = voiceOnly arg (0x3003a2ef/0x3003a31d)
//       msg.clientNum = clientNum (0x3003a32a)
//       Q_strncpyz(msg.token, voiceChatString, 0x96) (0x3003a311..0x3003a343:
//       strncpy(token, src, 0x95) then token[0x95]=0 at +0xa5 — exactly the
//       Q_strncpyz(dst, src, 0x96) expansion)
//       msg.spriteOrigin = { msg->origin[0], [1], [2] } from ECX
//         (0x3003a2fa/0x3003a300/0x3003a303/0x3003a316/0x3003a321/0x3003a32e)
//   * translated text: cfgHint = CG_GetTranslatedLocationString(element.location
//     ([ESI+0x305e1f6c], +0x38)) (0x3003a33a/0x3003a34b); translated =
//     CG_GetTranslatedVoiceChatString(pickedText) (0x3003a352 loads [ESP+0x14] at
//     depth ESP0-0x168 = ESP0-0x154 — the pick call's FOURTH out slot, the display
//     text, NOT the -0x150 soundName slot).
//   * Com_sprintf(msg.text, 0x96, fmt, element.name, "^3", cfgHint,
//     CG_VOICE_CHAT_COLOR_ESCAPE, color, translated) (0x3003a35b..0x3003a3ca), where fmt
//     is one of three .rdata strings chosen by mode:
//       mode==2 : "[%s]%s[%s]: %c%c%s"   (0x3007a158)
//       mode==1 : "(%s)%s(%s): %c%c%s"   (0x3007a144)
//       else    : "%s %s(%s): %c%c%s"    (0x3007a130)
//     and "^3" == 0x3007a16c, CG_VOICE_CHAT_COLOR_ESCAPE == 0x5e == '^'.
//   * CG_PlayVoiceChat(&cgVoiceChatScratch) (0x3003a3e7).
//
// (An earlier draft claimed the second %c consumed the voiceChatString pointer and
// flagged it as an apparent source bug. That was an ESP-depth misread: the operand
// is arg4 `color`. There is no source bug here.)
//
// TYPE NOTE: cgVoiceChatMsg_t.soundName is modeled as const char* (its CG_PlayVoiceChat
// contract), but CG_GetVoiceChat returns int32 sound handles; the DLL stores the raw
// dword either way, so the pick output is written through soundName as a resolved sound
// reference. Not re-typing another function's struct here.
//
// The /GS stack cookie (0x30081650 snapshot at 0x3003a256, checked via
// __security_check_cookie 0x30061639 at the RET) is a compiler artifact, not modeled.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
#include "math/vector_macros.h"

#define CG_VOICE_CHAT_SAY_TEAM 1
#define CG_VOICE_CHAT_SAY_TELL 2
#define CG_VOICE_CHAT_COLOR_ESCAPE '^'

void CG_VoiceChatLocal(const vec3_t origin, int32_t mode, int32_t voiceOnly,
                  int32_t clientNum, int32_t color, const char *cmd)
{
    const char *chat;
    cgVoiceChatTable_t *voiceChatList;
    const char *snd;
    qhandle_t sprite;
    cgVoiceChatMsg_t vchat;
    const char *loc;
    const char *text;
    clientInfo_t *ci;

    if (clientNum < 0 || clientNum >= MAX_CLIENTS_IN_SNAPSHOT) {
        clientNum = 0;
    }
    ci = &bgs.clientinfo[clientNum];
    if (!ci->infoValid) {
        return;
    }

    voiceChatList = CG_VoiceChatListForClient(clientNum);

    if (CG_GetVoiceChat(voiceChatList, cmd, &snd, &sprite, &chat)) {
        if (mode == CG_VOICE_CHAT_SAY_TEAM || !cg_teamChatsOnly.integer) {
            vchat.clientNum = clientNum;
            vchat.soundName = snd;
            vchat.icon = sprite;
            vchat.voiceOnly = voiceOnly;
            VectorCopy(origin, vchat.spriteOrigin);
            Q_strncpyz(vchat.token, cmd, sizeof(vchat.token));

            loc = CG_GetTranslatedLocationString(ci->location);
            text = CG_GetTranslatedVoiceChatString(chat);
            if (mode == CG_VOICE_CHAT_SAY_TELL) {
                Com_sprintf(vchat.text, sizeof(vchat.text), "[%s]%s[%s]: %c%c%s", ci->name, "^3", loc, CG_VOICE_CHAT_COLOR_ESCAPE, color, text);
            } else if (mode == CG_VOICE_CHAT_SAY_TEAM) {
                Com_sprintf(vchat.text, sizeof(vchat.text), "(%s)%s(%s): %c%c%s", ci->name, "^3", loc, CG_VOICE_CHAT_COLOR_ESCAPE, color, text);
            } else {
                Com_sprintf(vchat.text, sizeof(vchat.text), "%s %s(%s): %c%c%s", ci->name, "^3", loc, CG_VOICE_CHAT_COLOR_ESCAPE, color, text);
            }
            CG_AddBufferedVoiceChat(&vchat);
        }
    }
}
