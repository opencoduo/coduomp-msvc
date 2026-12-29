#ifndef XANIM_TREE_C_DECLS
#define XANIM_TREE_C_DECLS
#include "animation_private.h"
#include "qcommon/hunk.h"
#include "scripting/script_memory.h"

#include <stddef.h>

#ifndef XANIM_SYNC_LOOPING
#define XANIM_SYNC_LOOPING 1
#endif
#ifndef XANIM_SYNC_NON_LOOPING
#define XANIM_SYNC_NON_LOOPING 2
#endif
#ifndef XANIM_SYNC_MASK
#define XANIM_SYNC_MASK (XANIM_SYNC_LOOPING | XANIM_SYNC_NON_LOOPING)
#endif
enum {
    XANIM_NOTIFY_SOURCE = 4,
    XANIM_RUNTIME_TREE_MT_TAG = 5
};
#endif /* XANIM_TREE_C_DECLS */

#if !defined(XANIM_TREE_C_PIECE) || XANIM_TREE_C_PIECE == 1
/* Sources: CoDUOMP.exe 0x0043d380 and coduo_lnxded 0x08072a9f.
 * The Windows compiler inlines XAnimCreateTree and the hunk allocator;
 * Linux retains this source-level call graph. */
XAnimTree *Com_XAnimCreateTree(XAnim *sourceTree)
{
    return XAnimCreateTree(sourceTree, Hunk_AllocXAnimCreateTree);
}

/* Sources: CoDUOMP.exe 0x0043d3c0 and coduo_lnxded 0x08072aba.
 * Name: exact same-version Mac symbol MT_AllocAnimTree.  Linux retains an
 * allocation-tag argument in the MT allocator ABI, but MT_Alloc does not
 * inspect it; both bodies return the script-memory block selected for size. */
void *MT_AllocAnimTree(size_t size)
{
    return MT_Alloc(size, XANIM_RUNTIME_TREE_MT_TAG);
}

/* Sources: CoDUOMP.exe 0x0043d3e0 and coduo_lnxded 0x08072ad5.
 * Windows inlines the runtime-tree allocation and script-memory lookup;
 * Linux calls the same operations through MT_AllocAnimTree. */
XAnimTree *Com_XAnimCreateSmallTree(XAnim *sourceTree)
{
    return XAnimCreateTree(sourceTree, MT_AllocAnimTree);
}

/* Sources: CoDUOMP.exe 0x0043d420 and coduo_lnxded 0x08072af0.
 * Both free the runtime header, node-handle array, and two remap tables as one
 * allocation.  Windows computes the size inline; Linux retains the call to
 * XAnimFreeTree. */
void Com_XAnimFreeSmallTree(XAnimTree *runtimeTree)
{
    XAnimFreeTree(runtimeTree, MT_Free);
}
#endif

#if !defined(XANIM_TREE_C_PIECE) || XANIM_TREE_C_PIECE == 2
/* Sources: CoDUOMP.exe 0x00496d00 and coduo_lnxded 0x080b9570.
 * Name: exact same-version Mac symbol XAnimSetLeafNode. */
void XAnimSetLeafNode(XAnim *tree, uint16_t nodeIndex,
                      const char *animName)
{
    fileData_t *asset = FS_GetDataForFile("xanim", animName, "");
    XAnimEntry *entry;

    if (asset == NULL) {
        Com_Error(ERR_DROP, "\x15" "Cannot find 'xanim/%s'", animName);
        return;
    }

    /* Retail 0x496d33 forms the entry address once (`lea ecx,[edx+ecx*8+8]`). */
    entry = &tree->entries[nodeIndex];
    entry->childCount = 0;
    entry->payload.leafAsset = asset;
}

/* Sources: CoDUOMP.exe 0x00496d40 and coduo_lnxded 0x080b95e2.
 * Name: exact same-version Mac symbol XAnimSetParentNode. */
void XAnimSetParentNode(XAnim *tree, uint16_t nodeIndex,
                        const char *unusedName, uint16_t firstChildIndex,
                        uint16_t childCount, uint16_t flags)
{
    XAnimEntry *entry;
    int i;

    (void)unusedName;

    entry = &tree->entries[nodeIndex];
    entry->childCount = childCount;
    entry->payload.parent.flags = flags;
    entry->payload.parent.firstChildIndex = firstChildIndex;

    /* Retail 0x496d61 reloads firstChildIndex from the entry every pass. */
    for (i = 0; i < childCount; i++) {
        tree->entries[entry->payload.parent.firstChildIndex + i].parentIndex = nodeIndex;
    }
}

/* Sources: CoDUOMP.exe 0x00496d80 and coduo_lnxded 0x080b966a.
 * Name: exact same-version Mac symbol XAnimAllocTree. */
XAnim *XAnimAllocTree(const char *name, uint32_t nodeCount,
                      script_anim_tree_alloc_t alloc)
{
    XAnim *tree = (XAnim *)alloc(
        sizeof(*tree) + (size_t)nodeCount * sizeof(tree->entries[0]));

    tree->name = name;
    tree->nodeCount = nodeCount;
    return tree;
}

/* Sources: CoDUOMP.exe 0x00496da0 and coduo_lnxded 0x080b969a.
 * Both authoritative bodies allocate exactly 8 * nodeCount + 14 bytes on
 * i386, clear that complete range, then store the source-tree pointer. */
XAnimTree *XAnimCreateTree(
    XAnim *sourceTree, script_anim_tree_alloc_t alloc)
{
    int size = sourceTree->nodeCount;
    int treeSize = offsetof(XAnimTree, poolNodeHandles) + size * sizeof(uint16_t);
    int remapSize = 3 * size + 1;
    XAnimTree *runtimeTree;

    /* 0x00496da3 forms the header and remap-table sizes separately: the sum
     * is written at both uses, as a shared subexpression, rather than held
     * in a size variable (which MSVC folds to 8 * nodeCount + 14). */
    runtimeTree = (XAnimTree *)alloc(treeSize + 2 * remapSize);
    Com_Memset(runtimeTree, 0, treeSize + 2 * remapSize);
    runtimeTree->sourceTree = sourceTree;
    return runtimeTree;
}

/* Sources: CoDUOMP.exe 0x00496dd0 and coduo_lnxded 0x080b9700.
 * Both bodies pass the same packed runtime-tree size to the callback. */
void XAnimFreeTree(XAnimTree *runtimeTree,
                          void (*copy)(void *data, size_t size))
{
    XAnimTreeLayout layout;
    int size = runtimeTree->sourceTree->nodeCount;

    /* 0x00496dd5..0x00496ddd keep the header and remap sizes as separate
     * LEAs (2n+12, 3n+1, sum): sizes held in one local aggregate are not
     * forward-substituted into the single use, which scalar locals are
     * (MSVC then folds them to 8n+14). */
    layout.treeSize = offsetof(XAnimTree, poolNodeHandles) + size * sizeof(uint16_t);
    layout.remapSize = 3 * size + 1;
    copy(runtimeTree, layout.treeSize + 2 * layout.remapSize);
}
#endif

#if !defined(XANIM_TREE_C_PIECE) || XANIM_TREE_C_PIECE == 3
/* Sources: CoDUOMP.exe 0x0049bf70 and coduo_lnxded 0x080c0850.
 * Name: exact same-version Mac symbol XAnimFillInSyncNodes_r. */
void XAnimFillInSyncNodes_r(XAnim *tree, uint32_t animIndex,
                            uint8_t requireLooping)
{
    XAnimEntry *entry = &tree->entries[animIndex];
    int numChildren;
    int child;

    numChildren = entry->childCount;
    if (!numChildren) {
        fileData_t *asset = entry->payload.leafAsset;

        if (asset->data.xanimParts->looped != requireLooping) {
            if (requireLooping) {
                Com_Error(ERR_DROP,
                          "\x15" "animation '%s' in '%s' cannot be sync "
                          "looping and nonlooping",
                          asset->name, tree->name);
            } else {
                Com_Error(ERR_DROP,
                          "\x15" "animation '%s' in '%s' cannot be sync "
                          "nonlooping and looping",
                          asset->name, tree->name);
            }
        }
        return;
    }

    if (entry->payload.parent.flags & XANIM_SYNC_MASK) {
        int depth = 0;

        /* Retail 0x49bfe0 walks entry itself down to the leaf. */
        do {
            ++depth;
            entry = &tree->entries[entry->payload.parent.firstChildIndex];
        } while (entry->childCount);

        Com_Error(ERR_DROP,
                  "\x15" "duplicate specification of animation sync in "
                  "'%s', %d nodes above '%s'",
                  tree->name, depth, entry->payload.leafAsset->name);
    }

    entry->payload.parent.flags |= requireLooping
        ? XANIM_SYNC_LOOPING
        : XANIM_SYNC_NON_LOOPING;
    for (child = 0; child < numChildren; ++child) {
        XAnimFillInSyncNodes_r(
            tree, entry->payload.parent.firstChildIndex + child,
            requireLooping);
    }
}

/* Sources: CoDUOMP.exe 0x0049c040 and coduo_lnxded 0x080c09c8.
 * Name: exact same-version Mac symbol XAnimSetupSyncNodes_r. */
void XAnimSetupSyncNodes_r(XAnim *tree, uint32_t animIndex)
{
    XAnimEntry *entry = &tree->entries[animIndex];
    int numChildren;
    int syncFlags;
    int child;
    uint8_t requireLooping;

    numChildren = entry->childCount;
    if (!numChildren) {
        return;
    }

    syncFlags = entry->payload.parent.flags & XANIM_SYNC_MASK;
    if (syncFlags) {
        if (syncFlags == XANIM_SYNC_MASK) {
            Com_Error(ERR_DROP,
                      "\x15" "animation cannot be sync looping and sync "
                      "nonlooping");
        }

        entry->payload.parent.flags |= XANIM_NOTIFY_SOURCE;
        /* Retail 0x49c082 and Linux 0x080c0a33 form the flag once before
         * the child loop (Linux keeps it in a byte local). */
        requireLooping = syncFlags == XANIM_SYNC_LOOPING;
        for (child = 0; child < numChildren; ++child) {
            XAnimFillInSyncNodes_r(
                tree, entry->payload.parent.firstChildIndex + child,
                requireLooping);
        }
    } else {
        for (child = 0; child < numChildren; ++child) {
            XAnimSetupSyncNodes_r(
                tree, entry->payload.parent.firstChildIndex + child);
        }
    }
}

/* Sources: CoDUOMP.exe 0x0049c0e0 and coduo_lnxded 0x080c0aa8.
 * Name: exact same-version Mac symbol XAnimSetupSyncNodes. */
void XAnimSetupSyncNodes(XAnim *tree)
{
    XAnimSetupSyncNodes_r(tree, XANIM_ROOT_NODE_INDEX);
}
#endif
