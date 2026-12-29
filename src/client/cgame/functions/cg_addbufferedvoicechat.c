/* CG_AddBufferedVoiceChat: retail cgame cg_servercmds (split from recovered_tiny_routing_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

void CG_AddBufferedVoiceChat(const cgVoiceChatMsg_t *vchat) /* 0x3003a130 */
{
    cg_voiceChatBuffer[0] = *vchat;
    CG_PlayVoiceChat(&cg_voiceChatBuffer[0]);
}
