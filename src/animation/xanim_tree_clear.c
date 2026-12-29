#include "animation_private.h"

#include <string.h>

/*
 * The authoritative engines recursively release the same pool-node subtree
 * in child order, then clear its handle after XAnimFreeInfo:
 *
 *   CoDUOMP.exe   0x0049bbb0..0x0049bc12
 *   coduo_lnxded  0x080c02d8..0x080c0362
 *
 * The supporting Mac body at PEF code offset 0x000e5d80 has the same unsigned
 * node-index signature and call graph.
 */
void XAnimClearTreeWeights(XAnimTree *tree, uint32_t animIndex)
{
    uint16_t handle = tree->poolNodeHandles[animIndex];
    XAnimEntry *entry;
    int numChildren;
    int child;

    if (handle == 0) {
        return;
    }

    entry = &tree->sourceTree->entries[animIndex];
    numChildren = entry->childCount;
    for (child = 0; child < numChildren; ++child) {
        XAnimClearTreeWeights(
            tree, entry->payload.parent.firstChildIndex + child);
    }

    XAnimFreeInfo(tree, handle);
    tree->poolNodeHandles[animIndex] = 0;
}

/*
 * All three retained engines clear the active root, then release both packed
 * per-node part-remap tables in table order and descending node order:
 *
 *   CoDUOMP.exe   0x0049bc20..0x0049bcc3
 *   coduo_lnxded  0x080c0364..0x080c0455
 *   CoD UO MP PEF 0x000e5c80..0x000e5d48
 *
 * The byte-addressed compatibility accessors preserve the original unaligned
 * uint16_t table layout on hosts that cannot legally dereference it directly.
 */
void XAnimClearTree(XAnimTree *tree)
{
    int treeSize;
    int remapSize;
    uint16_t *partRemap;
    int count;
    int animIndex;

    XAnimClearTreeWeights(tree, XANIM_ROOT_NODE_INDEX);

    /* Retail 0x49bc33 rereads nodeCount per term (no folded 5n+13), and the
     * end of each table pass points at the second table, so the second pass
     * reloads that same pointer. */
    treeSize = sizeof(XAnimTree) + tree->sourceTree->nodeCount * sizeof(uint16_t);
    remapSize = 3 * tree->sourceTree->nodeCount + 1;
    partRemap = (uint16_t *)((char *)tree + treeSize);
    for (count = XANIM_PART_REMAP_TABLE_COUNT; count; --count) {
        for (animIndex = tree->sourceTree->nodeCount - 1; animIndex >= 0; --animIndex) {
            if (!partRemap[animIndex]) {
                continue;
            }

            SL_RemoveRefToStringOfLen(partRemap[animIndex],
                (int16_t)tree->sourceTree->entries[animIndex].payload.leafAsset->data.xanimParts->partNameHandles[0]
                    + DOBJ_PART_REMAP_PREFIX_SIZE);
            partRemap[animIndex] = 0;
        }
        partRemap = (uint16_t *)((char *)tree + treeSize + remapSize);
    }
}
