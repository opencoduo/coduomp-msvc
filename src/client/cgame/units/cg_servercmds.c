/* Retail cgame cg_servercmds translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x3016a9e0..0x303b3420 (.data) — the voice-chat table
 * region. Eight 0x49148-byte blocks (block[0]=axis @0x3016a9e0, block[1]=allies
 * @0x301b3b28), loaded at runtime from mp/axis_chat.voice / mp/allies_chat.voice by
 * the loader at 0x300396f0. The old mechanical owners (0x3016a9e0/0x301b3b28
 * = playercmd_finishplayerdamage; 0x303b3420 = the end sentinel, mislabeled
 * bg_calculateweaponposition_damagek) were wrong and are repaired here.
 * Zero-initialized in .data; contents are filled in at load time.
 * &cg_voiceChatTables[8] == 0x303b3420, the walk sentinel used at 0x30039ed2. */
cgVoiceChatTable_t cg_voiceChatTables[CG_VOICE_CHAT_TABLE_COUNT];
/* Source: uo_cgame_mp_x86.dll 0x303b3420..0x303b5d20 (.data).
 * The 0x148-byte descriptor copied by CG_VoiceChatLocal is element zero of the original
 * 32-entry buffered-voice-chat array.  The formerly unclaimed tail is exactly
 * 31 * 0x148 bytes, and the next object begins at 0x303b5d20. */
cgVoiceChatMsg_t cg_voiceChatBuffer[CG_VOICE_CHAT_BUFFER_COUNT];
/* Source: uo_cgame_mp_x86.dll 0x300dc494 (.data); refs=7 width=4; first=0x30035aa2; owner=pmovesingle.
 * Example: 30035aa2   68 94 c4 0d 30               PUSH 0x300dc494 | 30035ac6   68 94 c4 0d 30               PUSH 0x300dc494 | 30035ad3   a1 94 c4 0d 30               MOV EAX,[0x300dc494]
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc498 (.data); refs=1 width=1; first=0x30035d89; owner=pmovesingle.
 * Example: 30035d89   c6 05 98 c4 0d 30 00         MOV byte ptr [0x300dc498],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc499 (.data); refs=2 width=1; first=0x30035d5d; owner=pmovesingle.
 * Example: 30035d5d   8a 1d 99 c4 0d 30            MOV BL,byte ptr [0x300dc499] | 30035da5   88 1d 99 c4 0d 30            MOV byte ptr [0x300dc499],BL
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc49c (.data); refs=1 width=4; first=0x30035d69; owner=pmovesingle.
 * Example: 30035d69   89 0d 9c c4 0d 30            MOV dword ptr [0x300dc49c],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4a0 (.data); refs=1 width=4; first=0x30035dab; owner=pmovesingle.
 * Example: 30035dab   89 15 a0 c4 0d 30            MOV dword ptr [0x300dc4a0],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4a4 (.data); refs=1 width=4; first=0x30035d75; owner=pmovesingle.
 * Example: 30035d75   89 0d a4 c4 0d 30            MOV dword ptr [0x300dc4a4],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4a8 (.data); refs=1 width=1; first=0x30035d90; owner=pmovesingle.
 * Example: 30035d90   c6 05 a8 c4 0d 30 00         MOV byte ptr [0x300dc4a8],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4a9 (.data); refs=1 width=1; first=0x30035d97; owner=pmovesingle.
 * Example: 30035d97   c6 05 a9 c4 0d 30 00         MOV byte ptr [0x300dc4a9],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4aa (.data); refs=1 width=1; first=0x30035d9e; owner=pmovesingle.
 * Example: 30035d9e   c6 05 aa c4 0d 30 00         MOV byte ptr [0x300dc4aa],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4ac (.data); refs=1 width=imm; first=0x30035aee; owner=pmovesingle.
 * Example: 30035aee   68 ac c4 0d 30               PUSH 0x300dc4ac
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4b4 (.data); refs=1 width=4; first=0x30035d57; owner=pmovesingle.
 * Example: 30035d57   8b 0d b4 c4 0d 30            MOV ECX,dword ptr [0x300dc4b4]
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4b8 (.data); refs=1 width=4; first=0x30035d63; owner=pmovesingle.
 * Example: 30035d63   8b 15 b8 c4 0d 30            MOV EDX,dword ptr [0x300dc4b8]
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4bc (.data); refs=1 width=4; first=0x30035d6f; owner=pmovesingle.
 * Example: 30035d6f   8b 0d bc c4 0d 30            MOV ECX,dword ptr [0x300dc4bc]
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4c4 (.data); refs=3 width=4; first=0x300358c3; owner=pmovesingle.
 * Example: 300358c3   89 0d c4 c4 0d 30            MOV dword ptr [0x300dc4c4],ECX | 300358cf   81 25 c4 c4 0d 30 ff ff fe fd AND dword ptr [0x300dc4c4],0xfdfeffff | 30035e1a   8b 15 c4 c4 0d 30            MOV EDX,dword ptr [0x300dc4c4]
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4cc (.data); refs=2 width=4; first=0x3003597e; owner=pmovesingle.
 * Example: 3003597e   c7 05 cc c4 0d 30 00 00 00 00 MOV dword ptr [0x300dc4cc],0x0 | 300359e3   89 15 cc c4 0d 30            MOV dword ptr [0x300dc4cc],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4d0 (.data); refs=2 width=4; first=0x30035974; owner=pmovesingle.
 * Example: 30035974   c7 05 d0 c4 0d 30 00 00 00 00 MOV dword ptr [0x300dc4d0],0x0 | 300359fb   89 15 d0 c4 0d 30            MOV dword ptr [0x300dc4d0],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4d4 (.data); refs=2 width=4; first=0x3003596a; owner=pmovesingle.
 * Example: 3003596a   c7 05 d4 c4 0d 30 00 00 00 00 MOV dword ptr [0x300dc4d4],0x0 | 30035a13   89 15 d4 c4 0d 30            MOV dword ptr [0x300dc4d4],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4d8 (.data); refs=2 width=4; first=0x3003599c; owner=pmovesingle.
 * Example: 3003599c   c7 05 d8 c4 0d 30 00 00 00 00 MOV dword ptr [0x300dc4d8],0x0 | 30035a35   c7 05 d8 c4 0d 30 00 00 70 42 MOV dword ptr [0x300dc4d8],0x42700000
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4dc (.data); refs=2 width=4; first=0x30035992; owner=pmovesingle.
 * Example: 30035992   c7 05 dc c4 0d 30 00 00 00 00 MOV dword ptr [0x300dc4dc],0x0 | 30035a2b   c7 05 dc c4 0d 30 00 00 8c 42 MOV dword ptr [0x300dc4dc],0x428c0000
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc4e0 (.data); refs=1 width=4; first=0x30035988; owner=pmovesingle.
 * Example: 30035988   c7 05 e0 c4 0d 30 00 00 00 00 MOV dword ptr [0x300dc4e0],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc568 (.data); refs=1 width=imm; first=0x30035792; owner=snapvectortowards.
 * Example: 30035792   68 68 c5 0d 30               PUSH 0x300dc568
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc574 (.data); refs=1 width=imm; first=0x3003578d; owner=snapvectortowards.
 * Example: 3003578d   68 74 c5 0d 30               PUSH 0x300dc574
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc588 (.data); refs=3 width=4; first=0x30035a8d; owner=pmovesingle.
 * Example: 30035a8d   a3 88 c5 0d 30               MOV [0x300dc588],EAX | 30035ab0   a1 88 c5 0d 30               MOV EAX,[0x300dc588] | 30035d2a   a1 88 c5 0d 30               MOV EAX,[0x300dc588]
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc58c (.data); refs=1 width=4; first=0x30035a92; owner=pmovesingle.
 * Example: 30035a92   89 0d 8c c5 0d 30            MOV dword ptr [0x300dc58c],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc594 (.data); refs=1 width=4; first=0x3003586f; owner=pmovesingle.
 * Example: 3003586f   a3 94 c5 0d 30               MOV [0x300dc594],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc598 (.data); refs=1 width=4; first=0x30035874; owner=pmovesingle.
 * Example: 30035874   a3 98 c5 0d 30               MOV [0x300dc598],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc59c (.data); refs=1 width=4; first=0x30035879; owner=pmovesingle.
 * Example: 30035879   a3 9c c5 0d 30               MOV [0x300dc59c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc5a0 (.data); refs=1 width=4; first=0x3003587e; owner=pmovesingle.
 * Example: 3003587e   c7 05 a0 c5 0d 30 20 54 03 30 MOV dword ptr [0x300dc5a0],0x30035420
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc5a4 (.data); refs=1 width=4; first=0x30035888; owner=pmovesingle.
 * Example: 30035888   c7 05 a4 c5 0d 30 d0 57 03 30 MOV dword ptr [0x300dc5a4],0x300357d0
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc5a8 (.data); refs=1 width=4; first=0x300358a0; owner=pmovesingle.
 * Example: 300358a0   a3 a8 c5 0d 30               MOV [0x300dc5a8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x300dc5b0..0x300dc9b0 (.data). 1024-byte static
 * result buffer for CG_GetTranslatedVoiceChatString (0x3003a150). The function's
 * inline copies are unbounded; the next global proves the extent. The mechanical
 * export previously split this one buffer into five
 * dword/byte symbols (…b0/…b4/…b8/…bc/…c0, first=0x3003a1ad) which were really
 * stores into offsets 0/4/8/0xc/0x10 during the inlined strcpy of the constant
 * prefix; superseded here as the single buffer. */
static char cg_translatedVoiceChatString[MAX_STRING_CHARS];
#include "client/cgame/state/cg_parsescores.c"
#include "client/cgame/state/cg_parseserverinfo.c"
#include "client/cgame/state/cg_setconfigvalues.c"
#include "client/cgame/state/cg_parsefog.c"
#include "client/cgame/state/cg_registerconfigstringmenu.c"
#include "client/cgame/state/cg_registerconfigstringshader.c"
#include "client/cgame/state/cg_registerconfigstringassets.c"
#define CG_ASSET_SORT_2D CG_ASSET_SORT_2D__cg_configstringmodified
#define CS_HUD_STAT_14 CS_HUD_STAT_14__cg_configstringmodified
#include "client/cgame/state/cg_configstringmodified.c"
#undef CG_ASSET_SORT_2D
#undef CS_HUD_STAT_14
#include "client/cgame/state/cg_addtoteamchat.c"
#include "client/cgame/state/cg_maprestart.c"
#include "client/cgame/sound/cg_parsevoicechats.c"
#include "client/cgame/sound/cg_loadvoicechats.c"
#include "client/cgame/sound/cg_findvoicechatfileindex.c"
#include "client/cgame/sound/cg_picksoundalias.c"
#include "client/cgame/functions/cg_voicechatlistforclient.c"
#include "client/cgame/sound/cg_playvoicechat.c"
#include "client/cgame/functions/cg_addbufferedvoicechat.c"
#include "client/cgame/sound/cg_gettranslatedvoicechatstring.c"
#include "client/cgame/sound/cg_voicechat.c"
#include "client/cgame/sound/cg_parsevoicechat.c"
#include "client/cgame/ui/cg_openscriptmenu.c"
#include "client/cgame/ui/cg_checkopenwaitingscriptmenu.c"
#include "client/cgame/ui/cg_closescriptmenu.c"
#include "client/cgame/common/q_stripcontrol0x19.c"
#include "client/cgame/common/q_striptoalphanumeric.c"
#include "client/cgame/sound/cg_reverbcmd.c"
#include "client/cgame/sound/cg_localsound.c"
#include "client/cgame/sound/cg_localsound_f.c"
#include "client/cgame/state/cg_servercommand.c"
#include "client/cgame/state/cg_executenewservercommands.c"
