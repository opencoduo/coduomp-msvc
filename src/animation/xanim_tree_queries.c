#ifndef XANIM_TREE_QUERIES_C_DECLS
#define XANIM_TREE_QUERIES_C_DECLS
#include "xanim.h"

#ifndef XANIM_SYNC_LOOPING
#define XANIM_SYNC_LOOPING 1
#endif
#ifndef XANIM_SYNC_NON_LOOPING
#define XANIM_SYNC_NON_LOOPING 2
#endif
#ifndef XANIM_SYNC_MASK
#define XANIM_SYNC_MASK (XANIM_SYNC_LOOPING | XANIM_SYNC_NON_LOOPING)
#endif
#endif /* XANIM_TREE_QUERIES_C_DECLS */

#if !defined(XANIM_TREE_QUERIES_C_PIECE) || XANIM_TREE_QUERIES_C_PIECE == 1
/* Sources: CoDUOMP.exe 0x00496df0 and coduo_lnxded 0x080bf0de.
 * Name: exact same-version Mac symbol XAnimGetAnims. */
XAnim *XAnimGetAnims(XAnimTree *runtimeTree)
{
    return runtimeTree->sourceTree;
}
#endif

#if !defined(XANIM_TREE_QUERIES_C_PIECE) || XANIM_TREE_QUERIES_C_PIECE == 2
/*
 * Sources: CoDUOMP.exe 0x0049ab80..0x0049ab95 and coduo_lnxded
 * 0x080beef2..0x080bef2e.  Both bodies zero-extend the binary uint16_t frame
 * count, load it with FILD DWORD, divide by the binary32 frame rate with FDIV,
 * and return the quotient in ST0.  Name: exact same-version Mac symbol
 * XAnimGetLength.
 */
float XAnimGetLength(XAnim *tree, int32_t animIndex)
{
    const XAnimParts *record =
        tree->entries[animIndex].payload.leafAsset->data.xanimParts;
    const int32_t frameCountMinusOne = record->frameCountMinusOne;

    return frameCountMinusOne / record->frameRate;
}
#endif

#if !defined(XANIM_TREE_QUERIES_C_PIECE) || XANIM_TREE_QUERIES_C_PIECE == 3
/* Sources: CoDUOMP.exe 0x0049ac50 and coduo_lnxded 0x080bf082.
 * Name: exact same-version Mac symbol XAnimGetNumChildren. */
int32_t XAnimGetNumChildren(XAnim *tree, int32_t animIndex)
{
    return tree->entries[animIndex].childCount;
}

/* Sources: CoDUOMP.exe 0x0049ac60 and coduo_lnxded 0x080bf092.
 * Name: exact same-version Mac symbol XAnimGetChildAt. */
int32_t XAnimGetChildAt(XAnim *tree, int32_t animIndex,
                        int32_t childIndex)
{
    return tree->entries[animIndex].payload.parent.firstChildIndex +
           childIndex;
}

/* Sources: CoDUOMP.exe 0x0049ac70 and coduo_lnxded 0x080bf0a6.
 * Name: exact same-version Mac symbol XAnimGetAnimName. */
const char *XAnimGetAnimName(XAnim *tree, int32_t animIndex)
{
    XAnimEntry *entry = &tree->entries[animIndex];

    return entry->childCount != 0
               ? "<non-leaf anim>"
               : entry->payload.leafAsset->name;
}

/* Sources: CoDUOMP.exe 0x0049ac90 (uncalled body; Scr_GetAnim inlines both
 * uses) and coduo_lnxded 0x080bf0de (called by Scr_GetAnim 0x080af7ee and
 * 0x080af808).  Name: exact same-version Mac symbol XAnimGetAnimTreeDebugName,
 * the Mac neighbour of XAnimGetAnimName. */
const char *XAnimGetAnimTreeDebugName(XAnim *anims)
{
    return anims->name;
}

/* Sources: CoDUOMP.exe 0x0049aca0 (uncalled body; both syscall dispatchers
 * inline it) and coduo_lnxded 0x080bf0e8 (called by SV_GameSystemCalls
 * 0x08090a9f).  Name: exact same-version Mac symbol XAnimGetAnimTreeSize. */
int32_t XAnimGetAnimTreeSize(XAnim *anims)
{
    return anims->nodeCount;
}
#endif

#if !defined(XANIM_TREE_QUERIES_C_PIECE) || XANIM_TREE_QUERIES_C_PIECE == 4
/* Sources: CoDUOMP.exe 0x0049c0f0 and coduo_lnxded 0x080c0ac4.
 * Name: exact same-version Mac symbol XAnimHasTime. */
qboolean XAnimHasTime(XAnim *tree, int32_t animIndex)
{
    XAnimEntry *entry = &tree->entries[animIndex];

    return entry->childCount == 0 ||
           (entry->payload.parent.flags & XANIM_SYNC_MASK) != 0;
}

/* Sources: CoDUOMP.exe 0x0049c110 and coduo_lnxded 0x080c0b06.
 * Name: exact same-version Mac symbol XAnimIsPrimitive. */
qboolean XAnimIsPrimitive(XAnim *tree, int32_t animIndex)
{
    return tree->entries[animIndex].childCount == 0 ? qtrue : qfalse;
}
#endif

#if !defined(XANIM_TREE_QUERIES_C_PIECE) || XANIM_TREE_QUERIES_C_PIECE == 5
/* Sources: CoDUOMP.exe 0x0049c590 and coduo_lnxded 0x080c1142.
 * Both leaf paths return the serialized loop byte without normalizing it;
 * Linux's former qtrue/qfalse source reconstruction lost that distinction.
 * Name: exact same-version Mac symbol XAnimIsLooped. */
qboolean XAnimIsLooped(XAnim *tree, int32_t animIndex)
{
    XAnimEntry *entry = &tree->entries[animIndex];

    return entry->childCount != 0
               ? (entry->payload.parent.flags & XANIM_SYNC_LOOPING) != 0
               : entry->payload.leafAsset->data.xanimParts->looped;
}

/* Sources: CoDUOMP.exe 0x0049c5b0 and coduo_lnxded 0x080c1186.
 * Name: exact same-version Mac symbol XAnimNotetrackExists. */
qboolean XAnimNotetrackExists(XAnim *tree, int32_t animIndex,
                              uint16_t notetrack)
{
    xanim_notetrack_t *noteTrack =
        tree->entries[animIndex].payload.leafAsset->data.xanimParts
            ->noteTracks;

    if (noteTrack != NULL) {
        for (; noteTrack->nameHandle != 0; ++noteTrack) {
            if (noteTrack->nameHandle == notetrack) {
                return qtrue;
            }
        }
    }

    return qfalse;
}
#endif
