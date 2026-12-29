#ifndef XANIM_RUNTIME_C_DECLS
#define XANIM_RUNTIME_C_DECLS
#include "animation_private.h"
#include "math/q_math.h"

#include <stdbool.h>
#include <string.h>

#define XANIM_BLEND_TIME_EPSILON 0.0010000000474974513f
#define XANIM_WEIGHT_EPSILON 1.0000001111620804e-06f

enum {
    XANIM_GOAL_WEIGHT_RESULT_OK = 0,
    XANIM_GOAL_WEIGHT_RESULT_KNOB_NOT_ANCESTOR = 1,
    XANIM_GOAL_WEIGHT_RESULT_NO_NOTIFY_DESCENDANT = 2,
    XANIM_NOTIFY_CHILD_NONE = 0,
    XANIM_NOTIFY_INDEX_NONE = -1,
    XANIM_PROPERTY_LOOP_SYNC = 1,
    XANIM_PROPERTY_NON_LOOP_SYNC = 2,
    XANIM_PROPERTY_NOTIFY_SOURCE = 4,
    XANIM_SERVER_NOTIFY_ARGUMENT_COUNT = 1
};
#endif /* XANIM_RUNTIME_C_DECLS */

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00498220..0x00498330.
 * Name: same-module Mac symbol XAnimGetAverageRateFrequency. */
float XAnimGetAverageRateFrequency(uint32_t nodeIndex)
{
    XAnimEntry *entry;
    int32_t numChildren;
    float weightSum;
    float frequencySum;
    int32_t child;
    uint16_t handle;
    XAnimInfo *node;
    float weight;
    float frequency;

    entry = &xanim_curTree->sourceTree->entries[nodeIndex];
    numChildren = entry->childCount;
    if (!numChildren)
        return entry->payload.leafAsset->data.xanimParts->frequency;

    weightSum = 0.0f;
    frequencySum = 0.0f;
    for (child = 0; child < numChildren; child++) {
        handle = xanim_curTree->poolNodeHandles[entry->payload.parent.firstChildIndex + child];
        if (!handle)
            continue;
        node = &xanim_infoPoolNodes[handle];
        weight = node->states[xanim_poolPayloadSlot].currentWeight;
        if (weight == 0.0f)
            continue;
        frequency = XAnimGetAverageRateFrequency(entry->payload.parent.firstChildIndex + child);
        if (frequency == 0.0f)
            continue;
        weightSum += weight;
        frequencySum += frequency * node->states[xanim_poolPayloadSlot].rateScale * weight;
    }

    if (weightSum != 0.0f)
        return frequencySum / weightSum;
    return 0.0f;
}

/* Source: CoDUOMP.exe 0x00498340..0x00498445.
 * Name: exact same-module Mac symbol XAnimUpdateInfoNoWeightClient. */
uint8_t XAnimUpdateInfoNoWeightClient(uint32_t nodeIndex)
{
    uint16_t handle;
    XAnimInfo *node;
    XAnimEntry *entry;
    int32_t numChildren;
    int32_t child;
    uint8_t hasLiveChild;

    handle = xanim_curTree->poolNodeHandles[nodeIndex];
    if (!handle)
        return qfalse;

    node = &xanim_infoPoolNodes[handle];
    node->states[0].weightBlendTimeRemaining = 0;
    node->states[0].currentWeight = node->states[0].targetWeight;

    entry = &xanim_curTree->sourceTree->entries[nodeIndex];
    numChildren = entry->childCount;
    if (!numChildren) {
        if (node->states[0].currentWeight != 0 || node->states[0].targetWeight != 0 ||
            node->states[1].currentWeight != 0 || node->states[1].targetWeight != 0)
            return qtrue;

        XAnimFreeInfo(xanim_curTree, handle);
        xanim_curTree->poolNodeHandles[nodeIndex] = 0;
        return qfalse;
    }

    hasLiveChild = qfalse;
    for (child = 0; child < numChildren; child++) {
        if (XAnimUpdateInfoNoWeightClient(entry->payload.parent.firstChildIndex + child))
            hasLiveChild = qtrue;
    }
    if (hasLiveChild)
        return qtrue;

    if (node->states[0].currentWeight != 0 || node->states[0].targetWeight != 0 ||
        node->states[1].currentWeight != 0 || node->states[1].targetWeight != 0)
        return qtrue;

    XAnimFreeInfo(xanim_curTree, handle);
    xanim_curTree->poolNodeHandles[nodeIndex] = 0;
    return qfalse;
}
#endif

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00498620..0x00498768.
 * Name: same-module Mac symbol XAnimAddClientNotify. */
void XAnimAddClientNotify(XAnimInfo *node,
                          XAnimEntry *entry,
                          uint16_t nameHandle, float timeFrac,
                          uint16_t notifyType)
{
    int32_t insertIndex;
    xanim_deferred_notify_t *notify;

    (void)node;
    (void)entry;

    /* Retail performs no capacity check before the ordered insertion
     * (0x00498620): the queue relies on the caller's notify volume. */
    for (insertIndex = xanim_clientNotifyCount - 1; insertIndex >= 0; insertIndex--) {
        notify = &xanim_notifyList[insertIndex];
        if (timeFrac >= notify->timeFrac) {
            break;
        }
        notify[1] = notify[0];
    }

    notify = &xanim_notifyList[insertIndex + 1];
    notify->name = nameHandle != 0 ? SL_ConvertToString(nameHandle) : NULL;
    notify->timeFrac = timeFrac;
    notify->notifyType = notifyType;
    ++xanim_clientNotifyCount;
}

/* Source: CoDUOMP.exe 0x00498770..0x004989f5.
 * Name: same-module Mac symbol XAnimSetClientTime. */
void XAnimSetClientTime(XAnimInfo *node,
                        XAnimEntry *entry,
                        uint16_t notifyType)
{
    XAnimParts *record;
    xanim_notetrack_t *notify;

    node->states[0].oldTime = xanim_evalBaseTime;
    node->states[0].oldCycleCount = xanim_evalFromFrame;
    node->states[0].time = xanim_evalCurrentTime;
    node->states[0].cycleCount = xanim_serverNowFrame;

    if (notifyType == 0 || xanim_noteFrameStep == 0.0f) {
        return;
    }

    xanim_notifyEndTime = xanim_evalBaseTime;
    xanim_serverLastFrame = xanim_evalFromFrame;

    if (xanim_evalBaseTime == 1.0f) {
        XAnimAddClientNotify(
            node, entry, xanim_endNotifyHandle,
            XAnimGetNotifyFracLeaf(1.0f), notifyType);
        return;
    }

    if (entry->childCount != 0) {
        if (xanim_evalCurrentTime < xanim_evalBaseTime ||
            xanim_evalCurrentTime == 1.0f) {
            XAnimAddClientNotify(
                node, entry, xanim_endNotifyHandle,
                XAnimGetNotifyFracLeaf(1.0f), notifyType);
        }
        return;
    }

    record =
        entry->payload.leafAsset->data.xanimParts;
    notify =
        &record->noteTracks[XAnimGetNextNotifyTime(
            entry, node, xanim_evalBaseTime)];

    if (xanim_evalCurrentTime < xanim_evalBaseTime) {
        if (xanim_evalCurrentTime > notify->time) {
            do {
                XAnimAddClientNotify(
                    node, entry, notify->nameHandle,
                    XAnimGetNotifyFracLeaf(notify->time), notifyType);
                ++notify;
                if (notify->nameHandle == 0) {
                    return;
                }
            } while (xanim_evalCurrentTime > notify->time);
        } else if (!(xanim_evalBaseTime > notify->time)) {
            do {
                XAnimAddClientNotify(
                    node, entry, notify->nameHandle,
                    XAnimGetNotifyFracLeaf(notify->time), notifyType);
                ++notify;
            } while (notify->nameHandle != 0);

            /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
            for (notify = record->noteTracks;
                 xanim_evalCurrentTime > notify->time; notify += 2) {
                XAnimAddClientNotify(
                    node, entry, notify->nameHandle,
                    XAnimGetNotifyFracLeaf(notify->time), notifyType);
            }
        }
    } else if (xanim_evalCurrentTime == 1.0f) {
        if (!(xanim_evalBaseTime > notify->time)) {
            do {
                XAnimAddClientNotify(
                    node, entry, notify->nameHandle,
                    XAnimGetNotifyFracLeaf(notify->time), notifyType);
                ++notify;
            } while (notify->nameHandle != 0);
        }
    } else if (!(xanim_evalCurrentTime <= notify->time) &&
               !(xanim_evalBaseTime > notify->time)) {
        do {
            XAnimAddClientNotify(
                node, entry, notify->nameHandle,
                XAnimGetNotifyFracLeaf(notify->time), notifyType);
            ++notify;
            if (notify->nameHandle == 0) {
                return;
            }
        } while (xanim_evalCurrentTime > notify->time);
    }
}

/* Source: CoDUOMP.exe 0x00498a00..0x00498c12.
 * Name: exact same-module Mac symbol XAnimUpdateClientInfoSyncInternal. */
void XAnimUpdateClientInfoSyncInternal(uint32_t nodeIndex,
                                       bool notify)
{
    uint16_t handle = xanim_curTree->poolNodeHandles[nodeIndex];
    XAnimInfo *node;
    XAnimState *primary;
    XAnimEntry *entry;
    int numChildren;
    int32_t child;
    uint16_t notifyType;

    if (handle == 0) {
        return;
    }

    node = &xanim_infoPoolNodes[handle];
    primary = &node->states[0];

    /* Retail 0x00498a42 clears the bool parameter in place. */
    if (primary->targetWeight == 0.0f) {
        notify = 0;
    }

    /* Windows keeps the frame time plus epsilon wide through this comparison. */
    if (primary->weightBlendTimeRemaining <
        xanim_noteTime + XANIM_BLEND_TIME_EPSILON) {
        primary->currentWeight = primary->targetWeight;
        primary->weightBlendTimeRemaining = 0.0f;
    } else {
        /* 0x00498a6c..0x00498a81 divides before multiplying, stores the
         * result at 0x00498a7e, and compares the retained x87 value. */
        primary->currentWeight = (primary->targetWeight - primary->currentWeight) / primary->weightBlendTimeRemaining * xanim_noteTime + primary->currentWeight;
        if (primary->currentWeight < XANIM_WEIGHT_EPSILON) {
            primary->currentWeight =
                primary->targetWeight * XANIM_BLEND_TIME_EPSILON;
        }
        primary->weightBlendTimeRemaining -= xanim_noteTime;
    }

    entry =
        &xanim_curTree->sourceTree->entries[nodeIndex];
    if (notify) {
        notifyType = node->notifyType;
    } else {
        notifyType = 0;
    }
    XAnimSetClientTime(node, entry, notifyType);

    numChildren = entry->childCount;
    if (numChildren == 0) {
        if (primary->currentWeight == 0.0f &&
            primary->targetWeight == 0.0f &&
            node->states[1].currentWeight == 0.0f &&
            node->states[1].targetWeight == 0.0f) {
            XAnimFreeInfo(xanim_curTree, handle);
            xanim_curTree->poolNodeHandles[nodeIndex] = 0;
        }
        return;
    }

    if (primary->currentWeight == 0.0f &&
        primary->targetWeight == 0.0f) {
        uint8_t hasLiveChild = 0;

        for (child = 0; child < numChildren; ++child) {
            if (XAnimUpdateInfoNoWeightClient(
                    entry->payload.parent.firstChildIndex + child)) {
                hasLiveChild = 1;
            }
        }
        if (!hasLiveChild &&
            node->states[1].currentWeight == 0.0f &&
            node->states[1].targetWeight == 0.0f) {
            XAnimFreeInfo(xanim_curTree, handle);
            xanim_curTree->poolNodeHandles[nodeIndex] = 0;
        }
        return;
    }

    for (child = 0; child < numChildren; ++child) {
        XAnimUpdateClientInfoSyncInternal(
            entry->payload.parent.firstChildIndex + child, notify);
    }
}

/* Source: CoDUOMP.exe 0x00498c20..0x00498fb6.
 * Name: exact same-module Mac symbol XAnimUpdateClientInfoInternal. */
void XAnimUpdateClientInfoInternal(uint32_t nodeIndex, float delta,
                                   bool notify)
{
    uint16_t handle = xanim_curTree->poolNodeHandles[nodeIndex];
    XAnimInfo *node;
    XAnimState *primary;
    XAnimEntry *entry;
    int numChildren;
    int16_t currentFrame;
    int32_t child;
    float currentTime;
    uint16_t notifyType;
    XAnimParts *record;

    if (handle == 0) {
        return;
    }

    node = &xanim_infoPoolNodes[handle];
    primary = &node->states[0];

    /* Retail 0x00498c61 clears the bool parameter in place. */
    if (primary->targetWeight == 0.0f) {
        notify = 0;
    }

    /* Windows keeps the frame time plus epsilon wide through this comparison. */
    if (primary->weightBlendTimeRemaining <
        xanim_noteTime + XANIM_BLEND_TIME_EPSILON) {
        primary->currentWeight = primary->targetWeight;
        primary->weightBlendTimeRemaining = 0.0f;
    } else {
        /* 0x00498c8b..0x00498ca0 is the same retained blend chain as the
         * standalone primary-weight update. */
        primary->currentWeight = (primary->targetWeight - primary->currentWeight) / primary->weightBlendTimeRemaining * xanim_noteTime + primary->currentWeight;
        if (primary->currentWeight < XANIM_WEIGHT_EPSILON) {
            primary->currentWeight =
                primary->targetWeight * XANIM_BLEND_TIME_EPSILON;
        }
        primary->weightBlendTimeRemaining -= xanim_noteTime;
    }

    entry =
        &xanim_curTree->sourceTree->entries[nodeIndex];
    numChildren = entry->childCount;
    if (numChildren == 0) {
        if (primary->currentWeight == 0.0f &&
            primary->targetWeight == 0.0f) {
            if (node->states[1].currentWeight == 0.0f &&
                node->states[1].targetWeight == 0.0f) {
                XAnimFreeInfo(xanim_curTree, handle);
                xanim_curTree->poolNodeHandles[nodeIndex] = 0;
            }
            return;
        }

        /* 0x00498d4b..0x00498da3: the scaled step is stored back into delta
         * and its x87 value feeds the add; the time step global is written
         * only after the wrap loop. */
        record = entry->payload.leafAsset->data.xanimParts;
        delta = record->frequency * primary->rateScale * delta;
        currentTime = delta + primary->time;
        currentFrame = primary->cycleCount;
        if (currentTime >= 1.0f) {
            /* 0x00498d71 reads loadedRecord+0x02, the loop flag. */
            if (!record->looped) {
                currentTime = 1.0f;
            } else {
                do {
                    currentTime -= 1.0f;
                    ++currentFrame;
                } while (currentTime >= 1.0f);
            }
        }

        xanim_noteFrameStep = delta;
        xanim_evalCurrentTime = currentTime;
        xanim_evalBaseTime = primary->time;
        xanim_evalFromFrame = primary->cycleCount;
        xanim_serverNowFrame = currentFrame;
        if (notify) {
            notifyType = node->notifyType;
        } else {
            notifyType = 0;
        }
        XAnimSetClientTime(node, entry, notifyType);
        return;
    }

    if (primary->currentWeight == 0.0f &&
        primary->targetWeight == 0.0f) {
        uint8_t hasLiveChild = 0;

        for (child = 0; child < numChildren; ++child) {
            if (XAnimUpdateInfoNoWeightClient(
                    entry->payload.parent.firstChildIndex + child)) {
                hasLiveChild = 1;
            }
        }
        if (!hasLiveChild &&
            node->states[1].currentWeight == 0.0f &&
            node->states[1].targetWeight == 0.0f) {
            XAnimFreeInfo(xanim_curTree, handle);
            xanim_curTree->poolNodeHandles[nodeIndex] = 0;
        }
        return;
    }

    if ((entry->payload.parent.flags &
         (XANIM_PROPERTY_LOOP_SYNC | XANIM_PROPERTY_NON_LOOP_SYNC)) != 0) {
        /* 0x00498ea3..0x00498f18: same store-back step and late time-step
         * write as the leaf path. */
        delta = XAnimGetAverageRateFrequency(nodeIndex) * primary->rateScale * delta;
        currentTime = delta + primary->time;
        currentFrame = primary->cycleCount;
        if (currentTime >= 1.0f) {
            if (entry->payload.parent.flags & XANIM_PROPERTY_NON_LOOP_SYNC) {
                currentTime = 1.0f;
            } else {
                do {
                    currentTime -= 1.0f;
                    ++currentFrame;
                } while (currentTime >= 1.0f);
            }
        }

        xanim_noteFrameStep = delta;
        xanim_evalCurrentTime = currentTime;
        xanim_evalBaseTime = primary->time;
        xanim_evalFromFrame = primary->cycleCount;
        xanim_serverNowFrame = currentFrame;
        if (notify) {
            notifyType = node->notifyType;
        } else {
            notifyType = 0;
        }
        XAnimSetClientTime(node, entry, notifyType);

        xanim_evalBaseTime = primary->oldTime;
        xanim_evalFromFrame = primary->oldCycleCount;
        xanim_evalCurrentTime = primary->time;
        xanim_serverNowFrame = primary->cycleCount;
        for (child = 0; child < numChildren; ++child) {
            XAnimUpdateClientInfoSyncInternal(
                entry->payload.parent.firstChildIndex + child, notify);
        }
    } else {
        delta *= primary->rateScale;
        for (child = 0; child < numChildren; ++child) {
            XAnimUpdateClientInfoInternal(
                entry->payload.parent.firstChildIndex + child,
                delta, notify);
        }
    }
}
#endif

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00499150..0x004992eb.
 * Name: exact same-module Mac symbol XAnimUpdateServerInfoSyncInternal. */
void XAnimUpdateServerInfoSyncInternal(uint32_t nodeIndex)
{
    uint16_t handle = xanim_curTree->poolNodeHandles[nodeIndex];
    XAnimInfo *node;
    XAnimState *secondary;
    XAnimEntry *entry;
    int numChildren;
    int32_t child;

    if (handle == 0) {
        return;
    }

    node = &xanim_infoPoolNodes[handle];
    secondary = &node->states[1];

    secondary->oldTime = secondary->time;
    secondary->oldCycleCount = secondary->cycleCount;
    /* Windows keeps the frame time plus epsilon wide through this comparison. */
    if (secondary->weightBlendTimeRemaining <
        xanim_noteTime + XANIM_BLEND_TIME_EPSILON) {
        secondary->currentWeight = secondary->targetWeight;
        secondary->weightBlendTimeRemaining = 0.0f;
    } else {
        /* 0x004991b0..0x004991c9 divides before multiplying and compares the
         * retained result after storing its float copy at 0x004991c3. */
        secondary->currentWeight = (secondary->targetWeight - secondary->currentWeight) / secondary->weightBlendTimeRemaining * xanim_noteTime + secondary->currentWeight;
        if (secondary->currentWeight < XANIM_WEIGHT_EPSILON) {
            secondary->currentWeight =
                secondary->targetWeight * XANIM_BLEND_TIME_EPSILON;
        }
        secondary->weightBlendTimeRemaining -= xanim_noteTime;
    }

    entry =
        &xanim_curTree->sourceTree->entries[nodeIndex];
    numChildren = entry->childCount;
    if (numChildren == 0) {
        if (secondary->currentWeight == 0.0f &&
            secondary->targetWeight == 0.0f &&
            node->states[0].currentWeight == 0.0f &&
            node->states[0].targetWeight == 0.0f) {
            XAnimFreeInfo(xanim_curTree, handle);
            xanim_curTree->poolNodeHandles[nodeIndex] = 0;
        }
        return;
    }

    if (secondary->currentWeight == 0.0f &&
        secondary->targetWeight == 0.0f) {
        uint8_t hasLiveChild = 0;

        for (child = 0; child < numChildren; ++child) {
            if (XAnimUpdateOldServerTimeNoWeight(
                    entry->payload.parent.firstChildIndex + child)) {
                hasLiveChild = 1;
            }
        }
        if (!hasLiveChild &&
            node->states[0].currentWeight == 0.0f &&
            node->states[0].targetWeight == 0.0f) {
            XAnimFreeInfo(xanim_curTree, handle);
            xanim_curTree->poolNodeHandles[nodeIndex] = 0;
        }
        return;
    }

    for (child = 0; child < numChildren; ++child) {
        XAnimUpdateServerInfoSyncInternal(
            entry->payload.parent.firstChildIndex + child);
    }
}
#endif

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 4
/* Source: CoDUOMP.exe 0x00499360..0x00499398.
 * Name: same-module Mac symbol NotifyServerNotetrack. */
void NotifyServerNotetrack(uint16_t rootHandle, uint16_t notifyName,
                           uint16_t nameHandle)
{
    Scr_AddConstString(nameHandle);
    Scr_NotifyId(rootHandle, notifyName,
                 XANIM_SERVER_NOTIFY_ARGUMENT_COUNT);
}

/* Source: CoDUOMP.exe 0x004993a0..0x00499438.
 * Name: exact same-module Mac symbol XAnimGetServerNotifyFracSyncTotal. */
float XAnimGetServerNotifyFracSyncTotal(XAnimInfo *node,
                                        XAnimEntry *entry)
{
    float earliest = XAnimGetNotifyFracServer(node, entry);
    int32_t child;

    for (child = 0; child < entry->childCount; ++child) {
        int32_t childIndex = entry->payload.parent.firstChildIndex + child;
        uint16_t handle = xanim_curTree->poolNodeHandles[childIndex];

        if (handle != 0) {
            XAnimInfo *childNode = &xanim_infoPoolNodes[handle];

            if (childNode->states[1].currentWeight != 0.0f &&
                childNode->states[1].targetWeight != 0.0f) {
                const float childFraction =
                    XAnimGetServerNotifyFracSyncTotal(
                        childNode,
                        &xanim_curTree->sourceTree
                             ->entries[childIndex]);

                if (childFraction < earliest) {
                    earliest = (float)childFraction;
                }
            }
        }
    }
    return earliest;
}

/* Source: CoDUOMP.exe 0x00499440..0x004996d8.
 * Name: exact same-module Mac symbol XAnimFindServerNoteTrack.
 * The platform carrier preserves the leaf tail-return in ST0 through the
 * recursive Windows comparison; Linux has already narrowed it to binary32. */
xanim_notify_fraction_t XAnimFindServerNoteTrack(uint32_t nodeIndex,
                                                  float delta)
{
    /* coduo_lnxded 0x080bd01a declares these locals in this order, keeps
     * the child count in an int and tests the sync flags before the
     * unsynchronized child loop. */
    int32_t child;
    int32_t numChildren;
    uint16_t handle;
    XAnimInfo *node;
    XAnimState *secondary;
    XAnimEntry *entry;
    fileData_t *leafAsset;
    XAnimParts *record;
    float currentTime;
    int16_t currentFrame;
    float earliest;

    handle = xanim_curTree->poolNodeHandles[nodeIndex];
    if (handle == 0) {
        return 1.0f;
    }

    node = &xanim_infoPoolNodes[handle];
    secondary = &node->states[1];

    if (secondary->currentWeight == 0.0f ||
        secondary->targetWeight == 0.0f) {
        return 1.0f;
    }

    entry = &xanim_curTree->sourceTree->entries[nodeIndex];
    numChildren = entry->childCount;
    if (numChildren == 0) {
        leafAsset = entry->payload.leafAsset;
        record = leafAsset->data.xanimParts;

        delta = secondary->rateScale * record->frequency * delta;
        if (delta == 0.0f) {
            return 1.0f;
        }

        currentTime = secondary->oldTime + delta;
        currentFrame = secondary->oldCycleCount;
        /* 0x004994d8 reads loadedRecord+0x02, the loop flag. */
        if (record->looped == 0) {
            if (currentTime >= 1.0f) {
                currentTime = 1.0f;
            }
        } else {
            while (currentTime >= 1.0f) {
                currentTime -= 1.0f;
                ++currentFrame;
            }
        }

        if (currentFrame - secondary->cycleCount < secondary->time - currentTime) {
            return 1.0f;
        }

        xanim_noteFrameStep = delta;
        xanim_evalBaseTime = secondary->oldTime;
        xanim_evalFromFrame = secondary->oldCycleCount;
        xanim_evalCurrentTime = currentTime;
        xanim_notifyEndTime = secondary->time;
        xanim_serverLastFrame = secondary->cycleCount;
        return XAnimGetNotifyFracServer(node, entry);
    }

    if (entry->payload.parent.flags &
        (XANIM_PROPERTY_LOOP_SYNC | XANIM_PROPERTY_NON_LOOP_SYNC)) {
        delta = XAnimGetAverageRateFrequency(nodeIndex) * secondary->rateScale * delta;
        if (delta == 0.0f) {
            return 1.0f;
        }

        currentTime = secondary->oldTime + delta;
        currentFrame = secondary->oldCycleCount;
        if (entry->payload.parent.flags & XANIM_PROPERTY_NON_LOOP_SYNC) {
            if (currentTime >= 1.0f) {
                currentTime = 1.0f;
            }
        } else {
            while (currentTime >= 1.0f) {
                currentTime -= 1.0f;
                ++currentFrame;
            }
        }

        if (currentFrame - secondary->cycleCount < secondary->time - currentTime) {
            return 1.0f;
        }

        xanim_noteFrameStep = delta;
        xanim_evalBaseTime = secondary->oldTime;
        xanim_evalFromFrame = secondary->oldCycleCount;
        xanim_evalCurrentTime = currentTime;
        xanim_notifyEndTime = secondary->time;
        xanim_serverLastFrame = secondary->cycleCount;
        return XAnimGetServerNotifyFracSyncTotal(node, entry);
    }

    delta = delta * secondary->rateScale;
    if (delta == 0.0f) {
        return 1.0f;
    }

    earliest = 1.0f;
    for (child = 0; child < numChildren; ++child) {
        const xanim_notify_fraction_t childFraction =
            XAnimFindServerNoteTrack(entry->payload.parent.firstChildIndex + child, delta);

        if (childFraction < (xanim_notify_fraction_t)earliest) {
            earliest = (float)childFraction;
        }
    }
    return earliest;
}

/* Source: CoDUOMP.exe 0x004996e0..0x004999b4.
 * Name: exact same-module Mac symbol XAnimProcessServerNotify. */
void XAnimProcessServerNotify(XAnimInfo *node,
                              XAnimEntry *entry)
{
    XAnimParts *record;
    xanim_notetrack_t *notify;

    if (xanim_evalRootName == 0 || node->notifyName == 0) {
        return;
    }

    if (xanim_evalBaseTime == 1.0f) {
        Scr_AddConstString(xanim_endNotifyHandle);
        Scr_NotifyId(xanim_evalRootName, node->notifyName,
                     XANIM_SERVER_NOTIFY_ARGUMENT_COUNT);
        return;
    }

    if (entry->childCount != 0) {
        if (node->notifyChildIndex == 0) {
            if (!(xanim_evalCurrentTime < xanim_evalBaseTime ||
                  xanim_evalCurrentTime == 1.0f)) {
                return;
            }
            Scr_AddConstString(xanim_endNotifyHandle);
            Scr_NotifyId(xanim_evalRootName, node->notifyName,
                         XANIM_SERVER_NOTIFY_ARGUMENT_COUNT);
            return;
        }
        entry = &xanim_curTree->sourceTree
                     ->entries[node->notifyChildIndex];
    }

    record =
        entry->payload.leafAsset->data.xanimParts;
    notify =
        &record->noteTracks[node->notifyIndex];

    if (xanim_evalCurrentTime < xanim_evalBaseTime) {
        if (xanim_evalCurrentTime > notify->time) {
            do {
                NotifyServerNotetrack(xanim_evalRootName, node->notifyName,
                                notify->nameHandle);
                ++notify;
                if (notify->nameHandle == 0) {
                    break;
                }
            } while (xanim_evalCurrentTime > notify->time);

            node->notifyIndex = (int16_t)XAnimGetNextNotifyTime(
                entry, node, xanim_evalCurrentTime);
        } else if (!(xanim_evalBaseTime > notify->time)) {
            do {
                NotifyServerNotetrack(xanim_evalRootName, node->notifyName,
                                notify->nameHandle);
                ++notify;
            } while (notify->nameHandle != 0);

            for (notify = record->noteTracks;
                 xanim_evalCurrentTime > notify->time; ++notify) {
                NotifyServerNotetrack(xanim_evalRootName, node->notifyName,
                                notify->nameHandle);
            }
            node->notifyIndex = (int16_t)XAnimGetNextNotifyTime(
                entry, node, xanim_evalCurrentTime);
        }
    } else if (xanim_evalCurrentTime == 1.0f) {
        if (!(xanim_evalBaseTime > notify->time)) {
            do {
                NotifyServerNotetrack(xanim_evalRootName, node->notifyName,
                                notify->nameHandle);
                ++notify;
            } while (notify->nameHandle != 0);
        }
    } else if (!(xanim_evalCurrentTime <= notify->time) &&
               !(xanim_evalBaseTime > notify->time)) {
        do {
            NotifyServerNotetrack(xanim_evalRootName, node->notifyName,
                            notify->nameHandle);
            ++notify;
            if (notify->nameHandle == 0) {
                break;
            }
        } while (xanim_evalCurrentTime > notify->time);

        node->notifyIndex = (int16_t)XAnimGetNextNotifyTime(
            entry, node, xanim_evalCurrentTime);
    }
}

/* Source: CoDUOMP.exe 0x004999c0..0x00499a42.
 * Name: exact same-module Mac symbol XAnimProcessServerNotify_r. */
void XAnimProcessServerNotify_r(XAnimInfo *node,
                                XAnimEntry *entry)
{
    int32_t child;

    XAnimProcessServerNotify(node, entry);

    for (child = 0; child < entry->childCount; ++child) {
        int32_t childIndex = entry->payload.parent.firstChildIndex + child;
        uint16_t handle = xanim_curTree->poolNodeHandles[childIndex];

        if (handle != 0) {
            XAnimInfo *childNode = &xanim_infoPoolNodes[handle];

            if (childNode->states[1].currentWeight != 0.0f &&
                childNode->states[1].targetWeight != 0.0f) {
                XAnimProcessServerNotify_r(
                    childNode,
                    &xanim_curTree->sourceTree->entries[childIndex]);
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x00499a50..0x00499aaa.
 * Name: proven recursive secondary-window timestamp write. */
void XAnimStampSecondaryWindowStart(int32_t nodeIndex)
{
    uint16_t handle = xanim_curTree->poolNodeHandles[nodeIndex];
    XAnimState *state;
    XAnimEntry *entry;
    int32_t child;

    if (handle == 0) {
        return;
    }

    state = &xanim_infoPoolNodes[handle].states[1];
    state->time = xanim_evalCurrentTime;
    state->cycleCount = xanim_serverNowFrame;

    entry =
        &xanim_curTree->sourceTree->entries[nodeIndex];
    for (child = 0; child < entry->childCount; ++child) {
        XAnimStampSecondaryWindowStart(
            entry->payload.parent.firstChildIndex + child);
    }
}

/* Source: CoDUOMP.exe 0x00499ab0..0x00499d4f.
 * Name: exact same-module Mac symbol XAnimUpdateServerInfoInternal. */
void XAnimUpdateServerInfoInternal(uint32_t nodeIndex, float delta,
                                   bool notify)
{
    uint16_t handle = xanim_curTree->poolNodeHandles[nodeIndex];
    XAnimInfo *node;
    XAnimState *secondary;
    XAnimEntry *entry;
    int32_t numChildren;
    int32_t child;
    int16_t currentFrame;
    float currentTime;

    if (handle == 0) {
        return;
    }

    node = &xanim_infoPoolNodes[handle];
    secondary = &node->states[1];

    if (secondary->currentWeight == 0.0f) {
        return;
    }
    /* 0x499afb clears the byte notify parameter in place. */
    if (secondary->targetWeight == 0.0f) {
        notify = qfalse;
    }

    entry =
        &xanim_curTree->sourceTree->entries[nodeIndex];
    numChildren = entry->childCount;
    if (!numChildren) {
        XAnimParts *record =
            entry->payload.leafAsset->data.xanimParts;

        currentTime = record->frequency * secondary->rateScale * delta +
                      secondary->oldTime;
        currentFrame = secondary->oldCycleCount;

        /* 0x00499b1e reads loadedRecord+0x02, the loop flag. */
        if (record->looped == 0) {
            if (currentTime >= 1.0f) {
                currentTime = 1.0f;
            } else if (currentTime <= 0.0f) {
                return;
            }
        } else {
            while (currentTime < 0.0f) {
                currentTime += 1.0f;
                --currentFrame;
            }
            while (currentTime >= 1.0f) {
                currentTime -= 1.0f;
                ++currentFrame;
            }
        }

        /* 0x499bd8 leaves an unordered window comparison on the update path. */
        if ((int32_t)currentFrame - (int32_t)secondary->cycleCount <
            secondary->time - currentTime) {
            return;
        }
        if (notify) {
            xanim_evalCurrentTime = currentTime;
            xanim_evalBaseTime = secondary->time;
            xanim_evalFromFrame = secondary->cycleCount;
            XAnimProcessServerNotify(node, entry);
        }
        secondary->time = currentTime;
        secondary->cycleCount = currentFrame;
        return;
    }

    /* 0x499c14: synchronized children are the fall-through path; the plain
     * child loop is placed last. */
    if (entry->payload.parent.flags &
        (XANIM_PROPERTY_LOOP_SYNC | XANIM_PROPERTY_NON_LOOP_SYNC)) {
        currentTime = XAnimGetAverageRateFrequency(nodeIndex) *
                          secondary->rateScale * delta +
                      secondary->oldTime;
        currentFrame = secondary->oldCycleCount;

        if (entry->payload.parent.flags & XANIM_PROPERTY_NON_LOOP_SYNC) {
            if (currentTime >= 1.0f) {
                currentTime = 1.0f;
            } else if (currentTime <= 0.0f) {
                return;
            }
        } else {
            while (currentTime < 0.0f) {
                currentTime += 1.0f;
                --currentFrame;
            }
            while (currentTime >= 1.0f) {
                currentTime -= 1.0f;
                ++currentFrame;
            }
        }

        if ((int32_t)currentFrame - (int32_t)secondary->cycleCount <
            secondary->time - currentTime) {
            return;
        }
        xanim_evalCurrentTime = currentTime;
        if (notify) {
            xanim_evalBaseTime = secondary->time;
            xanim_evalFromFrame = secondary->cycleCount;
            XAnimProcessServerNotify_r(node, entry);
        }
        xanim_serverNowFrame = currentFrame;
        XAnimStampSecondaryWindowStart(nodeIndex);
        return;
    }

    /* 0x499d17 scales the delta parameter in place before the loop. */
    delta = delta * secondary->rateScale;
    for (child = 0; child < numChildren; ++child) {
        XAnimUpdateServerInfoInternal(
            entry->payload.parent.firstChildIndex + child,
            delta, notify);
    }
}
#endif

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 6
/* Source: CoDUOMP.exe 0x0049acd0..0x0049acf2, recovered from an exporter gap.
 * Name: exact same-module Mac symbol DObjInitServerTime. */
void DObjInitServerTime(DObj *obj, float serverTime)
{
    if (obj->runtimeTree == NULL) {
        return;
    }

    xanim_noteTime = serverTime;
    xanim_curTree = obj->runtimeTree;
    XAnimUpdateServerInfoSyncInternal(0);
}

/* Source: CoDUOMP.exe 0x0049ad00..0x0049ad39.
 * Name: exact same-module Mac symbol DObjUpdateClientInfo. */
void DObjUpdateClientInfo(DObj *obj, float serverTime)
{
    xanim_clientNotifyCount = 0;
    if (obj->runtimeTree == NULL) {
        return;
    }

    xanim_evalRootName = obj->rootHandle;
    xanim_curTree = obj->runtimeTree;
    xanim_noteTime = serverTime;
    XAnimUpdateClientInfoInternal(0, serverTime, true);
}

/* Source: CoDUOMP.exe 0x0049ad40..0x0049adda.
 * Name: exact same-module Mac symbol DObjUpdateServerInfo. */
qboolean DObjUpdateServerInfo(DObj *obj, float serverTime,
                              qboolean notify)
{
    xanim_notify_fraction_t notifyFraction;
    float notifyWindowEnd;

    if (obj->runtimeTree == NULL) {
        return qfalse;
    }

    xanim_evalRootName = obj->rootHandle;
    xanim_curTree = obj->runtimeTree;
    if (notify == qfalse) {
        XAnimUpdateServerInfoInternal(0, serverTime, false);
        return qfalse;
    }

    notifyFraction = XAnimFindServerNoteTrack(0, serverTime);
    if (notifyFraction != 1.0f) {
        notifyWindowEnd = notifyFraction * serverTime + XANIM_BLEND_TIME_EPSILON;
        if (notifyWindowEnd <= serverTime) {
            XAnimUpdateServerInfoInternal(0, notifyWindowEnd, true);
            return qtrue;
        }
    }

    XAnimUpdateServerInfoInternal(0, serverTime, true);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0049ade0..0x0049adeb, recovered from an exporter
 * gap. Name: exact same-module Mac symbol DObjGetClientNotifyList. */
int32_t DObjGetClientNotifyList(
    xanim_deferred_notify_t **outNotifyList)
{
    *outNotifyList = xanim_notifyList;
    return xanim_clientNotifyCount;
}
#endif

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 7
/* Source: CoDUOMP.exe 0x0049b4f0..0x0049b58f.
 * Name: same-module Mac symbol XAnimClearGoalWeight. */
void XAnimClearGoalWeight(XAnimTree *tree, uint32_t animIndex,
                          float blendTime)
{
    uint16_t handle = tree->poolNodeHandles[animIndex];
    XAnimInfo *node;
    XAnimState *payload;

    if (handle == 0) {
        return;
    }

    node = &xanim_infoPoolNodes[handle];
    payload =
        &node->states[xanim_poolPayloadSlot];
    if (!XAnimHasEffectiveWeight(tree, animIndex)) {
        payload->currentWeight = 0.0f;
        payload->weightBlendTimeRemaining = 0.0f;
        payload->targetWeight = 0.0f;
    } else if (payload->targetWeight != 0.0f) {
        payload->targetWeight = 0.0f;
        payload->weightBlendTimeRemaining = blendTime;
    } else if (payload->weightBlendTimeRemaining > blendTime) {
        payload->weightBlendTimeRemaining = blendTime;
    }

    if (xanim_poolPayloadSlot != 0) {
        XAnimClearServerNotify(node);
    }
}

/* Source: CoDUOMP.exe 0x0049b590..0x0049b5e3.
 * Name: same-module Mac symbol XAnimClearTreeGoalWeights_r. */
void XAnimClearTreeGoalWeights_r(XAnimTree *tree,
                                 uint32_t animIndex, float blendTime)
{
    XAnimEntry *entry;
    int numChildren;
    int i;

    if (tree->poolNodeHandles[animIndex] == 0) {
        return;
    }

    XAnimClearGoalWeight(tree, animIndex, blendTime);
    entry = &tree->sourceTree->entries[animIndex];
    numChildren = entry->childCount;
    for (i = 0; i < numChildren; i++) {
        XAnimClearTreeGoalWeights_r(
            tree, entry->payload.parent.firstChildIndex + i, blendTime);
    }
}

/* Source: CoDUOMP.exe 0x0049b5f0..0x0049b618.
 * Name: same-module Mac symbol XAnimClearTreeGoalWeights. */
void XAnimClearTreeGoalWeights(XAnimTree *tree,
                               uint32_t animIndex, float blendTime)
{
    if (blendTime < XANIM_BLEND_TIME_EPSILON) {
        blendTime = 0.0f;
    }
    XAnimClearTreeGoalWeights_r(tree, animIndex, blendTime);
}

/* Source: CoDUOMP.exe 0x0049b620..0x0049b671.
 * Name: same-module Mac symbol XAnimClearTreeGoalWeightsStrict. */
void XAnimClearTreeGoalWeightsStrict(XAnimTree *tree,
                                     uint32_t animIndex, float blendTime)
{
    XAnimEntry *entry;
    int32_t childCount;
    int32_t child;

    if (blendTime < XANIM_BLEND_TIME_EPSILON) {
        blendTime = 0.0f;
    }

    entry = &tree->sourceTree->entries[animIndex];
    childCount = entry->childCount;
    for (child = 0; child < childCount; ++child) {
        XAnimClearTreeGoalWeights_r(
            tree, entry->payload.parent.firstChildIndex + child, blendTime);
    }
}

/* Source: CoDUOMP.exe 0x0049b680..0x0049b93a.
 * Name: same-module Mac symbol XAnimClearGoalWeightKnobInternal. */
void XAnimClearGoalWeightKnobInternal(XAnimTree *tree,
                                      uint32_t animIndex, float weight,
                                      float blendTime)
{
    uint32_t parentIndex;
    XAnimEntry *parent;
    int numChildren;
    float maxWeight;
    int32_t child;
    float siblingBlendTime;

    if (animIndex == 0) {
        return;
    }

    parentIndex =
        tree->sourceTree->entries[animIndex].parentIndex;
    parent =
        &tree->sourceTree->entries[parentIndex];
    /* 0x0049b6a1 reads the child count once; the clear loop at 0x0049b92f
     * keeps it across the XAnimClearGoalWeight calls. */
    numChildren = parent->childCount;
    maxWeight = 0.0f;

    for (child = 0; child < numChildren; ++child) {
        uint16_t handle = tree->poolNodeHandles[parent->payload.parent.firstChildIndex + child];
        float currentWeight = handle != 0
            ? xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot]
                  .currentWeight
            : 0.0f;
        float siblingWeight;
        if (parent->payload.parent.firstChildIndex + child == animIndex) {
            /* 0x0049b707..0x0049b720 is the inlined Q_fabs: the difference
             * is stored to its binary32 argument home and the sign bit is
             * cleared in an integer register. */
            siblingWeight = Q_fabs(weight - currentWeight);
        } else {
            siblingWeight = currentWeight;
        }

        /* 0x0049b726 loads the sibling weight and compares it with the
         * running maximum. */
        if (siblingWeight > maxWeight) {
            maxWeight = siblingWeight;
        }
    }

    /* 0x0049b8ec..0x0049b8f4 stores this product for child calls, while its
     * retained x87 value controls the epsilon clamp. */
    siblingBlendTime = maxWeight * blendTime;
    if (siblingBlendTime < XANIM_BLEND_TIME_EPSILON) {
        siblingBlendTime = 0.0f;
    }

    for (child = 0; child < numChildren; ++child) {
        if (parent->payload.parent.firstChildIndex + child != animIndex) {
            XAnimClearGoalWeight(tree, parent->payload.parent.firstChildIndex + child, siblingBlendTime);
        }
    }
}

/* Source: CoDUOMP.exe 0x0049b940..0x0049b993.
 * Name: same-module Mac symbol XAnimSetCompleteGoalWeightKnob. */
void XAnimSetCompleteGoalWeightKnob(XAnimTree *tree,
                                    uint32_t animIndex, float weight,
                                    float blendTime, float rate,
                                    uint16_t notifyName, uint16_t notifyType,
                                    qboolean restart)
{
    if (weight < XANIM_BLEND_TIME_EPSILON) {
        weight = 0.0f;
    }

    XAnimClearGoalWeightKnobInternal(
        tree, animIndex, weight, blendTime);
    XAnimSetCompleteGoalWeight(tree, animIndex, weight, blendTime, rate,
                               notifyName, notifyType, restart);
}

/* Source: CoDUOMP.exe 0x0049b9a0..0x0049bae2.
 * Name: same-module Mac symbol XAnimSetCompleteGoalWeightKnobAll. */
int32_t XAnimSetCompleteGoalWeightKnobAll(
    XAnimTree *tree, uint32_t animIndex, uint32_t knobIndex,
    float weight, float blendTime, float rate, uint16_t notifyName,
    uint16_t notifyType, qboolean restart)
{
    int32_t result;
    uint32_t parentIndex;

    xanim_curTree = tree;
    if (weight < XANIM_BLEND_TIME_EPSILON) {
        weight = 0.0f;
    }

    XAnimClearGoalWeightKnobInternal(
        tree, animIndex, weight, blendTime);
    result = XAnimSetGoalWeightInternal(
        animIndex, weight, blendTime, rate, false, notifyName, notifyType);
    XAnimEnsureGoalWeightParent(animIndex, blendTime);
    XAnimUpdateSyncTime(animIndex, restart);
    if (xanim_poolPayloadSlot != 0) {
        XAnimUpdateServerNotify(animIndex);
    }

    parentIndex = animIndex;
    while (parentIndex != 0) {
        parentIndex =
            tree->sourceTree->entries[parentIndex].parentIndex;
        if (parentIndex == knobIndex) {
            return result;
        }

        XAnimClearGoalWeightKnobInternal(
            tree, parentIndex, 1.0f, blendTime);
        XAnimSetGoalWeightInternal(parentIndex, 1.0f, blendTime, 1.0f,
                                   false, 0, 0);
        XAnimUpdateSyncTime(parentIndex, restart);
        if (xanim_poolPayloadSlot != 0) {
            XAnimUpdateServerNotify(parentIndex);
        }
    }

    return XANIM_GOAL_WEIGHT_RESULT_KNOB_NOT_ANCESTOR;
}

/* Source: CoDUOMP.exe 0x0049baf0..0x0049bb43.
 * Name: same-module Mac symbol XAnimSetGoalWeightKnob. */
int32_t XAnimSetGoalWeightKnob(XAnimTree *tree,
                               uint32_t animIndex, float weight,
                               float blendTime, float rate,
                               uint16_t notifyName, uint16_t notifyType,
                               qboolean restart)
{
    if (weight < XANIM_BLEND_TIME_EPSILON) {
        weight = 0.0f;
    }

    XAnimClearGoalWeightKnobInternal(
        tree, animIndex, weight, blendTime);
    return XAnimSetGoalWeight(tree, animIndex, weight, blendTime, rate,
                              notifyName, notifyType, restart);
}

/* Source: CoDUOMP.exe 0x0049bb50..0x0049bba2.
 * Name: same-module Mac symbol XAnimClearChildGoalWeights. */
void XAnimClearChildGoalWeights(XAnimTree *tree,
                                uint32_t animIndex, float blendTime)
{
    XAnimEntry *entry;
    int numChildren;
    int i;

    if (blendTime < XANIM_BLEND_TIME_EPSILON) {
        blendTime = 0.0f;
    }

    entry = &tree->sourceTree->entries[animIndex];
    numChildren = entry->childCount;
    for (i = 0; i < numChildren; i++) {
        XAnimClearGoalWeight(
            tree, entry->payload.parent.firstChildIndex + i, blendTime);
    }
}
#endif

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 8
/* Source: CoDUOMP.exe 0x0049bd10..0x0049bd97.
 * Name: same-module Mac symbol XAnimGetDescendantWithGreatestWeight. */
uint32_t XAnimGetDescendantWithGreatestWeight(uint32_t animIndex)
{
    XAnimEntry *entry =
        &xanim_curTree->sourceTree->entries[animIndex];
    float greatestWeight;
    uint32_t greatestDescendant;
    int32_t child;
    if (entry->childCount == 0) {
        return animIndex;
    }

    greatestWeight = 0.0f;
    greatestDescendant = 0;
    for (child = 0; child < entry->childCount; ++child) {
        float weight =
            xanim_infoPoolNodes[xanim_curTree->poolNodeHandles[entry->payload.parent.firstChildIndex + child]]
                .states[xanim_poolPayloadSlot].targetWeight;

        /* Windows 0x0049bd5c..0x0049bd72 and Linux
         * 0x080c0556..0x080c0563 both take this path for an unordered
         * comparison as well as for weight > greatestWeight. */
        if (!(weight <= greatestWeight)) {
            uint32_t descendant =
                XAnimGetDescendantWithGreatestWeight(entry->payload.parent.firstChildIndex + child);
            if (descendant != 0) {
                greatestWeight = weight;
                greatestDescendant = descendant;
            }
        }
    }
    return greatestDescendant;
}

/* Source: CoDUOMP.exe 0x0049bda0..0x0049bf32; coduo_lnxded
 * 0x080c05a2..0x080c0803.
 * Name: same-module Mac symbol XAnimSetGoalWeightInternal. */
int32_t XAnimSetGoalWeightInternal(uint32_t animIndex, float weight,
                                   float blendTime, float rate,
                                   bool create, uint16_t notifyName,
                                   uint16_t notifyType)
{
    uint16_t handle;
    XAnimInfo *node;
    float weightDifference;
    XAnimEntry *entry;

    handle = xanim_curTree->poolNodeHandles[animIndex];
    if (!handle) {
        if (weight == 0.0f && !create)
            return XANIM_GOAL_WEIGHT_RESULT_OK;

        node = XAnimAllocInfo(xanim_curTree, animIndex);
        Com_Memset(node->states, 0, sizeof(node->states));
        node->notifyName = 0;
        node->notifyIndex = XANIM_NOTIFY_INDEX_NONE;
        node->notifyChildIndex = XANIM_NOTIFY_CHILD_NONE;
        node->notifyType = 0;
    } else {
        node = &xanim_infoPoolNodes[handle];
        if (xanim_poolPayloadSlot && node->notifyName)
            SL_RemoveRefToString(node->notifyName);
    }

    if (!animIndex) {
        weight = 1.0f;
        blendTime = 0.0f;
        rate = 1.0f;
    }

    /* 0x0049be4f..0x0049be81: the absolute difference is rounded through a
     * float slot; the product stays on the x87 stack across its field store
     * and the binary32 epsilon comparison. */
    weightDifference = weight - node->states[xanim_poolPayloadSlot].currentWeight;
    node->states[xanim_poolPayloadSlot].targetWeight = weight;
    weightDifference = Q_fabs(weightDifference);
    node->states[xanim_poolPayloadSlot].weightBlendTimeRemaining = weightDifference * blendTime;
    if (weightDifference * blendTime < XANIM_BLEND_TIME_EPSILON) {
        node->states[xanim_poolPayloadSlot].weightBlendTimeRemaining = 0.0f;
        node->states[xanim_poolPayloadSlot].currentWeight = weight;
    } else if (node->states[xanim_poolPayloadSlot].currentWeight == 0.0f) {
        node->states[xanim_poolPayloadSlot].currentWeight = weight * XANIM_BLEND_TIME_EPSILON;
    }
    node->states[xanim_poolPayloadSlot].rateScale = rate;

    /* 0x49bec2 places the client-slot notifyType store after the server
     * notify block and shares its return. */
    if (xanim_poolPayloadSlot) {
        node->notifyName = notifyName;
        if (notifyName)
            SL_AddRefToString(notifyName);
        node->notifyIndex = XANIM_NOTIFY_INDEX_NONE;

        entry = &xanim_curTree->sourceTree->entries[animIndex];
        if (!notifyName || !entry->childCount ||
            !(entry->payload.parent.flags & (XANIM_PROPERTY_LOOP_SYNC | XANIM_PROPERTY_NON_LOOP_SYNC))) {
            node->notifyChildIndex = XANIM_NOTIFY_CHILD_NONE;
            return XANIM_GOAL_WEIGHT_RESULT_OK;
        }

        node->notifyChildIndex = (uint16_t)XAnimGetDescendantWithGreatestWeight(animIndex);
        if (node->notifyChildIndex == XANIM_NOTIFY_CHILD_NONE)
            return XANIM_GOAL_WEIGHT_RESULT_NO_NOTIFY_DESCENDANT;
    } else {
        node->notifyType = notifyType;
    }
    return XANIM_GOAL_WEIGHT_RESULT_OK;
}
#endif

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 9
/* Source: CoDUOMP.exe 0x0049c1a0..0x0049c1fb.
 * Name: exact same-module Mac symbol XAnimUpdateServerNotify. */
void XAnimUpdateServerNotify(uint32_t animIndex)
{
    uint16_t handle = xanim_curTree->poolNodeHandles[animIndex];
    XAnimInfo *node = &xanim_infoPoolNodes[handle];
    XAnimState *secondary;
    XAnimEntry *entry;

    if (node->notifyName == 0) {
        return;
    }

    secondary = &node->states[XANIM_USER_SERVER];
    if (secondary->time == 1.0f) {
        node->notifyIndex = XANIM_NOTIFY_INDEX_NONE;
        return;
    }

    entry =
        &xanim_curTree->sourceTree->entries[animIndex];
    if (entry->childCount != 0) {
        if (node->notifyChildIndex == XANIM_NOTIFY_CHILD_NONE) {
            return;
        }
        entry = &xanim_curTree->sourceTree
                     ->entries[node->notifyChildIndex];
    }

    node->notifyIndex = (int16_t)XAnimGetNextNotifyTime(
        entry, node, secondary->time);
}

/* Source: CoDUOMP.exe 0x0049c200..0x0049c29b.
 * Name: same-module Mac symbol XAnimUpdateSyncTimeChildren. */
void XAnimUpdateSyncTimeChildren(uint32_t animIndex,
                                 XAnimInfo *source)
{
    XAnimEntry *entry =
        &xanim_curTree->sourceTree->entries[animIndex];
    int32_t child;

    for (child = 0; child < entry->childCount; ++child) {
        uint32_t childIndex =
            entry->payload.parent.firstChildIndex + (uint32_t)child;
        uint16_t handle = xanim_curTree->poolNodeHandles[childIndex];

        if (handle == 0) {
            continue;
        }

        XAnimCopyTimes(source, &xanim_infoPoolNodes[handle]);
        if (xanim_poolPayloadSlot != 0) {
            XAnimUpdateServerNotify(childIndex);
        }
        XAnimUpdateSyncTimeChildren(childIndex, source);
    }
}

/* Source: CoDUOMP.exe 0x0049c2a0..0x0049c49a.
 * Name: same-module Mac symbol XAnimUpdateSyncTime. */
void XAnimUpdateSyncTime(uint32_t animIndex, qboolean restart)
{
    uint32_t syncNodeIndex = animIndex;
    XAnimEntry *entry;

    while (syncNodeIndex != XANIM_ROOT_NODE_INDEX) {
        uint16_t handle =
            xanim_curTree->poolNodeHandles[syncNodeIndex];
        XAnimInfo *node = &xanim_infoPoolNodes[handle];
        XAnimEntry *entry =
            &xanim_curTree->sourceTree->entries[syncNodeIndex];

        if (entry->childCount != 0 &&
            (entry->payload.parent.flags &
             XANIM_PROPERTY_NOTIFY_SOURCE) != 0) {
            if (restart != qfalse ||
                !XAnimHasEffectiveParentWeight(
                    xanim_curTree, (uint32_t)syncNodeIndex) ||
                !XAnimHasEffectiveChildWeight(
                    xanim_curTree, (uint32_t)syncNodeIndex)) {
                if (xanim_poolPayloadSlot == 0) {
                    XAnimInitServerTime(node);
                } else {
                    XAnimInitClientTime(node);
                }
            }

            XAnimUpdateSyncTimeChildren(animIndex, node);
            while (animIndex != syncNodeIndex) {
                uint16_t animHandle =
                    xanim_curTree->poolNodeHandles[animIndex];
                XAnimCopyTimes(node, &xanim_infoPoolNodes[animHandle]);
                if (xanim_poolPayloadSlot != 0) {
                    /* XAnimUpdateServerNotify (0x0049c1a0) as LTCG inlines it here
                     * (0x0049c3ff..0x0049c462); its other callers keep the call. */
                    XAnimInfo *notifyNode = &xanim_infoPoolNodes[xanim_curTree->poolNodeHandles[animIndex]];

                    if (notifyNode->notifyName != 0) {
                        XAnimState *secondary = &notifyNode->states[XANIM_USER_SERVER];

                        if (secondary->time == 1.0f) {
                            notifyNode->notifyIndex = XANIM_NOTIFY_INDEX_NONE;
                        } else {
                            XAnimEntry *notifyEntry = &xanim_curTree->sourceTree->entries[animIndex];

                            if (notifyEntry->childCount == 0 || notifyNode->notifyChildIndex != XANIM_NOTIFY_CHILD_NONE) {
                                if (notifyEntry->childCount != 0)
                                    notifyEntry = &xanim_curTree->sourceTree->entries[notifyNode->notifyChildIndex];
                                notifyNode->notifyIndex = (int16_t)XAnimGetNextNotifyTime(notifyEntry, notifyNode, secondary->time);
                            }
                        }
                    }
                }
                animIndex =
                    xanim_curTree->sourceTree->entries[animIndex]
                        .parentIndex;
            }
            return;
        }

        syncNodeIndex = entry->parentIndex;
    }

    entry =
        &xanim_curTree->sourceTree->entries[animIndex];
    if (entry->childCount == 0 &&
        (restart != qfalse ||
         !XAnimHasEffectiveParentWeight(
             xanim_curTree, (uint32_t)animIndex) ||
         !XAnimHasEffectiveChildWeight(
             xanim_curTree, (uint32_t)animIndex))) {
        if (xanim_poolPayloadSlot == 0) {
            XAnimInitServerTime(&xanim_infoPoolNodes[xanim_curTree->poolNodeHandles[animIndex]]);
        } else {
            XAnimInitClientTime(&xanim_infoPoolNodes[xanim_curTree->poolNodeHandles[animIndex]]);
        }
    }
}

/* Source: CoDUOMP.exe 0x0049c4a0..0x0049c4e0.
 * Name: same-module Mac symbol XAnimEnsureGoalWeightParent. */
void XAnimEnsureGoalWeightParent(uint32_t animIndex, float blendTime)
{
    while (animIndex != 0) {
        animIndex =
            xanim_curTree->sourceTree->entries[animIndex].parentIndex;
        if (xanim_curTree->poolNodeHandles[animIndex] != 0) {
            return;
        }

        XAnimSetGoalWeightInternal(animIndex, 0.0f, blendTime, 1.0f,
                                   true, 0, 0);
    }
}

/* Source: CoDUOMP.exe 0x0049c4f0..0x0049c55a.
 * Name: same-module Mac symbol XAnimSetGoalWeight. */
int32_t XAnimSetGoalWeight(XAnimTree *tree, uint32_t animIndex,
                           float weight, float blendTime, float rate,
                           uint16_t notifyName, uint16_t notifyType,
                           qboolean restart)
{
    int32_t result;

    xanim_curTree = tree;
    if (weight < XANIM_BLEND_TIME_EPSILON) {
        weight = 0.0f;
    }

    result = XAnimSetGoalWeightInternal(
        animIndex, weight, blendTime, rate, false, notifyName, notifyType);
    XAnimEnsureGoalWeightParent(animIndex, blendTime);
    XAnimUpdateSyncTime(animIndex, restart);
    if (xanim_poolPayloadSlot != 0) {
        XAnimUpdateServerNotify(animIndex);
    }
    return result;
}

/* Source: CoDUOMP.exe 0x0049c560..0x0049c580.
 * Name: same-module Mac symbol XAnimSetAnimRate. */
void XAnimSetAnimRate(XAnimTree *tree, uint32_t animIndex,
                      float rate)
{
    uint16_t handle;

    xanim_curTree = tree;
    handle = tree->poolNodeHandles[animIndex];

    xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot].rateScale = rate;
}
#endif

#if !defined(XANIM_RUNTIME_C_PIECE) || XANIM_RUNTIME_C_PIECE == 10
/* Source: CoDUOMP.exe 0x0049c5e0..0x0049c6a2.
 * Name: same-module Mac symbol XAnimSetCompleteGoalWeight. */
void XAnimSetCompleteGoalWeight(XAnimTree *tree,
                                uint32_t animIndex, float weight,
                                float blendTime, float rate,
                                uint16_t notifyName, uint16_t notifyType,
                                qboolean restart)
{
    uint32_t parentIndex;

    xanim_curTree = tree;
    if (weight < XANIM_BLEND_TIME_EPSILON) {
        weight = 0.0f;
    }

    XAnimSetGoalWeightInternal(animIndex, weight, blendTime, rate,
                               false, notifyName, notifyType);

    parentIndex = animIndex;
    while (parentIndex != 0) {
        uint16_t handle;

        parentIndex =
            tree->sourceTree->entries[parentIndex].parentIndex;
        handle = tree->poolNodeHandles[parentIndex];

        if (handle == 0 ||
            xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot]
                    .targetWeight == 0.0f) {
            XAnimSetGoalWeightInternal(parentIndex, 1.0f, blendTime,
                                       1.0f, false, 0, 0);
        }
    }

    XAnimUpdateSyncTime(animIndex, restart);
    if (xanim_poolPayloadSlot != 0) {
        XAnimUpdateServerNotify(animIndex);
    }
}
#endif
