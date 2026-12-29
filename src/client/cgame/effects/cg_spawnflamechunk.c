// Source: uo_cgame_mp_x86.dll 0x30025600..0x300256d2
//
// CG_SpawnFlameChunk — pop one node off the flame-chunk free list
// (cg_freeFlameChunks), push it onto the active list (cg_activeFlameChunks), and
// splice it onto the secondary cg_flameChunkList, inheriting the `parent` chunk's
// place on that list when parent != NULL. Returns the new node, or NULL if the
// free list is exhausted.
//
// The free list built by CG_ClearFlameChunks (0x30025570) is the source of nodes.
//
// ABI note: the sole argument `parent` arrives in ESI (every caller sets ESI just
// before the CALL — XOR ESI,ESI for a root chunk, MOV ESI,<chunk> for a child) and
// the result is returned in EAX. RET (no imm) — caller-cleanup register argument.
// PUSH EDI / PUSH EBX in the body are callee-saved-register spills, not stack args.
//
// The dead-head drop never stores cg_flameChunkList and the active-list head is
// loaded once: the compiler keeps the list globals in registers across the node
// stores only while no object takes their addresses (no load-time reset in retail).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

flameChunk_t *CG_SpawnFlameChunk(flameChunk_t *parent)
{
    flameChunk_t *f;

    if (!cg_freeFlameChunks) {
        return NULL;
    }

    /* A dead head is dropped from the head list before the splice. */
    if (cg_flameChunkList && cg_flameChunkList->listMarker) {
        cg_flameChunkList = NULL;
    }

    /* Pop the first free chunk and push it onto the active list. */
    f = cg_freeFlameChunks;
    cg_freeFlameChunks = f->next;
    if (cg_freeFlameChunks) {
        cg_freeFlameChunks->prev = NULL;
    }

    f->next = cg_activeFlameChunks;
    if (cg_activeFlameChunks) {
        cg_activeFlameChunks->prev = f;
    }
    cg_activeFlameChunks = f;
    f->prev = NULL;
    f->liveFlag = 1;
    f->listMarker = 0;
    f->ownerSentinel = 0;
    f->emitScatterIndex = 0;
    f->unresolvedField_1c = 0;
    f->centerOffset[2] = 0;
    f->centerOffset[1] = 0;
    f->centerOffset[0] = 0;
    f->overrideMaterial = 0;
    f->spawnScale = 1.0f;

    /* The parent leaves the head list; the new chunk becomes its head. */
    if (parent) {
        if (parent == cg_flameChunkList) {
            cg_flameChunkList = cg_flameChunkList->listNext;
            if (cg_flameChunkList) {
                cg_flameChunkList->listPrev = NULL;
            }
        } else {
            if (parent->listNext) {
                parent->listNext->listPrev = parent->listPrev;
            }
            if (parent->listPrev) {
                parent->listPrev->listNext = parent->listNext;
            }
        }
        parent->listPrev = NULL;
        parent->listNext = NULL;
    }

    if (cg_flameChunkList) {
        cg_flameChunkList->listPrev = f;
    }
    f->listPrev = NULL;
    f->listNext = cg_flameChunkList;
    cg_flameChunkList = f;

    f->parent = parent;

    cg_numActiveFlameChunks++;

    return f;
}
