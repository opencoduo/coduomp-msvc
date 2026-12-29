// Source: uo_cgame_mp_x86.dll 0x30039ff0..0x3003a12c
//
// CG_PlayVoiceChat — handle a received voice-chat message.
// This function never touches an itemDef_t, a cvar-value string, or an
// enable/disable list. Its proven behavior is the voice-chat notify path:
//   - play the voice sound on the local sound channel (CG_PlaySoundAliasByName),
//   - stamp the speaker's talking head-icon (cgs.media.voiceChatIcon, "headiconVoiceChat")
//     and a cg.time display deadline — into the local cg_localVoiceChat* globals when
//     the speaker is the local client, otherwise into cg_entities[speaker],
//   - append the chat text to the team-chat buffer and print it (unless voice-only
//     or cg_noVoiceText is set).
// That matches the classic Quake3/CoD CG_PlayVoiceChat role.
//
// ABI: the message pointer arrives in EAX (register arg); the function has no stack
// arguments and returns with a bare RET (only ESI is saved/restored).
//
// Machine-code facts preserved:
//   * gate on cg_noVoiceChats.integer (0x3045818c): JNZ skips the whole sound/icon
//     block (nonzero => no voice sound and no icon).
//   * CG_PlaySoundAliasByName(this=&cg.snap->ps.psOrigin (LEA [cg.snap+0x20]),
//     soundName=msg->soundName (ESI+0x4), entityNum=cg.snap->ps.psClientNum (cg.snap+0xe0));
//     the single stack arg (entityNum) is caller-cleaned (ADD ESP,0x4).
//   * speaker test: msg->clientNum (ESI+0x0) == cg.snap->ps.psClientNum (cg.snap+0xe0).
//   * cg_entities[] is the 0x288-stride client-entity array at base 0x3048c6e0,
//     addressed by clientNum*0x288 (IMUL ...,0x288); voiceChatIcon @+0x230
//     (0x3048c910), voiceChatTime @+0x234 (0x3048c914), lerpOrigin vec3 @+0x208..
//     (0x3048c8e8/0x8ec/0x8f0).
//   * display deadline: cg.time (0x304831b0) + duration (0x30450dac) when the icon is
//     cgs.media.voiceChatIcon (ADD), else cg.time + 2*duration (LEA [t + d*2]).
//   * text path gate: msg->voiceOnly (ESI+0xc) == 0 AND cg_noVoiceText.integer
//     (0x304505cc) == 0.
//   * CG_AddToTeamChat(msg->text) takes its arg in ECX (MOV ECX,ESI after ADD
//     ESI,0xa6); then CG_Printf(va(": %s\n", msg->text)); the two va() args and
//     the one CG_Printf arg are cleaned together (ADD ESP,0xc).

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

/* A non-standard head icon stays up for twice the voice sprite time. */
#define CG_VOICE_CHAT_OTHER_ICON_TIME_SCALE 2

void CG_PlayVoiceChat(cgVoiceChatMsg_t *msg)
{
    if (!cg_noVoiceChats.integer) {
        CG_PlayClientSoundAliasByName(msg->soundName);
        if (msg->clientNum == cg.snap->ps.psClientNum) {
            cg.predictedPlayerEntity.voiceChatIcon = msg->icon;
            if (msg->icon == cgs.media.voiceChatIcon) {
                cg.predictedPlayerEntity.voiceChatTime = cg.time + cg_voiceSpriteTime.integer;
            } else {
                cg.predictedPlayerEntity.voiceChatTime = cg.time + cg_voiceSpriteTime.integer * CG_VOICE_CHAT_OTHER_ICON_TIME_SCALE;
            }
        } else {
            cg_entities[msg->clientNum].voiceChatIcon = msg->icon;
            cg_entities[msg->clientNum].lerpOrigin[0] = msg->spriteOrigin[0];
            cg_entities[msg->clientNum].lerpOrigin[1] = msg->spriteOrigin[1];
            cg_entities[msg->clientNum].lerpOrigin[2] = msg->spriteOrigin[2];
            if (msg->icon == cgs.media.voiceChatIcon) {
                cg_entities[msg->clientNum].voiceChatTime = cg.time + cg_voiceSpriteTime.integer;
            } else {
                cg_entities[msg->clientNum].voiceChatTime = cg.time + cg_voiceSpriteTime.integer * CG_VOICE_CHAT_OTHER_ICON_TIME_SCALE;
            }
        }
    }

    if (!msg->voiceOnly && !cg_noVoiceText.integer) {
        CG_AddToTeamChat(msg->text);
        CG_Printf(va(": %s\n", msg->text));
    }
}
