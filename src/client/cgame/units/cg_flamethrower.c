/* Retail cgame cg_flamethrower translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
/* Source: uo_cgame_mp_x86.dll 0x30134ce8 (.data); refs=4 width=4; first=0x30025571; owner=hudelem_destroyall.
 * Resolved from the machine code to a heap-buffer base POINTER (not a scalar):
 * the reader at 0x30025571 loads it into EBP and immediately uses it as the
 * REP STOS destination base to zero 0xa8000 dwords (MOV EDI,EBP; MOV ECX,0xa8000;
 * REP STOSD), i.e. it is the base address of a large client data buffer; the
 * writer at 0x300279f3 stores an allocator result into it; the shutdown/reset
 * path at 0x3002e3c0 passes it to cgame trap 0xc1 (release) and then nulls it.
 * Widened from the mechanical uint32_t to a typed pointer at its canonical home.
 * RESOLVED: this is the flame-chunk pool base. The 0x30025570 init
 * (CG_ClearFlameChunks) and 0x300279d0 allocator (CG_InitFlameChunks) have now
 * been reconstructed: the allocator requests FLAME_CHUNK_COUNT*FLAME_CHUNK_SIZE
 * == 0x2a0000 bytes via cgame trap 0xc0 and stores the block here; the init
 * clears it and threads 0x2000 flame-chunk nodes of 0x150 bytes into the free
 * list. Retyped from void* to flameChunk_t*.
 * Example: 30025571   8b 2d e8 4c 13 30            MOV EBP,dword ptr [0x30134ce8] | 300279f3   a3 e8 4c 13 30               MOV [0x30134ce8],EAX | 3002e3c0   8b 0d e8 4c 13 30            MOV ECX,dword ptr [0x30134ce8]
 */
flameChunk_t *cg_flameChunks = NULL;
/* Source: uo_cgame_mp_x86.dll 0x30134cec (.data); refs=1 width=4; first=0x300255ee; owner=hudelem_destroyall.
 * Example: 300255ee   c7 05 ec 4c 13 30 01 00 00 00 MOV dword ptr [0x30134cec],0x1
 */
/* RESOLVED: flame-chunk-system initialized flag, set to 1 by CG_ClearFlameChunks
 * (0x300255ee). See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x30134cec. */
qboolean cg_flameChunksInited = qfalse;
/* Source: uo_cgame_mp_x86.dll 0x30134cf0 (.data) — cg_lastFlameChunkProcessed (see
 * globals.h). refs=1; only writer is CG_MoveFlameChunk (0x300265af). */
flameChunk_t *cg_lastFlameChunkProcessed = NULL;
/* Source: uo_cgame_mp_x86.dll 0x30134cf4 (.data); refs=1 width=4; first=0x30027d42; owner=cg_fireflamechunks.
 * Example: 30027d42   a1 f4 4c 13 30               MOV EAX,[0x30134cf4]
 */
int32_t cg_fireFlameChunksCvarsRegistered = 0;
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x300a84f8..0x300a8503 (.data) — cg_flameSpriteSrcRight vec3.
 * Written by CG_AddFlameChunks (0x30027dbd/dc7/dd3) = cg.refdef.viewaxis[1]; read by
 * CG_AddFlameSpriteToScene (0x30026de7/ded/df2). Retyped from three uint32_t placeholders. */
#define cg_flameSpriteSrcRight cg_flameSpriteSrcRightState
static vec3_t cg_flameSpriteSrcRightState;
/* Source: uo_cgame_mp_x86.dll 0x300a8508 (.data); refs=3 width=4; first=0x30027119; owner=cg_addflamespritetoscene.
 * Example: 30027119   8b 04 8d 08 85 0a 30         MOV EAX,dword ptr [ECX*0x4 + 0x300a8508] | 3002723d   8b 14 b5 08 85 0a 30         MOV EDX,dword ptr [ESI*0x4 + 0x300a8508] | 30027a24   89 04 9d 08 85 0a 30         MOV dword ptr [EBX*0x4 + 0x300a8508],EAX
 * Retyped to the flamethrower-fire material handle table cg_flameFireMaterials[43]
 * (0x300a8508..0x300a85b4, 43 dwords). Filled at runtime by CG_InitFlameChunks; the
 * mechanical export only carved the leading dword, the rest of the .data span is
 * zero-initialized and not separately exported. */
#define cg_flameFireMaterials cg_flameFireMaterials4
static qhandle_t cg_flameFireMaterials4[43];
/* Source: uo_cgame_mp_x86.dll 0x300a85b4 (.data); refs=5 width=4; first=0x30025592; owner=hudelem_destroyall.
 * Example: 30025592   89 2d b4 85 0a 30            MOV dword ptr [0x300a85b4],EBP | 30025600   a1 b4 85 0a 30               MOV EAX,[0x300a85b4] | 30025624   89 3d b4 85 0a 30            MOV dword ptr [0x300a85b4],EDI
 */
/* RESOLVED: head of the flame-chunk free list (see globals.h). */
/* Source: uo_cgame_mp_x86.dll 0x300a85b4. */
#define cg_freeFlameChunks freeFlameChunks3
static flameChunk_t *freeFlameChunks3;
/* Source: uo_cgame_mp_x86.dll 0x300a85b8..0x300a85e7 (.data) — cg_flameDamageTrace, the
 * module-static 48-byte flame-damage-source trace record. Supersedes the ten mechanical
 * dword aliases the exporter carved out of this one object
 * (0x300a85b8/bc/c0/c4/c8/cc/d0/d4/e0/e7), all mis-labeled
 * owner=cg_playerturretpositionandblend (the mis-sized first-touching function). Filled by
 * CG_FlamethrowerTrace and consumed by CG_MoveFlameChunk (0x30025da0). Zero-init. */
#define cg_flameDamageTrace cg_flameDamageTrace3
static trace_t cg_flameDamageTrace3;
/* Source: uo_cgame_mp_x86.dll 0x300a85e8..0x300a86f8 (.data) — r_fullscreen
 * vmCvar mirror. Its address is passed to cvar register/update traps; the read at
 * 0x300a85f4 is its .integer field at +0x0c. */
#define cg_rFullscreenCvar g_cg_rFullscreenCvar
static vmCvar_t g_cg_rFullscreenCvar;
/* Source: uo_cgame_mp_x86.dll 0x300a86f8 (.data); refs=2 width=4; first=0x30027a54; owner=bg_finditem.
 * Example: 30027a54   89 04 9d f8 86 0a 30         MOV dword ptr [EBX*0x4 + 0x300a86f8],EAX | 30028e5f   8b 0c 85 f8 86 0a 30         MOV ECX,dword ptr [EAX*0x4 + 0x300a86f8]
 * Retyped to the flame-smoke material handle table cg_flameSmokeMaterials[6]
 * (0x300a86f8..0x300a8710, 6 dwords). Filled by CG_InitFlameChunks. */
static qhandle_t cg_flameSmokeMaterials[6];
/* Source: uo_cgame_mp_x86.dll 0x300a8710 (.data); refs=2 width=4; first=0x3002666f.
 * cg_flameDamageBestPosTime — the cg_flameTime stamp at which cg_flameDamageBestPos was
 * last recorded (see globals.h). RESOLVED from CG_FlameDamage (0x300265c0). The
 * mechanical owner=item_listbox_overlb was the first-touching function, not the identity.
 * Example: 3002666f CMP EBX,[0x300a8710] | 300266b0 MOV [0x300a8710],EBX */
#define cg_flameDamageBestPosTime cg_flameDamageBestPosTime7
static int32_t cg_flameDamageBestPosTime7;
/* Source: uo_cgame_mp_x86.dll 0x300a8718..0x300ab718 (.data).
 * cg_flameSoundLoops[1024] — flame sound-loop envelope table, stride 12 bytes.
 * Supersedes the three mechanical dword aliases (0x300a8718/871c/8720) the exporter
 * carved out of slot[0]. Every access strides it by 12 (index*3 dwords): the
 * "g_radiusdamage" owner FLD/FADD/FSTPs envA at [ECX*4 + 0x300a8718]
 * (0x30027405/748d/7494); CG_UpdateFlamethrowerSounds strides envA/envB/frameOwner by
 * flameChunk_t.field_34 and walks all 1024 in its decay pass. See cgFlameSoundLoop_t
 * in client_recovered.h. */
#define cg_flameSoundLoops g_cg_flameSoundLoops
static struct cgFlameSoundLoop_s g_cg_flameSoundLoops[1024];
/* Source: uo_cgame_mp_x86.dll 0x300ab718 (.data); refs=46 width=4; first=0x30023d10.
 * RESOLVED: cg_flameTime — the flame subsystem's per-frame time base, computed as
 * round(2 * cg.time) by CG_UpdateFlameTime (0x30023af0) and inlined at the head of
 * CG_AddFlameToScene (0x300272b0) and CG_AddFlameSpriteToScene (0x300268e0), and written
 * as `(uint32_t)flameTime` by CG_UpdateFlamethrowerSounds (0x30029210). Read via FILD as
 * an int timestamp by the flame chunk clock consumers (and by the per-frame chunk
 * driver CG_FlameAdjustSpeed, which shares this flame clock). The mechanical owner
 * label "cg_playadsanim" was the first-touching function, not the identity. */
#define cg_flameTime s_cg_flameTime
static int32_t s_cg_flameTime;
/* Source: uo_cgame_mp_x86.dll 0x300ab71c (.data); refs=5 width=4; first=0x30026dcc; owner=cg_addflamespritetoscene.
 * Example: 30026dcc   bb 1c b7 0a 30               MOV EBX,0x300ab71c | 30026e1a   89 15 1c b7 0a 30            MOV dword ptr [0x300ab71c],EDX | 30026e41   d9 05 1c b7 0a 30            FLD float ptr [0x300ab71c]
 */
#define cg_flameSpriteUp cg_flameSpriteUp8
static vec3_t cg_flameSpriteUp8;
/* Source: uo_cgame_mp_x86.dll 0x300ab720 (.data); refs=4 width=4; first=0x30026e20; owner=cg_addflamespritetoscene.
 * Example: 30026e20   a3 20 b7 0a 30               MOV [0x300ab720],EAX | 30026e73   d9 05 20 b7 0a 30            FLD float ptr [0x300ab720] | 30026ef1   d8 0d 20 b7 0a 30            FMUL float ptr [0x300ab720]
 */
/* Source: uo_cgame_mp_x86.dll 0x300ab724 (.data); refs=4 width=4; first=0x30026e25; owner=cg_addflamespritetoscene.
 * Example: 30026e25   89 0d 24 b7 0a 30            MOV dword ptr [0x300ab724],ECX | 30026e7f   d9 05 24 b7 0a 30            FLD float ptr [0x300ab724] | 30026efd   d8 0d 24 b7 0a 30            FMUL float ptr [0x300ab724]
 */
/* Source: uo_cgame_mp_x86.dll 0x300ab728 (.data); refs=6 width=4; first=0x30025598; owner=hudelem_destroyall.
 * Example: 30025598   89 3d 28 b7 0a 30            MOV dword ptr [0x300ab728],EDI | 3002562f   8b 3d 28 b7 0a 30            MOV EDI,dword ptr [0x300ab728] | 30025640   a3 28 b7 0a 30               MOV [0x300ab728],EAX
 */
/* RESOLVED: head of the flame-chunk active list (see globals.h). */
/* Source: uo_cgame_mp_x86.dll 0x300ab728. */
#define cg_activeFlameChunks activeFlameChunks4
static flameChunk_t *activeFlameChunks4;
/* Source: uo_cgame_mp_x86.dll 0x300ab72c (.data); refs=4 width=4; first=0x30026dd1; owner=cg_addflamespritetoscene.
 * Example: 30026dd1   bf 2c b7 0a 30               MOV EDI,0x300ab72c | 30026df8   89 15 2c b7 0a 30            MOV dword ptr [0x300ab72c],EDX | 30026e91   d8 0d 2c b7 0a 30            FMUL float ptr [0x300ab72c]
 */
#define cg_flameSpriteRight cg_flameSpriteRight9
static vec3_t cg_flameSpriteRight9;
/* Source: uo_cgame_mp_x86.dll 0x300ab730 (.data); refs=3 width=4; first=0x30026e04; owner=cg_addflamespritetoscene.
 * Example: 30026e04   a3 30 b7 0a 30               MOV [0x300ab730],EAX | 30026ea7   d8 0d 30 b7 0a 30            FMUL float ptr [0x300ab730] | 30026f32   d8 0d 30 b7 0a 30            FMUL float ptr [0x300ab730]
 */
/* Source: uo_cgame_mp_x86.dll 0x300ab734 (.data); refs=3 width=4; first=0x30026e0e; owner=cg_addflamespritetoscene.
 * Example: 30026e0e   89 0d 34 b7 0a 30            MOV dword ptr [0x300ab734],ECX | 30026eb5   d8 0d 34 b7 0a 30            FMUL float ptr [0x300ab734] | 30026f4d   d8 0d 34 b7 0a 30            FMUL float ptr [0x300ab734]
 */
/* Source: uo_cgame_mp_x86.dll 0x300ab738 (.data); refs=1 width=4; first=0x30027260; owner=cg_addflamespritetoscene.
 * Example: 30027260   a3 38 b7 0a 30               MOV [0x300ab738],EAX
 */
#define cg_flameLastSpritePos g_cg_flameLastSpritePos
static vec3_t g_cg_flameLastSpritePos;
/* Source: uo_cgame_mp_x86.dll 0x300ab73c (.data); refs=1 width=4; first=0x3002726c; owner=cg_addflamespritetoscene.
 * Example: 3002726c   89 0d 3c b7 0a 30            MOV dword ptr [0x300ab73c],ECX
 */
/* Source: uo_cgame_mp_x86.dll 0x300ab740 (.data); refs=1 width=4; first=0x30027279; owner=cg_addflamespritetoscene.
 * Example: 30027279   89 15 40 b7 0a 30            MOV dword ptr [0x300ab740],EDX
 */
/* Source: uo_cgame_mp_x86.dll 0x300ab744..0x300ab74f (.data) — cg_flameSpriteSrcUp vec3.
 * Written by CG_AddFlameChunks (0x30027ddf/de4/dea) = cg.refdef.viewaxis[2]; read by
 * CG_AddFlameSpriteToScene (0x30026dfe/e09/e14). Retyped from three uint32_t placeholders. */
static vec3_t cg_flameSpriteSrcUp;
/* Source: uo_cgame_mp_x86.dll 0x300ab750 (.data); refs=9 width=4; first=0x300240a3; owner=cg_addflamechunks.
 * Example: 300240a3   81 c5 50 b7 0a 30            ADD EBP,0x300ab750 | 30025589   bf 50 b7 0a 30               MOV EDI,0x300ab750 | 30025e36   8b b0 50 b7 0a 30            MOV ESI,dword ptr [EAX + 0x300ab750]
 */
/* RESOLVED 0x300ab750: base of the per-owner flame-info region, FLAME_INFO_COUNT elements
 * of FLAME_INFO_SIZE bytes (see globals.h). CG_ClearFlameChunks zeroes it all. */
static cgFlameInfo_t cg_flameInfo[FLAME_INFO_COUNT];
/* Source: uo_cgame_mp_x86.dll 0x300d9750 (.data); refs=7 width=4; first=0x3002559e; owner=hudelem_destroyall.
 * Example: 3002559e   89 3d 50 97 0d 30            MOV dword ptr [0x300d9750],EDI | 3002560e   8b 15 50 97 0d 30            MOV EDX,dword ptr [0x300d9750] | 300256c3   a3 50 97 0d 30               MOV [0x300d9750],EAX
 */
/* RESOLVED: head of the secondary flame-chunk list (see globals.h). */
/* Source: uo_cgame_mp_x86.dll 0x300d9750. */
#define cg_flameChunkList s_cg_flameChunkList
static flameChunk_t *s_cg_flameChunkList;
/* Source: uo_cgame_mp_x86.dll 0x300d9754 (.data); refs=2 width=4; first=0x30029232; owner=cg_updateflamethrowersounds.
 * Example: 30029232   8b 0d 54 97 0d 30            MOV ECX,dword ptr [0x300d9754] | 3002925f   a3 54 97 0d 30               MOV [0x300d9754],EAX
 * RESOLVED cg_flameSoundsPrevTime: cg.time of the previous CG_UpdateFlamethrowerSounds run.
 * Retyped to int32_t (signed time). Both references are that function's read/write.
 */
#define cg_flameSoundsPrevTime cg_flameSoundsPrevTime7
static int32_t cg_flameSoundsPrevTime7;
/* Source: uo_cgame_mp_x86.dll 0x300d9758 (.data); refs=4 width=4; first=0x300265c0.
 * cg_flameDamageTakenThisFrame — once-per-frame local flame-damage flag (see globals.h).
 * RESOLVED from CG_FlameDamage (0x300265c0) and the per-frame flame updater
 * (cleared 0x300290ef, forwarded via trap 0x58 at 0x30029192). The mechanical
 * owner=item_listbox_overlb was the first toucher, not the identity.
 * Example: 300265c0 MOV EAX,[0x300d9758] | 300268c6 MOV [0x300d9758],1 | 300290ef MOV [0x300d9758],EBP */
#define cg_flameDamageTakenThisFrame g_cg_flameDamageTakenThisFrame
static int32_t g_cg_flameDamageTakenThisFrame;
/* Source: uo_cgame_mp_x86.dll 0x300d975c (.data); refs=5 width=4; first=0x300255e6; owner=hudelem_destroyall.
 * Example: 300255e6   89 3d 5c 97 0d 30            MOV dword ptr [0x300d975c],EDI | 300256b9   8b 0d 5c 97 0d 30            MOV ECX,dword ptr [0x300d975c] | 300256cb   89 0d 5c 97 0d 30            MOV dword ptr [0x300d975c],ECX
 */
/* RESOLVED: count of active flame chunks (see globals.h). */
/* Source: uo_cgame_mp_x86.dll 0x300d975c. */
#define cg_numActiveFlameChunks cg_numActiveFlameChunks4
static int32_t cg_numActiveFlameChunks4;
/* Source: uo_cgame_mp_x86.dll 0x300d9760..0x300d976b (.data); refs=2+1+1 width=4; first=0x30026677.
 * cg_flameDamageBestPos — world position of the flame source that damaged the local player
 * this flame-frame (see globals.h). RESOLVED from CG_FlameDamage (0x300265c0);
 * supersedes the three mechanical dword aliases (0x300d9760/64/68) into one vec3. The
 * mechanical owner=item_listbox_overlb was the first toucher, not the identity.
 * Example: 30026694 MOV [0x300d9760],EAX | 3002669c MOV [0x300d9764],ECX | 300266a5 MOV [0x300d9768],EDX */
#define cg_flameDamageBestPos cg_flameDamageBestPosData
static vec3_t cg_flameDamageBestPosData;
/* Source: uo_cgame_mp_x86.dll 0x300d9770..0x300d9880 (.data) — r_overbrightbits
 * vmCvar mirror. 0x300d977c is its .integer at +0x0c. The comparison immediate
 * 0x300d97b0 in CG_UpdateFlamethrowerSounds is independently a one-past cursor
 * for cg_flameInfo[][+0x60], not a source object boundary. */
#define cg_rOverbrightBitsCvar cg_rOverbrightBitsCvar7
static vmCvar_t cg_rOverbrightBitsCvar7;
/* Source: uo_cgame_mp_x86.dll 0x300d9880 (.data); refs=3 width=4; first=0x30026d9b; owner=cg_addflamespritetoscene.
 * Example: 30026d9b   a1 80 98 0d 30               MOV EAX,[0x300d9880] | 30026da6   a3 80 98 0d 30               MOV [0x300d9880],EAX | 30027df0   89 2d 80 98 0d 30            MOV dword ptr [0x300d9880],EBP
 */
#define cg_flameDamageBillboardCount cg_flameDamageBillboardCount4
static int32_t cg_flameDamageBillboardCount4;
/* Source: uo_cgame_mp_x86.dll 0x300851c4 (.data); refs=4 width=imm; first=0x3002132f; owner=bg_animparseanimscript.
 * Example: 3002132f   3d c4 51 08 30               CMP EAX,0x300851c4 | 3002449e   68 c4 51 08 30               PUSH 0x300851c4 | 300260f5   ba c4 51 08 30               MOV EDX,0x300851c4
 */
vec3_t cg_flameTraceMins = { -2.0f, -2.0f, -2.0f };
/* Source: uo_cgame_mp_x86.dll 0x300851d0 (.data); refs=4 width=4; first=0x300244c4; owner=cg_addflamechunks.
 * Example: 300244c4   bb d0 51 08 30               MOV EBX,0x300851d0 | 3002606b   d8 1d d0 51 08 30            FCOMP float ptr [0x300851d0] | 300260f0   b9 d0 51 08 30               MOV ECX,0x300851d0
 */
vec3_t cg_flameTraceMaxs = { 2.0f, 2.0f, 2.0f };
/* Source: uo_cgame_mp_x86.dll 0x300851dc (.data); refs=1 width=4; first=0x30026db1; owner=cg_addflamespritetoscene.
 * Example: 30026db1   a1 dc 51 08 30               MOV EAX,[0x300851dc]
 */
uint32_t cg_flameSpriteState[5] = {
    1u, 1u, 0x3f800000u, 0x3f800000u, 0x3f800000u
};
/* Source: uo_cgame_mp_x86.dll 0x300851e0 (.data); refs=1 width=4; first=0x30027a99; owner=bg_finditem.
 * Example: 30027a99   c7 05 e0 51 08 30 00 00 00 00 MOV dword ptr [0x300851e0],0x0
 * Renamed cg_flameInitStateReset; role provisional (single write to 0, no reader).
 * Mechanical initial value 1 preserved (the .data image seed). */
#include "client/cgame/functions/cg_updateflametime.c"
#include "client/cgame/effects/cg_flamelerpvec.c"
#include "client/cgame/effects/cg_flamegetsizerate.c"
#include "client/cgame/effects/cg_updateflamechunk.c"
#include "client/cgame/effects/cg_spawnflamechunkonbone.c"
#include "client/cgame/effects/cg_startflamedamageeffect.c"
#include "client/cgame/effects/cg_emitplayerflamechunks.c"
#include "client/cgame/effects/cg_clearflamechunks.c"
#include "client/cgame/effects/cg_spawnflamechunk.c"
#include "client/cgame/effects/cg_freeflamechunk.c"
#include "client/cgame/functions/cg_flamesmokeparticle.c"
#include "client/cgame/effects/cg_mergeflamechunks.c"
#include "client/cgame/effects/cg_computeflamechunkorigin.c"
#include "client/cgame/effects/cg_advanceflamechunksize.c"
#include "client/cgame/effects/cg_flamethrowertrace.c"
#include "client/cgame/effects/cg_moveflamechunk.c"
#pragma optimize("p", on)
#include "client/cgame/effects/cg_flamedamage.c"
#pragma optimize("", on)
#include "client/cgame/effects/cg_addflametoscene.c"
#pragma optimize("p", on)
#include "client/cgame/effects/cg_addflamechunks.c"
#pragma optimize("", on)
#include "client/cgame/effects/cg_writeflameshaderfile.c"
#include "client/cgame/effects/cg_initflamechunks.c"
#include "client/cgame/functions/cg_shutdownflamechunks.c"
#include "client/cgame/effects/cg_flamedropdrip.c"
#pragma optimize("p", on)
#undef FLAME_CHUNK_KIND_STREAM
#include "client/cgame/effects/cg_fireflamechunks.c"
#pragma optimize("", on)
#include "client/cgame/effects/cg_sendflamedamagecommand.c"
#include "client/cgame/effects/cg_updateflamethrowersounds.c"
