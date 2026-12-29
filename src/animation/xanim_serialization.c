#include <malloc.h>
#include "compat/coduo_compiler.h"
#include "animation_private.h"

#include <math.h>

/*
 * The retained client and dedicated-server bodies serialize the same eight
 * XAnimState fields in the same order and store every loaded float back to
 * binary32 immediately:
 *
 *   CoDUOMP.exe   0x0049c6b0..0x0049c81f
 *   coduo_lnxded  0x080c1340..0x080c141e
 *   CoD UO MP PEF 0x000e8e70..0x000e8ed4, 0x000e8f10..0x000e8f74
 *
 * The platform-specific ReadFloat return ABI is declared in the
 * private boundary above; assignment to these fields preserves each original
 * caller's immediate binary32 store.
 */
void XAnimLoadAnimState(XAnimState *state)
{
    state->time = ReadFloat();
    state->oldTime = ReadFloat();
    state->cycleCount = (int16_t)ReadShort();
    state->oldCycleCount = (int16_t)ReadShort();
    state->targetWeight = ReadFloat();
    state->rateScale = ReadFloat();
    state->weightBlendTimeRemaining = ReadFloat();
    state->currentWeight = ReadFloat();
}

void XAnimSaveAnimState(const XAnimState *state)
{
    WriteFloat(state->time);
    WriteFloat(state->oldTime);
    WriteShort((uint16_t)state->cycleCount);
    WriteShort((uint16_t)state->oldCycleCount);
    WriteFloat(state->targetWeight);
    WriteFloat(state->rateScale);
    WriteFloat(state->weightBlendTimeRemaining);
    WriteFloat(state->currentWeight);
}

/*
 * The node record order, optional-string discriminator, state-slot order, and
 * complete 0x44-byte clone agree in both authoritative binaries:
 *
 *   CoDUOMP.exe   0x0049c820..0x0049ca08
 *   coduo_lnxded  0x080c1420..0x080c155a
 *   CoD UO MP PEF 0x000e8bf0..0x000e8cb8, 0x000e8d10..0x000e8e38
 */
void XAnimLoadAnimInfo(XAnimInfo *node)
{
    uint16_t notifyName;

    node->notifyIndex = (int16_t)ReadShort();
    node->notifyChildIndex = ReadShort();
    node->notifyType = ReadShort();
    /* Retail 0x49c87d joins both values in one halfword store. */
    if (ReadByte())
        notifyName = ReadString();
    else
        notifyName = 0;
    node->notifyName = notifyName;

    XAnimLoadAnimState(&node->states[XANIM_USER_CLIENT]);
    XAnimLoadAnimState(&node->states[XANIM_USER_SERVER]);
}

void XAnimSaveAnimInfo(const XAnimInfo *node)
{
    WriteShort((uint16_t)node->notifyIndex);
    WriteShort(node->notifyChildIndex);
    WriteShort(node->notifyType);

    if (node->notifyName) {
        WriteByte(1);
        WriteString(node->notifyName);
    } else {
        WriteByte(0);
    }

    XAnimSaveAnimState(&node->states[XANIM_USER_CLIENT]);
    XAnimSaveAnimState(&node->states[XANIM_USER_SERVER]);
}

void XAnimCloneAnimInfo(const XAnimInfo *source, XAnimInfo *dest)
{
    *dest = *source;
    if (dest->notifyName != 0) {
        SL_AddRefToString(dest->notifyName);
    }
}

/*
 * Both originals form the live-node bitset extent with wrapping 32-bit
 * arithmetic before allocating the temporary array.  Keeping the extent in a
 * uint32_t preserves that rule on 64-bit hosts.  The bit order, ascending node
 * walks, pool allocation/free behavior, and serialized node order also agree:
 *
 *   CoDUOMP.exe   0x0049ca10..0x0049ccd8
 *   coduo_lnxded  0x080c155c..0x080c1815
 *   CoD UO MP PEF 0x000e89d0..0x000e8bb4 (save/load support)
 */
void XAnimLoadAnimTree(XAnimTree *tree)
{
    uint32_t bitsetSize = ((tree->sourceTree->nodeCount - 1) >> 3) + 1;
    char *liveNodes = (char *)alloca(bitsetSize);
    int animIndex;

    ReadBuffer(liveNodes, bitsetSize);
    for (animIndex = 0; animIndex < tree->sourceTree->nodeCount; ++animIndex) {
        if (liveNodes[animIndex >> 3] & (1 << (animIndex & 7)))
            XAnimLoadAnimInfo(XAnimAllocInfo(tree, animIndex));
    }
}

void XAnimSaveAnimTree(XAnimTree *tree)
{
    uint32_t bitsetSize = ((tree->sourceTree->nodeCount - 1) >> 3) + 1;
    char *liveNodes = (char *)alloca(bitsetSize);
    int animIndex;

    Com_Memset(liveNodes, 0, bitsetSize);
    for (animIndex = 0; animIndex < tree->sourceTree->nodeCount; ++animIndex) {
        if (tree->poolNodeHandles[animIndex])
            liveNodes[animIndex >> 3] |= 1 << (animIndex & 7);
    }

    WriteBuffer(liveNodes, bitsetSize);
    for (animIndex = 0; animIndex < tree->sourceTree->nodeCount; ++animIndex) {
        uint16_t handle = tree->poolNodeHandles[animIndex];
        if (handle)
            XAnimSaveAnimInfo(&xanim_infoPoolNodes[handle]);
    }
}

void XAnimCloneAnimTree(XAnimTree *sourceTree, XAnimTree *destTree)
{
    int32_t nodeCount = (int32_t)sourceTree->sourceTree->nodeCount;
    int32_t animIndex;

    for (animIndex = 0; animIndex < nodeCount; ++animIndex) {
        uint16_t sourceHandle = sourceTree->poolNodeHandles[animIndex];
        XAnimInfo *destNode;

        /* Retail 0x49cbf2 rereads the destination handle at each use. */
        if (sourceHandle == 0) {
            if (destTree->poolNodeHandles[animIndex] != 0) {
                XAnimFreeInfo(destTree, destTree->poolNodeHandles[animIndex]);
                destTree->poolNodeHandles[animIndex] = 0;
            }
            continue;
        }

        if (destTree->poolNodeHandles[animIndex] == 0) {
            destNode = XAnimAllocInfo(destTree, (uint32_t)animIndex);
        } else {
            destNode = &xanim_infoPoolNodes[destTree->poolNodeHandles[animIndex]];
            XAnimClearServerInfo(destNode);
        }

        XAnimCloneAnimInfo(&xanim_infoPoolNodes[sourceHandle], destNode);
    }
}
