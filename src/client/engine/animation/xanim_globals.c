#include "xanim_pool.h"
#include "animation/xanim_eval.h"

/* CoDUOMP.exe-owned XAnim runtime storage.  The shared runtime subsystem
 * consumes these through the common declarations in animation_private.h. */
/* Retail region 1 of xanim (a C++ unit: external definitions), 0x00b6ad00..0x00b8d377 in c1-key order; the pool is
 * 8-aligned at 0x00b6ad10. No source names are known (CoD4's g_xAnimInfo/g_info_usage/g_notifyList set does not fit
 * the key order); every name here except xanim_evalCurrentTime, xanim_evalPoolWeightSelector, xanim_currentEvalState
 * and the region-2 handles is a recovery name chosen for key order. */
int32_t xanim_inUse;
float xanim_evalCurrentTime;
XAnimTree *xanim_curTree;
size_t xanim_bytes;
XAnimInfo xanim_infoPoolNodes[XANIM_POOL_NODE_COUNT];
int32_t xanim_evalPoolWeightSelector;
DObj *xanim_currentEvalState;
uint32_t xanim_ignoreBits[DOBJ_PART_BITSET_WORD_COUNT];
int32_t xanim_clientNotifyCount;
uint8_t xanim_leafOutputMode;
uint32_t xanim_usedBits[DOBJ_PART_BITSET_WORD_COUNT];
xanim_deferred_notify_t xanim_notifyList[XANIM_DEFERRED_NOTIFY_CAPACITY];
int32_t xanim_animPartCount;
int16_t xanim_serverLastFrame;
int32_t xanim_poolPayloadSlot;
float xanim_noteTime;
XModel **xanim_animChildRefs;
float xanim_notifyEndTime;
int32_t xanim_highWater;
uint16_t xanim_evalRootName;
float xanim_noteFrameStep;
int16_t xanim_evalFromFrame;
int32_t xanim_numModels;
float xanim_evalBaseTime;
int16_t xanim_serverNowFrame;

/* Retail region 2 (explicit zero, declaration order) 0x0389fe68/0x0389fe6c. */
uint16_t xanim_rootTreeHandle = 0;
uint16_t xanim_endNotifyHandle = 0;
