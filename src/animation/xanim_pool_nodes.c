#ifndef XANIM_POOL_NODES_C_DECLS
#define XANIM_POOL_NODES_C_DECLS
#include "animation_private.h"

#include <stddef.h>
#endif /* XANIM_POOL_NODES_C_DECLS */

#if !defined(XANIM_POOL_NODES_C_PIECE) || XANIM_POOL_NODES_C_PIECE == 1
/*
 * The authoritative Windows client and Linux dedicated server agree on the
 * pool-node ownership operations and their 16-bit free-list links:
 *
 *   CoDUOMP.exe   XAnimClearServerInfo  0x00498130
 *                 XAnimFreeInfo         0x00498180
 *                 XAnimAllocInfo        0x0049b370
 *   coduo_lnxded  XAnimClearServerInfo  0x080bb68c
 *                 XAnimFreeInfo         0x080bb6ae
 *                 XAnimAllocInfo        0x080bf9be
 *
 * The compilers schedule the independent free-list-head and allocation-count
 * stores differently, but there is no call or branch between them and the
 * resulting state is identical.
 */
void XAnimClearServerInfo(XAnimInfo *node)
{
    if (node->notifyName != 0) {
        SL_RemoveRefToString(node->notifyName);
    }
}

void XAnimFreeInfo(XAnimTree *tree, uint16_t handle)
{
    XAnimInfo *node = &xanim_infoPoolNodes[handle];

    XAnimClearServerInfo(node);
    /* Both bodies clear the free-list backlink at +0x08.  The former Linux
     * reconstruction named this access notifyChildIndex at unrelated +0x00. */
    node->freePrev = 0;
    node->freeNext = xanim_infoPoolNodes[0].freeNext;
    xanim_infoPoolNodes[xanim_infoPoolNodes[0].freeNext].freePrev = handle;
    xanim_infoPoolNodes[0].freeNext = handle;
    --xanim_inUse;
    --tree->activePoolNodeCount;
}
#endif

#if !defined(XANIM_POOL_NODES_C_PIECE) || XANIM_POOL_NODES_C_PIECE == 2
/*
 * The authoritative bodies release the same server-notify string ownership,
 * clear the handle, and reset the signed notify index to -1:
 *
 *   CoDUOMP.exe   0x004992f0..0x00499351
 *   coduo_lnxded  0x080bceb6..0x080bcee8
 *   CoD UO MP PEF 0x000edc30..0x000edc78
 *
 * Windows inlines the string-table reference-count fast path, whereas Linux
 * and this common source express the equivalent ownership release through
 * SL_RemoveRefToString.
 */
void XAnimClearServerNotify(XAnimInfo *node)
{
    if (node->notifyName != 0) {
        SL_RemoveRefToString(node->notifyName);
        node->notifyName = 0;
    }

    node->notifyIndex = -1;
}
#endif

#if !defined(XANIM_POOL_NODES_C_PIECE) || XANIM_POOL_NODES_C_PIECE == 3
/* 0x0049b370: retail pushes ESI at entry and keeps the free-list head in SI
 * from the test on. That colouring needs the head tested before it is
 * assigned to handle (the block-1 load is then a CSE temporary, so handle's
 * priority loses its entry-block term) and the next link in its own local
 * (more weighted uses than the CSE temporary): next then outranks handle and
 * takes ECX first, and handle falls through to ESI (c2 priority/picker). */
XAnimInfo *XAnimAllocInfo(XAnimTree *tree, uint32_t animIndex)
{
    uint16_t handle;
    uint16_t next;

    if (!xanim_infoPoolNodes[0].freeNext) {
        Com_Error(ERR_DROP,
                  "\x15" "exceeded maximum number of anim info");
        return NULL;
    }
    handle = xanim_infoPoolNodes[0].freeNext;

    ++xanim_inUse;
    if (xanim_inUse > xanim_highWater) {
        xanim_highWater = xanim_inUse;
    }
    ++tree->activePoolNodeCount;

    next = xanim_infoPoolNodes[handle].freeNext;
    xanim_infoPoolNodes[0].freeNext = next;
    xanim_infoPoolNodes[next].freePrev = 0;
    tree->poolNodeHandles[animIndex] = handle;
    return &xanim_infoPoolNodes[handle];
}
#endif
