#ifndef SHARED_ANIMATION_XANIM_EVAL_H
#define SHARED_ANIMATION_XANIM_EVAL_H

#include "dobj.h"
#include "xanim.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int32_t xanim_animPartCount;
extern uint32_t xanim_usedBits[DOBJ_PART_BITSET_WORD_COUNT];
extern uint32_t xanim_ignoreBits[DOBJ_PART_BITSET_WORD_COUNT];
extern uint8_t xanim_leafOutputMode;
extern int32_t xanim_evalPoolWeightSelector;

void TransformToQuatRefFrame(const vec2_t rotation, vec2_t vector);
void XAnimCalcDeltaParts(XAnimParts *record,
                         vec2_t rotation, vec3_t move, float time);
void XAnimCalcRelDeltaParts(XAnimParts *record, float weight,
                            float *delta,
                            float startTime, float endTime);
void XAnimCalcAbsDeltaParts(XAnimParts *record, float weight,
                            float *delta, float time);
/* C++-only declaration: the Mac __F name gives `bool` parameters; C units never call it. */
#ifdef __cplusplus
void XAnimCalcDeltaTree(XAnimTree *tree, uint32_t animIndex,
                        float weight, float *delta,
                        bool clear, bool normalize);
#endif
void XAnimCalcDelta(XAnimTree *tree, uint32_t animIndex,
                    vec2_t rotationDelta, vec3_t moveDelta,
                    int32_t weightSelector);
void XAnimCalcAbsDelta(XAnimTree *tree, uint32_t animIndex,
                       vec2_t rotationDelta, vec3_t moveDelta);
void XAnimGetRelDelta(XAnim *tree, uint32_t animIndex,
                      vec2_t rotationDelta, vec3_t moveDelta,
                      float startTime, float endTime);
void XAnimGetAbsDelta(XAnim *tree, uint32_t animIndex,
                      vec2_t rotationDelta, vec3_t moveDelta,
                      float time);
void XAnimCalcPartsSmallIndices(XAnimParts *record,
                                const uint8_t *partRemap, float time,
                                float weight, DObjAnimMat *parts);
void XAnimCalcPartsLargeIndices(XAnimParts *record,
                                const uint8_t *partRemap, float time,
                                float weight, DObjAnimMat *parts);
void XAnimCalcNonLoopEnd(XAnimParts *record,
                         const uint8_t *partRemap,
                         float weight, DObjAnimMat *parts);
void XAnimCalcData(fileData_t *entry,
                   XAnimToXModel *partRemap,
                   float weight, DObjAnimMat *parts,
                   float time);
/* C++-only declaration: the Mac __F name gives `bool` parameters; C units never call it. */
#ifdef __cplusplus
void XAnimCalc(uint32_t animIndex, float weight,
               DObjAnimMat *parts, bool clear,
               bool normalize);
#endif
void DObjCalcAnim(DObj *obj, const uint32_t *partBits);

#ifdef __cplusplus
}
#endif

#endif
