/* CG_VoiceChatListForClient: retail cgame cg_servercmds (split from recovered_small_dispatch_helpers.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include <string.h>

/* The Mac CG_VoiceChatListForClient is the corresponding selector used by
 * CG_VoiceChatLocal; this Windows leaf selects one of the two voice-chat lists
 * from the client's animation/team state. */
cgVoiceChatTable_t *CG_VoiceChatListForClient(int32_t clientNum) /* 0x30039fc0 */
{
    if (!bgs.clientinfo[clientNum].infoValid) {
        return &cg_voiceChatTables[0];
    }
    if (bgs.clientinfo[clientNum].team == TEAM_AXIS) {
        return &cg_voiceChatTables[0];
    }
    return &cg_voiceChatTables[1];
}
