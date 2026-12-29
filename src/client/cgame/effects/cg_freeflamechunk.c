// Source: uo_cgame_mp_x86.dll 0x300256e0..0x300257c8
//
// CG_FreeFlameChunk — recursively free one flame-chunk node and its parent chain,
// unlink it from every list it lives on, then push it back onto the flame-chunk
// free list (cg_freeFlameChunks) and decrement cg_numActiveFlameChunks.
//
// This is the inverse of CG_SpawnFlameChunk (0x30025600): a flameChunk_t node is
// simultaneously a member of the active list (next/prev, +0x0/+0x4, headed by
// cg_activeFlameChunks) and of the secondary cg_flameChunkList (listNext/listPrev,
// +0xc/+0x10, headed by cg_flameChunkList 0x300d9750). This routine detaches the
// node from both intrusive doubly-linked lists, then re-initialises the node as a
// clean free-list node.
//
// This body reads no weapon /
// reticle / zoom state and does no float math; it is pure intrusive linked-list
// surgery over flameChunk_t nodes and the flame-pool list-head globals
// (cg_activeFlameChunks / cg_flameChunkList / cg_freeFlameChunks /
// cg_numActiveFlameChunks) plus a recursive self-call over the parent chain — which
// is CG_FreeFlameChunk by call graph and behaviour. The matching PPC bank entry is
// cgame_mp.dll!CG_FreeFlameChunk.
//
// ABI: the sole argument `chunk` arrives on the stack ([ESP+0x15c] after the frame
// setup + PUSH EBX resolves to the first arg slot). RET with no immediate: cdecl,
// caller-cleaned. PUSH EBX/ESI/EDI in the body are callee-saved-register spills.
//
// The tail of the machine code performs the node re-init as a REP MOVSD copy of the
// whole 0x150-byte node into a stack temp, a REP STOSD zero of the node, then
// selective restores of the five link fields (next/prev/parent/listNext/listPrev)
// from the temp. The net effect is: zero the node except its five link pointers.
// The link fields are then set to their final free-list values (next :=
// cg_freeFlameChunks, prev := 0, parent := 0, listNext := 0, listPrev := 0), so the
// copy/zero/restore leaves the node holding exactly those five values with every
// other byte zeroed. It is written as the struct copy, memset and restores; the
// list-head stores and count are scheduled around them only while no object
// takes the list globals' addresses (the retail image has no load-time reset).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_FreeFlameChunk(flameChunk_t *f)
{
    flameChunk_t backup;

    /* Free the parent chain first. */
    if (f->parent) {
        CG_FreeFlameChunk(f->parent);
        f->parent = NULL;
    }

    f->liveFlag = 0;
    f->listMarker = 0;

    /* Remove from the active list. */
    if (f->next) {
        f->next->prev = f->prev;
    }
    if (f->prev) {
        f->prev->next = f->next;
    }
    if (f == cg_activeFlameChunks) {
        cg_activeFlameChunks = f->next;
    }

    /* Remove from the head list. */
    if (f == cg_flameChunkList) {
        cg_flameChunkList = f->listNext;
    }
    if (f->listNext) {
        f->listNext->listPrev = f->listPrev;
    }
    if (f->listPrev) {
        f->listPrev->listNext = f->listNext;
    }
    f->listNext = NULL;
    f->listPrev = NULL;

    /* Push onto the free list. */
    f->prev = NULL;
    f->next = cg_freeFlameChunks;
    if (cg_freeFlameChunks) {
        cg_freeFlameChunks->prev = f;
    }
    cg_freeFlameChunks = f;

    /* Clear everything except the list links. */
    backup = *f;
    memset(f, 0, sizeof(*f));
    f->next = backup.next;
    f->prev = backup.prev;
    f->parent = backup.parent;
    f->listNext = backup.listNext;
    f->listPrev = backup.listPrev;

    cg_numActiveFlameChunks--;
}
