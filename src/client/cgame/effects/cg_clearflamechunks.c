// Source: uo_cgame_mp_x86.dll 0x30025570..0x300255fa

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

/*
 * CG_ClearFlameChunks (0x30025570) — reset the client flame-chunk subsystem to
 * empty and rebuild the free list.
 *
 * This function touches no HUD-element state; it clears the flame-chunk
 * pool and the per-owner flame-info region, and threads every pool node onto the
 * free list. Its identity is proven by the call graph and data it owns:
 *   - The pool base cg_flameChunks (0x30134ce8) is allocated by CG_InitFlameChunks
 *     (0x300279d0), which requests exactly 0x2a0000 bytes via cgame trap 0xc0 and
 *     then CALLs this function (0x300279f8) — so this is the pool initializer.
 *   - CG_SpawnFlameChunk (0x30025600) pops nodes from the cg_freeFlameChunks list
 *     this function builds; CG_SpawnFlameChunkOnBone (0x30023d50) calls that
 *     spawner and prints "Out of flame chunks" on failure.
 *   - CG_AddFlameToScene (0x30024050) indexes the per-owner region cg_flameInfo
 *     (0x300ab750) with element stride 0xb8.
 * The exact original symbol is unproven (no cgame symbol table recovered), but the
 * role — "clear/rebuild the flame-chunk pool" — is proven; named accordingly. The
 * matching PPC bank entry is cgame_mp.dll!CG_ClearFlameChunks.
 *
 * ABI: PUSH EBP/ESI/EDI prologue, RET with no immediate (cdecl, no args, void).
 *
 *   0x3002557b  REP STOSD, ECX=0xa8000, EDI=EBP, EAX=0: zero the whole pool
 *               (0xa8000 dwords == 0x2a0000 bytes == FLAME_CHUNK_COUNT*FLAME_CHUNK_SIZE).
 *   0x30025584  REP STOSD, ECX=0xb800, EDI=cg_flameInfo, EAX=0: zero the whole
 *               per-owner flame-info region (0xb800 dwords == 0x2e000 bytes ==
 *               FLAME_INFO_COUNT*FLAME_INFO_SIZE).
 *   0x30025592  cg_freeFlameChunks = EBP (free list head := &node[0]).
 *   0x30025598  cg_activeFlameChunks = 0.
 *   0x3002559e  cg_flameChunkList = 0.
 *   0x300255b0  loop over i in [0, FLAME_CHUNK_COUNT):
 *                 node[i].next = &node[i+1]          (MOV [EAX-4],EDX; EDX=&node[i+1])
 *                 node[i].unresolvedField_1c = 0     (MOV [EAX+0x1c],EDI; EDI=0)
 *                 node[i].prev = (i==0) ? NULL       (SETLE/DEC/AND branchless:
 *                                       : &node[i-1]  ESI holds &node[i-1])
 *               EAX advances by FLAME_CHUNK_SIZE (0x150) each iteration; the loop
 *               counter compares ECX < 0x2000 (JL).
 *   0x300255e0  node[FLAME_CHUNK_COUNT-1].next = 0: terminate the last node
 *               (0x29feb0 == (FLAME_CHUNK_COUNT-1)*FLAME_CHUNK_SIZE == node[8191]+0).
 *   0x300255e6  cg_numActiveFlameChunks = 0.
 *   0x300255ee  cg_flameChunksInited = 1.
 *
 * The per-node prev link is computed branchlessly in the machine code:
 *   DL = (i <= 0);  EDX = DL - 1;  EDX = EDX & &node[i-1]
 * i.e. EDX is &node[i-1] for i>0 and 0 for i==0 (since i is a nonnegative counter,
 * (i<=0) is exactly (i==0)). Expressed here as the equivalent conditional.
 */
void CG_ClearFlameChunks(void)
{
    int32_t i;

    /* RTCW cg_flamethrower.c shape. The chunk pool is reached through the
     * cg_flameChunks pointer (0x30134ce8), so its extent is spelled out. */
    memset(cg_flameChunks, 0, FLAME_CHUNK_COUNT * sizeof(flameChunk_t));
    memset(cg_flameInfo, 0, sizeof(cg_flameInfo));

    cg_freeFlameChunks = cg_flameChunks;
    cg_activeFlameChunks = NULL;
    cg_flameChunkList = NULL;

    for (i = 0; i < FLAME_CHUNK_COUNT; i++) {
        cg_flameChunks[i].next = &cg_flameChunks[i + 1];

        if (i > 0) {
            cg_flameChunks[i].prev = &cg_flameChunks[i - 1];
        } else {
            cg_flameChunks[i].prev = NULL;
        }

        /* Retail clears +0x20 (MOV [EAX+0x1c],EDI with EAX = chunk + 4). */
        cg_flameChunks[i].liveFlag = qfalse;
    }
    cg_flameChunks[FLAME_CHUNK_COUNT - 1].next = NULL;

    cg_numActiveFlameChunks = 0;
    cg_flameChunksInited = qtrue;
}
