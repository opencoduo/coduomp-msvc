#ifndef ANIMATION_DIAGNOSTICS_C_DECLS
#define ANIMATION_DIAGNOSTICS_C_DECLS
#include "animation_private.h"
#endif /* ANIMATION_DIAGNOSTICS_C_DECLS */

#if !defined(ANIMATION_DIAGNOSTICS_C_PIECE) || ANIMATION_DIAGNOSTICS_C_PIECE == 1
/*
 * Both authoritative bodies enumerate the same model and bone fields, decode
 * the same byte-pair trace-remap string, and issue the same print sequence:
 * CoDUOMP.exe 0x00493a00..0x00493b40 and coduo_lnxded
 * 0x080c53b6..0x080c5560.  The supporting PowerPC body is at PEF file offset
 * 0x000f9bd0..0x000f9d58.
 */
void DObjDumpInfo(const DObj *obj)
{
    int32_t modelCount;
    int32_t modelBoneBase;
    int32_t modelIndex;
    int32_t boneCount;
    int32_t boneIndex;

    if (obj == NULL) {
        Com_Printf("No Dobj\n");
        return;
    }

    Com_Printf("\nModels:\n");

    modelCount = obj->modelCount;
    modelBoneBase = 0;
    for (modelIndex = 0; modelIndex < modelCount;
         ++modelIndex) {
        const XModel *model = obj->models[modelIndex];

        Com_Printf("%d: '%s'\n", modelBoneBase, model->name);
        modelBoneBase += XModelNumBones(model);
    }

    Com_Printf("\nBones:\n");
    boneCount = obj->boneCount;
    for (boneIndex = 0; boneIndex < boneCount; ++boneIndex) {
        Com_Printf("Bone %d: '%s'\n", boneIndex,
                   DObjGetBoneName(obj, boneIndex));
    }

    if (obj->tracePartRemapHandle) {
        const uint8_t *duplicatePart;

        Com_Printf("\nPart duplicates:\n");
        /* Linux 0x080c54df re-reads both pair bytes for each argument; there
         * are no source/target locals. */
        for (duplicatePart = ((const DObjTracePartRemap *)SL_ConvertToString(obj->tracePartRemapHandle))->duplicatePairs;
             *duplicatePart; duplicatePart += 2) {
            Com_Printf("%d ('%s') -> %d ('%s')\n", duplicatePart[0] - 1, DObjGetBoneName(obj, duplicatePart[0] - 1),
                       duplicatePart[1] - 1, DObjGetBoneName(obj, duplicatePart[1] - 1));
        }
    } else {
        Com_Printf("\nNo part duplicates.\n");
    }

    Com_Printf("\n");
}
#endif

#if !defined(ANIMATION_DIAGNOSTICS_C_PIECE) || ANIMATION_DIAGNOSTICS_C_PIECE == 2
/*
 * The authoritative client and dedicated-server bodies retain the same tree
 * walk, branch graph, notetrack lookup, format strings, and print order:
 *
 *   CoDUOMP.exe  0x0049a460..0x0049a783
 *   coduo_lnxded 0x080be3ca..0x080be80e
 *   CoD UO MP PEF file offset 0x000ec3b0..0x000ec7b4
 *
 * Windows keeps the leaf time subtraction, wrap addition, and frequency
 * division live in x87 under the process PC=53 policy until the vararg double
 * store.  Linux stores each result to binary32 before the next operation under
 * its PC=64 policy.  The two complete bodies preserve that observable target
 * difference without splitting the common diagnostic subsystem.
 */
void XAnimDisplay(XAnimTree *tree, uint32_t animIndex, int32_t depth)
{
    uint16_t handle = tree->poolNodeHandles[animIndex];
    XAnimEntry *entry;
    XAnimInfo *node;
    XAnimState *payload;
    int32_t indent;
    int32_t child;
    int numChildren;

    if (handle == 0) {
        return;
    }

    /* Retail 0x49a480 reads the source tree only after the handle test and
     * the child count before the weight test. */
    entry = &tree->sourceTree->entries[animIndex];
    numChildren = entry->childCount;
    node = &xanim_infoPoolNodes[handle];
    payload = &node->states[xanim_poolPayloadSlot];

    if (payload->currentWeight == 0.0f) {
        return;
    }

    for (indent = 0; indent < depth; ++indent) {
        Com_Printf(" ");
    }

    if (numChildren == 0) {
        XAnimParts *record = entry->payload.leafAsset->data.xanimParts;
        float realTimeDelta = payload->time - payload->oldTime;

        if (realTimeDelta < 0.0f) {
            realTimeDelta += 1.0f;
        }
        if (record->frequency != 0.0f) {
            realTimeDelta /= record->frequency;
        } else {
            realTimeDelta = 0.0f;
        }

        /* Notify arm first: matches the retail literal order (0x005a1a24..0x005a1b58); code unchanged. */
        if (xanim_poolPayloadSlot != 0 && node->notifyName != 0) {
            /* Retail 0x49a551 falls through to the notetrack time and
             * jumps to the 1.0 constant for a negative index. */
            float notifyWeight =
                node->notifyIndex >= 0
                    ? record->noteTracks[node->notifyIndex].time
                    : 1.0f;

            Com_Printf("(name) %s: (weight) %f -> %f, "
                       "(time) %f -> %f, (realtimedelta) %f, "
                       "'%s' (%f)\n",
                       entry->payload.leafAsset->name,
                       (double)payload->currentWeight,
                       (double)payload->targetWeight,
                       (double)payload->oldTime,
                       (double)payload->time,
                       (double)realTimeDelta,
                       SL_ConvertToString(node->notifyName),
                       (double)notifyWeight);
        } else {
            Com_Printf("(name) %s: (weight) %f -> %f, "
                       "(time) %f -> %f, (realtimedelta) %f\n",
                       entry->payload.leafAsset->name,
                       (double)payload->currentWeight,
                       (double)payload->targetWeight,
                       (double)payload->oldTime,
                       (double)payload->time,
                       (double)realTimeDelta);
        }
        return;
    }

    /* Retail 0x49a603 and 0x49a6ed fall through the inlined XAnimHasTime
     * test into the timed prints; the untimed print is the jump target. */
    /* Notify arm first, as in the leaf case above. */
    if (xanim_poolPayloadSlot != 0 && node->notifyName != 0) {
        /* Retail 0x49a621 converts the notify name inside each branch,
         * after the inlined XAnimHasTime test. */
        if (XAnimHasTime(tree->sourceTree, animIndex)) {
            if (node->notifyChildIndex == 0) {
                Com_Printf("(index) %d: (weight) %f -> %f, "
                           "(time) %f -> %f, '%s'\n",
                           animIndex, (double)payload->currentWeight,
                           (double)payload->targetWeight,
                           (double)payload->oldTime,
                           (double)payload->time, SL_ConvertToString(node->notifyName));
            } else {
                XAnimEntry *sourceEntry =
                    &tree->sourceTree->entries[node->notifyChildIndex];
                XAnimParts *sourceRecord =
                    sourceEntry->payload.leafAsset->data.xanimParts;
                float notifyWeight =
                    node->notifyIndex >= 0
                        ? sourceRecord->noteTracks[node->notifyIndex].time
                        : 1.0f;

                Com_Printf("(index) %d: (weight) %f -> %f, "
                           "(time) %f -> %f, '%s', (%f)\n",
                           animIndex, (double)payload->currentWeight,
                           (double)payload->targetWeight,
                           (double)payload->oldTime,
                           (double)payload->time, SL_ConvertToString(node->notifyName),
                           (double)notifyWeight);
            }
        } else {
            Com_Printf("(index) %d: (weight) %f -> %f, '%s'\n",
                       animIndex, (double)payload->currentWeight,
                       (double)payload->targetWeight, SL_ConvertToString(node->notifyName));
        }
    } else {
        if (XAnimHasTime(tree->sourceTree, animIndex)) {
            Com_Printf("(index) %d: (weight) %f -> %f, "
                       "(time) %f -> %f\n",
                       animIndex, (double)payload->currentWeight,
                       (double)payload->targetWeight,
                       (double)payload->oldTime,
                       (double)payload->time);
        } else {
            Com_Printf("(index) %d: (weight) %f -> %f\n", animIndex,
                       (double)payload->currentWeight,
                       (double)payload->targetWeight);
        }
    }

    for (child = 0; child < numChildren; ++child) {
        XAnimDisplay(tree, entry->payload.parent.firstChildIndex + child,
                     depth + 1);
    }
}
#endif

#if !defined(ANIMATION_DIAGNOSTICS_C_PIECE) || ANIMATION_DIAGNOSTICS_C_PIECE == 3
/*
 * The client and dedicated-server bodies test the runtime-tree pointer,
 * display the root at depth zero, and print the same trailing newline:
 * CoDUOMP.exe 0x0049b040..0x0049b06b and coduo_lnxded
 * 0x080bf59a..0x080bf5e0.  The supporting PowerPC body is at PEF file offset
 * 0x000eb410..0x000eb460.
 */
void DObjDisplayAnim(const DObj *obj)
{
    if (obj->runtimeTree == NULL) {
        Com_Printf("NO TREE\n");
        return;
    }

    XAnimDisplay(obj->runtimeTree, 0, 0);
    Com_Printf("\n");
}
#endif
