#include "animation_private.h"



/*
 * The authoritative client and dedicated-server bodies have the same branch
 * graph and the same unspilled x87 operation graph on every calculated path:
 *
 *   CoDUOMP.exe   0x004984b0..0x0049858c
 *   coduo_lnxded  0x080bbb04..0x080bbc44
 *
 * Each path executes FILD frameDelta, FLD notifyTime, FSUB startTime, FADDP,
 * and FDIV timeStep.  The surrounding process control word makes that chain
 * PC=53 on Windows and PC=64 on Linux.  Linux then stores the result to
 * binary32 before returning.  Windows leaves it in ST0: six direct notetrack
 * callers store it to binary32, but XAnimGetNotifyFracServer forwards the live
 * value into paths that can compare or multiply it before a store.  The shared
 * carrier therefore retains PC=53 width for Windows and performs the original
 * binary32 narrowing only for Linux.
 */
xanim_notify_fraction_t XAnimGetNotifyFracLeaf(float notifyTime)
{
    float frameDelta;

    if (xanim_notifyEndTime == 1.0f) {
        return 1.0f;
    }

    /* Retail 0x4984ff converts each frame delta in its own arm and joins
     * them for one fraction expression (0x498571). */
    if (xanim_evalCurrentTime < xanim_notifyEndTime) {
        if (xanim_evalCurrentTime > notifyTime) {
            frameDelta = xanim_serverLastFrame - xanim_evalFromFrame + 1;
        } else if (xanim_notifyEndTime <= notifyTime) {
            frameDelta = xanim_serverLastFrame - xanim_evalFromFrame;
        } else {
            return 1.0f;
        }
    } else {
        if ((xanim_evalCurrentTime > notifyTime || xanim_evalCurrentTime == 1.0f)
            && xanim_notifyEndTime <= notifyTime) {
            frameDelta = xanim_serverLastFrame - xanim_evalFromFrame;
        } else {
            return 1.0f;
        }
    }

    return (frameDelta + (notifyTime - xanim_evalBaseTime)) / xanim_noteFrameStep;
}

/*
 * The forwarding bodies agree in every authoritative instruction-level
 * dependency after normalizing the already-shared fileData_t/XAnimParts view:
 * CoDUOMP.exe 0x00498590..0x00498614 and coduo_lnxded
 * 0x080bbc46..0x080bbcf4.
 */
xanim_notify_fraction_t XAnimGetNotifyFracServer(XAnimInfo *node,
                                                  XAnimEntry *entry)
{
    float notifyTime;

    if (xanim_evalRootName == 0 || node->notifyName == 0) {
        return 1.0f;
    }

    if (entry->childCount != 0) {
        if (node->notifyChildIndex == 0) {
            return XAnimGetNotifyFracLeaf(1.0f);
        }
        entry = &xanim_curTree->sourceTree
                     ->entries[node->notifyChildIndex];
    }

    notifyTime = node->notifyIndex >= 0
        ? entry->payload.leafAsset->data.xanimParts->noteTracks[node->notifyIndex].time
        : 1.0f;
    return XAnimGetNotifyFracLeaf(notifyTime);
}
