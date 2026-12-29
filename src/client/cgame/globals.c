#include "globals.h"
#include "client_recovered.h"
#include "reference_client_crt.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>




/* Source: uo_cgame_mp_x86.dll 0x30412ecc (.data); refs=2 width=4; first=0x3002e536.
 * cg_marks.integer: cached .integer of the cg_addMarks cvar; the marks-enable
 * gate read by CG_ImpactMark (0x3002e536) and CG_AddMarks (0x3002e8c0).
 * Example: 3002e536   a1 cc 2e 41 30               MOV EAX,[0x30412ecc] | 3002e8c0   a1 cc 2e 41 30               MOV EAX,[0x30412ecc]
 */

/* Source: uo_cgame_mp_x86.dll 0x30413100 (.data); refs=1 width=imm; first=0x30022c07; owner=cmd_callvote_f.
 * Example: 30022c07   68 00 31 41 30               PUSH 0x30413100
 */

/* Source: uo_cgame_mp_x86.dll 0x304219c8 (.data); refs=20 width=4; first=0x300168d6; owner=cg_asset_parse.
 * Example: 300168d6   8b 15 c8 19 42 30            MOV EDX,dword ptr [0x304219c8] | 30016991   8b 0d c8 19 42 30            MOV ECX,dword ptr [0x304219c8] | 300169c4   d8 1d c8 19 42 30            FCOMP float ptr [0x304219c8]
 */

/* Source: uo_cgame_mp_x86.dll 0x30421ae8 (.data); refs=4 width=4; first=0x30045f86; owner=item_listbox_paint.
 * Example: 30045f86   d8 0d e8 1a 42 30            FMUL float ptr [0x30421ae8] | 30046018   d8 0d e8 1a 42 30            FMUL float ptr [0x30421ae8] | 30046064   d8 0d e8 1a 42 30            FMUL float ptr [0x30421ae8]
 */

/* Source: uo_cgame_mp_x86.dll 0x30421c0c (.data); refs=1 width=4; first=0x3003a50e.
 * cg_noTaunt.integer: voice-chat category filter flag, read only by
 * CG_VoiceChat (0x3003a410, MOV EAX,[0x30421c0c] at 0x3003a50e). When nonzero,
 * the "insult"/"taunt"/"praise"/"gauntlet" voice-chat categories are suppressed
 * (their display is skipped). Never written in this DLL — set from elsewhere (a cvar
 * mirror).
 * Example: 3003a50e   a1 0c 1c 42 30               MOV EAX,[0x30421c0c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30421d2c (.data); refs=2 width=4; first=0x300327cc; owner=com_parseonline.
 * Example: 300327cc   2b 05 2c 1d 42 30            SUB EAX,dword ptr [0x30421d2c] | 30037e6e   03 05 2c 1d 42 30            ADD EAX,dword ptr [0x30421d2c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30421e4c (.data); refs=1 width=4; first=0x30048536; owner=veh_updateclient.
 * Example: 30048536   a1 4c 1e 42 30               MOV EAX,[0x30421e4c]
 */

/* 0x30422054..0x3042205b are cgDC.cursorx/cursory. CGVM_MOUSE_EVENT
 * copies cgs.cursorX/cgs.cursorY into those fields. */
/* 0x30422064..0x3044028b are owned by cgDC fields; no separate storage. */
/* Source: uo_cgame_mp_x86.dll 0x3044034c (.data); refs=21 width=4; first=0x30022686; owner=vectordistance2d.
 * Example: 30022686   8b 15 4c 03 44 30            MOV EDX,dword ptr [0x3044034c] | 3002ec6b   a1 4c 03 44 30               MOV EAX,[0x3044034c] | 3002edbb   a1 4c 03 44 30               MOV EAX,[0x3044034c]
 */
/* 0x3044046c: cg_stats.integer; cvar-table entry 0x30085760. */

/* Source: uo_cgame_mp_x86.dll 0x304407c8 (.data); refs=2 width=4; first=0x3002ab0c; owner=pm_switchifempty.
 * Example: 3002ab0c   a1 c8 07 44 30               MOV EAX,[0x304407c8] | 30048a27   a1 c8 07 44 30               MOV EAX,[0x304407c8]
 * Repaired uint32_t->float: read as `float ptr` by CG_AddMovingTracer (moving-tracer
 * width, mode A). Zero-initialized in .bss (set at init by an unseen writer). */

/* Source: uo_cgame_mp_x86.dll 0x30447a04 (.data): cgs.glconfig, filled by
 * CG_Init's trap 0x4e. vidWidth/vidHeight are at original +0x84/+0x88. */
/* Source: uo_cgame_mp_x86.dll 0x30447aa4 (.data); refs=96; owner=pm_cmdscale label is wrong.
 * cgs.screenXScale (float). Written in the cgs-init path at 0x3002e016 as
 * (float)glconfig.vidWidth * (1.0f/640.0f) [FILD [0x30447a88]; FMUL
 * [0x3007c3f4]=0.0015625]; consumed as a float in every 2D-draw wrapper
 * (e.g. FMUL [0x30447aa4] at 0x30017d3b, and CG_DrawPic at 0x3001cae0, and
 * CG_DrawRotatedQuadPic at 0x3001ccf0). Zero-initialized .data (BSS tail).
 * The 1/640 factor is proven from the writer's .rdata constant 0x3007c3f4.
 */
/* Source: uo_cgame_mp_x86.dll 0x30447aa8 (.data); refs=96; owner=pm_cmdscale label is wrong.
 * cgs.screenYScale (float). Written in the cgs-init path at 0x3002e028 as
 * (float)glconfig.vidHeight * (1.0f/480.0f) [FILD [0x30447a8c]; FMUL
 * [0x3007c3f0]=0.0020833334]; consumed as a float in every 2D-draw wrapper
 * (e.g. FMUL [0x30447aa8] at 0x30017d0f, and CG_DrawPic at 0x3001caa4, and
 * CG_DrawRotatedQuadPic at 0x3001ccf0). Zero-initialized .data (BSS tail).
 * The 1/480 factor is proven from the writer's .rdata constant 0x3007c3f0.
 */
/* Source: uo_cgame_mp_x86.dll 0x30447ab0 (.data); refs=5 width=4; first=0x30018021.
 * cgs.serverCommandSequence — see globals.h. Read as the "cmd:%i" value by
 * CG_DrawSnapshot (0x30018021); written in the cgame init/config path (0x3002dfbb).
 * Example: 30018021   a1 b0 7a 44 30               MOV EAX,[0x30447ab0] | 3002dfbb   a3 b0 7a 44 30               MOV [0x30447ab0],EAX | 3003b476   a1 b0 7a 44 30               MOV EAX,[0x30447ab0]
 */
/* Source: uo_cgame_mp_x86.dll 0x30447ab4 (.data): cg.processedSnapshotNum — the
 * snapshot number cgame has consumed up through (see globals.h). Signed. Retyped from
 * the mechanical uint32_t (owner=g_runframe was the first-touching function).
 * Example: 3002dfb5   89 15 b4 7a 44 30            MOV dword ptr [0x30447ab4],EDX | 3003d220   a1 b4 7a 44 30               MOV EAX,[0x30447ab4] | 3003d247   a1 b4 7a 44 30               MOV EAX,[0x30447ab4]
 */
/* Source: uo_cgame_mp_x86.dll 0x30447ab8 (.data); refs=5 width=4; first=0x30018bd0.
 * cgs.localServer — the cgame "config values already registered"
 * once-guard. Set nonzero in the cgame config/init path (0x3002b20d, from a trap
 * return value used as a sentinel handle), then read as `if (flag != 0) return;`
 * by every config-value setter to make the registration idempotent:
 * CG_ParseWolfinfo (0x300383cf, 0x30038437), the sibling setter at 0x300383cf,
 * and 0x30018bd0. Role name; exact CoD symbol unproven. The mechanical
 * owner=cmd_veh_fireturret label is a wrong first-touch guess and is rejected.
 * Example: 30018bd0   a1 b8 7a 44 30               MOV EAX,[0x30447ab8] | 3002b20d   a3 b8 7a 44 30               MOV [0x30447ab8],EAX | 300383c7   a1 b8 7a 44 30               MOV EAX,[0x30447ab8]
 */
/* cgs serverinfo mirror cluster (see globals.h for full evidence). Filled by
 * CG_ParseServerinfo (0x30038380) from config string 0 via Info_ValueForKey,
 * then read by many cgame consumers. Contiguous: gametype[32], hostname[256],
 * maxclients (int32), mapname[64]. The mechanical owner=<first-touch> labels
 * are wrong first-touch guesses and are rejected. */
/* Source: uo_cgame_mp_x86.dll 0x30447abc (.data). cgs.gametype (cg_gameType
 * value, Q_strncpyz size 0x20). Written by CG_ParseServerinfo 0x300383bd; read
 * by 0x3002d5ef/0x30031c40/0x30036361. */
/* Source: uo_cgame_mp_x86.dll 0x30447adc (.data). cgs.hostname (sv_hostname
 * value, Q_strncpyz size 0x100). Written by CG_ParseServerinfo 0x300383a1; read
 * by 0x30036757/0x300367cd/0x3003682e. */
/* Source: uo_cgame_mp_x86.dll 0x30447bdc (.data). cgs.maxclients
 * (atoi(sv_maxclients)). Written by CG_ParseServerinfo 0x300383fd; read as int
 * by 0x30026344 (CMP) and 0x300327f1 (MOV EBP). */
/* Source: uo_cgame_mp_x86.dll 0x30447be0 (.data). cgs.mapname ("maps/mp/%s.bsp"
 * from serverinfo mapname, Com_sprintf size 0x40). Written by CG_ParseServerinfo
 * 0x30038412; read by 0x3002e0f7..0x3002e1f8 and 0x30036420. */
/* Source: uo_cgame_mp_x86.dll 0x30447c20..0x30447ca0 (.data).
 * cgs red/blue team-name buffers.  They occupy the two 64-byte fields between
 * mapname and the vote state; this build never directly references either field. */
/* cgame vote HUD display cluster (see globals.h for full evidence). Rebuilt in
 * batch by CG_InitVote (0x3002ddf0), per-field by the config-string
 * dispatcher (0x30038e70 cases 0x10/0x11/0x12/0x13), drawn by 0x3001b7d0. */
/* Source: uo_cgame_mp_x86.dll 0x30447ca0 (.data); refs=10 width=4; first=0x3001b814. */
/* Source: uo_cgame_mp_x86.dll 0x30447ca4 (.data); refs=5; first=0x3001bae1.
 * CG_PlayFxOnTag's indexed instruction uses this numerical displacement only
 * because MSVC folded the effect-id ASCII bias into the cgs.effectDefs address;
 * it does not access the vote object. */
/* Source: uo_cgame_mp_x86.dll 0x30447ca8 (.data); refs=4; first=0x3001badb. */
/* Source: uo_cgame_mp_x86.dll 0x30447cac (.data); refs=5 width=4; first=0x3001ba0e.
 * cgs.voteModified flag (set by dispatcher 0x30039003, tested/cleared by drawer). */
/* Source: uo_cgame_mp_x86.dll 0x30447cb0..0x30447daf (.data); refs=5;
 * cgs.voteString[256]. The two byte stores at +255 explicitly terminate the
 * preceding strncpy(...,255); there is no consumer proving a separate flag. */
/* The standard two-team vote block: four parallel two-int arrays followed by
 * two 256-byte vote strings.  No instruction in this build references the block,
 * but its field sizes exactly fill the interval before cgs.timeoutEndTime. */
/* Source: uo_cgame_mp_x86.dll 0x30447db0..0x30447db8 (.data). */
/* Source: uo_cgame_mp_x86.dll 0x30447db8..0x30447dc0 (.data). */
/* Source: uo_cgame_mp_x86.dll 0x30447dc0..0x30447dc8 (.data). */
/* Source: uo_cgame_mp_x86.dll 0x30447dc8..0x30447dd0 (.data). */
/* Source: uo_cgame_mp_x86.dll 0x30447dd0..0x30447fd0 (.data). */
/* Source: uo_cgame_mp_x86.dll 0x30447fd0 (.data); refs=11 width=4; first=0x3001bbd3; owner=pm_reloadclip.
 * Example: 3001bbd3   a1 d0 7f 44 30               MOV EAX,[0x30447fd0] | 3001bc08   8b 0d d0 7f 44 30            MOV ECX,dword ptr [0x30447fd0] | 3002dea3   c7 05 d0 7f 44 30 00 00 00 00 MOV dword ptr [0x30447fd0],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x30447fd4 (.data); refs=4 width=4; first=0x3001bc28; owner=pm_reloadclip.
 * Example: 3001bc28   8b 0d d4 7f 44 30            MOV ECX,dword ptr [0x30447fd4] | 3002de97   c7 05 d4 7f 44 30 00 00 00 00 MOV dword ptr [0x30447fd4],0x0 | 3002decd   c7 05 d4 7f 44 30 01 00 00 00 MOV dword ptr [0x30447fd4],0x1
 */
/* Source: uo_cgame_mp_x86.dll 0x30447fd8 (.data); refs=3 width=imm; first=0x3001bc31; owner=pm_reloadclip.
 * Example: 3001bc31   68 d8 7f 44 30               PUSH 0x30447fd8 | 3002df0d   68 d8 7f 44 30               PUSH 0x30447fd8 | 30039137   68 d8 7f 44 30               PUSH 0x30447fd8
 * The stores at 0x3002df1a/0x30039144 write the final terminator byte of the
 * same 256-byte string, not a separately consumed dirty flag. */
/* Source: uo_cgame_mp_x86.dll 0x304480d8 (.data): first signed HUD-stat sibling,
 * initialized from config string 14 by Q_atoi. */
/* Source: uo_cgame_mp_x86.dll 0x304480dc (.data); refs=4 width=4; first=0x30031521.
 * cgs.scores1 — middle sibling of the parallel HUD-stat int array
 * d8/dc/e0 (see globals.h). Signed, compared against the sentinel -9999 by its
 * display emitter CG_DrawRedScore (0x30031521); mechanical
 * owner=menuparse_itemdef label rejected. Zero-initialized .data.
 * Example: 30031521   a1 dc 80 44 30               MOV EAX,[0x304480dc] | 30031b60   a1 dc 80 44 30               MOV EAX,[0x304480dc] | 3003885d   a3 dc 80 44 30               MOV [0x304480dc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x304480e0 (.data); refs=4 width=4; first=0x300315f1.
 * cgs.scores2 — atoi-parsed system-info HUD integer stat (see globals.h).
 * Zero-initialized; the mechanical owner=script_orbit label is rejected (HUD state).
 * Example: 300315f1 MOV EAX,[0x304480e0] | 30031bd0 MOV EAX,[0x304480e0] | 3003887b MOV [0x304480e0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x304480e4..0x304484e3 (.data).
 * cgs.gameModels[256] — registered handles for the CS_MODELS block. The graphics
 * registration loop at 0x3002c6fd starts with config string 0x196 and destination
 * 0x304480e8, proving that it fills elements 1..255 and leaves element 0 empty.
 * vmMain command 10 and four entity render paths index the same base directly as
 * [index*4 + 0x304480e4]. The previous split scalar at 0x304480e4 plus an array at
 * 0x304480e8 was therefore one element late. */
/* Source: uo_cgame_mp_x86.dll 0x304484e4..0x30448624 (.data); the cgame effect-handle
 * table cgs.effectDefs[80] (see globals.h). Consumers index cgs.effectDefs[id] for
 * 0 < id < 80 (0x300164f1, 0x30021b17, 0x3002272f); the registration loop at
 * 0x3002c760 writes engine effect handles into it starting at &cgs.effectDefs[1]
 * (0x304484e8). Zero-initialized storage; filled at runtime by the registration
 * pass. Supersedes the mechanical g_data_bg_indexforstring_304484e4 and the
 * spuriously split element-[1] symbol g_data_pm_updateviewangles_304484e8.
 */
/* Source: uo_cgame_mp_x86.dll 0x30448624 (.data); 124-byte shellshock_t.
 * cgs.shellshocks[0]: the manual "cg_shellshock" console-command parameter
 * block (declared in client_recovered.h). Consumers: CG_ShellShock_f
 * (0x3001755f fills it via CG_SetShellShockParmsFromCvars), scene reader 0x30042160
 * (0x30042508 uses it as the active manual shellshock), and 0x3003921c.
 * Zero-initialized .data. */
/* Source: uo_cgame_mp_x86.dll 0x304486a0 (.data); refs=1 width=imm; first=0x3002c7af; owner=pm_updateviewangles.
 * Example: 3002c7af   be a0 86 44 30               MOV ESI,0x304486a0
 */
/* Source: uo_cgame_mp_x86.dll 0x30448de4 (.data); refs=2 width=4; first=0x3002c641; owner=pm_updateviewangles.
 * Example: 3002c641   a3 e4 8d 44 30               MOV [0x30448de4],EAX | 3002c6b0   a1 e4 8d 44 30               MOV EAX,[0x30448de4]
 */
/* Source: uo_cgame_mp_x86.dll 0x30448de8..0x304495e7 (.data); base of an
 * MAX_SUBMODELS-row int32 array indexed
 * by currentState.modelindex. This is cgs.inlineDrawModel[], the registered
 * handle table for "*N" inline/brush models (see globals.h). Writers/readers:
 * 3001f22e MOV ECX,[EAX*4+0x30448de8] (CG_Mover read) | 3001f388 MOV EAX,[EDX*4+0x30448de8]
 * | 3002c67b MOV [EBP*4+0x30448de8],EAX (registration store).
 * The next proven datum begins at 0x304495e8, so the complete 0x800-byte
 * interval is one 512-entry table. */
/* Source: uo_cgame_mp_x86.dll 0x304495e8..0x3044ade8 (.data).
 * cgs.inlineModelMidpoints[MAX_SUBMODELS]. CG_RegisterGraphics starts its loop at
 * model 1, hence the immediate 0x304495f4 == &array[1], advances by 0xc per model,
 * and is bounded by cgs.numInlineModels.  CG_EntityEffects indexes the same base
 * at 0x304495e8 with modelindex * 0xc.  The exact interval is 512 vec3_t entries. */
/* Source: uo_cgame_mp_x86.dll 0x3044ade8..0x3044b688 (.data).
 * cgs team-chat ring: msgs (0x3044ade8), msgTimes (0x3044b660), pos
 * (0x3044b680), lastPos (0x3044b684). See globals.h. */
/* The cgs cursor coordinates are copied into cgDC.cursorx/cursory by
 * vmMain's CGVM_MOUSE_EVENT command. Their placement immediately after the
 * cgs.teamChat* fields identifies them as the trailing cursor state in cgs. */
/* Source: uo_cgame_mp_x86.dll 0x3044b688 (.data). */
/* Source: uo_cgame_mp_x86.dll 0x3044b68c (.data). */
/* Source: uo_cgame_mp_x86.dll 0x3044b69c..0x3044b6a8 (.data); the FOV-zoom fade
 * animator (see cgFovFade_t in globals.h). The mechanical export split it into
 * four uint32 g_data_vectosignedangles_* scalars (wrong first-touch owner);
 * superseded here as one 16-byte struct. Writers: CG_Fade (0x3001ab50),
 * CG_GetViewFov (0x3003ffc0). Reader/evaluator: 0x3001a7c0. Zero-initialized. */
/* Source: uo_cgame_mp_x86.dll 0x3044b6ac (.data); refs=10 width=4; first=0x30018cfa.
 * (owner=cmd_veh_fireturret label is wrong.)
 * cgs.media hudSoftLine shader handle. Registered at 0x3002dfcc as
 *   MOV [0x3044b6ac], EAX  immediately after the shader lookup for the string
 *   "hudSoftLine" (g_string_hudsoftline) returns its handle in EAX. Consumed
 * as the qhandle_t argument to trap_R_DrawStretchPic by the HUD fill/soft-line draw
 * family: CG_FillRect (0x3001c4e0) and the line drawers at 0x3001c8e0/0x3001c980/
 * 0x3001ca20. Zero-initialized .data (BSS tail); the engine fills it at asset
 * registration. */
/* 0x3044b6ac */
/* 0x3044b6b0 */
/* 0x3044b6b4 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6b8 (.data); refs=1 width=4; first=0x3002c4d6; owner=pm_updateviewangles.
 * Example: 3002c4d6   a3 b8 b6 44 30               MOV [0x3044b6b8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6bc (.data); refs=1 width=4; first=0x3002c4c5; owner=pm_updateviewangles.
 * Example: 3002c4c5   a3 bc b6 44 30               MOV [0x3044b6bc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6c0 (.data); refs=3 width=4; first=0x30017e23.
 * cgs.media hudColorBar shader handle (owner=cg_initvote label is wrong). Registered
 * at 0x3002c4b4 with the qhandle_t returned by the "hudColorBar" shader lookup
 * (string 0x30078048). Consumed by CG_DrawTeamBackground (0x30017e23) and 0x3001890c.
 * Example: 30017e23 MOV EAX,[0x3044b6c0] | 3001890c MOV ECX,[0x3044b6c0] | 3002c4b4 MOV [0x3044b6c0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6c8 (.data); refs=2 width=4; first=0x3002c567.
 * cgs.media.railCoreShader — qhandle_t of the "railCore" shader. Written once by the
 * cgame media registration (0x3002c567: EAX = trap_R_RegisterShader("railCore", 2)),
 * read by the rail-trail segment builder (0x30043107 -> refEntity.spriteShaderHandle).
 * Name resolved from the registered shader string; supersedes owner=pm_updateviewangles.
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6cc (.data); refs=3 width=4; first=0x3002c54d; owner=pm_updateviewangles.
 * Example: 3002c54d   a3 cc b6 44 30               MOV [0x3044b6cc],EAX | 3003a02f   8b 0d cc b6 44 30            MOV ECX,dword ptr [0x3044b6cc] | 3003a0bf   a1 cc b6 44 30               MOV EAX,[0x3044b6cc]
 */
/* cgs.media.voiceChatIcon: "headiconVoiceChat" shader handle (owner label above is the
 * mechanical first-touch and is incorrect). See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x3044b6cc. */
/* cgs.media.balloonShader: "headiconTalkBalloon" shader handle (owner label above is
 * the mechanical first-touch and is incorrect). See globals.h.
 * Source: uo_cgame_mp_x86.dll 0x3044b6d0 (.data); refs=2 width=4; first=0x3002c55d.
 * Example: 3002c55d   a3 d0 b6 44 30               MOV [0x3044b6d0],EAX | 30032c0b   a1 d0 b6 44 30               MOV EAX,[0x3044b6d0]
 */
/* cgs.media.connectionShader: "headiconDisconnected" shader handle (owner label above is
 * the mechanical first-touch and is incorrect). See globals.h.
 * Source: uo_cgame_mp_x86.dll 0x3044b6d4 (.data); refs=2 width=4; first=0x3002bb25.
 * Example: 3002bb25   a3 d4 b6 44 30               MOV [0x3044b6d4],EAX | 30032ba8   a1 d4 b6 44 30               MOV EAX,[0x3044b6d4]
 */
/* cgs.media.youInKillCamIcon: "headiconYouInKillCam" shader handle (owner label above is
 * the mechanical first-touch and is incorrect). See globals.h.
 * Source: uo_cgame_mp_x86.dll 0x3044b6d8 (.data); refs=2 width=4; first=0x3002bb36.
 * Example: 3002bb36   a3 d8 b6 44 30               MOV [0x3044b6d8],EAX | 30032b7f   8b 15 d8 b6 44 30            MOV EDX,dword ptr [0x3044b6d8]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6dc (.data); refs=1 width=4; first=0x3002bbee; owner=pm_updateviewangles.
 * Example: 3002bbee   a3 dc b6 44 30               MOV [0x3044b6dc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6e4 (.data); refs=3 width=4; first=0x3002bbdd; owner=pm_updateviewangles.
 * Example: 3002bbdd   a3 e4 b6 44 30               MOV [0x3044b6e4],EAX | 30048706   8b 0d e4 b6 44 30            MOV ECX,dword ptr [0x3044b6e4] | 30048870   a1 e4 b6 44 30               MOV EAX,[0x3044b6e4]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6e8 (.data); refs=1 width=4; first=0x3002bb03; owner=pm_updateviewangles.
 * Example: 3002bb03   a3 e8 b6 44 30               MOV [0x3044b6e8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6ec (.data); refs=2 width=4; first=0x30018be9; owner=cmd_veh_fireturret.
 * Example: 30018be9   a1 ec b6 44 30               MOV EAX,[0x3044b6ec] | 3002bb14   a3 ec b6 44 30               MOV [0x3044b6ec],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6f0 (.data); refs=5 width=4; first=0x3001d1a8; owner=initweaponinfo.
 * Example: 3001d1a8   a1 f0 b6 44 30               MOV EAX,[0x3044b6f0] | 3001d1ba   a1 f0 b6 44 30               MOV EAX,[0x3044b6f0] | 3001d1cf   a1 f0 b6 44 30               MOV EAX,[0x3044b6f0]
 */
/* 0x3044b6f0; resolved from CG_TileClear (0x3001d160): registered via CG_RegisterShader (0x3003db80) at 0x3002c481, read 5x by CG_TileClear as the background-tile shader handle. */
/* Source: uo_cgame_mp_x86.dll 0x3044b6f4 (.data); refs=2 width=4; first=0x3002c492; owner=pm_updateviewangles.
 * Example: 3002c492   a3 f4 b6 44 30               MOV [0x3044b6f4],EAX | 30046cc9   8b 15 f4 b6 44 30            MOV EDX,dword ptr [0x3044b6f4]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b6f8..0x3044b720 (.data).
 * CG_DrawCursorhint indexes this same shared cursor-hint range; the eight
 * registered shader stores prove elements 2..9 and elements 0..1 remain zero. */
/* Source: uo_cgame_mp_x86.dll 0x3044b720 (.data); refs=3 width=4; first=0x3002bc8a; owner=pm_updateviewangles.
 * Example: 3002bc8a   a3 20 b7 44 30               MOV [0x3044b720],EAX | 300446d7   89 04 9d 20 b7 44 30         MOV dword ptr [EBX*0x4 + 0x3044b720],EAX | 300446e6   89 0c 9d 20 b7 44 30         MOV dword ptr [EBX*0x4 + 0x3044b720],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044b920 (.data); refs=2 width=4; first=0x3004473b; owner=bg_checkpronevalid.
 * Example: 3004473b   89 04 9d 20 b9 44 30         MOV dword ptr [EBX*0x4 + 0x3044b920],EAX | 3004474a   89 14 9d 20 b9 44 30         MOV dword ptr [EBX*0x4 + 0x3044b920],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb24..0x3044bb47 (.data); nine consecutive
 * 4-byte qhandle_t slots. Written once by the HUD stance/fatigue asset setup at
 * 0x3002bc9b..0x3002bd26, each entry filled by trap_R_RegisterShader(name, 5):
 *   [0]=hudStanceStand   [1]=hudStanceCrouch [2]=hudStanceProne [3]=hudStanceSprint
 *   [4]=hudStanceFlash   [5]=hudFatigueStand [6]=hudFatigueCrouch
 *   [7]=hudFatigueProne  [8]=hudFatigueSprint
 * Read as indexed handles by CG_DrawPlayerStance (0x3002f63b..0x3002f8db). */
/* Source: uo_cgame_mp_x86.dll 0x3044bb48 (.data); refs=1 width=4; first=0x3002bd2b; owner=pm_updateviewangles.
 * Example: 3002bd2b   c7 05 48 bb 44 30 00 00 00 00 MOV dword ptr [0x3044bb48],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb4c..0x3044bb57 (.data); three consecutive
 * 4-byte qhandle_t slots (0x3044bb4c/0x50/0x54). Written by objective-asset setup at 0x3002bd41/bd52/bd63 via
 * trap_R_RegisterShader(name,5); read as an array by CG_ObjectiveIcon
 * (0x3002fe50 MOV EAX,[ESI*4 + 0x3044bb4c]).
 *   3002bd41 MOV [0x3044bb4c],EAX  (= RegisterShader("hudObjective"))
 *   3002bd52 MOV [0x3044bb50],EAX  (= RegisterShader("hudObjectiveUp"))
 *   3002bd63 MOV [0x3044bb54],EAX  (= RegisterShader("hudObjectiveDown"))
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb58 (.data); refs=2 width=4; first=0x30016b9d; owner=cg_asset_parse.
 * Example: 30016b9d   8b 14 b5 58 bb 44 30         MOV EDX,dword ptr [ESI*0x4 + 0x3044bb58] | 3002bd77   a3 58 bb 44 30               MOV [0x3044bb58],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb5c (.data); refs=2 width=4; first=0x30016b80; owner=cg_asset_parse.
 * Example: 30016b80   8b 15 5c bb 44 30            MOV EDX,dword ptr [0x3044bb5c] | 3002bd88   a3 5c bb 44 30               MOV [0x3044bb5c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb60 (.data); refs=2 width=4; first=0x30017193; owner=cg_drawcompasstanks.
 * Example: 30017193   8b 0d 60 bb 44 30            MOV ECX,dword ptr [0x3044bb60] | 3002bd92   a3 60 bb 44 30               MOV [0x3044bb60],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb64 (.data); refs=2 width=4; first=0x300171c7; owner=cg_drawcompasstanks.
 * Example: 300171c7   a1 64 bb 44 30               MOV EAX,[0x3044bb64] | 3002bdaa   a3 64 bb 44 30               MOV [0x3044bb64],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb68 (.data); refs=2 width=4; first=0x300171ad; owner=cg_drawcompasstanks.
 * Example: 300171ad   8b 15 68 bb 44 30            MOV EDX,dword ptr [0x3044bb68] | 3002bdbb   a3 68 bb 44 30               MOV [0x3044bb68],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb6c (.data); refs=2 width=4; first=0x3001aac9; owner=cg_ejectweaponbrass.
 * Example: 3001aac9   8b 0d 6c bb 44 30            MOV ECX,dword ptr [0x3044bb6c] | 3002bdc5   a3 6c bb 44 30               MOV [0x3044bb6c],EAX
 */
/* 0x3044bb6c; "hudHitDirection" 2D shader handle. See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x3044bb70 (.data); first=0x30017cfb.
 * cgs.media.numberShaders[11] — HUD bitmap-number shader handles ('0'..'9', then '-');
 * registered by the loop at 0x3002bad1 and read by the digit drawer 0x30031300.
 * See globals.h. The mechanical export captured only element 0; superseded as the
 * full qhandle_t[11] array. owner=pm_cmdscale (a first-toucher) rejected.
 * Example: 3002badf   89 86 70 bb 44 30            MOV dword ptr [ESI + 0x3044bb70],EAX | 3003146f   8b 0c b5 70 bb 44 30         MOV ECX,dword ptr [ESI*0x4 + 0x3044bb70]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bb9c (.data); refs=2 width=4; first=0x3002c5e4; owner=pm_updateviewangles.
 * Example: 3002c5e4   a3 9c bb 44 30               MOV [0x3044bb9c],EAX | 30032d55   8b 15 9c bb 44 30            MOV EDX,dword ptr [0x3044bb9c]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bba0 (.data); refs=1 width=4; first=0x3002c4a3; owner=pm_updateviewangles.
 * Example: 3002c4a3   a3 a0 bb 44 30               MOV [0x3044bba0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bba4 (.data); refs=2 width=4; first=0x3002c5fd; owner=pm_updateviewangles.
 * Example: 3002c5fd   a3 a4 bb 44 30               MOV [0x3044bba4],EAX | 30032f3e   a1 a4 bb 44 30               MOV EAX,[0x3044bba4]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bba8 (.data); refs=1 width=4; first=0x3002c503; owner=pm_updateviewangles.
 * Example: 3002c503   a3 a8 bb 44 30               MOV [0x3044bba8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbac (.data); refs=1 width=4; first=0x3002c4e7; owner=pm_updateviewangles.
 * Example: 3002c4e7   a3 ac bb 44 30               MOV [0x3044bbac],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbb0 (.data); refs=1 width=4; first=0x3002b615; owner=playercmd_finishplayerdamage.
 * Example: 3002b615   a3 b0 bb 44 30               MOV [0x3044bbb0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbb4 (.data); refs=1 width=4; first=0x3002b62a; owner=playercmd_finishplayerdamage.
 * Example: 3002b62a   a3 b4 bb 44 30               MOV [0x3044bbb4],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbb8 (.data); refs=3 width=4; first=0x30022eab.
 * cgs.media.soundOutOfAmmo: the registered "player_out_of_ammo" local-sound identifier.
 * The cgame sound-registration pass (0x3002b560) registers "player_out_of_ammo"
 * (string 0x30078794) via engine syscall 0xc3 and stores the returned handle here:
 * the store MOV [0x3044bbb8],EAX at 0x3002b654 captures the result of the syscall
 * at 0x3002b644 whose pushed argument was that string. CG_OutOfAmmoChange
 * (0x30034a00) loads it and hands it to CG_PlaySoundAliasByName as the sound identifier.
 * Retyped from the mechanical uint32_t (owner=cmd_callvote_f was the first-touching
 * function, not the identity) to const char * to match CG_PlaySoundAliasByName.
 * Example: 30034a8a   a1 b8 bb 44 30               MOV EAX,[0x3044bbb8]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbbc (.data); refs=2 width=4; first=0x30022a4f; owner=cmd_callvote_f.
 * Example: 30022a4f   8b 0d bc bb 44 30            MOV ECX,dword ptr [0x3044bbbc] | 3002b67e   a3 bc bb 44 30               MOV [0x3044bbbc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbc0 (.data); refs=1 width=4; first=0x300234bc; owner=cmd_callvote_f.
 * Example: 300234bc   a1 c0 bb 44 30               MOV EAX,[0x3044bbc0]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbc4 (.data); refs=1 width=4; first=0x3002318f; owner=cmd_callvote_f.
 * Example: 3002318f   8b 0d c4 bb 44 30            MOV ECX,dword ptr [0x3044bbc4]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbc8 (.data); refs=1 width=4; first=0x300231a9; owner=cmd_callvote_f.
 * Example: 300231a9   a1 c8 bb 44 30               MOV EAX,[0x3044bbc8]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbcc (.data); refs=1 width=4; first=0x300231ce; owner=cmd_callvote_f.
 * Example: 300231ce   8b 15 cc bb 44 30            MOV EDX,dword ptr [0x3044bbcc]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbd0 (.data); refs=4 width=4; first=0x3001ba2b; owner=cg_drawtracer.
 * Example: 3001ba2b   a1 d0 bb 44 30               MOV EAX,[0x3044bbd0] | 3002b669   a3 d0 bb 44 30               MOV [0x3044bbd0],EAX | 3003ade6   8b 15 d0 bb 44 30            MOV EDX,dword ptr [0x3044bbd0]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bbd4 (.data); refs=2 width=4; first=0x30023257; owner=cmd_callvote_f.
 * Example: 30023257   8b 04 85 d4 bb 44 30         MOV EAX,dword ptr [EAX*0x4 + 0x3044bbd4] | 3002b7a0   bf d4 bb 44 30               MOV EDI,0x3044bbd4
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bc30 (.data); refs=2 width=4; first=0x30023417; owner=cmd_callvote_f.
 * Example: 30023417   8b 04 bd 30 bc 44 30         MOV EAX,dword ptr [EDI*0x4 + 0x3044bc30] | 3002b7b4   bf 30 bc 44 30               MOV EDI,0x3044bc30
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bc8c..0x3044bce8 (.data).
 * One dormant 23-surface handle bank in the contiguous media layout. */
/* Source: uo_cgame_mp_x86.dll 0x3044bce8 (.data); refs=1 width=imm; first=0x3002b7c3; owner=playercmd_finishplayerdamage.
 * Example: 3002b7c3   bf e8 bc 44 30               MOV EDI,0x3044bce8
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bd44..0x3044bda0 (.data).
 * One dormant 23-surface handle bank in the contiguous media layout. */
/* Source: uo_cgame_mp_x86.dll 0x3044bda0 (.data); refs=1 width=imm; first=0x3002b7e1; owner=playercmd_finishplayerdamage.
 * Example: 3002b7e1   bf a0 bd 44 30               MOV EDI,0x3044bda0
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bdfc (.data); refs=1 width=imm; first=0x3002b7d2; owner=playercmd_finishplayerdamage.
 * Example: 3002b7d2   bf fc bd 44 30               MOV EDI,0x3044bdfc
 */
/* Source: uo_cgame_mp_x86.dll 0x3044be58 (.data); refs=1 width=imm; first=0x3002b7f0; owner=playercmd_finishplayerdamage.
 * Example: 3002b7f0   bf 58 be 44 30               MOV EDI,0x3044be58
 */
/* Source: uo_cgame_mp_x86.dll 0x3044beb4..0x3044bf10 (.data).
 * A 23-surface handle bank. CG_EntityEvent indexes it through the compiler's
 * base-minus-four form [event*4 + 0x3044bf0c] for event values 0x46..0x5c. */
/* Source: uo_cgame_mp_x86.dll 0x3044bf10 (.data); refs=3 width=4; first=0x3002b7ff; owner=playercmd_finishplayerdamage.
 * Example: 3002b7ff   bf 10 bf 44 30               MOV EDI,0x3044bf10 | 30048f11   8b 04 95 10 bf 44 30         MOV EAX,dword ptr [EDX*0x4 + 0x3044bf10] | 3004906b   8b 04 b5 10 bf 44 30         MOV EAX,dword ptr [ESI*0x4 + 0x3044bf10]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bf6c (.data); refs=3 width=4; first=0x3002b80e; owner=playercmd_finishplayerdamage.
 * Example: 3002b80e   bf 6c bf 44 30               MOV EDI,0x3044bf6c | 30048f04   8b 04 95 6c bf 44 30         MOV EAX,dword ptr [EDX*0x4 + 0x3044bf6c] | 30049074   8b 04 b5 6c bf 44 30         MOV EAX,dword ptr [ESI*0x4 + 0x3044bf6c]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044bfc8 (.data); refs=1 width=imm; first=0x3002b81d; owner=playercmd_finishplayerdamage.
 * Example: 3002b81d   bf c8 bf 44 30               MOV EDI,0x3044bfc8
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c024 (.data); refs=1 width=imm; first=0x3002b82c; owner=playercmd_finishplayerdamage.
 * Example: 3002b82c   bf 24 c0 44 30               MOV EDI,0x3044c024
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c080 (.data); refs=1 width=imm; first=0x3002b83b; owner=playercmd_finishplayerdamage.
 * Example: 3002b83b   bf 80 c0 44 30               MOV EDI,0x3044c080
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c0dc (.data); refs=1 width=imm; first=0x3002b84a; owner=playercmd_finishplayerdamage.
 * Example: 3002b84a   bf dc c0 44 30               MOV EDI,0x3044c0dc
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c138 (.data); refs=1 width=imm; first=0x3002b859; owner=playercmd_finishplayerdamage.
 * Example: 3002b859   bf 38 c1 44 30               MOV EDI,0x3044c138
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c194 (.data); refs=2 width=4; first=0x300232fa; owner=cmd_callvote_f.
 * Example: 300232fa   8b 04 b5 94 c1 44 30         MOV EAX,dword ptr [ESI*0x4 + 0x3044c194] | 3002b86a   89 35 94 c1 44 30            MOV dword ptr [0x3044c194],ESI
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1b4 (.data); refs=2 width=4; first=0x3002332f; owner=cmd_callvote_f.
 * Example: 3002332f   8b 04 b5 b4 c1 44 30         MOV EAX,dword ptr [ESI*0x4 + 0x3044c1b4] | 3002b8b0   89 35 b4 c1 44 30            MOV dword ptr [0x3044c1b4],ESI
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1d4 (.data); refs=2 width=4; first=0x30022910; owner=cmd_callvote_f.
 * Example: 30022910   a1 d4 c1 44 30               MOV EAX,[0x3044c1d4] | 3002b8ff   a3 d4 c1 44 30               MOV [0x3044c1d4],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1d8 (.data); refs=3 width=4; first=0x300228c4; owner=cmd_callvote_f.
 * Example: 300228c4   a1 d8 c1 44 30               MOV EAX,[0x3044c1d8] | 300229bc   a1 d8 c1 44 30               MOV EAX,[0x3044c1d8] | 3002b914   a3 d8 c1 44 30               MOV [0x3044c1d8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1dc (.data); refs=2 width=4; first=0x3002295c; owner=cmd_callvote_f.
 * Example: 3002295c   a1 dc c1 44 30               MOV EAX,[0x3044c1dc] | 3002b929   a3 dc c1 44 30               MOV [0x3044c1dc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1e0 (.data); refs=2 width=4; first=0x30022b09; owner=cmd_callvote_f.
 * Example: 30022b09   8b 0d e0 c1 44 30            MOV ECX,dword ptr [0x3044c1e0] | 3002b93e   a3 e0 c1 44 30               MOV [0x3044c1e0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1e4 (.data); refs=2 width=4; first=0x3002b953; owner=playercmd_finishplayerdamage.
 * Example: 3002b953   a3 e4 c1 44 30               MOV [0x3044c1e4],EAX | 30048203   a1 e4 c1 44 30               MOV EAX,[0x3044c1e4]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1e8 (.data); refs=2 width=4; first=0x3002312e; owner=cmd_callvote_f.
 * Example: 3002312e   8b 15 e8 c1 44 30            MOV EDX,dword ptr [0x3044c1e8] | 3002b9d4   a3 e8 c1 44 30               MOV [0x3044c1e8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1ec (.data); refs=2 width=4; first=0x30023115; owner=cmd_callvote_f.
 * Example: 30023115   a1 ec c1 44 30               MOV EAX,[0x3044c1ec] | 3002b9e9   a3 ec c1 44 30               MOV [0x3044c1ec],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1f0 (.data); refs=2 width=4; first=0x30023157; owner=cmd_callvote_f.
 * Example: 30023157   8b 0d f0 c1 44 30            MOV ECX,dword ptr [0x3044c1f0] | 3002b9fe   a3 f0 c1 44 30               MOV [0x3044c1f0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1f4 (.data); refs=2 width=4; first=0x30022b3c; owner=cmd_callvote_f.
 * Example: 30022b3c   8b 15 f4 c1 44 30            MOV EDX,dword ptr [0x3044c1f4] | 3002b968   a3 f4 c1 44 30               MOV [0x3044c1f4],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1f8 (.data); refs=2 width=4; first=0x30022b23; owner=cmd_callvote_f.
 * Example: 30022b23   a1 f8 c1 44 30               MOV EAX,[0x3044c1f8] | 3002b980   a3 f8 c1 44 30               MOV [0x3044c1f8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c1fc (.data); refs=2 width=4; first=0x30023298; owner=cmd_callvote_f.
 * Example: 30023298   a1 fc c1 44 30               MOV EAX,[0x3044c1fc] | 3002b995   a3 fc c1 44 30               MOV [0x3044c1fc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c200 (.data); refs=2 width=4; first=0x3002324a; owner=cmd_callvote_f.
 * Example: 3002324a   a1 00 c2 44 30               MOV EAX,[0x3044c200] | 3002b7aa   a3 00 c2 44 30               MOV [0x3044c200],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c204 (.data); refs=2 width=4; first=0x300232d6; owner=cmd_callvote_f.
 * Example: 300232d6   a1 04 c2 44 30               MOV EAX,[0x3044c204] | 3002b9aa   a3 04 c2 44 30               MOV [0x3044c204],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c208 (.data); refs=2 width=4; first=0x300232c1; owner=cmd_callvote_f.
 * Example: 300232c1   a1 08 c2 44 30               MOV EAX,[0x3044c208] | 3002b9bf   a3 08 c2 44 30               MOV [0x3044c208],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c20c (.data); refs=2 width=4; first=0x3002ba13; owner=playercmd_finishplayerdamage.
 * Example: 3002ba13   a3 0c c2 44 30               MOV [0x3044c20c],EAX | 3003ada8   8b 0d 0c c2 44 30            MOV ECX,dword ptr [0x3044c20c]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c210 (.data); refs=1 width=4; first=0x3002ba2b; owner=playercmd_finishplayerdamage.
 * Example: 3002ba2b   a3 10 c2 44 30               MOV [0x3044c210],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c214 (.data); refs=1 width=4; first=0x3002b5be; owner=playercmd_finishplayerdamage.
 * Example: 3002b5be   a3 14 c2 44 30               MOV [0x3044c214],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c218 (.data); refs=1 width=4; first=0x3002b5d3; owner=playercmd_finishplayerdamage.
 * Example: 3002b5d3   a3 18 c2 44 30               MOV [0x3044c218],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c21c (.data); refs=1 width=4; first=0x3002b5eb; owner=playercmd_finishplayerdamage.
 * Example: 3002b5eb   a3 1c c2 44 30               MOV [0x3044c21c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c220 (.data); refs=1 width=4; first=0x3002b600; owner=playercmd_finishplayerdamage.
 * Example: 3002b600   a3 20 c2 44 30               MOV [0x3044c220],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c224 (.data); refs=2 width=4; first=0x30022cff; owner=cmd_callvote_f.
 * Example: 30022cff   8b 0d 24 c2 44 30            MOV ECX,dword ptr [0x3044c224] | 3002b696   a3 24 c2 44 30               MOV [0x3044c224],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c228 (.data); refs=2 width=4; first=0x30022d19; owner=cmd_callvote_f.
 * Example: 30022d19   a1 28 c2 44 30               MOV EAX,[0x3044c228] | 3002b6ab   a3 28 c2 44 30               MOV [0x3044c228],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c22c (.data); refs=1 width=4; first=0x3002b714; owner=playercmd_finishplayerdamage.
 * Example: 3002b714   a3 2c c2 44 30               MOV [0x3044c22c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c230 (.data); refs=2 width=4; first=0x3001a150; owner=veh_playercollision.
 * Example: 3001a150   8b 14 bd 30 c2 44 30         MOV EDX,dword ptr [EDI*0x4 + 0x3044c230] | 3002b6c0   a3 30 c2 44 30               MOV [0x3044c230],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c240 (.data); refs=1 width=4; first=0x3002ba3b; owner=playercmd_finishplayerdamage.
 * Example: 3002ba3b   a3 40 c2 44 30               MOV [0x3044c240],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c244 (.data); refs=3 width=4; first=0x30029546; owner=cg_updateflamethrowersounds.
 * Example: 30029546   a1 44 c2 44 30               MOV EAX,[0x3044c244] | 3002955a   a1 44 c2 44 30               MOV EAX,[0x3044c244] | 3002b741   a3 44 c2 44 30               MOV [0x3044c244],EAX
 * RESOLVED cgs.media.flameFireSound: alias-name pointer stored from cgame_syscall(0xc3,
 * "flamethrower_fire") at 0x3002b741.
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c24c (.data); refs=2 width=4; first=0x3002522c; owner=cg_addflamechunks.
 * cgs.media.flameStartSound: flame start-sound qhandle (writer 0x3002b756; consumed by
 * CG_FireFlameChunks 0x3002522c). RESOLVED (role) on consume. */
/* Source: uo_cgame_mp_x86.dll 0x3044c250 (.data); refs=2 width=4; first=0x300294d2; owner=cg_updateflamethrowersounds.
 * Example: 300294d2   8b 15 50 c2 44 30            MOV EDX,dword ptr [0x3044c250] | 3002b76b   a3 50 c2 44 30               MOV [0x3044c250],EAX
 * RESOLVED cgs.media.flameStreamSound: alias-name pointer stored from cgame_syscall(0xc3,
 * "flamethrower_stream") at 0x3002b76b.
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c258 (.data); refs=3 width=4; first=0x30029645; owner=cg_updateflamethrowersounds.
 * Example: 30029645   8b 0d 58 c2 44 30            MOV ECX,dword ptr [0x3044c258] | 300296e8   8b 0d 58 c2 44 30            MOV ECX,dword ptr [0x3044c258] | 3002b795   a3 58 c2 44 30               MOV [0x3044c258],EAX
 * RESOLVED cgs.media.flameCooldownSound: alias-name pointer stored from cgame_syscall(0xc3,
 * "flamethrower_cooldown") at 0x3002b795.
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c25c (.data); refs=1 width=4; first=0x3002b780; owner=playercmd_finishplayerdamage.
 * Example: 3002b780   a3 5c c2 44 30               MOV [0x3044c25c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c260 (.data); refs=1 width=4; first=0x3002b729; owner=playercmd_finishplayerdamage.
 * Example: 3002b729   a3 60 c2 44 30               MOV [0x3044c260],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c264 (.data); refs=2 width=4; first=0x300231e8; owner=cmd_callvote_f.
 * Example: 300231e8   8b 0d 64 c2 44 30            MOV ECX,dword ptr [0x3044c264] | 3002b63f   a3 64 c2 44 30               MOV [0x3044c264],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c268 (.data); refs=1 width=4; first=0x3002bffe; owner=pm_updateviewangles.
 * Example: 3002bffe   a3 68 c2 44 30               MOV [0x3044c268],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c26c (.data); refs=1 width=4; first=0x3002c232; owner=pm_updateviewangles.
 * Example: 3002c232   a3 6c c2 44 30               MOV [0x3044c26c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044c270 (.data); refs=1 width=4; first=0x3002c470; owner=pm_updateviewangles.
 * Example: 3002c470   a3 70 c2 44 30               MOV [0x3044c270],EAX
 * Resolved from the binary (fixes a mechanical name-address collision that had labeled this
 * cgs.media.backTileShader): at 0x3002c459 the media-init (CG_RegisterGraphics 0x3002ba50)
 * pushes the string "ui/assets/checkbox_fail" (0x30078080) with trap id 0x59 and stores the
 * trap return here (0x3002c470). So 0x3044c270 is the checkbox-fail UI material handle. The
 * real cgs.media.backTileShader is 0x3044b6f0 (registered from "gfx/2d/backtile" @0x30078070
 * via CG_RegisterShader, read by CG_TileClear). Binary-adjudicated. */
/* Source: uo_cgame_mp_x86.dll 0x3044c274 (.data); one contiguous array spanning
 * 0x3044c274..0x3044cab4 (== 0x3044c274 + 22*24*4). RESOLVED as
 * cgs.media.impactEffects[CG_IMPACT_EFFECT_TYPES][CG_IMPACT_SURFACE_TYPES], superseding the
 * mechanical export which split this single array into 22 `g_trypushingentity`
 * scalars plus three overlapping `[0x400]` tables (0x3044c6f4/754/7b4) and one
 * interior `cmd_callvote_f` symbol (0x3044c7b0 == &cgs.media.impactEffects[13][23]).
 * Read flat as [row][weapon + surface*24] by CG_EntityEvent (0x30022810) and by the
 * weapon renderer at 0x30048f21/0x30048f27. Zero-initialized. */
/* Source: uo_cgame_mp_x86.dll 0x3044cab4 (.data); refs=2 width=4; first=0x3002c836; owner=pm_updateviewangles.
 * Example: 3002c836   a3 b4 ca 44 30               MOV [0x3044cab4],EAX | 30048f3c   8b 3d b4 ca 44 30            MOV EDI,dword ptr [0x3044cab4]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cab8 (.data); refs=1 width=4; first=0x30027a7f; owner=bg_finditem.
 * Example: 30027a7f   a3 b8 ca 44 30               MOV [0x3044cab8],EAX
 * Retyped/renamed cgs.media.flameSmokeEffect (effect handle for smoke_flamethrower.efx). */
/* Source: uo_cgame_mp_x86.dll 0x3044cabc (.data); refs=1 width=4; first=0x30027a94; owner=bg_finditem.
 * Example: 30027a94   a3 bc ca 44 30               MOV [0x3044cabc],EAX
 * Retyped/renamed cgs.media.flameSmokeEffectLarge (handle for smoke_flamethrower_lg.efx). */
/* Source: uo_cgame_mp_x86.dll 0x3044cac0 (.data); refs=2 width=4; first=0x30021251; owner=bg_animparseanimscript.
 * Example: 30021251   8b 04 9d c0 ca 44 30         MOV EAX,dword ptr [EBX*0x4 + 0x3044cac0] | 300212df   8b 14 9d c0 ca 44 30         MOV EDX,dword ptr [EBX*0x4 + 0x3044cac0]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cac4 (.data); refs=1 width=4; first=0x3002c860; owner=pm_updateviewangles.
 * Example: 3002c860   a3 c4 ca 44 30               MOV [0x3044cac4],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cac8 (.data); refs=1 width=4; first=0x3002c84b; owner=pm_updateviewangles.
 * Example: 3002c84b   a3 c8 ca 44 30               MOV [0x3044cac8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cacc (.data); refs=1 width=4; first=0x3002c875; owner=pm_updateviewangles.
 * Example: 3002c875   a3 cc ca 44 30               MOV [0x3044cacc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cad0 (.data); refs=1 width=4; first=0x3002c88a; owner=pm_updateviewangles.
 * Example: 3002c88a   a3 d0 ca 44 30               MOV [0x3044cad0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cad4 (.data); refs=1 width=4; first=0x3002c89f; owner=pm_updateviewangles.
 * Example: 3002c89f   a3 d4 ca 44 30               MOV [0x3044cad4],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cad8 (.data); refs=1 width=4; first=0x3002c8b4; owner=pm_updateviewangles.
 * Example: 3002c8b4   a3 d8 ca 44 30               MOV [0x3044cad8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cadc (.data); refs=1 width=4; first=0x3002c8e1; owner=pm_updateviewangles.
 * Example: 3002c8e1   a3 dc ca 44 30               MOV [0x3044cadc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cae0 (.data); refs=1 width=4; first=0x3002c8cc; owner=pm_updateviewangles.
 * Example: 3002c8cc   a3 e0 ca 44 30               MOV [0x3044cae0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cae4 (.data); refs=1 width=4; first=0x3002c8f6; owner=pm_updateviewangles.
 * Example: 3002c8f6   a3 e4 ca 44 30               MOV [0x3044cae4],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cae8 (.data); refs=1 width=4; first=0x3002c90b; owner=pm_updateviewangles.
 * Example: 3002c90b   a3 e8 ca 44 30               MOV [0x3044cae8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044caec (.data); refs=1 width=4; first=0x3002c920; owner=pm_updateviewangles.
 * Example: 3002c920   a3 ec ca 44 30               MOV [0x3044caec],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044caf0 (.data); refs=1 width=4; first=0x3002c93a; owner=pm_updateviewangles.
 * Example: 3002c93a   a3 f0 ca 44 30               MOV [0x3044caf0],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3044caf4 (.data); refs=5 width=4; first=0x3001b8ac; owner=cg_drawtracer.
 * Example: 3001b8ac   a1 f4 ca 44 30               MOV EAX,[0x3044caf4] | 3001b949   a1 f4 ca 44 30               MOV EAX,[0x3044caf4] | 3001b96f   8b 0d f4 ca 44 30            MOV ECX,dword ptr [0x3044caf4]
 */
/* Source: uo_cgame_mp_x86.dll 0x3044caf8 (.data); refs=5 width=4; first=0x3001b7e8; owner=cg_drawtracer.
 * Example: 3001b7e8   a1 f8 ca 44 30               MOV EAX,[0x3044caf8] | 3001b8a0   39 0d f8 ca 44 30            CMP dword ptr [0x3044caf8],ECX | 30039553   89 35 f8 ca 44 30            MOV dword ptr [0x3044caf8],ESI
 */
/* Source: uo_cgame_mp_x86.dll 0x3044cafc (.data): random startup value in [-1,1). */
/* Source: uo_cgame_mp_x86.dll 0x3044cb00 (.data); base of a 0x4d0-stride
 * clientInfo_t table indexed by (corpse entity number - 0x40). All three
 * mechanical refs use this base identically after `SUB idx,0x40; IMUL idx,idx,0x4d0`:
 * 0x30021e0a (writes elem+0x3e0/+0x3e8), 0x30034708 (CG_Corpse),
 * and 0x3003c8e6 — proving a per-corpse client animation/info array. Superseded
 * from the mechanical g_data_bg_calculateweaponangles_* scalar (the owner label
 * was a wrong first-touch artifact; this is not a weapon-angles datum).
 * Eight retail records are proven by the +0x4c4 field walk and the next
 * independent datum after the array. Coordinated mod builds may configure a
 * larger shared PLAYER_CLONE_COUNT for both game and cgame. */
/* Source: uo_cgame_mp_x86.dll 0x3044f18c (.data); the renderer-stats HUD detail
 * level read by CG_DrawFPS (>1 gates the detailed lines) and by an adjacent
 * unreconstructed reader at 0x3001874f. Exact cvar name unresolved; named by role.
 * Example: 3001831f MOV EAX,[0x3044f18c] | 3001874f MOV EAX,[0x3044f18c]
 */
/* 0x3044f2ac: cg_thirdPerson.integer; cvar-table entry 0x30085710. */

/* Source: uo_cgame_mp_x86.dll 0x3044f3cc (.data); refs=1 width=4; first=0x30047be0.
 * Brass-ejection master enable flag; the sole reader CG_EjectWeaponBrass (0x30047be0)
 * gates all shell-casing effect play on it being nonzero.
 * Example: 30047be0   a1 cc f3 44 30               MOV EAX,[0x3044f3cc]
 */

/* Source: uo_cgame_mp_x86.dll 0x3044f60c (.data); refs=6 width=4; first=0x30030f1c.
 * RESOLVED: cg_currentSelectedPlayer.integer — HUD trap-54 emit iteration cursor (see globals.h).
 * Example: 30030f1c   a1 0c f6 44 30               MOV EAX,[0x3044f60c] | 30030f37   a3 0c f6 44 30               MOV [0x3044f60c],EAX | 30031020   a1 0c f6 44 30               MOV EAX,[0x3044f60c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3044f644 (.data); refs=1 width=imm; first=0x30005c8b; owner=script_method_hudelem_destroy.
 * Example: 30005c8b   81 fe 44 f6 44 30            CMP ESI,0x3044f644
 */

/* Source: uo_cgame_mp_x86.dll 0x3044f96c (.data); refs=3 width=4; first=0x30022b7e; owner=cmd_callvote_f.
 * Example: 30022b7e   a1 6c f9 44 30               MOV EAX,[0x3044f96c] | 30022bb9   a1 6c f9 44 30               MOV EAX,[0x3044f96c] | 30022bf5   a1 6c f9 44 30               MOV EAX,[0x3044f96c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3044fa8c (.data); refs=3 width=4; first=0x30019ba3.
 * cg_drawCrosshair.integer: externally-set (cvar-integer) HUD/3D-view draw-enable
 * gate read by CG_DrawTurretCrossHair (0x30019ba3) and two sibling view draws; see
 * globals.h. Mechanical owner=pm_viewheighttablelerp was a first-touch mislabel. */

/* Source: uo_cgame_mp_x86.dll 0x3044fba8 (.data); refs=1 width=4; first=0x3003020f; owner=clientendframe.
 * Example: 3003020f   d8 1d a8 fb 44 30            FCOMP float ptr [0x3044fba8]
 */

/* Source: uo_cgame_mp_x86.dll 0x3044fcc8 (.data); refs=8 width=4; first=0x30016905; owner=cg_asset_parse.
 * Example: 30016905   d8 25 c8 fc 44 30            FSUB float ptr [0x3044fcc8] | 30016911   d8 05 c8 fc 44 30            FADD float ptr [0x3044fcc8] | 300169f7   d9 05 c8 fc 44 30            FLD float ptr [0x3044fcc8]
 */

/* Source: uo_cgame_mp_x86.dll 0x3044fdec (.data); refs=3 width=4; first=0x30032c2c; owner=g_isvehicleusable.
 * Example: 30032c2c   a1 ec fd 44 30               MOV EAX,[0x3044fdec] | 30032cc2   a1 ec fd 44 30               MOV EAX,[0x3044fdec] | 30032db2   a1 ec fd 44 30               MOV EAX,[0x3044fdec]
 */

/* Source: uo_cgame_mp_x86.dll 0x3044ff08 (.data); refs=5 width=4; first=0x300046f8; owner=bg_getminspreadforweapon.
 * bg_swingSpeed.value — the legs/torso swing stepScale used by BG_PlayerAngles
 * (0x30004550); read-only in this binary's reconstructed code, .data initializer 0.
 * Type superseded to float (see globals.h). The exporter's wrong owner label is dropped.
 * Example: 300046f8   8b 35 08 ff 44 30            MOV ESI,dword ptr [0x3044ff08] | 30004724   8b 15 08 ff 44 30            MOV EDX,dword ptr [0x3044ff08] | 3000477e   8b 15 08 ff 44 30            MOV EDX,dword ptr [0x3044ff08]
 */

/* Source: uo_cgame_mp_x86.dll 0x30450148 (.data); refs=1 width=4; first=0x30025419; owner=cg_addflamechunks.
 * cg_timescale.value: float divisor consumed by CG_FireFlameChunks
 * (0x30025419). RESOLVED (role) on consume; retyped uint32_t -> float. */

/* Source: uo_cgame_mp_x86.dll 0x3045014c (.data); refs=2 width=4; first=0x3002de90; owner=g_dobjcalcpose.
 * Example: 3002de90   83 3d 4c 01 45 30 01         CMP dword ptr [0x3045014c],0x1 | 30037d9a   a1 4c 01 45 30               MOV EAX,[0x3045014c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30450268 (.data); refs=4 width=4; first=0x30045fcb; owner=item_listbox_paint.
 * Example: 30045fcb   d8 0d 68 02 45 30            FMUL float ptr [0x30450268] | 30046032   d8 0d 68 02 45 30            FMUL float ptr [0x30450268] | 3004607e   d8 0d 68 02 45 30            FMUL float ptr [0x30450268]
 */

/* Source: uo_cgame_mp_x86.dll 0x304504ac (.data); refs=3 width=4; first=0x30035a4d; owner=pmovesingle.
 * Example: 30035a4d   a1 ac 04 45 30               MOV EAX,[0x304504ac] | 30035a83   8b 0d ac 04 45 30            MOV ECX,dword ptr [0x304504ac] | 30035d38   8b 0d ac 04 45 30            MOV ECX,dword ptr [0x304504ac]
 */
/* Source: uo_cgame_mp_x86.dll 0x304505cc (.data); refs=1 width=4; first=0x3003a100; owner=item_enableshowviacvar.
 * Example: 3003a100   a1 cc 05 45 30               MOV EAX,[0x304505cc]
 */
/* cg_noVoiceText.integer: cached .integer of the cg_noVoiceText cvar. When nonzero,
 * CG_PlayVoiceChat (0x30039ff0) suppresses printing/team-chatting the chat text.
 * (owner label above is the mechanical first-touch and is incorrect). See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x304505cc. */

/* Source: uo_cgame_mp_x86.dll 0x304506e8 (.data); refs=3 width=4; first=0x3002ab11; owner=pm_switchifempty.
 * Example: 3002ab11   d9 05 e8 06 45 30            FLD float ptr [0x304506e8] | 300482e6   a1 e8 06 45 30               MOV EAX,[0x304506e8] | 30048a2c   d9 05 e8 06 45 30            FLD float ptr [0x304506e8]
 */
/* Repaired uint32_t->float: read as `float ptr` (moving-tracer length, mode A).
 * Zero-initialized in .bss (set at init by an unseen writer). */

/* Source: uo_cgame_mp_x86.dll 0x30450928 (.data); refs=1 width=4; first=0x3001aa43; owner=cg_ejectweaponbrass.
 * Example: 3001aa43   d9 05 28 09 45 30            FLD float ptr [0x30450928]
 */
/* 0x30450928; damage-direction arrow icon height. See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x30450a4c (.data); refs=3 width=4; first=0x3001c04c; owner=fire_lead.
 * Example: 3001c04c   a1 4c 0a 45 30               MOV EAX,[0x30450a4c] | 3001c066   a1 4c 0a 45 30               MOV EAX,[0x30450a4c] | 3001c079   a1 4c 0a 45 30               MOV EAX,[0x30450a4c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30450b6c (.data); refs=1 width=4; first=0x30018731.
 * cg_drawSnapshot.integer — enable flag for the snapshot-timing debug HUD line; read by
 * CG_DrawUpperRight (0x30018730) to gate CG_DrawSnapshot. The owner=
 * pm_weapon_finishrechamber label was a size-collision mislabel and is corrected.
 * Example: 30018731   a1 6c 0b 45 30               MOV EAX,[0x30450b6c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30450dac (.data); refs=3 width=4; first=0x3003a048; owner=item_enableshowviacvar.
 * Example: 3003a048   8b 15 ac 0d 45 30            MOV EDX,dword ptr [0x30450dac] | 3003a060   8b 0d ac 0d 45 30            MOV ECX,dword ptr [0x30450dac] | 3003a0c7   8b 0d ac 0d 45 30            MOV ECX,dword ptr [0x30450dac]
 */
/* cg_voiceSpriteTime.integer: runtime dword read only by CG_PlayVoiceChat
 * (0x30039ff0) as the voice-chat icon display duration added to cg.time (added once
 * for the default icon, doubled otherwise). Uninitialized in the image and not
 * written by .text in this DLL, so it is engine/externally initialized. Exact CoD
 * source symbol unresolved -> address suffix retained. (owner label above is the
 * mechanical first-touch and is incorrect.) See globals.h. */

/* Source: uo_cgame_mp_x86.dll 0x30450fec (.data); refs=1 width=4; first=0x3001d6d0; owner=veh_checkpushclients.
 * Example: 3001d6d0   a1 ec 0f 45 30               MOV EAX,[0x30450fec]
 */

/* Source: uo_cgame_mp_x86.dll 0x30451108 (.data); refs=1 width=4; first=0x30044ce6; owner=setclientviewangle.
 * Example: 30044ce6   d9 05 08 11 45 30            FLD float ptr [0x30451108]
 */

/* Source: uo_cgame_mp_x86.dll 0x30451348 (.data); refs=1 width=4; first=0x30044ed1; owner=setclientviewangle.
 * Example: 30044ed1   d9 05 48 13 45 30            FLD float ptr [0x30451348]
 */

/* Source: uo_cgame_mp_x86.dll 0x3045146c (.data); refs=3 width=4; first=0x300430a1.
 * cg_railTrailTime.integer — rail-trail segment lifetime in ms. Consumed only by the
 * rail-trail segment builder (0x300430a0): gates drawing (skip when <= 0), sets
 * le->endTime = cg.time + this and le->lifeRate = 1.0f / this. Read as signed int;
 * no writer in this DLL (engine/loader/cvar-provided). Supersedes owner=pmove.
 */

/* Source: uo_cgame_mp_x86.dll 0x304516ac (.data); refs=1 width=4; first=0x3001b0f0; owner=sp_script_origin.
 * Example: 3001b0f0   a1 ac 16 45 30               MOV EAX,[0x304516ac]
 * Resolved on consume by CG_DrawSubtitles (0x3001b0f0): boolean enable gate
 * for a fixed-position debug/HUD draw; never written in this DLL. See globals.h. */

/* Source: uo_cgame_mp_x86.dll 0x304517c8 (.data); refs=8 width=4; first=0x300169a3; owner=cg_asset_parse.
 * Example: 300169a3   d8 1d c8 17 45 30            FCOMP float ptr [0x304517c8] | 300169b4   8b 15 c8 17 45 30            MOV EDX,dword ptr [0x304517c8] | 300169e3   d9 05 c8 17 45 30            FLD float ptr [0x304517c8]
 */

/* Source: uo_cgame_mp_x86.dll 0x304518ec (.data); refs=1 width=4; first=0x3002efed; owner=bullet_fire_extended.
 * cg_hudStanceHintPrints.integer — read-only gate in CG_DrawPlayerStance: when nonzero the
 * change-detection path compares cg_stanceHintChangeTime against cg.time; when zero
 * it forces cg_stanceHintChangeTime = -1. No writer appears in the exported code
 * (set by an unrecovered snapshot path); role name, exact source name unresolved. */

/* Source: uo_cgame_mp_x86.dll 0x30451b2c (.data). cg_languagewarningsaserrors.integer:
 * when nonzero, a failed string translation is a fatal BG_AnimParseError(7,...) instead of
 * a Com_Printf warning. Read-only in the four cgame translate helpers (first=
 * 0x3002d707); cvar-integer snapshot; provisional role name (exact cvar name
 * unresolved). */

/* Source: uo_cgame_mp_x86.dll 0x30451c48 (.data); refs=1 width=4; first=0x3001aa07; owner=cg_ejectweaponbrass.
 * Example: 3001aa07   d9 05 48 1c 45 30            FLD float ptr [0x30451c48]
 */
/* 0x30451c48; damage-direction arrow icon width. See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x30451e8c (.data); refs=2 width=4; first=0x3001c401.
 * cg_skybox.integer — boolean gating the cg.refdef.rdflags bit 0x10 (draw-world vs
 * no-world-model) before trap_R_RenderScene in CG_DrawActive (0x3001c3fb); also read
 * by the refdef builder at 0x30041e53. */

/* Source: uo_cgame_mp_x86.dll 0x304520cc (.data); refs=1 width=4; first=0x3001c008; owner=fire_lead.
 * Example: 3001c008   a1 cc 20 45 30               MOV EAX,[0x304520cc]
 */

/* Source: uo_cgame_mp_x86.dll 0x304521e8 (.data); refs=2 width=4; first=0x30045f1c; owner=item_listbox_paint.
 * Example: 30045f1c   d9 05 e8 21 45 30            FLD float ptr [0x304521e8] | 300468f7   d9 05 e8 21 45 30            FLD float ptr [0x304521e8]
 */

/* Source: uo_cgame_mp_x86.dll 0x30452428 (.data); refs=4 width=4; first=0x30019c21.
 * cg_crosshairAlpha.value: externally-set view/HUD fade or blend fraction,
 * gated < 0.01f by CG_DrawTurretCrossHair and scaled by sibling view draws; see
 * globals.h. Mechanical owner=pm_viewheighttablelerp was a first-touch mislabel. */

/* Source: uo_cgame_mp_x86.dll 0x30452548 (.data); refs=10 width=4; first=0x30016a2c; owner=cg_asset_parse.
 * Example: 30016a2c   d8 1d 48 25 45 30            FCOMP float ptr [0x30452548] | 30016a39   a1 48 25 45 30               MOV EAX,[0x30452548] | 30016a4a   d8 25 48 25 45 30            FSUB float ptr [0x30452548]
 */

/* Source: uo_cgame_mp_x86.dll 0x3045266c (.data); refs=1 width=4; first=0x300349c7; owner=cg_interpolateentityposition (mislabeled; superseded).
 * cg_debugPosition.integer — developer toggle read by CG_ResetPlayerEntity (0x30034880).
 * Example: 300349c7   39 1d 6c 26 45 30            CMP dword ptr [0x3045266c],EBX
 */

/* Source: uo_cgame_mp_x86.dll 0x3045278c (.data): cg_drawGun.integer —
 * field +0xc of the vmCvar_t at 0x30452780 (cg_cvarTable[1] "cg_drawGun"), not a
 * standalone global. CG_DrawCrosshair reads it twice (0x30019ed2: at full ADS the
 * crosshair is suppressed when the gun model is drawn; 0x30019fcf: the ADS
 * transition overlay reticle is drawn only when it is hidden); third reader at
 * 0x300465d5 (view-weapon add path).
 * Example: 30019ed2   a1 8c 27 45 30               MOV EAX,[0x3045278c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30452aec (.data). cg_languagewarnings.integer:
 * when zero, a failed string translation is silently returned as a plain copy of
 * the input; when nonzero, the translate helpers emit a "Could not translate ..."
 * warning/error and return an "^1UNLOCALIZED(^7...^1)^7" decorated placeholder.
 * Read-only in the four cgame translate helpers (first=0x3002d6fa); cvar-integer
 * snapshot; provisional role name (exact cvar name unresolved). */

/* Source: uo_cgame_mp_x86.dll 0x30452c08 (.data); refs=1 width=4; first=0x300191d4.
 * cg_centertime.value — center-print fade duration in seconds, read as a
 * float by CG_DrawCenterString (0x300191b0): FLD [0x30452c08]; FMUL 1000.0; Q_rint
 * -> ms passed to CG_FadeColor as totalMsec. Example:
 * 300191d4   d9 05 08 2c 45 30            FLD float ptr [0x30452c08]. */

/* Source: uo_cgame_mp_x86.dll 0x30452d2c (.data); refs=2 width=4; owner=reached_binarymover.
 * cg_chatHeight.integer — cvar-integer snapshot of visible team-chat lines.
 * CG_AddToTeamChat (0x30039390) clamps to [1..TEAMCHAT_HEIGHT] and uses it as the
 * ring modulus; <=0 flushes the ring. Signed compares (JL/JLE) in the machine
 * code prove int, not uint32_t. */

/* Source: uo_cgame_mp_x86.dll 0x30452f6c (.data); refs=1 width=4; first=0x3001b070.
 * Example: 3001b070   a1 6c 2f 45 30               MOV EAX,[0x30452f6c]
 * Resolved on consume by CG_DrawMiniConsole (0x3001b070): a signed-int
 * developer/debug-draw gate. The consumer loads it, rejects the draw when it is
 * negative (JL), and — when the developer cvar is off — also rejects it when it
 * is zero (draw only when >0 or in developer mode). Never written anywhere in
 * this DLL, so its value is engine/loader-provided (same pattern as
 * cg_hudAlpha.value). Exact source cvar name unresolved (refs=1, no writer, no
 * string); named by proven role, address suffix kept. The mechanical
 * owner=colorbytes3 first-touch label is rejected. Retyped uint32_t -> int32_t:
 * the sole access is a signed compare. */

/* Source: uo_cgame_mp_x86.dll 0x304555a8 (.data); refs=1 width=4; first=0x30044f14; owner=setclientviewangle.
 * Example: 30044f14   d9 05 a8 55 45 30            FLD float ptr [0x304555a8]
 */

/* Source: uo_cgame_mp_x86.dll 0x304556c8 (.data); refs=4 width=4; first=0x300483f9; owner=menus_open.
 * Example: 300483f9   d8 35 c8 56 45 30            FDIV float ptr [0x304556c8] | 30048422   d9 05 c8 56 45 30            FLD float ptr [0x304556c8] | 3004842f   d9 05 c8 56 45 30            FLD float ptr [0x304556c8]
 */

/* Source: uo_cgame_mp_x86.dll 0x30455908 (.data); refs=2 width=4; first=0x300455f3.
 * cg_tracerChanceLMG.value — the per-shot tracer spawn probability [0..1] used for the
 * "mode A" ammo types (ammoType 3/4/5: LMG/HMG/UMG). CG_BulletTrajectoryEffects
 * (0x30048d60) overrides its default chance (cg_tracerChance.value, 0x30456208) with this
 * value when bg_weaponInfos[weapon]->ammoType is 3, 4, or 5, then draws the tracer
 * only when rand()/32768 < chance. Read (never written in this DLL; runtime/cvar-like
 * init outside .text) as a float. Type repaired uint32_t->float; the mechanical
 * owner=cg_drawplayerstance label was only the first toucher (0x30045550 reads the
 * same twin pair). Exact CoD source name unproven; role name from CG_BulletTrajectoryEffects.
 * Example: 30048dee   8b 0d 08 59 45 30   MOV ECX,dword ptr [0x30455908] */

/* Source: uo_cgame_mp_x86.dll 0x30455fc8 (.data): cg_crosshairAlphaMin.value —
 * field +0x8 of the vmCvar_t at 0x30455fc0 (cg_cvarTable[43] "cg_crosshairAlphaMin"),
 * not a standalone global. CG_DrawCrosshair (0x3001a239/0x3001a246) clamps the
 * side-reticle alpha up to it.
 * Example: 3001a239   d8 1d c8 5f 45 30            FCOMP float ptr [0x30455fc8]
 */

/* Source: uo_cgame_mp_x86.dll 0x30456208 (.data); refs=3 width=4; first=0x30045556.
 * cg_tracerChance.value — the default per-shot tracer spawn probability [0..1]. CG_BulletTrajectoryEffects
 * (0x30048d60) first gates the whole routine on cg_tracerChance.value > 0.0 (no tracers when
 * <= 0), uses it as the default spawn chance for non-{3,4,5} weapon classes, then draws
 * the tracer only when rand()/32768 < chance (FLD chance; FMUL 32768.0; FCOMPP vs
 * (float)rand()). Read (never written in this DLL; runtime/cvar-like init outside .text)
 * as a float. Type repaired uint32_t->float; the mechanical owner=cg_drawplayerstance
 * label was only the first toucher (0x30045550 reads the same twin pair). Exact CoD
 * source name unproven; role name from CG_BulletTrajectoryEffects.
 * Example: 30048d60   d9 05 08 62 45 30   FLD float ptr [0x30456208] */
/* 0x3045632c: cg_norender.integer.integer; cvar-table entry 0x30085880. */

/* Source: uo_cgame_mp_x86.dll 0x30456448 (.data); refs=1 width=4; first=0x300301f3; owner=clientendframe.
 * Example: 300301f3   d8 1d 48 64 45 30            FCOMP float ptr [0x30456448]
 */

/* Source: uo_cgame_mp_x86.dll 0x30456568 (.data); refs=6 width=4; first=0x30016a70; owner=cg_asset_parse.
 * Example: 30016a70   d8 25 68 65 45 30            FSUB float ptr [0x30456568] | 30016a78   d8 05 68 65 45 30            FADD float ptr [0x30456568] | 30017093   d8 25 68 65 45 30            FSUB float ptr [0x30456568]
 */

/* Source: uo_cgame_mp_x86.dll 0x304567ac (.data); the cg_letterbox.integer gate.
 * Read (only) by CG_CalcVrect (3003f576 MOV EAX,[0x304567ac]) and TESTed: when
 * nonzero the vertical view size is scaled to 85%. Proven-by-role name; exact
 * source identity unresolved (writer not in the reconstructed set). Zero in the
 * image. See globals.h for rationale. */

/* Source: uo_cgame_mp_x86.dll 0x304568cc (.data); refs=2 width=4; first=0x3002b350; owner=trap_syscall_2.
 * Example: 3002b350   a1 cc 68 45 30               MOV EAX,[0x304568cc] | 3003cd45   8b 0d cc 68 45 30            MOV ECX,dword ptr [0x304568cc]
 */

/* Source: uo_cgame_mp_x86.dll 0x304569e8 (.data); refs=1 width=4; first=0x3003f7a9; owner=CG_OffsetThirdPersonView.
 * Example: 3003f7a9   d9 05 e8 69 45 30            FLD float ptr [0x304569e8]
 */

/* Source: uo_cgame_mp_x86.dll 0x30456b0c (.data); refs=2 width=4.
 * cvar integer enable-flag for the overlay-A developer info screen. Read at
 * 0x3001b360 (CG_DrawDebugOverlays dispatcher) and 0x3001acd1 (inside its
 * overlay-A target 0x3001acc0). Never written in .text; the cvar system owns the
 * store. Renamed from the wrong mechanical owner "info_setvalueforkey". */

/* Source: uo_cgame_mp_x86.dll 0x30456d48 (.data); refs=1 width=4; first=0x30044ec1; owner=setclientviewangle.
 * Example: 30044ec1   d9 05 48 6d 45 30            FLD float ptr [0x30456d48]
 */

/* Source: uo_cgame_mp_x86.dll 0x30456f8c (.data); refs=4 width=4; first=0x3002281f; owner=cmd_callvote_f.
 * cg_debugEvents.integer -- cached integer of the "cg_debugevents" cvar; boolean gate for the
 * entity-event debug traces (CG_EntityEvent / CG_EntityPreEvent). See globals.h.
 * Example: 3002281f   a1 8c 6f 45 30               MOV EAX,[0x30456f8c] | 3002284b   a1 8c 6f 45 30               MOV EAX,[0x30456f8c] | 30022868   a1 8c 6f 45 30               MOV EAX,[0x30456f8c]
 */

/* Source: uo_cgame_mp_x86.dll 0x304570a8 (.data); refs=2 width=4; first=0x3001c35f.
 * cg_stereoSeparation.value — stereo eye-separation distance (float); CG_DrawActive FLDs it
 * and scales by ±0.5f per eye to offset the view origin before trap_R_RenderScene. */

/* Source: uo_cgame_mp_x86.dll 0x304571cc (.data); refs=1 width=4.
 * cvar integer enable-flag for the overlay-B script-VM debug screen
 * (0x30017e90). Read only at 0x3001b36e (CG_DrawDebugOverlays dispatcher). Never
 * written in .text. Renamed from the wrong mechanical owner "cmd_fogswitch_f". */

/* Source: uo_cgame_mp_x86.dll 0x3045764c (.data): cg_crosshairDynamic.integer —
 * field +0xc of the vmCvar_t at 0x30457640 (cg_cvarTable[44] "cg_crosshairDynamic"),
 * not a standalone global. CG_DrawCrosshair (0x3001a0c0) keeps the projected
 * impact-point crosshair shift only when it is set.
 * Example: 3001a0c0   a1 4c 76 45 30               MOV EAX,[0x3045764c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3045776c (.data); refs=1 width=4; first=0x3001a9bf; owner=cg_ejectweaponbrass.
 * Example: 3001a9bf   a1 6c 77 45 30               MOV EAX,[0x3045776c]
 */
/* 0x3045776c; ADS-anchor gate for damage arrows. See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x3045788c (.data); refs=1 width=4; first=0x3001a620.
 * cg_drawCrosshairNames.integer — externally-set (cvar-integer) enable gate for the
 * crosshair player-name HUD; read by CG_DrawCrosshairNames (0x3001a620).
 */

/* Source: uo_cgame_mp_x86.dll 0x30457be8 (.data); refs=1 width=4; first=0x30044e1f; owner=setclientviewangle.
 * Example: 30044e1f   d9 05 e8 7b 45 30            FLD float ptr [0x30457be8]
 */

/* Source: uo_cgame_mp_x86.dll 0x30457d0c (.data); refs=4 width=4; first=0x300228a6; owner=cmd_callvote_f.
 * Example: 300228a6   a1 0c 7d 45 30               MOV EAX,[0x30457d0c] | 300228f2   a1 0c 7d 45 30               MOV EAX,[0x30457d0c] | 3002293e   a1 0c 7d 45 30               MOV EAX,[0x30457d0c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30457f48 (.data); refs=1 width=4; first=0x30044e11; owner=setclientviewangle.
 * Example: 30044e11   d9 05 48 7f 45 30            FLD float ptr [0x30457f48]
 */

/* Source: uo_cgame_mp_x86.dll 0x3045818c (.data); refs=1 width=4; first=0x30039ff3; owner=item_enableshowviacvar.
 * Example: 30039ff3   a1 8c 81 45 30               MOV EAX,[0x3045818c]
 */
/* cg_noVoiceChats.integer: cached .integer of the cg_noVoiceChats cvar. When nonzero,
 * CG_PlayVoiceChat (0x30039ff0) skips playing the voice sound and stamping the talking
 * head-icon entirely. (owner label above is the mechanical first-touch and is
 * incorrect.) See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x3045818c. */

/* Source: uo_cgame_mp_x86.dll 0x304582ac (.data); refs=1 width=4; first=0x30021004.
 * RESOLVED: cg_vehicletrails.integer (+0xc of the vmCvar at 0x304582a0,
 * cg_cvarTable entry 183); no separate object exists at this address. The
 * owner=bg_animparseanimscript label was a first-touch artifact. */

/* Source: uo_cgame_mp_x86.dll 0x304583c8 (.data/.bss); refs=11 width=4 (float);
 * a global fade/overlay alpha scale. Multiplied into color alpha at every read
 * site (e.g. CG_FadeColor 0x3001d200: color[3] = scale * fadeFrac). Never
 * written in this DLL; engine/loader-provided. owner=bytetodir is a first-touch
 * artifact (rejected). Retyped uint32_t -> float; exact source name unresolved,
 * named by proven role.
 * Example: 3001af5a d9 05 c8 83 45 30  FLD float ptr [0x304583c8] |
 *          3001c646 d8 4c 24 10        FMUL DWORD PTR [esp+0x10]  (scale*alpha) */

/* Source: uo_cgame_mp_x86.dll 0x3045860c (.data); refs=4 width=4; first=0x30018fe5; owner=cmd_veh_fireturret.
 * Example: 30018fe5   a1 0c 86 45 30               MOV EAX,[0x3045860c] | 30022c38   a1 0c 86 45 30               MOV EAX,[0x3045860c] | 30035841   a1 0c 86 45 30               MOV EAX,[0x3045860c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3045884c (.data); refs=1 width=4; first=0x3003ac00.
 * Enable gate for the guarded CG_LocalAnnouncerSound command handler (0x3003ac00); a zero
 * value makes that handler return immediately. Only reference in the DLL; no writer
 * present, so its exact source identity is unresolved and it is named by role.
 * Retyped uint32_t -> qboolean (TESTed as a truth value).
 * Example: 3003ac00   a1 4c 88 45 30               MOV EAX,[0x3045884c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30458bac (.data); refs=4 width=4; first=0x30018ff3; owner=cmd_veh_fireturret.
 * Example: 30018ff3   a1 ac 8b 45 30               MOV EAX,[0x30458bac] | 30022c45   a1 ac 8b 45 30               MOV EAX,[0x30458bac] | 3003584e   a1 ac 8b 45 30               MOV EAX,[0x30458bac]
 */

/* Source: uo_cgame_mp_x86.dll 0x30458ccc (.data); refs=1; first=0x3001fb2f.
 * cg_dumpAnims.integer — special DObj index finalized once per frame by
 * CG_AddPacketEntities (0x3001f810). See globals.h. */

/* Source: uo_cgame_mp_x86.dll 0x30458dec (.data); refs=1 width=4; first=0x30018bc0; owner=cmd_veh_fireturret.
 * Example: 30018bc0   a1 ec 8d 45 30               MOV EAX,[0x30458dec]
 */
/* Source: uo_cgame_mp_x86.dll 0x30458f08 (.data): cg_errorDecay float value. */

/* Source: uo_cgame_mp_x86.dll 0x30458f0c (.data); refs=1 width=4; first=0x30035c34; owner=pmovesingle.
 * Example: 30035c34   a1 0c 8f 45 30               MOV EAX,[0x30458f0c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3045902c (.data); refs=1 width=4.
 * cvar integer enable-flag for CG_DrawShader (0x3001b2b0). Read only at
 * 0x3001b37c (CG_DrawDebugOverlays dispatcher). Never written in .text. Renamed
 * from the wrong mechanical owner "cmd_fogswitch_f". */

/* Source: uo_cgame_mp_x86.dll 0x30459144 (.data); refs=5 width=4; first=0x30022477.
 * cg.clientNum — installed from CG_Init's clientNum argument, used to index
 * bgs.clientinfo[] (0x30022477), and compared to cg.snap->clientNum
 * by the trap-54 HUD digit emitter (0x30031321) and 0x30037498. See globals.h.
 * Retyped uint32_t->int32_t; owner=scr_vehicle_think (a first-toucher) superseded.
 * Example: 30022477   8b 15 44 91 45 30            MOV EDX,dword ptr [0x30459144] | 3002dfaf   89 0d 44 91 45 30            MOV dword ptr [0x30459144],ECX | 30031321   3b 05 44 91 45 30            CMP EAX,dword ptr [0x30459144]
 */
/* cg.demoPlayback (0x30459148): written by the active-frame driver from its
 * demoPlayback argument and read as the live-input/prediction suppression gate. */
/* Source: uo_cgame_mp_x86.dll 0x3045914c (.data); refs=1 width=4; first=0x3001bfe1; owner=fire_lead.
 * Example: 3001bfe1   a1 4c 91 45 30               MOV EAX,[0x3045914c]
 */
/* Source: uo_cgame_mp_x86.dll 0x30459150 (.data); refs=5 width=4.
 * cg.lockedViewFace — the locked/cube-face render selector: 0 means "normal view",
 * 1..6 select one of six axis-aligned camera orientations. The refdef dispatcher
 * (0x30041a30) tests it != 0 to branch into the locked-view builder (0x30040360),
 * which uses (value-1) as a 6-entry jump-table index picking the viewaxis basis.
 * Named by that proven role; exact source field name unresolved and other
 * consumers (0x3001bfee) not yet reconstructed. owner=fire_lead was the mechanical
 * first-toucher and is not the identity. */
/* Source: uo_cgame_mp_x86.dll 0x30459154 (.data); refs=3 width=4.
 * cg.lockedViewSize — the locked-view square viewport base size (int). The
 * locked-view builder (0x30040360) sets refdef width == height == (this + 2) and
 * derives the square fov from atan2(size+2, size). Written together with
 * cg.lockedViewFace by the request setter at 0x300421b8. Named by proven role;
 * exact source field name unresolved. owner=cg_spawntracer was a size-collision
 * mislabel (the 0x30040360 builder is not CG_BulletTrajectoryEffects). */
/* Source: uo_cgame_mp_x86.dll 0x30459158 (.data); refs=6 width=4; first=0x30018026.
 * cg.latestSnapshotNum — see globals.h. Written by CG_ProcessSnapshots (0x3003d30a)
 * next to the "n < cg.latestSnapshotNum" error string; read as the "snap:%i" value
 * by CG_DrawSnapshot (0x30018026).
 * Example: 30018026   8b 0d 58 91 45 30            MOV ECX,dword ptr [0x30459158] | 3003d225   8b 0d 58 91 45 30            MOV ECX,dword ptr [0x30459158] | 3003d241   8b 0d 58 91 45 30            MOV ECX,dword ptr [0x30459158]
 */
/* Source: uo_cgame_mp_x86.dll 0x3045915c (.data); refs=3 width=4; first=0x3003d2d4.
 * cg.latestSnapshotTime — the engine server time (ms) of the most recent
 * snapshot. Written by CG_ProcessSnapshots (0x3003d2d0), which passes its address as
 * the second out-parameter of cgame_syscall(CG_GET_CURRENT_SNAPSHOT_NUMBER, &n,
 * &cg.latestSnapshotTime) and then mirrors it into cg_effectAnimTime
 * (0x3003d31c: MOV [0x3053a034],ECX). Read as a "snapshot time" base to form elapsed
 * deltas from cg.time by two consumers: the lagometer/ping ring writer at 0x30018a10
 * (cg.time - it) and 0x300421e5 (SUB EAX, it).
 * Example: 3003d2d4   68 5c 91 45 30               PUSH 0x3045915c | 3003d316   8b 0d 5c 91 45 30            MOV ECX,dword ptr [0x3045915c] | 300421e5   2b 05 5c 91 45 30            SUB EAX,dword ptr [0x3045915c]
 */
/* Source: uo_cgame_mp_x86.dll 0x30459160 (.data); refs=137 width=4; first=0x300177a5; owner=pm_interuptweaponwithsprintmove.
 * Example: 300177a5   a1 60 91 45 30               MOV EAX,[0x30459160] | 3001802c   8b 15 60 91 45 30            MOV EDX,dword ptr [0x30459160] | 30018acc   8b 15 60 91 45 30            MOV EDX,dword ptr [0x30459160]
 */
/* cg.snap: the current client snapshot pointer. CG_SetInitialSnapshot
 * (FUN_3003c9d0) stores the installed snapshot here; the transition loop
 * (FUN_3003d2d0) reads snap->snapFlags (+0x00) and snap->serverTime (+0x08)
 * through it. Retyped from the mechanical uint32_t/void* to snapshot_t *. */
/* Source: uo_cgame_mp_x86.dll 0x30459160. */
/* cg.nextSnap (0x30459164, .data): the next/incoming client snapshot pointer,
 * paired with cg.snap. CG_BuildSolidList (0x30035030) reads it and walks
 * snap->entities[] to rebuild the per-frame mark lists. Retyped from the mechanical
 * uint32_t (the owner=cg_asset_parse label was the first-touching function, not the
 * identity). refs=32.
 * Example: 30016570   8b 0d 64 91 45 30            MOV ECX,dword ptr [0x30459164] | 3003503a first MOV EDI,[0x30459164] read by the mark-list builder */
/* Source: uo_cgame_mp_x86.dll 0x30459168 (.data): cg.activeSnapshots[0] — first
 * double-buffered snapshot slot (see globals.h). The mechanical export captured only
 * the first dword of this large snapshot_t; retyped to the full object. Its address
 * is taken as the trap_GetSnapshot destination and compared against cg.snap.
 * Example: 3003d260   81 3d 60 91 45 30 68 91 45 30 CMP dword ptr [0x30459160],0x30459168 | 3003d271   be 68 91 45 30               MOV ESI,0x30459168
 */
/* Source: uo_cgame_mp_x86.dll 0x3046e188 (.data): cg.activeSnapshots[1] — second
 * double-buffered snapshot slot (see globals.h). Truncated to its first dword by the
 * mechanical export; retyped to the full snapshot_t object.
 * Example: 3003d26a   be 88 e1 46 30               MOV ESI,0x3046e188
 */
/* Source: uo_cgame_mp_x86.dll 0x304831a8 (.data); refs=16 width=4; first=0x3001ea35; owner=fire_artillery.
 * cg.frameInterpolation: the [0,1) inter-snapshot lerp fraction. Written by
 * CG_SetFrameInterpolation (0x3001f710) and read as a float lerp weight by ~16
 * consumers (e.g. pushed as the `frac` arg to interpolation helper 0x3004bd00 at
 * 0x3001ea35/0x3001eae9/0x3001ebac). Retyped from the mechanical uint32_t to float;
 * the owner=fire_artillery label was the first-touching function, not the identity.
 * Example: 3001ea35   8b 15 a8 31 48 30            MOV EDX,dword ptr [0x304831a8] | 3001eae9   8b 15 a8 31 48 30            MOV EDX,dword ptr [0x304831a8] | 3001ebac   a1 a8 31 48 30               MOV EAX,[0x304831a8]
 */
/* Source: uo_cgame_mp_x86.dll 0x304831ac (.data). cg.frametime — the current client
 * frame's elapsed time in ms (see globals.h). Retyped from the mechanical uint32_t
 * to int32_t; (owner=finishspawningitem) was the first-touching function, not the
 * identity. Consumed across ~38 sites as an int->float per-frame delta. */
/* Source: uo_cgame_mp_x86.dll 0x304831b0 (.data); refs=146 width=4; first=0x30016605; owner=cg_asset_parse.
 * Example: 30016605   8b 15 b0 31 48 30            MOV EDX,dword ptr [0x304831b0] | 30016643   a1 b0 31 48 30               MOV EAX,[0x304831b0] | 30016684   8b 0d b0 31 48 30            MOV ECX,dword ptr [0x304831b0]
 */
/* Source: uo_cgame_mp_x86.dll 0x304831b4 (.data); refs=7 width=4; first=0x30035b1c; owner=pmovesingle.
 * Example: 30035b1c   8b 15 b4 31 48 30            MOV EDX,dword ptr [0x304831b4] | 30035cfa   8b 15 b4 31 48 30            MOV EDX,dword ptr [0x304831b4] | 3003c9e3   a3 b4 31 48 30               MOV [0x304831b4],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x304831b8 (.data); refs=6 width=4; first=0x30035132; owner=cg_registerimpacteffects.
 * Example: 30035132   a1 b8 31 48 30               MOV EAX,[0x304831b8] | 30035146   a1 b8 31 48 30               MOV EAX,[0x304831b8] | 3003557f   b8 b8 31 48 30               MOV EAX,0x304831b8
 */
/* Source: uo_cgame_mp_x86.dll 0x304831bc (.data); refs=4 width=4; first=0x30034d4a; owner=cg_addscalefade.
 * Example: 30034d4a   89 15 bc 31 48 30            MOV dword ptr [0x304831bc],EDX | 30039580   c7 05 bc 31 48 30 01 00 00 00 MOV dword ptr [0x304831bc],0x1 | 3003d009   a1 bc 31 48 30               MOV EAX,[0x304831bc]
 */
/* Source: uo_cgame_mp_x86.dll 0x304831c0 (.data); refs=17 width=4; first=0x30019bdd; owner=pm_viewheighttablelerp.
 * A boolean view/render-state flag written only as 0/1 at 0x30042558/0x30042564 (from a
 * `mode >= 6` compare). Consumers disagree on its exact meaning (a "not third-person"
 * effect-tag gate in CG_mg42_DoControllers vs. a "not ready" bail in
 * CG_CheckForCursorHints), so it is left mechanical until its writer (0x30042540) is
 * reconstructed.
 * Example: 30019bdd MOV EAX,[0x304831c0] | 30042558 MOV [0x304831c0],0 | 30042564 MOV [0x304831c0],1
 */
/* Source: uo_cgame_mp_x86.dll 0x304831c4 (.data); refs=31 width=4; first=0x3001a26a.
 * Example: 3001a26a   b9 c4 31 48 30               MOV ECX,0x304831c4 | 3001fa11   bf c4 31 48 30               MOV EDI,0x304831c4 | 3002081c   be c4 31 48 30               MOV ESI,0x304831c4
 * RESOLVED: cg.predictedPlayerState base object. Its address is
 * &cg.predictedPlayerState, passed to BG/CG helpers (e.g. CG_TouchItem hands it to
 * BG_PlayerTouchesItem and BG_CanItemBeGrabbed). owner=veh_playercollision was only
 * the first toucher, not the identity. */
/* Source: uo_cgame_mp_x86.dll 0x304876c8..0x30487950 (.data).
 * Complete predicted local-player centity. Its nextState, interpolated fields,
 * event latches, and voice-chat fields are all members of this one object. */
/* Source: uo_cgame_mp_x86.dll 0x30487950 (.data); refs=7 width=4; first=0x30034e01.
 * RESOLVED: cg.weaponPosition.prevAdsFraction — previous frame's ADS zoom fraction, read/written
 * as a float scalar by CG_CalculateWeaponPostion_PositionToADS (0x30045480) to detect this frame's
 * zoom direction, then updated to the current cg.predictedPlayerState.adsFraction. The
 * owner=cg_addscalefade label was only the first toucher: CG_AddScaleFade
 * (0x30034d40) STOSD-zero-fills a 12-dword scratch block starting here (resets it).
 * Retyped from the mislabeled uint32 placeholder to float.
 * Example: 30034e01   bf 50 79 48 30               MOV EDI,0x30487950 | 300454d0   d9 05 50 79 48 30            FLD float ptr [0x30487950] | 3004552b   a3 50 79 48 30               MOV [0x30487950],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487954 (.data); refs=5 width=4; first=0x30019560.
 * RESOLVED: cg.weaponPosition.adsZoomingIn — qboolean written each frame at 0x30045521/0x30045533
 * (1 when adsFraction rose above cg.weaponPosition.prevAdsFraction this frame, else 0) and read by
 * CG_GetWeapReticleZoom (0x30019520) to select adsZoomInFrac vs adsZoomOutFrac.
 * The owner=sp_trigger_mount_no_brush label was a wrong size-based auto-name.
 * Example: 30019560   a1 54 79 48 30               MOV EAX,[0x30487954] | 30045521   a3 54 79 48 30               MOV [0x30487954],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487958..0x30487963 (.data); three consecutive
 * width-4 floats. Superseded the mechanical uint32 triple
 * g_data_com_dprintf_30487958/5c/60: 0x30045070 (CG_CalculateWeaponPosition_BasePosition) writes v[0],
 * v[1], v[2] of a scratch vec3 into these three slots as one vector store
 * (300450a5 MOV [58],EAX | 300450aa MOV [5c],ECX | 300450b0 MOV [60],EDX), so
 * this is a single vec3_t, not three scalars. It records the weapon-movement view
 * angle offset computed and applied this frame (the "owner=com_dprintf" label
 * was a wrong size-based auto-name). Sole writer; role-proven provisional name.
 */
/* Source: uo_cgame_mp_x86.dll 0x30487964 (.data); refs=2 width=4; first=0x3004670d; owner=bg_playerstatetoentitystate.
 * Example: 3004670d   8b 15 64 79 48 30            MOV EDX,dword ptr [0x30487964] | 3004686c   89 15 64 79 48 30            MOV dword ptr [0x30487964],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487968..0x30487973 (.data). */
/* Source: uo_cgame_mp_x86.dll 0x30487974 (.data); refs=2 width=4; first=0x300466cd; owner=bg_playerstatetoentitystate.
 * Example: 300466cd   8b 15 74 79 48 30            MOV EDX,dword ptr [0x30487974] | 3004684f   89 15 74 79 48 30            MOV dword ptr [0x30487974],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487978 (.data); refs=2 width=4; first=0x300466c8; owner=bg_playerstatetoentitystate.
 * Example: 300466c8   a1 78 79 48 30               MOV EAX,[0x30487978] | 30046859   a3 78 79 48 30               MOV [0x30487978],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048797c (.data); refs=2 width=4; first=0x300466dd; owner=bg_playerstatetoentitystate.
 * Example: 300466dd   8b 0d 7c 79 48 30            MOV ECX,dword ptr [0x3048797c] | 30046862   89 0d 7c 79 48 30            MOV dword ptr [0x3048797c],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487980 (.data); refs=28 width=4; first=0x3001952c.
 * RESOLVED: cg.currentWeaponInfo — pointer to the current predicted weapon's
 * weaponInfo_t record. Cached once per predicted frame at 0x30034d79 from
 * bg_weaponInfos[cg.predictedPlayerState.currentWeapon] (0x30034d64 loads the
 * bg_weaponInfos table, indexes by currentWeapon at 0x3048329c, stores the pointer
 * here). Read across cgame view/HUD code via typed field access, e.g.
 * CG_GetWeapReticleZoom (0x30019520): adsZoomInFrac +0x278, adsOverlayShader +0x280.
 * The owner=sp_trigger_mount_no_brush label was a wrong size-based auto-name.
 * Example: 3001952c   8b 15 80 79 48 30            MOV EDX,dword ptr [0x30487980] | 30034d79   a3 80 79 48 30               MOV [0x30487980],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487984: prediction-error decay timestamp. */
/* Source: uo_cgame_mp_x86.dll 0x30487988..0x30487993: three-component
 * positional prediction error. */
/* Source: uo_cgame_mp_x86.dll 0x30487994 (.data). RESOLVED: cg.eventSequence,
 * the predicted-event counter incremented by CG_CheckPlayerstateEvents. See
 * globals.h. Supersedes the mechanical owner=sp_script_vehicle. */
/* Source: uo_cgame_mp_x86.dll 0x30487998..0x304879d8 (.data). RESOLVED:
 * cg.predictableEvents[MAX_PREDICTED_EVENTS], the predicted-event id ring written by
 * CG_CheckPlayerstateEvents. See globals.h. Supersedes the mechanical single-dword
 * owner=sp_script_vehicle; the 16-entry array occupies the previously-zero span up
 * to the next mechanical entry at 0x304879d8. */
/* Source: uo_cgame_mp_x86.dll 0x304879d8 (.data); refs=7 width=4; first=0x30022c76; owner=cmd_callvote_f (first-touch artifact; real owner is CG_EntityEvent).
 * FLD/FMUL/FSTP-accessed float (retyped from uint32_t).
 * Example: 30022c76   d8 0d d8 79 48 30            FMUL float ptr [0x304879d8] | 30022ca1   d9 1d d8 79 48 30            FSTP float ptr [0x304879d8] | 30022ca9   d9 05 d8 79 48 30            FLD float ptr [0x304879d8]
 */
/* Source: uo_cgame_mp_x86.dll 0x304879dc (.data); refs=5 width=4; first=0x30022c58; owner=cmd_callvote_f (first-touch artifact; real owner is CG_EntityEvent).
 * Example: 30022c58   8b 35 dc 79 48 30            MOV ESI,dword ptr [0x304879dc] | 30022cc6   89 0d dc 79 48 30            MOV dword ptr [0x304879dc],ECX | 30022cf1   89 0d dc 79 48 30            MOV dword ptr [0x304879dc],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x304879e0 (.data): cg.landChange, the signed
 * local bullet/body-hit impulse applied by the view and weapon kick envelopes. */
/* Source: uo_cgame_mp_x86.dll 0x304879e4 (.data): cg.landTime, the
 * cg.time stamp paired with cg.landChange. */
/* Source: uo_cgame_mp_x86.dll 0x304879e8..0x30487a77 (.data). cg.dobjPreviewOrientations[3] — three per-frame scratch
 * orientations rebuilt from cg.time by CG_AddPacketEntities (0x3001f810). See
 * globals.h for the full record layout and evidence. This single typed array
 * supersedes the ~25 mechanical g_data_finishspawningitem_* dwords that captured
 * only the individually-xref'd words of one contiguous 0x90-byte scratch block.
 * Zero-initialized in the exported image; rebuilt each frame. */
/* Source: uo_cgame_mp_x86.dll 0x30487a78 (.data); refs=16 width=4; first=0x3001967e; owner=stuckinclient.
 * Example: 3001967e   da 05 78 7a 48 30            FIADD dword ptr [0x30487a78] | 300198cc   da 05 78 7a 48 30            FIADD dword ptr [0x30487a78] | 30019cd6   da 05 78 7a 48 30            FIADD dword ptr [0x30487a78]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487a7c (.data); refs=9 width=4; first=0x300196a0; owner=stuckinclient.
 * Example: 300196a0   da 05 7c 7a 48 30            FIADD dword ptr [0x30487a7c] | 300198a6   da 05 7c 7a 48 30            FIADD dword ptr [0x30487a7c] | 30019cae   da 05 7c 7a 48 30            FIADD dword ptr [0x30487a7c]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487a80 (.data); refs=12 width=4; first=0x30019670; owner=stuckinclient.
 * Example: 30019670   db 05 80 7a 48 30            FILD dword ptr [0x30487a80] | 30019766   db 05 80 7a 48 30            FILD dword ptr [0x30487a80] | 300198b0   db 05 80 7a 48 30            FILD dword ptr [0x30487a80]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487a84 (.data); refs=14 width=4; first=0x30019692; owner=stuckinclient.
 * Example: 30019692   db 05 84 7a 48 30            FILD dword ptr [0x30487a84] | 30019737   db 05 84 7a 48 30            FILD dword ptr [0x30487a84] | 30019779   db 05 84 7a 48 30            FILD dword ptr [0x30487a84]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487a88 (.data); refs=6 width=4; first=0x30019448; owner=cg_parseimpacteffects.
 * Example: 30019448   d9 05 88 7a 48 30            FLD float ptr [0x30487a88] | 30019498   d9 05 88 7a 48 30            FLD float ptr [0x30487a88] | 3001a29f   d8 35 88 7a 48 30            FDIV float ptr [0x30487a88]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487a8c (.data); refs=7 width=4; first=0x3001945f; owner=cg_parseimpacteffects.
 * Example: 3001945f   d9 05 8c 7a 48 30            FLD float ptr [0x30487a8c] | 300194e1   d9 05 8c 7a 48 30            FLD float ptr [0x30487a8c] | 30019fbd   d8 35 8c 7a 48 30            FDIV float ptr [0x30487a8c]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487a90..0x30487a9b (.data) — cg.refdef.vieworg,
 * the current client view/camera origin vec3 (.x@0x30487a90, .y@0x30487a94,
 * .z@0x30487a98). Mechanical owner=bg_indexforstring is the first-touching-function
 * label and is wrong. Proven vec3: written as a 3-dword copy from a stack vec3
 * (0x3003fd39 MOV [0x30487a90],EDX / [0x30487a94],EAX / [0x30487a98],ECX) and
 * consumed as a vec3 (VectorDistance base at 0x3001b390; FLD/FADD/FSTP over the
 * three components in the camera-shake aggregate at 0x3001b669). Supersedes the
 * three prior uint32_t g_data_bg_indexforstring_30487a{90,94,98} placeholders
 * (one vec3, not three ints). Exact original cg field name not fully proved.
 */
/* Source: uo_cgame_mp_x86.dll 0x30487a9c..0x30487aa7 (.data) — cg.refdef.viewaxis[0],
 * the view/aim forward direction vec3 (.x@0x30487a9c, .y@0x30487aa0, .z@0x30487aa4),
 * stored right after cg.refdef.vieworg. Proven vec3: written as unit axis vectors by
 * 0x300403e1.. and FLD'd as a 3-dword triple by CG_ScanForCrosshairEntity
 * (0x3001a4d3/508/525) to form the crosshair trace endpoint, and by the tracer/fire
 * paths (0x30026c88/0x30034c45). The mechanical owner=cg_parseimpacteffects was only
 * the first toucher. Supersedes the three prior uint32_t placeholders (one vec3, not
 * three ints); exact CoD field name unproven, role and shape proven.
 * Example: 3001a4d3   d9 05 9c 7a 48 30   FLD float ptr [0x30487a9c] | 3001a508 FLD [0x30487aa0] | 3001a525 FLD [0x30487aa4]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487aa8..0x30487ab3 (.data) — cg.refdef.viewaxis[1],
 * the second row of cg.refdef.viewaxis (Q3 viewaxis[1], the "left" basis vector),
 * a vec3 stored right after cg.refdef.viewaxis[0] (viewaxis[0]). Proven vec3: the
 * locked/cube-face refdef builder (0x30040360) writes .aa8/.aac/.ab0 as one of six
 * axis-aligned unit rows via its jump-table switch, and consumers FLD the three
 * consecutive dwords in order. Supersedes the three prior uint32_t
 * g_data_cg_parseimpacteffects_30487a{a8,ac,b0} placeholders (one vec3, not three
 * ints); owner=cg_parseimpacteffects was only the first toucher. */
/* Source: uo_cgame_mp_x86.dll 0x30487ab4..0x30487abf (.data) — cg.refdef.viewaxis[2],
 * the third row of cg.refdef.viewaxis (Q3 viewaxis[2], the "up" basis vector), a
 * vec3 stored right after cg.refdef.viewaxis[1]. Proven vec3: the locked/cube-face
 * refdef builder (0x30040360) writes .ab4/.ab8/.abc as one of six axis-aligned unit
 * rows via its jump-table switch. Supersedes the three prior uint32_t
 * g_data_cg_parseimpacteffects_30487a{b4,b8,bc} placeholders (one vec3, not three
 * ints); owner=cg_parseimpacteffects was only the first toucher. */
/* Source: uo_cgame_mp_x86.dll 0x30487ac0 (.data); refs=2 width=4; first=0x300420e7; owner=script_method_player_cloneplayer.
 * Example: 300420e7   a3 c0 7a 48 30               MOV [0x30487ac0],EAX | 3004264e   89 0d c0 7a 48 30            MOV dword ptr [0x30487ac0],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487ac4 (.data); refs=11 width=4; first=0x3001c3fb.
 * cg.refdef.rdflags — rdflags bitfield of the cg.refdef block (base 0x30487a78 + 0x4c)
 * submitted to trap_R_RenderScene. Toggled per cg_skybox.integer in CG_DrawActive
 * (bit 0x10) and by the refdef builders in the 0x30040/0x30042 cluster (bit 0x8). */
/* Source: uo_cgame_mp_x86.dll 0x30487a78..0x30487ac7 (.data): the contiguous
 * renderer refdef prefix saved and restored as 0x50 bytes by CG_DrawSkyBoxPortal. */
/* Source: uo_cgame_mp_x86.dll 0x30487ac8..0x30487ad3 (.data).
 * cg.refdefViewAngles — contiguous pitch/yaw/roll Euler vector. CG_CalcVehicleViewPos
 * passes its base to AnglesToAxisNegRight at 0x30040f1c; CG_ShakeCamera updates all
 * three components at 0x3001b6ba..0x3001b716. */
/* Source: uo_cgame_mp_x86.dll 0x30487ad4 (.data); previous view angles passed
 * on the stack to BG_CalculateWeaponPosition_Sway at 0x30044c9c.
 * Example: 30034d9e   89 15 d4 7a 48 30            MOV dword ptr [0x30487ad4],EDX | 30044c9c   68 d4 7a 48 30               PUSH 0x30487ad4
 */
/* Source: uo_cgame_mp_x86.dll 0x30487ad8 (.data); refs=1 width=4; first=0x30034d98; owner=cg_addscalefade.
 * Example: 30034d98   89 15 d8 7a 48 30            MOV dword ptr [0x30487ad8],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487adc (.data); refs=1 width=4; first=0x30034d92; owner=cg_addscalefade.
 * Example: 30034d92   89 15 dc 7a 48 30            MOV dword ptr [0x30487adc],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x30487ae0 (.data); refs=3 width=4; first=0x30034db0; owner=cg_addscalefade.
 * Example: 30034db0   89 15 e0 7a 48 30            MOV dword ptr [0x30487ae0],EDX | 30044ca1   bf e0 7a 48 30               MOV EDI,0x30487ae0 | 30046777   8b 0d e0 7a 48 30            MOV ECX,dword ptr [0x30487ae0]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487ae4 (.data); refs=2 width=4; first=0x30034daa; owner=cg_addscalefade.
 * Example: 30034daa   89 15 e4 7a 48 30            MOV dword ptr [0x30487ae4],EDX | 30046781   8b 15 e4 7a 48 30            MOV EDX,dword ptr [0x30487ae4]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487ae8 (.data); refs=2 width=4; first=0x30034da4; owner=cg_addscalefade.
 * Example: 30034da4   89 15 e8 7a 48 30            MOV dword ptr [0x30487ae8],EDX | 3004676e   a1 e8 7a 48 30               MOV EAX,[0x30487ae8]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487aec (.data); positional sway output passed
 * in EAX to BG_CalculateWeaponPosition_Sway at 0x30044ca6.
 * Example: 30034dc2   89 15 ec 7a 48 30            MOV dword ptr [0x30487aec],EDX | 30044ca6   b8 ec 7a 48 30               MOV EAX,0x30487aec
 */
/* Source: uo_cgame_mp_x86.dll 0x30487af0 (.data); refs=2 width=4; first=0x30034dbc; owner=cg_addscalefade.
 * Example: 30034dbc   89 15 f0 7a 48 30            MOV dword ptr [0x30487af0],EDX | 300453d8   d8 25 f0 7a 48 30            FSUB float ptr [0x30487af0]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487af4 (.data); refs=2 width=4; first=0x30034db6; owner=cg_addscalefade.
 * Example: 30034db6   89 15 f4 7a 48 30            MOV dword ptr [0x30487af4],EDX | 300453e2   d9 05 f4 7a 48 30            FLD float ptr [0x30487af4]
 */
/* Source: uo_cgame_mp_x86.dll 0x30487af8 (.data); the "DObj info" key table, 1023
 * dwords indexed by ESI*4. Mechanical export saw only slot 0 as a scalar
 * (owner=pm_clearaimdownsightflag is the first writer, not the real owner);
 * superseded with the proven 1023-entry array shape. See globals.h for the full
 * table description and accessor/consumer list. Writers seen:
 *   300163e4  MOV [ESI*4 + 0x30487af8],EDI   (CG_FreeClientDObjInfo, null)
 *   3001648e  MOV [ESI*4 + 0x30487af8],EDI   (CG_FreeEntityDObjInfo, null)
 *   30021ed2  CMP [ESI*4 + 0x30487af8],EAX   (CG_UpdateEntityDObjModel, match) */
/* Source: uo_cgame_mp_x86.dll 0x30488af4 (.data); the "DObj info" model table, 1023
 * dwords indexed by ESI*4 (immediately follows cg.dObjInfoKeys; next datum at
 * 0x30489af0). Same repair as cg.dObjInfoKeys above. Writers seen:
 *   300163ee  MOV [ESI*4 + 0x30488af4],EDI   (free helper, null)
 *   30016498  MOV [ESI*4 + 0x30488af4],EDI   (free helper, null)
 *   30021edb  CMP [ESI*4 + 0x30488af4],EDI   (CG_UpdateEntityDObjModel, match) */
/* Source: uo_cgame_mp_x86.dll 0x30489af0 (.data); refs=2 width=4; first=0x30040358; owner=veh_setupcollmap.
 * Example: 30040358   d9 1d f0 9a 48 30            FSTP float ptr [0x30489af0] | 300426be   a1 f0 9a 48 30               MOV EAX,[0x30489af0]
 */
/* Source: uo_cgame_mp_x86.dll 0x30489af4..0x30489ef3 (.data); 0x400 bytes; first=0x3002ba98.
 * cg.infoScreenText[1024] — "LOADING... %s" status scratch buffer; see globals.h. Spans
 * exactly to 0x30489ef3 (element [0x3ff], the forced NUL) with the next global at 0x30489ef4.
 * Supersedes the mechanical g_data_pm_updateviewangles_30489af4 (dword) and _30489ef3 (byte)
 * placeholders, which were two views of this one array.
 */
/* Source: uo_cgame_mp_x86.dll 0x30489ef4 (.data); refs=3 width=4 — cg.vehicleViewReset, a
 * qboolean latch: CG_Respawn (0x30034df2) sets it to 1 on a snapshot reset;
 * CG_CalcVehicleViewValues (0x30040580) reads it (0x30040675), reseeds cg.vehicleViewPrevAxis
 * when set, and clears it back to 0 (0x3004068c). owner=cg_addscalefade was a first-toucher.
 * See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x30489ef8..0x30489f1b (.data) — cg.vehicleViewPrevAxis, the
 * previous frame's vehicle/turret tag orientation basis (axis_t, 3x3). Read/written only by
 * CG_CalcVehicleViewValues (0x30040580) for view-angle smoothing; owner=convertquattomat was a
 * mechanical first-toucher. See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x30489f1c (.data); refs=2 width=4; first=0x30037dd7; owner=yawvectors.
 * Example: 30037dd7   8b 0d 1c 9f 48 30            MOV ECX,dword ptr [0x30489f1c] | 30037df3   a3 1c 9f 48 30               MOV [0x30489f1c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x30489f20 (.data); refs=9 width=4; first=0x30036ea8.
 * cg.numScores — see globals.h. Signed row-count clamped to
 * MAX_CLIENTS by the scoreboard build routine at 0x30038000.
 * Example: 30036ea8   8b 15 20 9f 48 30            MOV EDX,dword ptr [0x30489f20] | 3003808c   c7 05 20 9f 48 30 40 00 00 00   MOV dword ptr [0x30489f20],0x40
 */
/* Source: uo_cgame_mp_x86.dll 0x30489f24..0x30489f33 (.data), 16 bytes.
 * cg.teamScores[TEAM_COUNT] — per-team scores sent as server-command args 2/3
 * and drawn in the score column; see globals.h. Supersedes the mechanical
 * per-element split (0x30489f28/0x30489f2c
 * as cg_entitypreevent, 0x30489f30 as g_touchtriggers): one team-indexed int
 * array, not four scalars. Team-indexed store 0x300380a1 MOV [0x30489f24],EAX and
 * loads 0x3003732d MOV EAX,[EBX*4 + 0x30489f24] (header) / 0x30037c0c-c11 (body).
 */
/* Source: uo_cgame_mp_x86.dll 0x30489f34..0x30489f43 (.data), 16 bytes.
 * cg.scoreboardTeamPings[TEAM_COUNT] — per-team ping sum, then integer average (totals-row
 * ping column); see globals.h. Supersedes the mechanical per-element split (0x30489f38/
 * 0x30489f3c/0x30489f40 as g_touchtriggers): one team-indexed int array, not four
 * scalars. Team-indexed accumulate 0x300382a2 ADD [EAX*4 + 0x30489f34],ECX and
 * load 0x30037336 MOV EAX,[EBX*4 + 0x30489f34] (header).
 */
/* Source: uo_cgame_mp_x86.dll 0x30489f44..0x30489f53 (.data); refs=6+4+4+4 width=4.
 * cg.scoreboardTeamCount[team_t] — see globals.h. Proven as a 4-element int
 * array indexed by team by 0x30038295 (`inc [0x30489f44 + eax*4]`) and
 * 0x30037121 (`mov eax,[ebx*4 + 0x30489f44]`).
 */
/* Source: uo_cgame_mp_x86.dll 0x30489f54..0x3048a553 (.data), 0x600 bytes.
 * cg.scores[64] — collected scoreboard rows (cgScore_t, stride 0x18),
 * see globals.h.
 * Example: 3003783d   be 54 9f 48 30   MOV ESI,0x30489f54 (ScoresList base) |
 *          300380ff   bf 54 9f 48 30   MOV EDI,0x30489f54 (build STOSD base) |
 *          30038154   be 54 9f 48 30   MOV ESI,0x30489f54 (build fill base)
 */
/* Source: uo_cgame_mp_x86.dll 0x3048a554 (.data); refs=7 width=4; first=0x3001af19; owner=bytetodir.
 * Example: 3001af19   a1 54 a5 48 30               MOV EAX,[0x3048a554] | 3001afd3   a1 54 a5 48 30               MOV EAX,[0x3048a554] | 3001bd35   c7 05 54 a5 48 30 01 00 00 00 MOV dword ptr [0x3048a554],0x1
 */
/* Source: uo_cgame_mp_x86.dll 0x3048a55c (.data); refs=5 width=4; first=0x3001af46; owner=bytetodir.
 * Example: 3001af46   8b 15 5c a5 48 30            MOV EDX,dword ptr [0x3048a55c] | 3001afec   8b 15 5c a5 48 30            MOV EDX,dword ptr [0x3048a55c] | 3001bd30   a3 5c a5 48 30               MOV [0x3048a55c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048a560 (.data); refs=13 width=4; first=0x300327c3; owner=com_parseonline.
 * Example: 300327c3   a1 60 a5 48 30               MOV EAX,[0x3048a560] | 300327d2   a3 60 a5 48 30               MOV [0x3048a560],EAX | 300327d9   c7 05 60 a5 48 30 00 00 00 00 MOV dword ptr [0x3048a560],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x3048a564 (.data); refs=6 width=4; first=0x300370a2.
 * cg.scoreboardOverflowed — the scoreboard "flowed off the bottom" latch; see
 * globals.h. Read at 0x300370a2 / 0x30037420, set to 1 at 0x300370f0, cleared per
 * frame by the body drawer.
 * Example: 300370a2   a1 64 a5 48 30               MOV EAX,[0x3048a564] | 300370f0   c7 05 64 a5 48 30 01 00 00 00 MOV dword ptr [0x3048a564],0x1 | 30037420   a1 64 a5 48 30               MOV EAX,[0x3048a564]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048a568 (.data); the scoreboard "fragged by" name
 * buffer char[0x20]. Supersedes the mis-captured cg_scoreboardFadedOut byte and the
 * aliased 0x3048a587 terminator symbol (both were byte slices of this one string).
 * Example: 3002251d PUSH 0x3048a568 (strncpy dest) | 30031a90 MOV AL,[0x3048a568]
 * (name[0] gate) | 30031aaa PUSH 0x3048a568 (va %s). See globals.h for the full
 * proof (strncpy count 0x1f + terminator zero at 0x3048a587). */
/* Source: uo_cgame_mp_x86.dll 0x3048a588..0x3048a9ac (.data).
 * Dormant spectator/HUD fields in the cg aggregate. The preceding name buffer
 * has a proven bound, and no instruction or relocation addresses this interval. */
/* cg.centerPrint* HUD state. Resolved from CG_PriorityCenterPrint (0x30019050,
 * "Center Print" tag @0x30076cdc) and the renderer at 0x300191b0. Contiguous
 * layout: time(4) @a9ac, charWidth(4) @a9b0, y(4) @a9b4,
 * string[1024] @a9b8..adb8,
 * lines(4) @adb8, priority(4) @adbc. */
/* Source: uo_cgame_mp_x86.dll 0x3048a9ac (.data). Written cg.time+2000 @0x30019102. */
/* Source: uo_cgame_mp_x86.dll 0x3048a9b0 (.data). (int)charWidth @0x3001911b; FILD @0x30019220. */
/* Source: uo_cgame_mp_x86.dll 0x3048a9b4 (.data). (int)y @0x30019111; FILD @0x30019256. */
/* Source: uo_cgame_mp_x86.dll 0x3048a9b8 (.data). Q_strncpyz dest, destsize 1024;
 * last byte @0x3048adb7 forced to 0 at 0x3001909d. */
/* Source: uo_cgame_mp_x86.dll 0x3048adb8 (.data). Set 1 @0x30019127; INC @0x30019157/0x30019175. */
/* Source: uo_cgame_mp_x86.dll 0x3048adbc (.data). Read @0x30019060; written @0x30019090. */
/* Source: uo_cgame_mp_x86.dll 0x3048adc0..0x3048ade4 (.bss, zero-init).
 * cg.screenFade: the full-screen fade/flash overlay state block. The sole consumer, CG_DrawFade (0x3001ab90), proves the
 * real shape: endTime (int, cg.time ms) at +0x00, rate (float, 0 => inactive) at +0x04,
 * a current RGBA at +0x08, and a stored source RGBA at +0x18. Superseded to one typed
 * struct. See cg_screen_fade_t in globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x3048ade8 (.data); refs=3 width=4; first=0x30034a76.
 * cg.lowAmmoWarning: persistent low/out-of-ammo warning state, owned solely by
 * CG_OutOfAmmoChange (0x30034a00). 0 = has ammo / not warned; 1 = warned with some
 * ammo remaining; 2 = warned with zero ammo. Reset to 0 when the scaled ammo total
 * reaches threshold. Retyped from the mechanical uint32_t (owner=quateigentrace was
 * the first-touching function label, not the identity).
 * Example: 30034a76   8b 0d e8 ad 48 30            MOV ECX,dword ptr [0x3048ade8] | 30034aa1   89 0d e8 ad 48 30            MOV dword ptr [0x3048ade8],ECX | 30034ab0   c7 05 e8 ad 48 30 00 00 00 00 MOV dword ptr [0x3048ade8],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x3048adec (.data); refs=4 width=4; first=0x3001a59c.
 * RESOLVED (role): cg.crosshairClientNum — the client/entity number under the crosshair.
 * CG_ScanForCrosshairEntity (0x3001a4d0) writes the traced entity number here
 * (0x3001a59c MOV [0x3048adec],ECX) after gating on hittable contents, != local
 * clientNum, and < MAX_CLIENTS; the crosshair-name HUD drawer (0x3001a65a/0x3001a6ea)
 * reads it as the va("%s", name) index. The mechanical owner=cg_drawscoreboard was
 * only the first-touching label and is itself a wrong name-guess (see
 * CG_ScanForCrosshairEntity). Exact CoD symbol unconfirmed; named by proven role.
 */
/* Source: uo_cgame_mp_x86.dll 0x3048adf0 (.data); refs=3 width=4; first=0x3001a5a2.
 * RESOLVED (role): cg.crosshairClientTime — the cg.time latched when the crosshair
 * entity was last acquired. CG_ScanForCrosshairEntity stores cg.time here
 * (0x3001a5a2 MOV [0x3048adf0],EAX); the drawer at 0x3001a640 uses it as the
 * CG_FadeColor start time so the name fades after the target is lost. Provisional
 * role name; exact CoD symbol unconfirmed.
 */
/* Source: uo_cgame_mp_x86.dll 0x3048adfc (.data); refs=2 width=4; first=0x3001a6f0.
 * cg.crosshairHealthEntNum — entity whose health is latched for the crosshair-name
 * tint; written at 0x3003cfab, compared to cg.crosshairClientNum at 0x3001a6f0.
 * Example: 3001a6f0   3b 15 fc ad 48 30            CMP EDX,dword ptr [0x3048adfc] | 3003cfab   a3 fc ad 48 30               MOV [0x3048adfc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae00 (.data); refs=2 width=4; first=0x3001a6f8.
 * cg.crosshairHealth — latched health (0..100) of cg.crosshairHealthEntNum;
 * written at 0x3003cfb6, FILDed and scaled by 0.01 at 0x3001a6f8 for the name tint.
 * Example: 3001a6f8   db 05 00 ae 48 30            FILD dword ptr [0x3048ae00] | 3003cfb6   89 0d 00 ae 48 30            MOV dword ptr [0x3048ae00],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae08 (.data); refs=5 width=4; first=0x3001a5e6; owner=pm_jumpforsurface.
 * Example: 3001a5e6   89 0d 08 ae 48 30            MOV dword ptr [0x3048ae08],ECX | 300303e0   8b 35 08 ae 48 30            MOV ESI,dword ptr [0x3048ae08] | 3003042e   89 3d 08 ae 48 30            MOV dword ptr [0x3048ae08],EDI
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae0c (.data); refs=4 width=4; first=0x3001a5d4; owner=pm_jumpforsurface.
 * Example: 3001a5d4   89 0d 0c ae 48 30            MOV dword ptr [0x3048ae0c],ECX | 3003040c   8b 15 0c ae 48 30            MOV EDX,dword ptr [0x3048ae0c] | 3003049c   a1 0c ae 48 30               MOV EAX,[0x3048ae0c]
 */
/* CG_FadeColor start time (startMsec): latched from cg.time by
 * CG_CheckForCursorHints (0x3001a5d4) and consumed as the fade start by the
 * drawer's CG_FadeColor call (FUN_3001d200 does cg.time - startTime). */
/* Source: uo_cgame_mp_x86.dll 0x3048ae0c. */
/* Source: uo_cgame_mp_x86.dll 0x3048ae10 (.data); refs=3 width=4; first=0x3001a5da; owner=pm_jumpforsurface.
 * Example: 3001a5da   89 15 10 ae 48 30            MOV dword ptr [0x3048ae10],EDX | 30030406   8b 0d 10 ae 48 30            MOV ECX,dword ptr [0x3048ae10] | 30039543   89 35 10 ae 48 30            MOV dword ptr [0x3048ae10],ESI
 */
/* CG_FadeColor duration (totalMsec): latched by CG_CheckForCursorHints and
 * consumed as the fade length by the drawer's CG_FadeColor call. */
/* Source: uo_cgame_mp_x86.dll 0x3048ae10. */
/* Source: uo_cgame_mp_x86.dll 0x3048ae14 (.data); refs=3 width=4; first=0x3001a5f2; owner=pm_jumpforsurface.
 * Example: 3001a5f2   89 15 14 ae 48 30            MOV dword ptr [0x3048ae14],EDX | 30030be1   a1 14 ae 48 30               MOV EAX,[0x3048ae14] | 30030c08   db 05 14 ae 48 30            FILD dword ptr [0x3048ae14]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae18 (.data); refs=2 width=4; first=0x3001a5fe; owner=pm_jumpforsurface.
 * Example: 3001a5fe   a3 18 ae 48 30               MOV [0x3048ae18],EAX | 30030973   a1 18 ae 48 30               MOV EAX,[0x3048ae18]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae24 (.data) — cg.damageFeedbackTime: cg.time
 * latched at the very top of CG_DamageFeedback (0x30034acc copies cg.time here
 * unconditionally on every hit). Write-only in this DLL (refs=1, no reader here);
 * a "time of last damage-feedback" latch.
 * Example: 30034acc   a3 24 ae 48 30               MOV [0x3048ae24],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae28 (.data); refs=2 width=4; first=0x3001ab00; owner=pm_weapon_finishweaponbreakdown.
 * Example: 3001ab00   a1 28 ae 48 30               MOV EAX,[0x3048ae28] | 3001ab44   c7 05 28 ae 48 30 00 00 00 00 MOV dword ptr [0x3048ae28],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae38 (.data); refs=1 width=4; first=0x30022666; owner=vectordistance2d.
 * Example: 30022666   a3 38 ae 48 30               MOV [0x3048ae38],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae3c (.data); refs=2 width=4; first=0x30022678; owner=vectordistance2d.
 * Example: 30022678   89 0d 3c ae 48 30            MOV dword ptr [0x3048ae3c],ECX | 3003953d   89 35 3c ae 48 30            MOV dword ptr [0x3048ae3c],ESI
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae40 (.data); refs=1 width=4; first=0x3002267e; owner=vectordistance2d.
 * Example: 3002267e   89 0d 40 ae 48 30            MOV dword ptr [0x3048ae40],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae44 (.data); width=4.
 * cg.weaponSelectTime — cg.time (ms) of the last weapon (re)selection; drives the
 * fading weapon-name overlay (see globals.h). Zero-initialized in .data. Written by
 * the weapon-select cluster and read as CG_FadeColor's startMsec. The mechanical
 * owner=vectordistance2d label was only a first-touch artifact. */
/* Source: uo_cgame_mp_x86.dll 0x3048ae50 (.data); refs=2 width=4; first=0x300395af; owner=cg_drawsoundoverlay.
 * Example: 300395af   a3 50 ae 48 30               MOV [0x3048ae50],EAX | 3004734f   81 fd 50 ae 48 30            CMP EBP,0x3048ae50
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae70 (.data); refs=3 width=4; first=0x300395e3; owner=cg_drawsoundoverlay.
 * Example: 300395e3   89 35 70 ae 48 30            MOV dword ptr [0x3048ae70],ESI | 30046bbb   8b 15 70 ae 48 30            MOV EDX,dword ptr [0x3048ae70] | 30046bc9   a3 70 ae 48 30               MOV [0x3048ae70],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048ae74..0x3048aed3 (.data) — cg.damageDirIndicators[8],
 * the active damage-direction HUD arrow ring (serverTime/duration/yaw per slot).
 * Registered by CG_AddDamageDirection (0x30034ac0), drawn by CG_DrawDamageDirectionIndicators
 * (0x3001a980), zeroed on reset (0x30039595 / 0x30034e36). See globals.h.
 * Example: 3001aa1c   be 74 ae 48 30               MOV ESI,0x3048ae74 | 30034ca1   89 86 74 ae 48 30            MOV dword ptr [ESI + 0x3048ae74],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048aed4 (.data) — cg.damageDirLatestServerTime, latched
 * right after the array (writer 0x30034d28). Mechanical owner=cg_ejectweaponbrass rejected.
 * Example: 3001aaeb   81 fe d4 ae 48 30            CMP ESI,0x3048aed4 | 30034d28   89 0d d4 ae 48 30            MOV dword ptr [0x3048aed4],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048aee8 (.data); refs=2 width=4; first=0x3001a13c; owner=veh_playercollision.
 * Example: 3001a13c   a1 e8 ae 48 30               MOV EAX,[0x3048aee8] | 3001a170   89 35 e8 ae 48 30            MOV dword ptr [0x3048aee8],ESI
 */
/* Source: uo_cgame_mp_x86.dll 0x3048aeec (.data); refs=1 width=4; first=0x3002e54b.
 * cg.suppressMarksGate: nonzero => CG_ImpactMark returns without making a
 * mark. Exact source name unresolved (single reader, no recovered writer); address
 * suffix retained as the disambiguator. owner=veh_unlinkplayer label rejected.
 * Example: 3002e54b   a1 ec ae 48 30               MOV EAX,[0x3048aeec]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048af0c (.data); refs=3 width=4; first=0x3001a8f0; owner=dynasink (rejected).
 * cg.v_dmg_time: consumed by CG_DrawFlashDamage (0x3001a8e0), set to
 * cg.time+500 by the trigger path (0x30034d1e) and zeroed by reset (0x3003959d).
 */
/* Source: uo_cgame_mp_x86.dll 0x3048af10 (.data); refs=6 width=4; first=0x3001a90d; owner=dynasink (rejected).
 * cg.v_dmg_pitch: signed float magnitude of the damage flash; FMUL'd into the
 * fade alpha by CG_DrawFlashDamage (0x3001a90d), written by 0x30034b3c/0x30034c6b.
 */
/* Source: uo_cgame_mp_x86.dll 0x3048af14 (.data) — cg.v_dmg_roll: the horizontal
 * component of the directional damage blend, paired with cg.v_dmg_pitch (the
 * value/magnitude at 0x3048af10). CG_DamageFeedback (0x30034ac0) writes them as a
 * {X, value} pair: X = -DotProduct(cg.refdef.viewaxis[1], damageDir)*kick (0x30034c3f),
 * and the all-directions special case (yaw==255 && pitch==255) sets X=0 (0x30034b30).
 * A float, read together with cg.v_dmg_pitch by the damage-blend renderers
 * (0x3003fbba, 0x30046729) and cleared by the effect reset (0x30034e13). This is the
 * classic Quake3/CoD cg.damageX.
 * Example: 30034b30   c7 05 14 af 48 30 00 00 00 00 MOV dword ptr [0x3048af14],0x0 | 30034c3f   d9 1d 14 af 48 30            FSTP float ptr [0x3048af14] | 30034e13   a3 14 af 48 30               MOV [0x3048af14],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048af18: current bobCycle phase in radians. */
/* Source: uo_cgame_mp_x86.dll 0x3048af1c (.data); refs=7 width=4; first=0x30034dec; owner=cg_addscalefade.
 * Example: 30034dec   89 15 1c af 48 30            MOV dword ptr [0x3048af1c],EDX | 3003fbb0   8b 0d 1c af 48 30            MOV ECX,dword ptr [0x3048af1c] | 3003fd50   8b 35 1c af 48 30            MOV ESI,dword ptr [0x3048af1c]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048af20..0x3048b000 (.data).
 * Unreferenced loader-zero view/weapon state in the original cg aggregate. */
/* Source: uo_cgame_mp_x86.dll 0x3048b000 (.data); refs=1 width=4; first=0x300465f4; owner=bg_playerstatetoentitystate.
 * Example: 300465f4   39 35 00 b0 48 30            CMP dword ptr [0x3048b000],ESI
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b004..0x3048b057 (.bss, zero-initialized).
 * The fxTest command state shared by CG_FxTest (0x3003f430) and the periodic
 * emitter (0x30042110): a 64-byte effect-name string, world origin, last emit
 * time, and interval. Q_strncpyz(..., 63) plus the explicit NUL store at +0x3f
 * proves that 0x3048b004 is char[64], not an effectDef_t payload. */
/* Source: uo_cgame_mp_x86.dll 0x3048b058..0x3048b063 (.data) — cg.viewKickVel,
 * the view-kick angular-velocity vec3 (.x@0x3048b058, .y@0x3048b05c, .z@0x3048b060).
 * CG_KickAngles (0x3003f9f0) iterates it as a 3-float array in lockstep with
 * cg.viewKickAngles (integrates a centering acceleration into each component,
 * zeroes a component on center/clamp). Init function (0x30034de6/de0/dda) zeroes
 * all three; 0x30042592/88/7e also zeroes them as a unit. Consolidates the three
 * uint32_t g_data_cg_addscalefade_3048b05{8,c}/3048b060 placeholders into one vec3.
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b064..0x3048b06f (.data) — cg.viewKickAngles,
 * the view-kick angular-offset vec3 (.x@0x3048b064, .y@0x3048b068, .z@0x3048b06c)
 * added to the view during first-person rendering. CG_KickAngles (0x3003f9f0)
 * integrates cg.viewKickVel into it, clamps each component to +/-10.0 deg, and
 * resets to 0 on a zero crossing. Other view code reads the components (FADD
 * [0x3048b064] at 0x300426f7, [0x3048b068] at 0x3004270a, [0x3048b06c] at
 * 0x3004271a). Consolidates the three uint32_t g_data_cg_addscalefade_3048b06{4,8,c}
 * placeholders into one vec3.
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b070..0x3048b07b (.data) — cg.adsViewErrorAngles,
 * the persistent ADS view-error (idle aim-wander) angular-offset vec3
 * (.x@0x3048b070, .y@0x3048b074, .z@0x3048b078). CG_UpdateAdsViewError (0x30036070)
 * steps .x and .y (FADD/FSTP [0x3048b070] at 0x30036180/0x3003618e, [0x3048b074] at
 * 0x3003619c/0x300361aa); the sway integrator at 0x30041746 writes .z. The view
 * builder at 0x300426ed adds this vec3 to cg.viewKickAngles (FLD [0x3048b070] +
 * [0x3048b064] at 0x300426ed/0x300426f7, and the parallel .y/.z at 0x30042704/
 * 0x30042714). Consolidates the three uint32_t g_data_*_3048b07{0,4,8} placeholders
 * into one vec3; the scriptent_moveaxis / g_moverpush owner labels were mechanical
 * first-touchers and are wrong.
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b07c..0x3048b0b8 (.data).
 * Five dormant vec3-sized lanes in the contiguous view-kick/ADS state block. */
/* Source: uo_cgame_mp_x86.dll 0x3048b0b8 (.data); refs=4 width=4; first=0x30019379; owner=cg_parseimpacteffects.
 * Example: 30019379   a1 b8 b0 48 30               MOV EAX,[0x3048b0b8] | 3004680f   d9 1d b8 b0 48 30            FSTP float ptr [0x3048b0b8] | 30046838   a3 b8 b0 48 30               MOV [0x3048b0b8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b0bc (.data); refs=4 width=4; first=0x30019373; owner=cg_parseimpacteffects.
 * Example: 30019373   8b 0d bc b0 48 30            MOV ECX,dword ptr [0x3048b0bc] | 30046822   d9 1d bc b0 48 30            FSTP float ptr [0x3048b0bc] | 3004683d   89 0d bc b0 48 30            MOV dword ptr [0x3048b0bc],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b0c0..0x3048b0cb (.data) — cg.adsViewOffset,
 * the ADS view-relative offset vec3 (.x@0x3048b0c0, .y@0x3048b0c4, .z@0x3048b0c8).
 * CG_CalculateWeaponPosition_SaveOffsetMovement (0x300451a0) writes it as one vec3 —
 * out[i] = (pos[i] - cg.refdef.vieworg[i]) * adsFraction — and both it and
 * 0x30046a00 zero all three dwords when ADS is inactive. Supersedes the three
 * prior uint32_t g_data_script_method_scriptbuiltin_setrig_3048b0c{0,4,8}
 * placeholders (one vec3, not three ints). Exact original cg field name not
 * fully proved.
 * Example: 300451d9   d9 1d c0 b0 48 30            FSTP float ptr [0x3048b0c0] | 30045206   c7 05 c0 b0 48 30 00 00 00 00 MOV dword ptr [0x3048b0c0],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b0cc (.data); refs=3 width=4; first=0x30034e22; owner=cg_addscalefade.
 * Example: 30034e22   a3 cc b0 48 30               MOV [0x3048b0cc],EAX | 30046734   8b 0d cc b0 48 30            MOV ECX,dword ptr [0x3048b0cc] | 30046876   a3 cc b0 48 30               MOV [0x3048b0cc],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b0d0 (.data); refs=3 width=4; first=0x30034e1d; owner=cg_addscalefade.
 * Example: 30034e1d   a3 d0 b0 48 30               MOV [0x3048b0d0],EAX | 30046747   8b 15 d0 b0 48 30            MOV EDX,dword ptr [0x3048b0d0] | 3004687f   89 0d d0 b0 48 30            MOV dword ptr [0x3048b0d0],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b0d4 (.data); refs=3 width=4; first=0x30034e18; owner=cg_addscalefade.
 * Example: 30034e18   a3 d4 b0 48 30               MOV [0x3048b0d4],EAX | 3004673e   a1 d4 b0 48 30               MOV EAX,[0x3048b0d4] | 30046889   89 15 d4 b0 48 30            MOV dword ptr [0x3048b0d4],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b0d8 (.data); refs=4 width=4; first=0x30034e31; owner=cg_addscalefade.
 * Example: 30034e31   a3 d8 b0 48 30               MOV [0x3048b0d8],EAX | 3004675a   8b 0d d8 b0 48 30            MOV ECX,dword ptr [0x3048b0d8] | 30046896   a3 d8 b0 48 30               MOV [0x3048b0d8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b0dc (.data); refs=3 width=4; first=0x30034e2c; owner=cg_addscalefade.
 * Example: 30034e2c   a3 dc b0 48 30               MOV [0x3048b0dc],EAX | 30046764   8b 15 dc b0 48 30            MOV EDX,dword ptr [0x3048b0dc] | 3004689b   89 0d dc b0 48 30            MOV dword ptr [0x3048b0dc],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b0d8..0x3048b0e3 (.data). */
/* cg.specialTagPlacement — supersedes the 13 mechanical
 * g_data_pm_beginreloadloop_3048b0{e4..110} scalars (the "pm_beginreloadloop" owner
 * was only the first toucher, not the subsystem). One fixed entity placement, laid
 * out as orientation_t across 0x3048b0e4..0x3048b113 (0x30 bytes):
 *   origin  @ 0x3048b0e4 (+0x00): 3001ff8e MOV EAX,[0x3048b0e4] / 3002ae05 reads;
 *                                 written at 300460d4/300460e1/300460bc.
 *   axis[0] @ 0x3048b0f0 (+0x0c): 0x3048b0f0/f4/f8.
 *   axis[1] @ 0x3048b0fc (+0x18): 0x3048b0fc/100/104.
 *   axis[2] @ 0x3048b108 (+0x24): 0x3048b108/10c/110.
 * Zero-initialized in the exported image; written as a unit by the tag/effect setup
 * around 0x300460b0.. and read as origin+axis by CG_GetDObjOrientation (0x3002adb0)
 * and 0x3001fec0. Provisional name by role. */
/* Source: uo_cgame_mp_x86.dll 0x3048b114 (.data); refs=5 width=4; first=0x3001bffb; owner=fire_lead.
 * Example: 3001bffb   a1 14 b1 48 30               MOV EAX,[0x3048b114] | 30034511   8b 0d 14 b1 48 30            MOV ECX,dword ptr [0x3048b114] | 30034d8c   89 15 14 b1 48 30            MOV dword ptr [0x3048b114],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b118..0x3048b52c (.data).
 * Loader-zero, unreferenced tail of the cg view/effect aggregate before the
 * separately proven camera-shake array. */
/* Source: uo_cgame_mp_x86.dll 0x3048b52c..0x3048b5bc (.data): the fixed 4-slot
 * camera-shake table, cg_shakeSource_t cg.shakeSources[4] (stride 0x24). This
 * supersedes the mechanical per-dword captures the exporter made inside the
 * array: 0x3048b52c (slot0.startMsec, MOV ECX,0x3048b52c / LEA EDI,[EDI*4+base]),
 * 0x3048b548/0x3048b56c/0x3048b590/0x3048b5b4 (slots 0..3 scaledAmplitude, the
 * FLD sources in the weakest-slot min scan). All-zero .data initializer. Written
 * by CG_StartShakeCamera (0x3001b420, REP MOVSD of a 0x24 stack copy), read by
 * CG_UpdateCameraShake (0x3001b390) and the aggregate walker (0x3001b550).
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5bc (.data); refs=5 width=4; first=0x3001b4ac.
 * cg.shakeSpinPhase — the random phase offset (radians) applied to the camera-shake
 * sway. NOT part of cg.shakeSources[4] (that array ends at 0x3048b5bc); the array's
 * end address is only used as the loop-end bound in CG_StartShakeCamera (CMP at
 * 0x3001b4ac). Proven float: CG_ShakeCamera (0x3001b550) FSTPs a fresh random phase
 * in [-PI, PI) here on frames with no active shake (0x3001b606) and FADDs it as the
 * phase argument of the three FSIN sway terms (0x3001b6a5/6d0/6fb). Type repaired
 * uint32_t->float; mechanical owner=script_method_scriptbuiltin_viewki rejected. */
/* Source: uo_cgame_mp_x86.dll 0x3048b5c0 (.data); refs=3 width=4; first=0x3001b5b1.
 * cg.shakeExternAmplitude — an externally-supplied shake amplitude (float) written by
 * 0x3001f901 (MOV [0x3048b5c0],EBP) and merged into the shake maximum by
 * CG_ShakeCamera: 0x3001b5b1 FLDs it and FCOMPs it against the running max of the
 * table's scaledAmplitude values, adopting it when larger.
 * Example: 3001b5b1   d9 05 c0 b5 48 30            FLD float ptr [0x3048b5c0] | 3001b5c2   8b 15 c0 b5 48 30            MOV EDX,dword ptr [0x3048b5c0] | 3001f901   89 2d c0 b5 48 30            MOV dword ptr [0x3048b5c0],EBP
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5c4 (.data); refs=1 width=4; first=0x30039597; owner=cg_drawsoundoverlay.
 * Example: 30039597   89 35 c4 b5 48 30            MOV dword ptr [0x3048b5c4],ESI
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5c8 (.data); refs=3 width=4; first=0x3001d391.
 * cg.hudSpinBaseTime — the spinning-HUD animation base time (float). Writers FSTP a
 * float here from atof of config string 11 (CG_NorthDirectionChanged 0x3001d391 and
 * 0x3002e350); the sole consumer CG_UpdateCompassOrientation FSUBs it (0x3001d3aa). */
/* Source: uo_cgame_mp_x86.dll 0x3048b5cc (.data); refs=5 width=4; first=0x3001d412; owner=pm_beginweaponchange.
 * Example: 3001d412   a1 cc b5 48 30               MOV EAX,[0x3048b5cc] | 3001d68a   d9 1d cc b5 48 30            FSTP float ptr [0x3048b5cc] | 3001d69b   89 2d cc b5 48 30            MOV dword ptr [0x3048b5cc],EBP
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5d0 (.data); refs=29 width=4; first=0x3001d481.
 * cg.hudSpinVel — angular velocity (float, deg/s) of the spinning HUD element
 * (angle = cg.hudSpinAngle at 0x3048b5cc). All 29 refs live in CG_UpdateCompassOrientation,
 * which integrates/damps/clamps it. Type repaired uint32_t->float (all x87).
 * Example: 3001d481   d9 05 d0 b5 48 30            FLD float ptr [0x3048b5d0] | 3001d49a   d9 05 d0 b5 48 30            FLD float ptr [0x3048b5d0] | 3001d514   d8 2d d0 b5 48 30            FSUBR float ptr [0x3048b5d0]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5d4 (.data); refs=10 width=4; first=0x300168c5; owner=cg_asset_parse.
 * Example: 300168c5   d8 25 d4 b5 48 30            FSUB float ptr [0x3048b5d4] | 30016942   d8 25 d4 b5 48 30            FSUB float ptr [0x3048b5d4] | 30016ee8   d8 25 d4 b5 48 30            FSUB float ptr [0x3048b5d4]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5d8 (.data); refs=18 width=4; first=0x3001b5a9; owner=item_slider_paint.
 * Example: 3001b5a9   81 ff d8 b5 48 30            CMP EDI,0x3048b5d8 | 3001d7ad   d9 05 d8 b5 48 30            FLD float ptr [0x3048b5d8] | 3001d7c6   d9 05 d8 b5 48 30            FLD float ptr [0x3048b5d8]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5dc (.data); refs=3 width=4; first=0x30016617; owner=cg_asset_parse.
 * Example: 30016617   89 91 dc b5 48 30            MOV dword ptr [ECX + 0x3048b5dc],EDX | 30016693   89 8f dc b5 48 30            MOV dword ptr [EDI + 0x3048b5dc],ECX | 300167f2   be dc b5 48 30               MOV ESI,0x3048b5dc
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5e0 (.data); refs=4 width=4; first=0x30016623; owner=cg_asset_parse.
 * Example: 30016623   89 91 e0 b5 48 30            MOV dword ptr [ECX + 0x3048b5e0],EDX | 3001674e   d9 9f e0 b5 48 30            FSTP float ptr [EDI + 0x3048b5e0] | 3001677b   89 97 e0 b5 48 30            MOV dword ptr [EDI + 0x3048b5e0],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5e4 (.data); refs=3 width=4; first=0x30016635; owner=cg_asset_parse.
 * Example: 30016635   89 91 e4 b5 48 30            MOV dword ptr [ECX + 0x3048b5e4],EDX | 3001675c   d9 9f e4 b5 48 30            FSTP float ptr [EDI + 0x3048b5e4] | 30016781   89 87 e4 b5 48 30            MOV dword ptr [EDI + 0x3048b5e4],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5e8 (.data); refs=3 width=4; first=0x3001663b; owner=cg_asset_parse.
 * Example: 3001663b   89 81 e8 b5 48 30            MOV dword ptr [ECX + 0x3048b5e8],EAX | 30016787   89 8f e8 b5 48 30            MOV dword ptr [EDI + 0x3048b5e8],ECX | 300167b0   d9 9f e8 b5 48 30            FSTP float ptr [EDI + 0x3048b5e8]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048b5ec (.data); refs=4 width=4; first=0x30016648; owner=cg_asset_parse.
 * Example: 30016648   39 81 ec b5 48 30            CMP dword ptr [ECX + 0x3048b5ec],EAX | 30016655   89 81 ec b5 48 30            MOV dword ptr [ECX + 0x3048b5ec],EAX | 300167cd   39 87 ec b5 48 30            CMP dword ptr [EDI + 0x3048b5ec],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048badc (.data); refs=3 width=4; first=0x30016cbb; owner=cg_drawcompasstanks.
 * Example: 30016cbb   89 91 dc ba 48 30            MOV dword ptr [ECX + 0x3048badc],EDX | 30016d38   89 87 dc ba 48 30            MOV dword ptr [EDI + 0x3048badc],EAX | 30016e37   bd dc ba 48 30               MOV EBP,0x3048badc
 */
/* Source: uo_cgame_mp_x86.dll 0x3048bae0 (.data); refs=5 width=4; first=0x30016bcd; owner=cg_asset_parse.
 * Example: 30016bcd   81 ff e0 ba 48 30            CMP EDI,0x3048bae0 | 30016cc7   89 91 e0 ba 48 30            MOV dword ptr [ECX + 0x3048bae0],EDX | 30016dbd   d9 9f e0 ba 48 30            FSTP float ptr [EDI + 0x3048bae0]
 */
/* Source: uo_cgame_mp_x86.dll 0x3048bae4 (.data); refs=3 width=4; first=0x30016cd3; owner=cg_drawcompasstanks.
 * Example: 30016cd3   89 91 e4 ba 48 30            MOV dword ptr [ECX + 0x3048bae4],EDX | 30016dcb   d9 9f e4 ba 48 30            FSTP float ptr [EDI + 0x3048bae4] | 30016df0   89 97 e4 ba 48 30            MOV dword ptr [EDI + 0x3048bae4],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048bae8 (.data); refs=4 width=4; first=0x30016cf0; owner=cg_drawcompasstanks.
 * Example: 30016cf0   89 81 e8 ba 48 30            MOV dword ptr [ECX + 0x3048bae8],EAX | 30016cfb   89 91 e8 ba 48 30            MOV dword ptr [ECX + 0x3048bae8],EDX | 30016df6   89 87 e8 ba 48 30            MOV dword ptr [EDI + 0x3048bae8],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048baec (.data); refs=1 width=4; first=0x30016ce2; owner=cg_drawcompasstanks.
 * Example: 30016ce2   89 91 ec ba 48 30            MOV dword ptr [ECX + 0x3048baec],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x3048bfdc (.data); refs=4 width=4; first=0x3001c468.
 * RESOLVED (on consume by CG_CalculateWeaponPosition_Sway, 0x30044c10): pointer to
 * the active shell-shock parameter record; its first field (+0x00) is the
 * shell-shock duration (ms) that the sway scaler divides the elapsed time by
 * (0x30044c3e MOV ECX,[0x3048bfdc]; 0x30044c4a MOV ECX,[ECX] -> duration). The
 * writer CG_DrawActiveFrame (0x300424e0) sets it either to the default params row
 * (0x30448624) or to an indexed entry of the shell-shock params table
 * (imul idx,0x7c; add 0x30448624). Grouped with cg.shellShockSwayStartTime /
 * cg.shellShockSwayDuration, which the same writer stores together. The mechanical
 * owner=g_getnonpvsfriendlyinfo label was only the first toucher, not the identity.
 * Example: 3004250d MOV [0x3048bfdc],EBX | 30044c4a MOV ECX,[ECX]. */
/* Source: uo_cgame_mp_x86.dll 0x3048bfe0 (.data); refs=5 width=4; first=0x300171ec.
 * RESOLVED (on consume by CG_CalculateWeaponPosition_Sway, 0x30044c10): the
 * shell-shock sway start time (signed ms). The sway scaler forms the eased
 * envelope's remaining = cg.shellShockSwayDuration - cg.time + cg.shellShockSwayStartTime
 * (0x30044c21..0x30044c34). Written together with the params pointer / duration by
 * CG_DrawActiveFrame (0x300424e0). Mechanical owner=cg_drawcompasstanks was only a
 * first toucher; retyped uint32->int32 for the signed time arithmetic.
 * Example: 30042513 MOV [0x3048bfe0],EAX | 30044c27 MOV ESI,[0x3048bfe0]. */
/* Source: uo_cgame_mp_x86.dll 0x3048bfe4 (.data); refs=3 width=4; first=0x3001c45d.
 * Active shellshock duration (signed ms). CG_CalculateWeaponPosition_Sway computes
 * startTime + duration - cg.time from this and cg.shellShockSwayStartTime. Written
 * together with the params pointer by CG_DrawActiveFrame (0x300424e0). Mechanical
 * owner=g_getnonpvsfriendlyinfo was only a first toucher; retyped uint32->int32.
 * Example: 3004253b MOV [0x3048bfe4],EDI | 30044c21 MOV EAX,[0x3048bfe4]. */
/* Source: uo_cgame_mp_x86.dll 0x3048bfe8 (.data); refs=5; first=0x3003c122.
 * Shellshock looping-sound end time (a signed millisecond timestamp; 0 = no
 * shellshock sound active). Mechanical uint32/owner=player_getmethod repaired: the
 * writer in CG_UpdateShellShockSound (0x3003c4ef) stores a computed future
 * cg.time-relative deadline (entity+0x64 - startTime + cg.time + duration), and
 * readers there compare cg.time against it (0x3003c4ac JGE) to decide whether the
 * sound has finished. CG_EndShellShockSound (0x3003c0f0) tests it for nonzero,
 * and when a sound is active registers "shellshock_end_abort" and plays it, then
 * clears this to 0. Retyped to int32_t for the signed time comparison. */
/* Source: uo_cgame_mp_x86.dll 0x3048bfec (.data). Shellshock mouse-sensitivity
 * scale. Retyped uint32 -> float: all accesses are x87 (FLD/FSTP/FCOMP), and
 * the writers store the float bit patterns 0x3f800000 (1.0f) and computed floats,
 * never integers. Raw .data byte value is 0; the neutral 1.0f is written at
 * runtime by CG_EndShellShock (0x3003c1d0) / CG_EndShellShockMouse (0x3003c170).
 * Renamed from mechanical g_data_pm_lightlandingforsurface_3048bfec (wrong
 * owner/width) on consume by CG_EndShellShock.
 * Example: 3003c1f5 MOV dword ptr [0x3048bfec],0x3f800000 (=1.0f) | 3003c559 mouse update writes the interpolated sensitivity.
 */
/* Source: uo_cgame_mp_x86.dll 0x3048bff0 (.data). Shellshock screen-blur amount,
 * component X. Retyped uint32 -> float (x87 FLD/FUCOMP accesses). Raw .data value
 * 0. Renamed from mechanical g_data_pm_jump_3048bff0 on consume by CG_EndShellShock.
 * Example: 3003b679 FLD float ptr [0x3048bff0] | 3003c20b MOV dword ptr [0x3048bff0],0x0 (=0.0f).
 */
/* Source: uo_cgame_mp_x86.dll 0x3048bff4 (.data). Shellshock screen-blur amount,
 * component Y. Retyped uint32 -> float (x87 FLD/FUCOMP accesses). Raw .data value
 * 0. Renamed from mechanical g_data_pm_jump_3048bff4 on consume by CG_EndShellShock.
 * Example: 3003b68e FLD float ptr [0x3048bff4] | 3003c215 MOV dword ptr [0x3048bff4],0x0 (=0.0f).
 */
/* Source: uo_cgame_mp_x86.dll 0x3048bff8 (.data); refs=3 width=4; first=0x3003b833.
 * cg.fadeOverlayActive: CG_DrawShellShockSavedScreenBlend's (0x3003b7e0) "drew overlay last frame"
 * latch; it is the only accessor of all 3 refs.
 * Example: 3003b833   a1 f8 bf 48 30               MOV EAX,[0x3048bff8] | 3003b858   a3 f8 bf 48 30               MOV [0x3048bff8],EAX | 3003b861   c7 05 f8 bf 48 30 00 00 00 00 MOV dword ptr [0x3048bff8],0x0
 */
/* Source: uo_cgame_mp_x86.dll 0x3048bffc (.data); width=4.
 * cg.shellShockStartTime: cg.time (ms) captured when "cg_shellshock" triggers.
 * Written by CG_ShellShock_f (0x30017572) and read by scene reader 0x30042160
 * (0x300424fd). */
/* Source: uo_cgame_mp_x86.dll 0x3048c000 (.data); width=4.
 * cg.shellShockDuration: shellshock duration (ms) for "cg_shellshock". Written
 * by CG_ShellShock_f (0x30017577) and read by scene reader 0x30042160
 * (0x30042502). */
/* Source: uo_cgame_mp_x86.dll 0x3048c004 (.data) — cg.adsViewErrorLatched, the
 * one-shot latch guarding the ADS view-error step in CG_UpdateAdsViewError
 * (0x30036070): the step runs only while this is 0, then sets it to 1 (0x30036110);
 * a frame that fails the scope/overlay gate clears it to 0 (0x300361b8), re-arming
 * the next activation. Also cleared by the cgame state reset at 0x30034e4e (MOV
 * [0x3048c004],EDX with EDX==0). Modeled int32 boolean; the owner=cg_addscalefade
 * label was the first toucher, not the identity.
 */
/* 0x3048c030 RESOLVED: cg_crosshairNoGun.string (+0x10 of the vmCvar at
 * 0x3048c020); no separate object exists at this address. See globals.h. */

/* Source: uo_cgame_mp_x86.dll 0x3048c14c (.data); refs=1 width=4; first=0x3002b370; owner=trap_syscall_3.
 * Example: 3002b370   a1 4c c1 48 30               MOV EAX,[0x3048c14c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3048c268 (.data); refs=2 width=4; first=0x3002ab1d; owner=pm_switchifempty.
 * Example: 3002ab1d   8b 0d 68 c2 48 30            MOV ECX,dword ptr [0x3048c268] | 30048a38   8b 15 68 c2 48 30            MOV EDX,dword ptr [0x3048c268]
 */
/* Repaired uint32_t->float: read as `float ptr` (moving-tracer width, mode B).
 * Zero-initialized in .bss (set at init by an unseen writer). */

/* Source: uo_cgame_mp_x86.dll 0x3048c388 (.data); refs=1 width=4; first=0x30048541; owner=veh_updateclient.
 * Example: 30048541   d9 05 88 c3 48 30            FLD float ptr [0x3048c388]
 */

/* Source: uo_cgame_mp_x86.dll 0x3048c458 (.data); refs=1 width=4; first=0x30048eda; owner=registeritem.
 * Example: 30048eda   8d ad 58 c4 48 30            LEA EBP,[EBP + 0x3048c458]
 */

/* Source: uo_cgame_mp_x86.dll 0x3048c4a8 (.data); refs=31 width=4; first=0x300167e5.
 * RESOLVED (role): cg_hudCompassSize.value — a float animation fraction, read-only in the
 * exported code (FLD/FMUL only). The tag/render family and weapon-select draws slide a
 * screen element with `(cg_hudCompassSize.value - 1.0f)*112.0f + rect.x` (0x30031cf1,
 * 0x30031db4, 0x30031ecc, 0x30031feb, 0x3002fe82) and FMUL by it as a scale elsewhere
 * (0x30016a7e, 0x3002f91b, 0x300302db). Set by the asset/init path (owner=cg_asset_parse,
 * its first toucher; no writer in the exported set). Exact CoD source name unproven.
 * Example: 300167e5   d9 05 a8 c4 48 30            FLD float ptr [0x3048c4a8] | 30016814   d9 05 a8 c4 48 30            FLD float ptr [0x3048c4a8] | 30016826   d9 05 a8 c4 48 30            FLD float ptr [0x3048c4a8]
 */

/* Source: uo_cgame_mp_x86.dll 0x3048c5cc (.data); refs=1 (0x3002cb21) width=4.
 * Sole consumer CG_PlaySoundAliasByName (0x3002ca80) loads this dword and passes it as
 * the final argument of cgame_syscall(CG_SUBTITLE, ...). Zero in the image; no .text
 * writer, so engine/externally-initialized. Provisional role name (was mechanical
 * g_data_script_addlistitem_3048c5cc; the script_addlistitem owner was a wrong
 * size-based guess rejected during CG_PlaySoundAliasByName reconstruction).
 * 3002cb21   8b 15 cc c5 48 30            MOV EDX,dword ptr [0x3048c5cc] */

/* 0x3048c6f8 is cg_entities[0].currentStatePos.trBase (+0x18), not a second global.
 * All five users multiply the entity index by 0x288 before adding this address,
 * proving the pointer is &cg_entities[index].currentStatePos.trBase. */
/* 0x3048c768 is the low byte of cg_entities[index].stateFilter (+0x88):
 * 30047ea4 indexes the array with the already-proven 0x288 centity stride. */
/* 0x3048c8c8 is cg_entities[0].currentValid (+0x1e8), not separate storage. Every
 * indexed use has the cg_entities 0x288-byte stride. */
/* Source: uo_cgame_mp_x86.dll 0x3052e6ec (.data); refs=1 width=4; first=0x30035a7e; owner=pmovesingle.
 * Example: 30035a7e   a1 ec e6 52 30               MOV EAX,[0x3052e6ec]
 */

/* Source: uo_cgame_mp_x86.dll 0x3052e808 (.data); refs=1 width=4; first=0x300187e9; owner=reached_binarymover.
 * Example: 300187e9   d8 2d 08 e8 52 30            FSUBR float ptr [0x3052e808]
 */

/* Source: uo_cgame_mp_x86.dll 0x3052e80c (.data); refs=2 width=4; owner=reached_binarymover.
 * cg_chatTime.integer — cvar-integer snapshot (ms a team-chat line stays visible).
 * CG_AddToTeamChat flushes the ring when <=0 (signed JLE); the team-info drawer
 * uses it as the fade window. */

/* Source: uo_cgame_mp_x86.dll 0x3052e8c8 (.data); refs=2 width=imm; first=0x3003c9fb; owner=debugdumpanims.
 * Example: 3003c9fb   3d c8 e8 52 30               CMP EAX,0x3052e8c8 | 3003d36b   3d c8 e8 52 30               CMP EAX,0x3052e8c8
 */

/* Source: uo_cgame_mp_x86.dll 0x3052ea4c (.data) — cg_hudDamageIconTime.integer:
 * the display lifetime (ms) copied into cg.damageDirIndicators[best].duration when
 * CG_DamageFeedback (0x30034c8c) registers a new damage-direction arrow. Read-only
 * here (refs=1); set elsewhere (config/tunable).
 * Example: 30034c8c   8b 0d 4c ea 52 30            MOV ECX,dword ptr [0x3052ea4c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3052ec8c (.data); refs=1 width=4; first=0x30048f2d; owner=registeritem.
 * Example: 30048f2d   8b 0d 8c ec 52 30            MOV ECX,dword ptr [0x3052ec8c]
 */
/* Source: uo_cgame_mp_x86.dll 0x3052ec8c. */

/* Source: uo_cgame_mp_x86.dll 0x3052efec (.data); refs=3 width=4; first=0x30003f6f; owner=bg_evaluatetrajectory.
 * Example: 30003f6f   83 3d ec ef 52 30 01         CMP dword ptr [0x3052efec],0x1 | 3000421f   83 3d ec ef 52 30 02         CMP dword ptr [0x3052efec],0x2 | 30034323   83 3d ec ef 52 30 05         CMP dword ptr [0x3052efec],0x5
 */
/* 0x3052efec: supersedes g_data_bg_evaluatetrajectory_3052efec */
/* Source: uo_cgame_mp_x86.dll 0x3052f10c (.data); refs=7 width=4; first=0x30035905; owner=pmovesingle.
 * Example: 30035905   a1 0c f1 52 30               MOV EAX,[0x3052f10c] | 30035b60   a1 0c f1 52 30               MOV EAX,[0x3052f10c] | 30035c14   a1 0c f1 52 30               MOV EAX,[0x3052f10c]
 */
/* 0x3052f10c: cgame developer/debug-print gate (see globals.h). */
/* Source: uo_cgame_mp_x86.dll 0x3052f34c (.data); refs=1 width=4; first=0x30035680.
 * Example: 30035680   a1 4c f3 52 30               MOV EAX,[0x3052f34c]
 * RESOLVED (behavioral): cg_predictItems.integer — cached integer value of the
 * cg_predictItems.integer cvar; CG_TouchItem (0x30035680) early-returns when it is 0. */

/* Source: uo_cgame_mp_x86.dll 0x3052f6ac (.data); refs=1 width=4; first=0x3001bd53; owner=pm_airmove (mislabel).
 * Example: 3001bd53   a1 ac f6 52 30               MOV EAX,[0x3052f6ac]
 * RESOLVED: cg_descriptiveText.integer — boolean enable gate for the spectator
 * follow-mode key-hint HUD; the sole consumer CG_DrawSpectatorMessage
 * (0x3001bd50) reads it as `if (!cg_descriptiveText.integer) return;`.
 */

/* Source: uo_cgame_mp_x86.dll 0x3052f7c8 (.data); refs=2 width=4; first=0x3003ffef; owner=bg_parseweaponinfospecificfieldtyp.
 * Example: 3003ffef   8b 0d c8 f7 52 30            MOV ECX,dword ptr [0x3052f7c8] | 30040352   d8 35 c8 f7 52 30            FDIV float ptr [0x3052f7c8]
 */
/* 0x3052f7c8; see globals.h. Base FOV degrees (cg_fov cvar mirror). */
/* Source: uo_cgame_mp_x86.dll 0x3052f8ec (.data); refs=2 width=4; first=0x3001b07c; owner=colorbytes3 (mechanical owner wrong).
 * Resolved on consume by Com_DPrintf (0x3002b470): developer-mode gate, the cached
 * integer of the Quake3 `developer` cvar. Both readers test it as a boolean and
 * skip developer-only work when zero. See globals.h for the full note.
 * Example: 3001b07c   8b 0d ec f8 52 30            MOV ECX,dword ptr [0x3052f8ec] | 3002b482   a1 ec f8 52 30               MOV EAX,[0x3052f8ec]
 */

/* Source: uo_cgame_mp_x86.dll 0x3052fb28 (.data); refs=1 width=4; first=0x30044e31; owner=setclientviewangle.
 * Example: 30044e31   d9 05 28 fb 52 30            FLD float ptr [0x3052fb28]
 */

/* Source: uo_cgame_mp_x86.dll 0x3052fc4c (.data); refs=1 width=4; first=0x3001a5ce.
 * Example: 3001a5ce   8b 15 4c fc 52 30            MOV EDX,dword ptr [0x3052fc4c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3052ffa8 (.data); refs=2 (0x3002cac7, 0x3002caf3) width=4.
 * Sole consumer CG_PlaySoundAliasByName (0x3002ca80) reads it with FLD float ptr and
 * scales by 1000.0f into a millisecond time. Retyped uint32_t -> float to match the
 * float access. Zero in the image; no .text writer, so engine/externally-set.
 * Provisional role name (was mechanical g_data_script_addlistitem_3052ffa8; the
 * script_addlistitem owner was a wrong size-based guess).
 * 3002cac7   d9 05 a8 ff 52 30            FLD float ptr [0x3052ffa8] */

/* Source: uo_cgame_mp_x86.dll 0x305300cc (.data); refs=4 width=4; first=0x30019bd0; owner=pm_viewheighttablelerp.
 * Example: 30019bd0   a1 cc 00 53 30               MOV EAX,[0x305300cc] | 30019eb2   a1 cc 00 53 30               MOV EAX,[0x305300cc] | 3001fb3f   39 2d cc 00 53 30            CMP dword ptr [0x305300cc],EBP
 */

/* Source: uo_cgame_mp_x86.dll 0x305301ec (.data); refs=3 width=4; first=0x300303b2; owner=pm_footsteps.
 * Example: 300303b2   a1 ec 01 53 30               MOV EAX,[0x305301ec] | 3003044b   a1 ec 01 53 30               MOV EAX,[0x305301ec] | 30030475   a1 ec 01 53 30               MOV EAX,[0x305301ec]
 */
/* 0x305301ec */
/* Source: uo_cgame_mp_x86.dll 0x30530308 (.data); refs=1 width=4; first=0x3003f798; owner=CG_OffsetThirdPersonView.
 * Example: 3003f798   d8 25 08 03 53 30            FSUB float ptr [0x30530308]
 */

/* Source: uo_cgame_mp_x86.dll 0x30530428 (.data); refs=1 width=4; first=0x30044eb5; owner=setclientviewangle.
 * Example: 30044eb5   d9 05 28 04 53 30            FLD float ptr [0x30530428]
 */

/* Source: uo_cgame_mp_x86.dll 0x30530668 (.data); refs=3 width=4; first=0x3002ab23; owner=pm_switchifempty.
 * Example: 3002ab23   d9 05 68 06 53 30            FLD float ptr [0x30530668] | 300482f1   8b 0d 68 06 53 30            MOV ECX,dword ptr [0x30530668] | 30048a3e   d9 05 68 06 53 30            FLD float ptr [0x30530668]
 */
/* Repaired uint32_t->float: read as `float ptr` (moving-tracer length, mode B).
 * Zero-initialized in .bss (set at init by an unseen writer). */

/* 0x30538600 is cg_trapStringBuffer1[256] (defined near the top of this file);
 * the mechanical uint32_t alias for this address was removed as a duplicate. */
/* 0x30538700 is cg_trapStringB[0], passed by address at 0x30031a28; the
 * mechanical bg_playanimname dword alias was a false first-touch name. */
/* Source: uo_cgame_mp_x86.dll 0x3053880c (.data); refs=1 width=4; read-only dev-print
 * gate for PM_Weapon_PrintWeaponState. See globals.h.
 * Example: 3001479f   a1 0c 88 53 30               MOV EAX,[0x3053880c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3053892c (.data); refs=1 width=4; read-only dev-print
 * gate for PM_Weapon_PrintWeaponAnim. See globals.h.
 * Example: 300147ba   a1 2c 89 53 30               MOV EAX,[0x3053892c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30538a48 (.data): bg_bobMax.value. Its registered cvar
 * name is the literal "bg_bobMax.value" at 0x30078be4; the value is consumed as a float
 * maximum-amplitude argument by both view bob-factor calls at 0x3003fd64/0x3003fd85. */

/* Source: uo_cgame_mp_x86.dll 0x30538b68 (.data); refs=5 width=4; first=0x30014ddf; owner=vector5add.
 * bg_bobAmplitudeProne.value — prone-stance bob amplitude scale (see globals.h). Retyped
 * to float, superseding the mechanical uint32_t. Zero-initialized in .data; set at
 * runtime. Consumed by BG_GetVerticalBobFactor (0x30014dd0) and the bob family.
 */

/* Source: uo_cgame_mp_x86.dll 0x30538c88 (.data); refs=5 width=4; first=0x30014def; owner=vector5add.
 * bg_bobAmplitudeDucked.value — crouched-stance bob amplitude scale (see globals.h).
 */

/* Source: uo_cgame_mp_x86.dll 0x30538da8 (.data); refs=5 width=4; first=0x30014df7; owner=vector5add.
 * bg_bobAmplitudeStanding.value — standing (default) stance bob amplitude scale (see globals.h).
 */

/* Source: uo_cgame_mp_x86.dll 0x30538ecc (.data); refs=1 width=4; first=0x3000ffe5; owner=pm_setmovementdir.
 * Example: 3000ffe5   a1 cc 8e 53 30               MOV EAX,[0x30538ecc]
 */

/* Source: uo_cgame_mp_x86.dll 0x30538fec (.data); refs=1 width=4; first=0x3000cde9; owner=veh_findvaliddismountspot.
 * Example: 3000cde9   db 05 ec 8f 53 30            FILD dword ptr [0x30538fec]
 */

/* Source: uo_cgame_mp_x86.dll 0x3053910c (.data). bg_foliagesnd_minspeed.integer — horizontal-speed
 * floor (units/s, signed int) below which PM_FoliageSounds (0x3000c110) plays no foliage
 * sound and above which it interpolates the sound interval. Never written in this DLL
 * (cvar/config owned). See globals.h.
 * Example: 3000c110   db 05 0c 91 53 30            FILD dword ptr [0x3053910c] | 3000c155   a1 0c 91 53 30               MOV EAX,[0x3053910c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3053922c (.data). bg_viewheight_prone.integer — prone-stance
 * muzzle view height; sole reader CG_CalcMuzzlePoint (FILD [0x3053922c]). See globals.h. */

/* Source: uo_cgame_mp_x86.dll 0x3053934c (.data). bg_foliagesnd_fastinterval.integer — foliage-sound
 * repeat interval (ms, signed int) at/above the speed ceiling; upper end of the
 * speed->interval lerp in PM_FoliageSounds (0x3000c110). Never written in this DLL
 * (cvar/config owned). See globals.h.
 * Example: 3000c185   a1 4c 93 53 30               MOV EAX,[0x3053934c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30539468 (.data). Upper endpoint of the
 * PM_CrashLand fall-height-to-damage envelope. */

/* Source: uo_cgame_mp_x86.dll 0x30539748 (.data); refs=2 width=4; first=0x3000cd60; owner=veh_findvaliddismountspot.
 * Example: 3000cd60   d9 05 48 97 53 30            FLD float ptr [0x30539748] | 3000cd8c   d8 25 48 97 53 30            FSUB float ptr [0x30539748]
 */

/* Source: uo_cgame_mp_x86.dll 0x3053974c (.data); refs=1 width=4; first=0x3000cdce; owner=veh_findvaliddismountspot.
 * Example: 3000cdce   db 05 4c 97 53 30            FILD dword ptr [0x3053974c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30539850 (.data); refs=186 width=4; first=0x3000829c.
 * pm: pointer to the current BG animation player-DObj context. The
 * mechanical owner=bg_getweaponindexforname label was only the first touching
 * function and is NOT the identity; the writers at 0x3000e050/0x3000e740 install
 * this pointer while preparing a player's animation state. Zero-initialized
 * (installed at runtime).
 * Example: 3000829c   8b 0d 50 98 53 30            MOV ECX,dword ptr [0x30539850] | 300082c8   a1 50 98 53 30               MOV EAX,[0x30539850] | 30008312   a1 50 98 53 30               MOV EAX,[0x30539850]
 */
/* pm is defined in the bg_pmove unit (units/bg_pmove.c). */
/* Source: uo_cgame_mp_x86.dll 0x3053986c (.data). bg_foliagesnd_resetinterval.integer — quiet-time delay
 * (ms, signed int) added to playerState_t::foliageSoundTime (+0x38) on the below-floor
 * path of PM_FoliageSounds (0x3000c110) before the foliage timer is reset to 0. Never
 * written in this DLL (cvar/config owned). See globals.h.
 * Example: 3000c135   8b 3d 6c 98 53 30            MOV EDI,dword ptr [0x3053986c]
 */

/* Source: uo_cgame_mp_x86.dll 0x3053998c (.data). bg_foliagesnd_slowinterval.integer — foliage-sound
 * repeat interval (ms, signed int) at the speed floor; base of the speed->interval lerp in
 * PM_FoliageSounds (0x3000c110). Never written in this DLL (cvar/config owned). See globals.h.
 * Example: 3000c18d   2b 05 8c 99 53 30            SUB EAX,dword ptr [0x3053998c] | 3000c19d   da 05 8c 99 53 30            FIADD dword ptr [0x3053998c]
 */

/* Source: uo_cgame_mp_x86.dll 0x30539aac (.data). bg_viewheight_standing.integer — default/standing
 * stance view height; read by CG_CalcMuzzlePoint (fallthrough FILD) and PM_VerifyPronePosition.
 * See globals.h. */

/* Source: uo_cgame_mp_x86.dll 0x30539bc8 (.data). Lower endpoint of the
 * PM_CrashLand fall-height-to-damage envelope. */

/* Source: uo_cgame_mp_x86.dll 0x30539cec (.data); refs=3 width=4; first=0x3000cb14; owner=veh_findvaliddismountspot.
 * Example: 3000cb14   8b 3d ec 9c 53 30            MOV EDI,dword ptr [0x30539cec] | 3000cb4e   db 05 ec 9c 53 30            FILD dword ptr [0x30539cec] | 3000cbd3   db 05 ec 9c 53 30            FILD dword ptr [0x30539cec]
 */

/* Source: uo_cgame_mp_x86.dll 0x30539e0c (.data). bg_viewheight_crouched.integer — crouch-stance muzzle
 * view height; sole reader CG_CalcMuzzlePoint (FILD [0x30539e0c]). See globals.h. */

/* Source: uo_cgame_mp_x86.dll 0x30539f2c (.data). bg_foliagesnd_maxspeed.integer — horizontal-speed
 * ceiling (units/s, signed int) of the speed->interval interpolation in PM_FoliageSounds
 * (0x3000c110); the speed fraction is clamped to 1.0 at this ceiling. Never written in this
 * DLL (cvar/config owned). See globals.h.
 * Example: 3000c160   8b 15 2c 9f 53 30            MOV EDX,dword ptr [0x30539f2c]
 */

/* 0x3053a484 is NOT a distinct global: it is bgs.animationTable.entries[0] + 0x44
 * (bg_static_animation_t.moveSpeed of entry 0). The lone reference at 0x30004230,
 * `MOV ECX,[EAX + 0x3053a484]` with EAX = animIndex*0x5c, is
 * bgs.animationTable.entries[animIndex].moveSpeed. The former mechanical
 * g_data_launchitem_3053a484 storage aliased into the bgs.animationTable.entries[] array above
 * (two symbols owning one address); removed. Consumers index bgs.animationTable.entries[]. */
/* 0x3053a490 / 0x3053a494 are NOT distinct globals: they are bgs.animationTable.entries[0] + 0x50
 * / +0x54 (bg_static_animation_t.flags / .stateFlags of entry 0), consumed by
 * BG_AnimPlayerConditions (0x30004860) as bgs.animationTable.entries[animNum].flags/.stateFlags.
 * The former mechanical g_data_bg_getminspreadforweapon_3053a490 / g_data_fire_grenade_3053a494
 * storage aliased into the bgs.animationTable.entries[] array above (two symbols owning one
 * address); removed. Consumers index bgs.animationTable.entries[]. */
/* Source: uo_cgame_mp_x86.dll 0x305e1f0c (.data); refs=4 width=2/4; first=0x30003eff; owner=bg_evaluatetrajectory.
 * Example: 30003eff   0f b7 15 0c 1f 5e 30         MOVZX EDX,word ptr [0x305e1f0c] | 30003fce   0f b7 15 0c 1f 5e 30         MOVZX EDX,word ptr [0x305e1f0c] | 30005c26   a3 0c 1f 5e 30               MOV [0x305e1f0c],EAX
 */
/* Source: uo_cgame_mp_x86.dll 0x305e1f10 (.data); refs=4 width=2/4; first=0x30003f3e; owner=bg_evaluatetrajectory.
 * Example: 30003f3e   0f b7 0d 10 1f 5e 30         MOVZX ECX,word ptr [0x305e1f10] | 30004012   0f b7 05 10 1f 5e 30         MOVZX EAX,word ptr [0x305e1f10] | 30005c2b   89 0d 10 1f 5e 30            MOV dword ptr [0x305e1f10],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x305e1f14 (.data); refs=2 width=2/4; first=0x30005c31; owner=vectorlength (mislabeled; superseded).
 * A copy of bgs.turningAnimHandle (0x305e1f30), written as a full int32 by
 * BG_FindAnimTrees (0x30005be0) alongside the torso/legs resolved
 * copies (0x305e1f0c/0x305e1f10). Read back as a 16-bit bone index
 * (MOVZX word) at 0x30034945.
 * Example: 30005c31   89 15 14 1f 5e 30            MOV dword ptr [0x305e1f14],EDX | 30034945   0f b7 0d 14 1f 5e 30         MOVZX ECX,word ptr [0x305e1f14]
 */
/* Source: uo_cgame_mp_x86.dll 0x305e1f20 (.data); the loaded master "multiplayer"
 * anim tree. Written by the loader-setup function (0x30005be0) and read back by
 * BG_LoadAnimTreeInstances (0x30005c40) as the source tree for the per-entity
 * instances it creates. See bgs.multiplayerAnimTree in globals.h. Renamed from the
 * mechanical g_data_vectorlength_* (owner label was a first-touch artifact).
 */
/* Source: uo_cgame_mp_x86.dll 0x305e1f24 (.data); refs=3 width=2/4; first=0x30003dd9; owner=bg_evaluatetrajectory (mislabeled; superseded).
 * Bone index for "root"; filled by BG_FindAnims (0x30005b50).
 * Example: 30003dd9   a1 24 1f 5e 30               MOV EAX,[0x305e1f24] | 30005b50   68 24 1f 5e 30               PUSH 0x305e1f24 | 300348a9   0f b7 0d 24 1f 5e 30         MOVZX ECX,word ptr [0x305e1f24]
 */
/* Source: uo_cgame_mp_x86.dll 0x305e1f28 (.data); refs=2 width=4; first=0x30005b65; owner=pm_getjumpfactor (mislabeled; superseded).
 * Bone index for "torso".
 * Example: 30005b65   68 28 1f 5e 30               PUSH 0x305e1f28 | 30005c09   a1 28 1f 5e 30               MOV EAX,[0x305e1f28]
 */
/* Source: uo_cgame_mp_x86.dll 0x305e1f2c (.data); refs=2 width=4; first=0x30005b7a; owner=pm_getjumpfactor (mislabeled; superseded).
 * Bone index for "legs".
 * Example: 30005b7a   68 2c 1f 5e 30               PUSH 0x305e1f2c | 30005c0e   8b 0d 2c 1f 5e 30            MOV ECX,dword ptr [0x305e1f2c]
 */
/* Source: uo_cgame_mp_x86.dll 0x305e1f30 (.data); refs=2 width=4; first=0x30005b8f; owner=pm_getjumpfactor (mislabeled; superseded).
 * Bone index for "turning".
 * Example: 30005b8f   68 30 1f 5e 30               PUSH 0x305e1f30 | 30005c14   8b 15 30 1f 5e 30            MOV EDX,dword ptr [0x305e1f30]
 */
/* Source: uo_cgame_mp_x86.dll 0x305e1f34 (.data); refs=40 width=4; first=0x30002f55; owner=clearregistereditems.
 * RESOLVED IDENTITY: this address is the base of bgs.clientinfo — the per-client
 * BG animation / player-state array, element type clientInfo_t (a dedicated
 * exactly-0x4d0-byte element; NOT the oversized playerState_t — see globals.h),
 * stride 0x4d0. Proven by BG_EvaluateConditions (0x30002ee0) and
 * CG_DrawPlayerLocation (0x30031280), both indexing `0x305e1f34 + clientNum*0x4d0`;
 * element 0's conditionWords sub-block (+0x468) is bgs.clientinfo[0].conditionWords[0] at
 * 0x305e239c, confirming they are one array. The mechanical "clearregistereditems"
 * owner label is the exporter's wrong first-toucher and is superseded here.
 * Example: 30002f55   8d b1 34 1f 5e 30            LEA ESI,[ECX + 0x305e1f34] | 300032c0   8d b6 34 1f 5e 30            LEA ESI,[ESI + 0x305e1f34] | 30016582   8b 90 34 1f 5e 30            MOV EDX,dword ptr [EAX + 0x305e1f34]
 *
 * Outer extent (MAX_CLIENTS) is not proven by these consumers; storage sized to the
 * standard MP client count (64) as a provisional bound, mirroring per-client conditionWords.
 * CONSOLIDATION THREAD: the later g_data_* fragments at 0x305e1f40.. are interior
 * columns of element 0 of THIS array and should be folded in once their consumers are
 * reconstructed.
 */
/* 0x305e1f60 was the mechanical fragment for an interior column of bgs.clientinfo[]
 * element 0 (element base 0x305e1f34, so 0x305e1f60 == +0x2c). It is now the per-client
 * clientInfo_t.team field (see globals.h), owned by bgs.clientinfo[] storage
 * below; the standalone g_data_cg_asset_parse_305e1f60 definition is removed to avoid two
 * symbols aliasing the same storage. */
/* 0x305e2334 / 0x305e2338 are interior columns of bgs.clientinfo[] element 0
 * (element base 0x305e1f34): 0x305e2334 == +0x400 (gunHandLeft), 0x305e2338 ==
 * +0x404 (dobjNeedsUpdate). They are folded into clientInfo_t and backed by the
 * bgs.clientinfo[64] storage above; the mechanical
 * g_data_pm_beginaimdownsight_305e2334/_305e2338 definitions are removed here to
 * avoid two symbols aliasing the same storage. Consumer:
 * CG_ProcessClientNoteTracks (0x3001f760). */
/* Source: uo_cgame_mp_x86.dll 0x305e239c (.data); refs=12 width=4; first=0x300034b4; owner=bg_loadanimtreeinstances.
 * RESOLVED IDENTITY: this address is
 * bgs.clientinfo[0].conditionWords[0][0], an interior member of
 * the per-client player-animation array.
 * Example: 300034b4   c7 80 9c 23 5e 30 ... MOV dword ptr [EAX + 0x305e239c],0x0 | 300034e9   89 0c c5 9c 23 5e 30   MOV dword ptr [EAX*0x8 + 0x305e239c],ECX
 *
 * The inner dimension is BG_ANIM_MAX_CONDITIONS (11), proven by the 0x58-byte
 * +0x468..+0x4bf member extent and the matching script-condition count. The
 * machine's multiplier 154 is the 0x4d0-byte outer player-record stride measured
 * in 8-byte condition entries (0x4d0 / 8), not an inner array bound. The outer
 * storage is provisionally sized to the standard MP client count (64).
 * CONSOLIDATION THREAD: the later g_data_* fragments at 0x305e23a4.. (owners
 * cg_registersounds/turret_think/fire_grenade) are columns of THIS array and
 * should be folded in once their consumers are reconstructed.
 */
/* 0x305e23c4 / 0x305e23c8 are interior columns of bgs.clientinfo[] element 0
 * (element base 0x305e1f34): 0x305e23c4 == +0x490, 0x305e23c8 == +0x494. They are
 * folded into clientInfo_t.conditionWords[ANIM_COND_MOVETYPE][2] and backed by the
 * bgs.clientinfo[64] storage above; the mechanical g_data_turret_think_305e23c4/
 * _305e23c8 definitions are removed here to avoid two symbols aliasing the same
 * storage. Consumers: BG_AnimScriptAnimation (0x300031d0), anim-slot writer (0x30004c7a). */
/* 0x305e23f8 is bgs.clientinfo[0].animTree (+0x4c4), not a
 * separately allocated array. BG_LoadAnimTreeInstances walks that field with the
 * containing clientInfo_t stride. */



/* cg_cvarTable-proven vmCvar_t objects consolidated from field-only globals. */

