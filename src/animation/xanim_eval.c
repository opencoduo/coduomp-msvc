#ifndef XANIM_EVAL_C_DECLS
#define XANIM_EVAL_C_DECLS
#include "compat/coduo_compiler.h"
#include "xanim_eval.h"

#include "animation_private.h"
#include "xanim_asset_load.h"

#include <math.h>
#include <string.h>

#define XANIM_PACKED_SHORT_SCALE 3.0518509447574615e-05f
/* The relative-delta rotation lanes accumulate products of TWO int16-packed
 * rotation samples, so XAnimCalcRelDeltaParts scales by the SQUARE of the
 * packed-short scale: bits 0x30800200 (CoDUOMP.exe fmuls [0x5b9e14] at
 * 0x498009, coduo_lnxded rodata 0x80ea1bc), each binary's only reference. */
#define XANIM_PACKED_SHORT_SCALE_SQUARED 9.313794180343393e-10f

enum {
    XANIM_EVAL_TREE_ROOT_NODE = 0,
    XANIM_EVAL_SKIP_LAST_PART_BIT = 0x80
};

/* NOT_FROM_ORIGINAL_SOURCE: named lanes of the six-float carrier in the
 * retail XAnimCalcDelta* signatures.  Keeping the carrier an actual float
 * array preserves the canonical ABI without aliasing it through a struct. */
enum {
    XANIM_DELTA_ROTATION_0 = 0,
    XANIM_DELTA_ROTATION_1,
    XANIM_DELTA_TRANSLATION_WEIGHT,
    XANIM_DELTA_TRANSLATION_0,
    XANIM_DELTA_TRANSLATION_1,
    XANIM_DELTA_TRANSLATION_2,
    XANIM_DELTA_LANE_COUNT
};

typedef float xanim_delta_t[XANIM_DELTA_LANE_COUNT];

typedef float xanim_eval_fraction_t;
#endif /* XANIM_EVAL_C_DECLS */

#if !defined(XANIM_EVAL_C_PIECE) || XANIM_EVAL_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00497000..0x004973e1;
 * coduo_lnxded 0x080b9b72.
 * Name: same-module Mac symbol XAnimCalcPartsSmallIndices.  The Linux body gives the local
 * declaration order, the separate current and next key-frame pointers and
 * the unrolled translation lanes. */
void XAnimCalcPartsSmallIndices(XAnimParts *record,
                                const uint8_t *partRemap, float time,
                                float weight, DObjAnimMat *parts)
{
    DObjAnimMat *part;
    int32_t i;
    const int16_t *quatFrame;
    const int16_t *nextQuatFrame;
    const float *transFrame;
    const float *nextTransFrame;
    const xanim_int16_vec4_t *quat4Frames;
    const xanim_int16_vec2_t *quat2Frames;
    vec3_t *transFrames;
    xanim_part_stream_pair_t *partStreams;
    float scaledWeight;
    int32_t partIndex;
    int32_t frameIndex;
    float frameFrac;
    int32_t size;
    int32_t keyFrameIndex;
    float keyFrameLerpFrac;
    xanim_rotation_stream_t *quat;
    xanim_translation_stream_t *trans;
    int32_t numParts;
    int32_t frameCount;
    const uint8_t *rotationBits;

    frameCount = record->frameCountMinusOne;
    scaledWeight = weight * XANIM_PACKED_SHORT_SCALE;
    frameFrac = frameCount * time;
    frameIndex = (int32_t)frameFrac;
    rotationBits = record->compressedRotationBits;
    numParts = (int16_t)record->partNameHandles[0];
    for (i = 0; i < numParts; ++i) {
        partIndex = partRemap[i];
        if (((const char *)xanim_ignoreBits)[partIndex >> 3] & (1 << (partIndex & 7)))
            continue;

        part = &parts[partIndex];
        partStreams = &record->partStreamPairs[i];
        quat = partStreams->rotation;
        if (((const char *)rotationBits)[i >> 3] & (1 << (i & 7))) {
            if (quat) {
                size = quat->frameIndex;
                if (!size) {
                    part->quat[2] += quat->data.inlinePrefix.lane0 * scaledWeight;
                    part->quat[3] += quat->data.inlinePrefix.lane1 * scaledWeight;
                } else {
                    if (size < frameCount) {
                        keyFrameIndex = GetTimeIndexSmall(time, quat->tail.byteKeys, size, frameIndex);
                        keyFrameLerpFrac = (frameFrac - quat->tail.byteKeys[keyFrameIndex]) /
                                           (quat->tail.byteKeys[keyFrameIndex + 1] - quat->tail.byteKeys[keyFrameIndex]);
                    } else {
                        keyFrameIndex = frameIndex;
                        keyFrameLerpFrac = frameFrac - keyFrameIndex;
                    }
                    quat2Frames = quat->data.frames2;
                    quatFrame = quat2Frames[keyFrameIndex].components;
                    nextQuatFrame = quat2Frames[keyFrameIndex + 1].components;
                    part->quat[2] += (quatFrame[0] + (nextQuatFrame[0] - quatFrame[0]) * keyFrameLerpFrac) * scaledWeight;
                    part->quat[3] += (quatFrame[1] + (nextQuatFrame[1] - quatFrame[1]) * keyFrameLerpFrac) * scaledWeight;
                }
            } else {
                part->quat[3] += weight;
            }
        } else {
            size = quat->frameIndex;
            if (!size) {
                part->quat[0] += quat->data.inlinePrefix.lane0 * scaledWeight;
                part->quat[1] += quat->data.inlinePrefix.lane1 * scaledWeight;
                part->quat[2] += quat->tail.inlineFull.lane2 * scaledWeight;
                part->quat[3] += quat->tail.inlineFull.lane3 * scaledWeight;
            } else {
                if (size < frameCount) {
                    keyFrameIndex = GetTimeIndexSmall(time, quat->tail.byteKeys, size, frameIndex);
                    keyFrameLerpFrac = (frameFrac - quat->tail.byteKeys[keyFrameIndex]) /
                                       (quat->tail.byteKeys[keyFrameIndex + 1] - quat->tail.byteKeys[keyFrameIndex]);
                } else {
                    keyFrameIndex = frameIndex;
                    keyFrameLerpFrac = frameFrac - keyFrameIndex;
                }
                quat4Frames = quat->data.frames4;
                quatFrame = quat4Frames[keyFrameIndex].components;
                nextQuatFrame = quat4Frames[keyFrameIndex + 1].components;
                part->quat[0] += (quatFrame[0] + (nextQuatFrame[0] - quatFrame[0]) * keyFrameLerpFrac) * scaledWeight;
                part->quat[1] += (quatFrame[1] + (nextQuatFrame[1] - quatFrame[1]) * keyFrameLerpFrac) * scaledWeight;
                part->quat[2] += (quatFrame[2] + (nextQuatFrame[2] - quatFrame[2]) * keyFrameLerpFrac) * scaledWeight;
                part->quat[3] += (quatFrame[3] + (nextQuatFrame[3] - quatFrame[3]) * keyFrameLerpFrac) * scaledWeight;
            }
        }

        trans = partStreams->translation;
        if (trans) {
            size = trans->frameIndex;
            if (!size) {
                part->translation[0] += weight * trans->data.inlineLane0;
                part->translation[1] += weight * trans->inlineLanes.lane1;
                part->translation[2] += weight * trans->inlineLanes.lane2;
            } else {
                if (size < frameCount) {
                    keyFrameIndex = GetTimeIndexSmall(time, trans->key.byteKeys, size, frameIndex);
                    keyFrameLerpFrac = (frameFrac - trans->key.byteKeys[keyFrameIndex]) /
                                       (trans->key.byteKeys[keyFrameIndex + 1] - trans->key.byteKeys[keyFrameIndex]);
                } else {
                    keyFrameIndex = frameIndex;
                    keyFrameLerpFrac = frameFrac - keyFrameIndex;
                }
                transFrames = trans->data.frames;
                transFrame = transFrames[keyFrameIndex];
                nextTransFrame = transFrames[keyFrameIndex + 1];
                part->translation[0] += ((nextTransFrame[0] - transFrame[0]) * keyFrameLerpFrac + transFrame[0]) * weight;
                part->translation[1] += ((nextTransFrame[1] - transFrame[1]) * keyFrameLerpFrac + transFrame[1]) * weight;
                part->translation[2] += ((nextTransFrame[2] - transFrame[2]) * keyFrameLerpFrac + transFrame[2]) * weight;
            }
        }
        part->accumulatedWeight += weight;
    }
}

/* Source: CoDUOMP.exe 0x004973f0..0x004977d1;
 * coduo_lnxded 0x080ba17a.
 * Name: same-module Mac symbol XAnimCalcPartsLargeIndices.  The Linux body gives the local
 * declaration order, the separate current and next key-frame pointers and
 * the unrolled translation lanes. */
void XAnimCalcPartsLargeIndices(XAnimParts *record,
                                const uint8_t *partRemap, float time,
                                float weight, DObjAnimMat *parts)
{
    DObjAnimMat *part;
    int32_t i;
    const int16_t *quatFrame;
    const int16_t *nextQuatFrame;
    const float *transFrame;
    const float *nextTransFrame;
    const xanim_int16_vec4_t *quat4Frames;
    const xanim_int16_vec2_t *quat2Frames;
    vec3_t *transFrames;
    xanim_part_stream_pair_t *partStreams;
    float scaledWeight;
    int32_t partIndex;
    int32_t frameIndex;
    float frameFrac;
    int32_t size;
    int32_t keyFrameIndex;
    float keyFrameLerpFrac;
    xanim_rotation_stream_t *quat;
    xanim_translation_stream_t *trans;
    int32_t numParts;
    int32_t frameCount;
    const uint8_t *rotationBits;

    frameCount = record->frameCountMinusOne;
    scaledWeight = weight * XANIM_PACKED_SHORT_SCALE;
    frameFrac = frameCount * time;
    frameIndex = (int32_t)frameFrac;
    rotationBits = record->compressedRotationBits;
    numParts = (int16_t)record->partNameHandles[0];
    for (i = 0; i < numParts; ++i) {
        partIndex = partRemap[i];
        if (((const char *)xanim_ignoreBits)[partIndex >> 3] & (1 << (partIndex & 7)))
            continue;

        part = &parts[partIndex];
        partStreams = &record->partStreamPairs[i];
        quat = partStreams->rotation;
        if (((const char *)rotationBits)[i >> 3] & (1 << (i & 7))) {
            if (quat) {
                size = quat->frameIndex;
                if (!size) {
                    part->quat[2] += quat->data.inlinePrefix.lane0 * scaledWeight;
                    part->quat[3] += quat->data.inlinePrefix.lane1 * scaledWeight;
                } else {
                    if (size < frameCount) {
                        keyFrameIndex = GetTimeIndexLarge(time, quat->tail.shortKeys, size, frameIndex);
                        keyFrameLerpFrac = (frameFrac - quat->tail.shortKeys[keyFrameIndex]) /
                                           (quat->tail.shortKeys[keyFrameIndex + 1] - quat->tail.shortKeys[keyFrameIndex]);
                    } else {
                        keyFrameIndex = frameIndex;
                        keyFrameLerpFrac = frameFrac - keyFrameIndex;
                    }
                    quat2Frames = quat->data.frames2;
                    quatFrame = quat2Frames[keyFrameIndex].components;
                    nextQuatFrame = quat2Frames[keyFrameIndex + 1].components;
                    part->quat[2] += (quatFrame[0] + (nextQuatFrame[0] - quatFrame[0]) * keyFrameLerpFrac) * scaledWeight;
                    part->quat[3] += (quatFrame[1] + (nextQuatFrame[1] - quatFrame[1]) * keyFrameLerpFrac) * scaledWeight;
                }
            } else {
                part->quat[3] += weight;
            }
        } else {
            size = quat->frameIndex;
            if (!size) {
                part->quat[0] += quat->data.inlinePrefix.lane0 * scaledWeight;
                part->quat[1] += quat->data.inlinePrefix.lane1 * scaledWeight;
                part->quat[2] += quat->tail.inlineFull.lane2 * scaledWeight;
                part->quat[3] += quat->tail.inlineFull.lane3 * scaledWeight;
            } else {
                if (size < frameCount) {
                    keyFrameIndex = GetTimeIndexLarge(time, quat->tail.shortKeys, size, frameIndex);
                    keyFrameLerpFrac = (frameFrac - quat->tail.shortKeys[keyFrameIndex]) /
                                       (quat->tail.shortKeys[keyFrameIndex + 1] - quat->tail.shortKeys[keyFrameIndex]);
                } else {
                    keyFrameIndex = frameIndex;
                    keyFrameLerpFrac = frameFrac - keyFrameIndex;
                }
                quat4Frames = quat->data.frames4;
                quatFrame = quat4Frames[keyFrameIndex].components;
                nextQuatFrame = quat4Frames[keyFrameIndex + 1].components;
                part->quat[0] += (quatFrame[0] + (nextQuatFrame[0] - quatFrame[0]) * keyFrameLerpFrac) * scaledWeight;
                part->quat[1] += (quatFrame[1] + (nextQuatFrame[1] - quatFrame[1]) * keyFrameLerpFrac) * scaledWeight;
                part->quat[2] += (quatFrame[2] + (nextQuatFrame[2] - quatFrame[2]) * keyFrameLerpFrac) * scaledWeight;
                part->quat[3] += (quatFrame[3] + (nextQuatFrame[3] - quatFrame[3]) * keyFrameLerpFrac) * scaledWeight;
            }
        }

        trans = partStreams->translation;
        if (trans) {
            size = trans->frameIndex;
            if (!size) {
                part->translation[0] += weight * trans->data.inlineLane0;
                part->translation[1] += weight * trans->inlineLanes.lane1;
                part->translation[2] += weight * trans->inlineLanes.lane2;
            } else {
                if (size < frameCount) {
                    keyFrameIndex = GetTimeIndexLarge(time, trans->key.shortKeys, size, frameIndex);
                    keyFrameLerpFrac = (frameFrac - trans->key.shortKeys[keyFrameIndex]) /
                                       (trans->key.shortKeys[keyFrameIndex + 1] - trans->key.shortKeys[keyFrameIndex]);
                } else {
                    keyFrameIndex = frameIndex;
                    keyFrameLerpFrac = frameFrac - keyFrameIndex;
                }
                transFrames = trans->data.frames;
                transFrame = transFrames[keyFrameIndex];
                nextTransFrame = transFrames[keyFrameIndex + 1];
                part->translation[0] += ((nextTransFrame[0] - transFrame[0]) * keyFrameLerpFrac + transFrame[0]) * weight;
                part->translation[1] += ((nextTransFrame[1] - transFrame[1]) * keyFrameLerpFrac + transFrame[1]) * weight;
                part->translation[2] += ((nextTransFrame[2] - transFrame[2]) * keyFrameLerpFrac + transFrame[2]) * weight;
            }
        }
        part->accumulatedWeight += weight;
    }
}

/* Source: CoDUOMP.exe 0x004977e0..0x00497a00.
 * Name: same-module Mac symbol XAnimCalcNonLoopEnd. */
void XAnimCalcNonLoopEnd(XAnimParts *record,
                         const uint8_t *partRemap,
                         float weight, DObjAnimMat *parts)
{
    const uint8_t *skipBits = (const uint8_t *)xanim_ignoreBits;
    float scaledWeight = weight * XANIM_PACKED_SHORT_SCALE;
    int32_t partCount = (int16_t)record->partNameHandles[0];
    const uint8_t *rotationBits = record->compressedRotationBits;
    int32_t targetPart;

    for (targetPart = 0; targetPart < partCount; ++targetPart) {
        int32_t sourcePart = partRemap[targetPart];
        DObjAnimMat *part;
        xanim_part_stream_pair_t *streams;
        xanim_rotation_stream_t *primary;
        xanim_translation_stream_t *secondary;

        if (((const char *)skipBits)[sourcePart >> 3] & (1 << (sourcePart & 7))) {
            continue;
        }

        part = &parts[sourcePart];
        streams =
            &record->partStreamPairs[targetPart];
        primary = streams->rotation;

        if (((const char *)rotationBits)[targetPart >> 3] & (1 << (targetPart & 7))) {
            /* 0x497865 places the missing-stream arm after both sampled
             * arms. */
            if (primary != NULL) {
                if (primary->frameIndex == 0) {
                    part->quat[2] += (float)primary->data.inlinePrefix.lane0 * scaledWeight;
                    part->quat[3] += (float)primary->data.inlinePrefix.lane1 * scaledWeight;
                } else {
                    xanim_int16_vec2_t *frame;

                    frame =
                        &primary->data.frames2[primary->frameIndex];
                    part->quat[2] += (float)frame->components[0] * scaledWeight;
                    part->quat[3] += (float)frame->components[1] * scaledWeight;
                }
            } else {
                part->quat[3] += weight;
            }
        } else if (primary->frameIndex == 0) {
            part->quat[0] += (float)primary->data.inlinePrefix.lane0 * scaledWeight;
            part->quat[1] += (float)primary->data.inlinePrefix.lane1 * scaledWeight;
            part->quat[2] += (float)primary->tail.inlineFull.lane2 * scaledWeight;
            part->quat[3] += (float)primary->tail.inlineFull.lane3 * scaledWeight;
        } else {
            xanim_int16_vec4_t *frame;
            int32_t lane;

            frame =
                &primary->data.frames4[primary->frameIndex];
            for (lane = 0; lane < 4; ++lane) {
                part->quat[lane] += (float)frame->components[lane] * scaledWeight;
            }
        }

        secondary = streams->translation;
        if (secondary != NULL) {
            if (secondary->frameIndex == 0) {
                part->translation[0] += weight * secondary->data.inlineLane0;
                part->translation[1] += weight * secondary->inlineLanes.lane1;
                part->translation[2] += weight * secondary->inlineLanes.lane2;
            } else {
                float *frame;

                frame =
                    secondary->data.frames[secondary->frameIndex];
                part->translation[0] += weight * frame[0];
                part->translation[1] += weight * frame[1];
                part->translation[2] += weight * frame[2];
            }
        }

        part->accumulatedWeight += weight;
    }
}
#endif

#if !defined(XANIM_EVAL_C_PIECE) || XANIM_EVAL_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00497a60..0x00497b0f.
 * Name: exact same-module Mac symbol XAnimCalcData. */
void XAnimCalcData(fileData_t *entry,
                   XAnimToXModel *partRemap,
                   float weight, DObjAnimMat *parts,
                   float time)
{
    int32_t word;
    XAnimParts *record;

    for (word = 0; word < DOBJ_PART_BITSET_WORD_COUNT; ++word) {
        uint32_t sourcePartBits;

        memcpy(&sourcePartBits,
               &partRemap->partBits[(size_t)word * sizeof(sourcePartBits)],
               sizeof(sourcePartBits));
        xanim_usedBits[word] |=
            sourcePartBits & ~xanim_ignoreBits[word];
    }

    record = entry->data.xanimParts;
    if (time == 1.0f || record->frameCountMinusOne == 0) {
        XAnimCalcNonLoopEnd(
            record, partRemap->boneIndex, weight, parts);
    } else if (record->frameCountMinusOne <
               XANIM_SMALL_FRAME_KEY_LIMIT) {
        XAnimCalcPartsSmallIndices(
            record, partRemap->boneIndex, time, weight, parts);
    } else {
        XAnimCalcPartsLargeIndices(
            record, partRemap->boneIndex, time, weight, parts);
    }
}

/* Source: CoDUOMP.exe 0x00497b10..0x00497eee.
 * Name: exact same-module Mac symbol XAnimCalcDeltaParts.  Retail keeps the
 * byte-key and short-key bodies as two source copies; LTCG merges their
 * common translation tails. */
void XAnimCalcDeltaParts(XAnimParts *record,
                         vec2_t rotation, vec3_t move, float time)
{
    /* coduo_lnxded 0x080bac12 declares these locals in this order and keeps
     * separate current and next key-frame pointers. */
    const xanim_int16_vec2_t *quatFrame;
    const xanim_int16_vec2_t *nextQuatFrame;
    vec3_t *transFrame;
    vec3_t *nextTransFrame;
    const xanim_int16_vec2_t *quatFrames;
    vec3_t *transFrames;
    float frameFrac;
    int32_t frameIndex;
    xanim_part_stream_pair_t *deltaMotion;
    xanim_rotation_stream_t *quat;
    xanim_translation_stream_t *trans;
    int32_t size;
    int32_t keyFrameIndex;
    float keyFrameLerpFrac;
    int32_t frameCount;

    frameCount = record->frameCountMinusOne;
    if (time == 1.0f || !frameCount) {
        deltaMotion = record->deltaMotion;
        quat = deltaMotion->rotation;
        if (quat) {
            if (!quat->frameIndex) {
                rotation[0] = quat->data.inlinePrefix.lane0;
                rotation[1] = quat->data.inlinePrefix.lane1;
            } else {
                quatFrame = &quat->data.frames2[quat->frameIndex];
                rotation[0] = quatFrame->components[0];
                rotation[1] = quatFrame->components[1];
            }
        } else {
            rotation[0] = 0.0f;
            rotation[1] = 32767.0f;
        }

        trans = deltaMotion->translation;
        if (trans) {
            if (!trans->frameIndex) {
                move[0] = trans->data.inlineLane0;
                move[1] = trans->inlineLanes.lane1;
                move[2] = trans->inlineLanes.lane2;
            } else {
                transFrame = &trans->data.frames[trans->frameIndex];
                move[0] = transFrame[0][0];
                move[1] = transFrame[0][1];
                move[2] = transFrame[0][2];
            }
        } else {
            move[0] = move[1] = move[2] = 0.0f;
        }
        return;
    }

    frameFrac = frameCount * time;
    frameIndex = (int32_t)frameFrac;
    deltaMotion = record->deltaMotion;
    if (frameCount < XANIM_SMALL_FRAME_KEY_LIMIT) {
        quat = deltaMotion->rotation;
        if (quat) {
            size = quat->frameIndex;
            if (!size) {
                rotation[0] = quat->data.inlinePrefix.lane0;
                rotation[1] = quat->data.inlinePrefix.lane1;
            } else {
                if (size < frameCount) {
                    keyFrameIndex = GetTimeIndexSmall(time, quat->tail.byteKeys, size, frameIndex);
                    keyFrameLerpFrac = (frameFrac - quat->tail.byteKeys[keyFrameIndex]) /
                                       (quat->tail.byteKeys[keyFrameIndex + 1] - quat->tail.byteKeys[keyFrameIndex]);
                } else {
                    keyFrameIndex = frameIndex;
                    keyFrameLerpFrac = frameFrac - frameIndex;
                }
                quatFrames = quat->data.frames2;
                quatFrame = &quatFrames[keyFrameIndex];
                nextQuatFrame = &quatFrames[keyFrameIndex + 1];
                rotation[0] = quatFrame->components[0] + (nextQuatFrame->components[0] - quatFrame->components[0]) * keyFrameLerpFrac;
                rotation[1] = quatFrame->components[1] + (nextQuatFrame->components[1] - quatFrame->components[1]) * keyFrameLerpFrac;
            }
        } else {
            rotation[0] = 0.0f;
            rotation[1] = 32767.0f;
        }

        trans = deltaMotion->translation;
        if (trans) {
            size = trans->frameIndex;
            if (!size) {
                move[0] = trans->data.inlineLane0;
                move[1] = trans->inlineLanes.lane1;
                move[2] = trans->inlineLanes.lane2;
            } else {
                if (size < frameCount) {
                    keyFrameIndex = GetTimeIndexSmall(time, trans->key.byteKeys, size, frameIndex);
                    keyFrameLerpFrac = (frameFrac - trans->key.byteKeys[keyFrameIndex]) /
                                       (trans->key.byteKeys[keyFrameIndex + 1] - trans->key.byteKeys[keyFrameIndex]);
                } else {
                    keyFrameIndex = frameIndex;
                    keyFrameLerpFrac = frameFrac - frameIndex;
                }
                transFrames = trans->data.frames;
                transFrame = &transFrames[keyFrameIndex];
                nextTransFrame = &transFrames[keyFrameIndex + 1];
                move[0] = ((*nextTransFrame)[0] - (*transFrame)[0]) * keyFrameLerpFrac + (*transFrame)[0];
                move[1] = ((*nextTransFrame)[1] - (*transFrame)[1]) * keyFrameLerpFrac + (*transFrame)[1];
                move[2] = ((*nextTransFrame)[2] - (*transFrame)[2]) * keyFrameLerpFrac + (*transFrame)[2];
            }
        } else {
            move[0] = move[1] = move[2] = 0.0f;
        }
    } else {
        quat = deltaMotion->rotation;
        if (quat) {
            size = quat->frameIndex;
            if (!size) {
                rotation[0] = quat->data.inlinePrefix.lane0;
                rotation[1] = quat->data.inlinePrefix.lane1;
            } else {
                if (size < frameCount) {
                    keyFrameIndex = GetTimeIndexLarge(time, quat->tail.shortKeys, size, frameIndex);
                    keyFrameLerpFrac = (frameFrac - quat->tail.shortKeys[keyFrameIndex]) /
                                       (quat->tail.shortKeys[keyFrameIndex + 1] - quat->tail.shortKeys[keyFrameIndex]);
                } else {
                    keyFrameIndex = frameIndex;
                    keyFrameLerpFrac = frameFrac - frameIndex;
                }
                quatFrames = quat->data.frames2;
                quatFrame = &quatFrames[keyFrameIndex];
                nextQuatFrame = &quatFrames[keyFrameIndex + 1];
                rotation[0] = quatFrame->components[0] + (nextQuatFrame->components[0] - quatFrame->components[0]) * keyFrameLerpFrac;
                rotation[1] = quatFrame->components[1] + (nextQuatFrame->components[1] - quatFrame->components[1]) * keyFrameLerpFrac;
            }
        } else {
            rotation[0] = 0.0f;
            rotation[1] = 32767.0f;
        }

        trans = deltaMotion->translation;
        if (trans) {
            size = trans->frameIndex;
            if (!size) {
                move[0] = trans->data.inlineLane0;
                move[1] = trans->inlineLanes.lane1;
                move[2] = trans->inlineLanes.lane2;
            } else {
                if (size < frameCount) {
                    keyFrameIndex = GetTimeIndexLarge(time, trans->key.shortKeys, size, frameIndex);
                    keyFrameLerpFrac = (frameFrac - trans->key.shortKeys[keyFrameIndex]) /
                                       (trans->key.shortKeys[keyFrameIndex + 1] - trans->key.shortKeys[keyFrameIndex]);
                } else {
                    keyFrameIndex = frameIndex;
                    keyFrameLerpFrac = frameFrac - frameIndex;
                }
                transFrames = trans->data.frames;
                transFrame = &transFrames[keyFrameIndex];
                nextTransFrame = &transFrames[keyFrameIndex + 1];
                move[0] = ((*nextTransFrame)[0] - (*transFrame)[0]) * keyFrameLerpFrac + (*transFrame)[0];
                move[1] = ((*nextTransFrame)[1] - (*transFrame)[1]) * keyFrameLerpFrac + (*transFrame)[1];
                move[2] = ((*nextTransFrame)[2] - (*transFrame)[2]) * keyFrameLerpFrac + (*transFrame)[2];
            }
        } else {
            move[0] = move[1] = move[2] = 0.0f;
        }
    }
}

/* Source: CoDUOMP.exe 0x00497ef0..0x00497f58.
 * Name: exact same-module Mac symbol TransformToQuatRefFrame. */
void TransformToQuatRefFrame(const vec2_t rotation, vec2_t vector)
{
    float zz;
    float r;
    float s;
    float zzs;
    float xzs;
    float newLane0;

    zz = rotation[0] * rotation[0];
    r = rotation[1] * rotation[1] + zz;
    if (r != 0.0f) {
        s = 2.0f / r;
        /* 0x00497f1b is the one intermediate binary32 store. */
        zzs = zz * s;
        xzs = rotation[1] * rotation[0] * s;
        newLane0 = (1.0f - zzs) * vector[0] + xzs * vector[1];
        vector[1] = vector[1] - (zzs * vector[1] + xzs * vector[0]);
        vector[0] = newLane0;
    }
}

/* Source: CoDUOMP.exe 0x00497f60..0x004980a0.
 * Name: same-module Mac symbol XAnimCalcRelDeltaParts. */
void XAnimCalcRelDeltaParts(XAnimParts *record, float weight,
                            float *deltaLanes,
                            float startTime, float endTime)
{
    float *delta = deltaLanes;
    const float packedShortScaleSquared = XANIM_PACKED_SHORT_SCALE_SQUARED;
    vec2_t startRotation;
    vec2_t endRotation;
    vec3_t startMove;
    vec3_t endMove;
    vec3_t moveDelta;
    float scaledWeight;

    XAnimCalcDeltaParts(record, startRotation, startMove, startTime);
    XAnimCalcDeltaParts(record, endRotation, endMove, endTime);

    if (record->looped != 0 && endTime < startTime) {
        xanim_translation_stream_t *translation =
            record->deltaMotion->translation;

        if (translation != NULL) {
            if (translation->frameIndex == 0) {
                endMove[0] += translation->data.inlineLane0;
                endMove[1] += translation->inlineLanes.lane1;
                endMove[2] += translation->inlineLanes.lane2;
            } else {
                const float *lastFrame =
                    translation->data.frames[translation->frameIndex];
                endMove[0] += lastFrame[0];
                endMove[1] += lastFrame[1];
                endMove[2] += lastFrame[2];
            }
        }
    }

    scaledWeight = weight * packedShortScaleSquared;

    delta[XANIM_DELTA_ROTATION_0] = (float)(
        delta[XANIM_DELTA_ROTATION_0] +
        ((endRotation[0] *
              startRotation[1] -
          endRotation[1] *
              startRotation[0]) *
         scaledWeight));
    delta[XANIM_DELTA_ROTATION_1] = (float)(
        delta[XANIM_DELTA_ROTATION_1] +
        ((endRotation[1] *
              startRotation[1] +
          endRotation[0] *
              startRotation[0]) *
         scaledWeight));

    moveDelta[0] = endMove[0] - startMove[0];
    moveDelta[1] = endMove[1] - startMove[1];
    moveDelta[2] = endMove[2] - startMove[2];
    TransformToQuatRefFrame(endRotation, moveDelta);

    delta[XANIM_DELTA_TRANSLATION_WEIGHT] += weight;
    delta[XANIM_DELTA_TRANSLATION_0] += weight * moveDelta[0];
    delta[XANIM_DELTA_TRANSLATION_1] += weight * moveDelta[1];
    delta[XANIM_DELTA_TRANSLATION_2] += weight * moveDelta[2];
}

/* Source: CoDUOMP.exe 0x004980b0..0x00498124.
 * Name: same-module Mac symbol XAnimCalcAbsDeltaParts. */
void XAnimCalcAbsDeltaParts(XAnimParts *record, float weight,
                            float *delta, float time)
{
    vec2_t rotation;
    vec3_t move;
    float scale;

    XAnimCalcDeltaParts(record, rotation, move, time);
    scale = weight * XANIM_PACKED_SHORT_SCALE;
    delta[XANIM_DELTA_ROTATION_0] += rotation[0] * scale;
    delta[XANIM_DELTA_ROTATION_1] += rotation[1] * scale;
    delta[XANIM_DELTA_TRANSLATION_WEIGHT] += weight;
    delta[XANIM_DELTA_TRANSLATION_0] += move[0] * weight;
    delta[XANIM_DELTA_TRANSLATION_1] += move[1] * weight;
    delta[XANIM_DELTA_TRANSLATION_2] += move[2] * weight;
}
#endif

#if !defined(XANIM_EVAL_C_PIECE) || XANIM_EVAL_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00499d50..0x0049a45f.
 * Name: same-module Mac symbol XAnimCalc(unsigned int, float, DObjAnimMat *,
 * bool, bool).  Retail turns the single-active-child call into a loop back to
 * the child search, shares one XAnimSetModel call between the two remap
 * refresh arms, and unrolls the final normalization loop by four. */
void XAnimCalc(uint32_t animIndex, float weight,
               DObjAnimMat *parts, bool clear,
               bool normalize)
{
    /* coduo_lnxded 0x080bdbdc declares these locals in this order, nests the
     * second-child search and the blend inside the first-child search, and
     * keeps one scale local for the squared length. */
    float weight2;
    float weight1;
    int i;
    int j;
    int numChildren;
    DObjAnimMat *blendParts;
    float scale;
    uint16_t handle;
    XAnimEntry *entry;
    uint8_t *remapGeneration;

    entry = &xanim_curTree->sourceTree->entries[animIndex];
    numChildren = entry->childCount;
    if (!numChildren) {
        if (clear) {
            XAnimClearData(parts);
        }

        remapGeneration = &xanim_currentEvalState->partRemapTable[xanim_curTree->sourceTree->nodeCount * sizeof(uint16_t)];
        if (!((uint16_t *)xanim_currentEvalState->partRemapTable)[animIndex]) {
            remapGeneration[animIndex + 1] = remapGeneration[0];
            ((uint16_t *)xanim_currentEvalState->partRemapTable)[animIndex] =
                XAnimSetModel(entry, xanim_animChildRefs, xanim_numModels);
        } else if (remapGeneration[animIndex + 1] != remapGeneration[0]) {
            remapGeneration[animIndex + 1] = remapGeneration[0];
            SL_RemoveRefToStringOfLen(
                ((uint16_t *)xanim_currentEvalState->partRemapTable)[animIndex],
                (int16_t)entry->payload.leafAsset->data.xanimParts->partNameHandles[0] + DOBJ_PART_REMAP_PREFIX_SIZE);
            ((uint16_t *)xanim_currentEvalState->partRemapTable)[animIndex] =
                XAnimSetModel(entry, xanim_animChildRefs, xanim_numModels);
        }

        XAnimCalcData(entry->payload.leafAsset,
                      (XAnimToXModel *)SL_ConvertToString(((uint16_t *)xanim_currentEvalState->partRemapTable)[animIndex]),
                      weight, parts,
                      xanim_infoPoolNodes[xanim_curTree->poolNodeHandles[animIndex]]
                          .states[xanim_poolPayloadSlot].time);
        return;
    }

    for (i = 0; i < numChildren; i++) {
        handle = xanim_curTree->poolNodeHandles[entry->payload.parent.firstChildIndex + i];
        if (!handle) {
            continue;
        }
        weight1 = xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot].currentWeight;
        if (weight1 == 0.0f) {
            continue;
        }

        for (j = i + 1; j < numChildren; j++) {
            handle = xanim_curTree->poolNodeHandles[entry->payload.parent.firstChildIndex + j];
            if (!handle) {
                continue;
            }
            weight2 = xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot].currentWeight;
            if (weight2 == 0.0f) {
                continue;
            }

            blendParts = clear ? parts : (DObjAnimMat *)CODUO_ALLOCA(xanim_bytes);
            XAnimCalc(entry->payload.parent.firstChildIndex + i, weight1, blendParts, true, true);
            XAnimCalc(entry->payload.parent.firstChildIndex + j, weight2, blendParts, false, true);
            for (j++; j < numChildren; j++) {
                handle = xanim_curTree->poolNodeHandles[entry->payload.parent.firstChildIndex + j];
                if (!handle) {
                    continue;
                }
                weight2 = xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot].currentWeight;
                if (weight2 == 0.0f) {
                    continue;
                }
                XAnimCalc(entry->payload.parent.firstChildIndex + j, weight2, blendParts, false, true);
            }

            if (!normalize) {
                for (i = 0; i < xanim_animPartCount; i++, parts++) {
                    if (((char *)xanim_ignoreBits)[i >> 3] & (1 << (i & 7))) {
                        continue;
                    }
                    if (parts->accumulatedWeight == 0.0f) {
                        continue;
                    }
                    scale = 1.0f / parts->accumulatedWeight;
                    parts->quat[0] *= scale;
                    parts->quat[1] *= scale;
                    parts->quat[2] *= scale;
                    parts->quat[3] *= scale;
                    parts->translation[0] *= scale;
                    parts->translation[1] *= scale;
                    parts->translation[2] *= scale;
                }
            } else if (clear) {
                for (i = 0; i < xanim_animPartCount; i++, parts++) {
                    if (((char *)xanim_ignoreBits)[i >> 3] & (1 << (i & 7))) {
                        continue;
                    }
                    scale = parts->quat[0] * parts->quat[0] + parts->quat[1] * parts->quat[1]
                        + parts->quat[2] * parts->quat[2] + parts->quat[3] * parts->quat[3];
                    if (scale != 0.0f) {
                        scale = weight / (float)sqrt(scale);
                        parts->quat[0] *= scale;
                        parts->quat[1] *= scale;
                        parts->quat[2] *= scale;
                        parts->quat[3] *= scale;
                    }
                    if (parts->accumulatedWeight != 0.0f) {
                        scale = weight / parts->accumulatedWeight;
                        parts->accumulatedWeight = weight;
                        parts->translation[0] *= scale;
                        parts->translation[1] *= scale;
                        parts->translation[2] *= scale;
                    }
                }
            } else {
                for (i = 0; i < xanim_animPartCount; i++, parts++, blendParts++) {
                    if (((char *)xanim_ignoreBits)[i >> 3] & (1 << (i & 7))) {
                        continue;
                    }
                    scale = blendParts->quat[0] * blendParts->quat[0] + blendParts->quat[1] * blendParts->quat[1]
                        + blendParts->quat[2] * blendParts->quat[2] + blendParts->quat[3] * blendParts->quat[3];
                    if (scale != 0.0f) {
                        scale = weight / (float)sqrt(scale);
                        parts->quat[0] += scale * blendParts->quat[0];
                        parts->quat[1] += scale * blendParts->quat[1];
                        parts->quat[2] += scale * blendParts->quat[2];
                        parts->quat[3] += scale * blendParts->quat[3];
                    }
                    if (blendParts->accumulatedWeight != 0.0f) {
                        scale = weight / blendParts->accumulatedWeight;
                        parts->accumulatedWeight += weight;
                        parts->translation[0] += scale * blendParts->translation[0];
                        parts->translation[1] += scale * blendParts->translation[1];
                        parts->translation[2] += scale * blendParts->translation[2];
                    }
                }
            }
            return;
        }

        XAnimCalc(entry->payload.parent.firstChildIndex + i, weight, parts, clear, normalize);
        return;
    }

    if (clear) {
        XAnimClearData(parts);
    }
}
#endif

#if !defined(XANIM_EVAL_C_PIECE) || XANIM_EVAL_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0049a790..0x0049ab74.
 * Name: same-module Mac symbol XAnimCalcDeltaTree(XAnimTree_s *, unsigned
 * int, float, float *, bool, bool).  The leaf path and the weight-lane
 * selection are open-coded in retail; the non-normalized translation scale
 * shares its tail with the cleared branch. */
void XAnimCalcDeltaTree(XAnimTree *tree, uint32_t animIndex,
                        float weight, float *delta,
                        bool clear, bool normalize)
{
    /* coduo_lnxded 0x080be810 declares these locals in this order, nests the
     * second-child search and the blend inside the first-child search, and
     * keeps one scale local for the squared length. */
    float weight2;
    float weight1;
    int i;
    int j;
    int numChildren;
    float *blendDelta;
    float scale;
    xanim_delta_t scratch;
    uint16_t handle;
    XAnimEntry *entry;
    fileData_t *leafAsset;
    XAnimParts *parts;
    XAnimInfo *info;
    XAnimState *state;

    entry = &tree->sourceTree->entries[animIndex];
    numChildren = entry->childCount;
    if (!numChildren) {
        if (clear) {
            delta[XANIM_DELTA_ROTATION_0] = 0.0f;
            delta[XANIM_DELTA_ROTATION_1] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_WEIGHT] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_0] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_1] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_2] = 0.0f;
        }
        leafAsset = entry->payload.leafAsset;
        parts = leafAsset->data.xanimParts;
        if (!parts->hasDeltaMotion) {
            return;
        }
        handle = tree->poolNodeHandles[animIndex];
        if (!handle) {
            return;
        }
        info = &xanim_infoPoolNodes[handle];
        state = &info->states[xanim_poolPayloadSlot];
        if (xanim_leafOutputMode) {
            XAnimCalcAbsDeltaParts(parts, weight, delta, state->time);
        } else {
            XAnimCalcRelDeltaParts(parts, weight, delta, state->oldTime, state->time);
        }
        return;
    }

    for (i = 0; i < numChildren; i++) {
        handle = tree->poolNodeHandles[entry->payload.parent.firstChildIndex + i];
        if (!handle) {
            continue;
        }
        state = &xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot];
        weight1 = !xanim_evalPoolWeightSelector ? state->currentWeight : state->targetWeight;
        if (weight1 == 0.0f) {
            continue;
        }

        for (j = i + 1; j < numChildren; j++) {
            handle = tree->poolNodeHandles[entry->payload.parent.firstChildIndex + j];
            if (!handle) {
                continue;
            }
            state = &xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot];
            weight2 = !xanim_evalPoolWeightSelector ? state->currentWeight : state->targetWeight;
            if (weight2 == 0.0f) {
                continue;
            }

            blendDelta = clear ? delta : scratch;
            XAnimCalcDeltaTree(tree, entry->payload.parent.firstChildIndex + i, weight1, blendDelta, true, true);
            XAnimCalcDeltaTree(tree, entry->payload.parent.firstChildIndex + j, weight2, blendDelta, false, true);
            for (j++; j < numChildren; j++) {
                handle = tree->poolNodeHandles[entry->payload.parent.firstChildIndex + j];
                if (!handle) {
                    continue;
                }
                state = &xanim_infoPoolNodes[handle].states[xanim_poolPayloadSlot];
                weight2 = !xanim_evalPoolWeightSelector ? state->currentWeight : state->targetWeight;
                if (weight2 == 0.0f) {
                    continue;
                }
                XAnimCalcDeltaTree(tree, entry->payload.parent.firstChildIndex + j, weight2, blendDelta, false, true);
            }

            if (!normalize) {
                if (delta[XANIM_DELTA_TRANSLATION_WEIGHT] != 0.0f) {
                    scale = 1.0f / delta[XANIM_DELTA_TRANSLATION_WEIGHT];
                    delta[XANIM_DELTA_TRANSLATION_0] *= scale;
                    delta[XANIM_DELTA_TRANSLATION_1] *= scale;
                    delta[XANIM_DELTA_TRANSLATION_2] *= scale;
                }
            } else if (clear) {
                scale = delta[XANIM_DELTA_ROTATION_0] * delta[XANIM_DELTA_ROTATION_0]
                    + delta[XANIM_DELTA_ROTATION_1] * delta[XANIM_DELTA_ROTATION_1];
                if (scale != 0.0f) {
                    scale = weight / (float)sqrt(scale);
                    delta[XANIM_DELTA_ROTATION_0] *= scale;
                    delta[XANIM_DELTA_ROTATION_1] *= scale;
                }
                if (delta[XANIM_DELTA_TRANSLATION_WEIGHT] != 0.0f) {
                    scale = weight / delta[XANIM_DELTA_TRANSLATION_WEIGHT];
                    delta[XANIM_DELTA_TRANSLATION_WEIGHT] = weight;
                    delta[XANIM_DELTA_TRANSLATION_0] *= scale;
                    delta[XANIM_DELTA_TRANSLATION_1] *= scale;
                    delta[XANIM_DELTA_TRANSLATION_2] *= scale;
                }
            } else {
                scale = blendDelta[XANIM_DELTA_ROTATION_0] * blendDelta[XANIM_DELTA_ROTATION_0]
                    + blendDelta[XANIM_DELTA_ROTATION_1] * blendDelta[XANIM_DELTA_ROTATION_1];
                if (scale != 0.0f) {
                    scale = weight / (float)sqrt(scale);
                    delta[XANIM_DELTA_ROTATION_0] += scale * blendDelta[XANIM_DELTA_ROTATION_0];
                    delta[XANIM_DELTA_ROTATION_1] += scale * blendDelta[XANIM_DELTA_ROTATION_1];
                }
                if (blendDelta[XANIM_DELTA_TRANSLATION_WEIGHT] != 0.0f) {
                    scale = weight / blendDelta[XANIM_DELTA_TRANSLATION_WEIGHT];
                    delta[XANIM_DELTA_TRANSLATION_WEIGHT] += weight;
                    delta[XANIM_DELTA_TRANSLATION_0] += scale * blendDelta[XANIM_DELTA_TRANSLATION_0];
                    delta[XANIM_DELTA_TRANSLATION_1] += scale * blendDelta[XANIM_DELTA_TRANSLATION_1];
                    delta[XANIM_DELTA_TRANSLATION_2] += scale * blendDelta[XANIM_DELTA_TRANSLATION_2];
                }
            }
            return;
        }

        XAnimCalcDeltaTree(tree, entry->payload.parent.firstChildIndex + i, weight, delta, clear, normalize);
        return;
    }

    if (clear) {
        delta[XANIM_DELTA_ROTATION_0] = 0.0f;
        delta[XANIM_DELTA_ROTATION_1] = 0.0f;
        delta[XANIM_DELTA_TRANSLATION_WEIGHT] = 0.0f;
        delta[XANIM_DELTA_TRANSLATION_0] = 0.0f;
        delta[XANIM_DELTA_TRANSLATION_1] = 0.0f;
        delta[XANIM_DELTA_TRANSLATION_2] = 0.0f;
    }
}
#endif

#if !defined(XANIM_EVAL_C_PIECE) || XANIM_EVAL_C_PIECE == 5
/* Source: CoDUOMP.exe 0x0049adf0..0x0049b036.
 * Name: same-module Mac symbol DObjCalcAnim. */
void DObjCalcAnim(DObj *obj, const uint32_t *partBits)
{
    dobj_eval_storage_t *storage;
    unsigned char allEvaluated;
    int32_t word;
    DObjAnimMat *output;
    int32_t globalPart;
    int32_t modelIndex;
    const XModelPartsData *payload;
    const xanim_int16_vec4_t *baseRotation;
    int32_t count;

    storage = obj->evaluationStorage;
    allEvaluated = 1;
    for (word = 0; word < DOBJ_PART_BITSET_WORD_COUNT; ++word) {
        xanim_usedBits[word] = ~partBits[word] | storage->evaluatedPartBits[word];
        if (~xanim_usedBits[word])
            allEvaluated = 0;
    }
    if (allEvaluated)
        return;

    for (word = 0; word < DOBJ_PART_BITSET_WORD_COUNT; ++word) {
        storage->evaluatedPartBits[word] |= partBits[word];
        xanim_ignoreBits[word] = xanim_usedBits[word];
    }

    xanim_numModels = obj->modelCount;
    xanim_curTree = obj->runtimeTree;
    xanim_animChildRefs = obj->models;
    xanim_currentEvalState = obj;
    xanim_animPartCount = obj->boneCount;

    output = (DObjAnimMat *)((unsigned char *)storage + sizeof(*storage) + xanim_animPartCount * sizeof(DObjSkelMat));
    if (xanim_curTree) {
        xanim_bytes = xanim_animPartCount * sizeof(DObjAnimMat);
        ((uint8_t *)xanim_ignoreBits)[sizeof(xanim_ignoreBits) - 1] |= XANIM_EVAL_SKIP_LAST_PART_BIT;
        XAnimCalc(XANIM_EVAL_TREE_ROOT_NODE, 1.0f, output, true, false);
    }

    globalPart = 0;
    for (modelIndex = 0; modelIndex < xanim_numModels; modelIndex++) {
        payload = xanim_animChildRefs[modelIndex]->info->parts->data.xmodelParts;

        /* 0x0049af33..0x0049af79: counts down to zero (movsx; je; dec; jne). */
        for (count = payload->rootPartCount; count; count--) {
            if (!(((const char *)xanim_usedBits)[globalPart >> 3] & (1 << (globalPart & 7)))) {
                output->quat[0] = 0.0f;
                output->quat[1] = 0.0f;
                output->quat[2] = 0.0f;
                output->quat[3] = 1.0f;
                output->translation[2] = 0.0f;
                output->translation[1] = 0.0f;
                output->translation[0] = 0.0f;
            }
            ++output;
            ++globalPart;
        }

        baseRotation = payload->baseRotations;
        for (count = payload->partNameTableSlot->partNameTable->count - payload->rootPartCount; count; count--) {
            if (!(((const char *)xanim_usedBits)[globalPart >> 3] & (1 << (globalPart & 7)))) {
                output->quat[0] = baseRotation->components[0] * XANIM_PACKED_SHORT_SCALE;
                output->quat[1] = baseRotation->components[1] * XANIM_PACKED_SHORT_SCALE;
                output->quat[2] = baseRotation->components[2] * XANIM_PACKED_SHORT_SCALE;
                output->quat[3] = baseRotation->components[3] * XANIM_PACKED_SHORT_SCALE;
                output->translation[2] = 0.0f;
                output->translation[1] = 0.0f;
                output->translation[0] = 0.0f;
            }
            ++output;
            ++globalPart;
            ++baseRotation;
        }
    }
}
#endif

#if !defined(XANIM_EVAL_C_PIECE) || XANIM_EVAL_C_PIECE == 6
/* Source: CoDUOMP.exe 0x0049b070..0x0049b0f3.
 * Name: same-module Mac symbol XAnimCalcDelta. */
void XAnimCalcDelta(XAnimTree *tree, uint32_t animIndex,
                    vec2_t rotationDelta, vec3_t moveDelta,
                    int32_t weightSelector)
{
    xanim_delta_t delta;

    xanim_leafOutputMode = qfalse;
    xanim_evalPoolWeightSelector = weightSelector;
    XAnimCalcDeltaTree(
        tree, animIndex, 1.0f, delta, true, false);
    if (delta[XANIM_DELTA_ROTATION_0] != 0.0f &&
        delta[XANIM_DELTA_ROTATION_1] != 0.0f) {
        rotationDelta[0] = delta[XANIM_DELTA_ROTATION_0];
        rotationDelta[1] = delta[XANIM_DELTA_ROTATION_1];
    } else {
        rotationDelta[0] = 0.0f;
        rotationDelta[1] = 1.0f;
    }
    moveDelta[0] = delta[XANIM_DELTA_TRANSLATION_0];
    moveDelta[1] = delta[XANIM_DELTA_TRANSLATION_1];
    moveDelta[2] = delta[XANIM_DELTA_TRANSLATION_2];
}

/* Source: CoDUOMP.exe 0x0049b100..0x0049b181.
 * Name: same-module Mac symbol XAnimCalcAbsDelta. */
void XAnimCalcAbsDelta(XAnimTree *tree, uint32_t animIndex,
                       vec2_t rotationDelta, vec3_t moveDelta)
{
    xanim_delta_t delta;

    xanim_leafOutputMode = qtrue;
    xanim_evalPoolWeightSelector = 1;
    XAnimCalcDeltaTree(
        tree, animIndex, 1.0f, delta, true, false);
    if (delta[XANIM_DELTA_ROTATION_0] == 0.0f &&
        delta[XANIM_DELTA_ROTATION_1] == 0.0f) {
        rotationDelta[0] = 0.0f;
        rotationDelta[1] = 1.0f;
    } else {
        rotationDelta[0] = delta[XANIM_DELTA_ROTATION_0];
        rotationDelta[1] = delta[XANIM_DELTA_ROTATION_1];
    }
    moveDelta[0] = delta[XANIM_DELTA_TRANSLATION_0];
    moveDelta[1] = delta[XANIM_DELTA_TRANSLATION_1];
    moveDelta[2] = delta[XANIM_DELTA_TRANSLATION_2];
}

/* Source: CoDUOMP.exe 0x0049b190..0x0049b262.
 * Name: same-module Mac symbol XAnimGetRelDelta. */
void XAnimGetRelDelta(XAnim *tree, uint32_t animIndex,
                      vec2_t rotationDelta, vec3_t moveDelta,
                      float startTime, float endTime)
{
    xanim_delta_t delta;
    XAnimEntry *entry = &tree->entries[animIndex];
    XAnimParts *record;

    if (entry->childCount == 0) {
        record = entry->payload.leafAsset->data.xanimParts;
        if (record->hasDeltaMotion != 0) {
            delta[XANIM_DELTA_ROTATION_0] = 0.0f;
            delta[XANIM_DELTA_ROTATION_1] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_WEIGHT] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_0] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_1] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_2] = 0.0f;
            XAnimCalcRelDeltaParts(record, 1.0f, delta, startTime, endTime);
            if (delta[XANIM_DELTA_ROTATION_0] == 0.0f &&
                delta[XANIM_DELTA_ROTATION_1] == 0.0f) {
                rotationDelta[0] = 0.0f;
                rotationDelta[1] = 1.0f;
            } else {
                rotationDelta[0] = delta[XANIM_DELTA_ROTATION_0];
                rotationDelta[1] = delta[XANIM_DELTA_ROTATION_1];
            }
            moveDelta[0] = delta[XANIM_DELTA_TRANSLATION_0];
            moveDelta[1] = delta[XANIM_DELTA_TRANSLATION_1];
            moveDelta[2] = delta[XANIM_DELTA_TRANSLATION_2];
            return;
        }
    }

    rotationDelta[0] = 0.0f;
    rotationDelta[1] = 1.0f;
    moveDelta[0] = 0.0f;
    moveDelta[1] = 0.0f;
    moveDelta[2] = 0.0f;
}

/* Source: CoDUOMP.exe 0x0049b270..0x0049b361.
 * Name: same-module Mac symbol XAnimGetAbsDelta. */
void XAnimGetAbsDelta(XAnim *tree, uint32_t animIndex,
                      vec2_t rotationDelta, vec3_t moveDelta,
                      float time)
{
    xanim_delta_t delta;
    XAnimEntry *entry = &tree->entries[animIndex];
    XAnimParts *record;

    if (entry->childCount == 0) {
        record = entry->payload.leafAsset->data.xanimParts;
        if (record->hasDeltaMotion != 0) {
            delta[XANIM_DELTA_ROTATION_0] = 0.0f;
            delta[XANIM_DELTA_ROTATION_1] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_WEIGHT] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_0] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_1] = 0.0f;
            delta[XANIM_DELTA_TRANSLATION_2] = 0.0f;
            XAnimCalcAbsDeltaParts(record, 1.0f, delta, time);
            if (delta[XANIM_DELTA_ROTATION_0] == 0.0f &&
                delta[XANIM_DELTA_ROTATION_1] == 0.0f) {
                rotationDelta[0] = 0.0f;
                rotationDelta[1] = 1.0f;
            } else {
                rotationDelta[0] = delta[XANIM_DELTA_ROTATION_0];
                rotationDelta[1] = delta[XANIM_DELTA_ROTATION_1];
            }
            moveDelta[0] = delta[XANIM_DELTA_TRANSLATION_0];
            moveDelta[1] = delta[XANIM_DELTA_TRANSLATION_1];
            moveDelta[2] = delta[XANIM_DELTA_TRANSLATION_2];
            return;
        }
    }

    rotationDelta[0] = 0.0f;
    rotationDelta[1] = 1.0f;
    moveDelta[0] = 0.0f;
    moveDelta[1] = 0.0f;
    moveDelta[2] = 0.0f;
}
#endif
