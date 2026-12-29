#ifndef FX_BOLT_CPP_DECLS
#define FX_BOLT_CPP_DECLS
#include "scripting/script_cpp_compat.h"
#include "../q_shared.h"
/* NOT_FROM_ORIGINAL_SOURCE: retain the VC7.1 keyword after the shared
 * headers' C++11 alignment compatibility mappings. */
#undef __alignof
#include "fx_bolt.h"

#include "fx_archive.h"
#include "fx_memory.h"

enum {
    FX_BOLT_UNBOUND = -1
};

#endif /* FX_BOLT_CPP_DECLS */

/* FxPrimitives.cpp (fx_primitives.cpp) includes this piece where retail emits it; the bolt-frame
 * pointer's inline members and the pool operators live in fx_bolt.h. */
#if !defined(FX_BOLT_CPP_PIECE) || FX_BOLT_CPP_PIECE == 2
/* Source: CoDUOMP.exe 0x004a0a40..0x004a0aae.
 * Name: same-module Mac symbol CFxBoltFrame::Acquire, which returns a
 * CFxBoltFramePtr through a hidden result pointer (EBX under LTCG). Retail
 * increments the reference count of a failed allocation without a NULL test
 * (0x004a0aa5..0x004a0aa7). */
CFxBoltFramePtr CFxBoltFrame::Acquire(const sfx_bolt_info_t *boltInfo)
{
    cfx_bolt_frame_t *frame;

    for (frame = fxBoltFrames; frame; frame = frame->next) {
        if (frame->boltInfo.entityNum == boltInfo->entityNum && frame->boltInfo.boneIndex == boltInfo->boneIndex)
            goto acquired;
    }

    /* The inlined pool allocator is callee-cleanup (RET 4 at 0x004a50a2). */
    frame = new CFxBoltFrame(boltInfo);

acquired:
    return CFxBoltFramePtr(frame);
}

/* Source: CoDUOMP.exe 0x004a0ab0..0x004a0aea.
 * Name: same-module Mac symbol CFxBoltFrame::Release. */
void CFxBoltFrame::Release() const
{
    cfx_bolt_frame_t **link;

    if (--referenceCount)
        return;

    for (link = &fxBoltFrames; *link; link = &(*link)->next) {
        if (*link == this) {
            *link = next;
            break;
        }
    }
    delete this;
}

/* Source: CoDUOMP.exe 0x004a0af0..0x004a0b2b.
 * Name: same-module Mac symbol CFxBoltFrame::GetOrientation. */
orientation_t *CFxBoltFrame::GetOrientation()
{
    if (boltInfo.entityNum < 0) {
        return NULL;
    }
    if (lastSkeletonCacheKey != com_skelTimeStamp) {
        lastSkeletonCacheKey = com_skelTimeStamp;
        if (FX_GetBoneOrientation(&boltInfo, &orientation) == qfalse) {
            boltInfo.entityNum = FX_BOLT_UNBOUND;
            boltInfo.boneIndex = FX_BOLT_UNBOUND;
            return NULL;
        }
    }
    return &orientation;
}

/* Source: CoDUOMP.exe 0x004a0b30..0x004a0b56.
 * Name and parameter type: exact same-module Mac symbol
 * CFxBoltFrame::CFxBoltFrame(SFxBoltInfo const *); Acquire inlines it. */
CFxBoltFrame::CFxBoltFrame(const sfx_bolt_info_t *boltInfo)
{
    referenceCount = 0;
    lastSkeletonCacheKey = 0;
    this->boltInfo = *boltInfo;
    next = fxBoltFrames;
    fxBoltFrames = this;
}

/* Source: CoDUOMP.exe 0x004a0b60..0x004a0c48.
 * Name: same-module Mac symbol CFxBoltFramePtr::Archive. A loaded negative
 * entity assigns a NULL frame pointer through the raw-pointer assignment,
 * which increments the NULL frame's count after releasing the old frame
 * (0x004a0be5..0x004a0bf4). */
void CFxBoltFramePtr::Archive(CFxArchive &archive)
{
    sfx_bolt_info_t boltInfo;
    cfx_bolt_frame_t *source;

    if (archive.loading) {
        boltInfo.entityNum = archive.ReadInt();
        if (boltInfo.entityNum >= 0) {
            boltInfo.boneIndex = archive.ReadInt();
            *this = CFxBoltFrame::Acquire(&boltInfo);
        } else {
            source = NULL;
            *this = source;
        }
        return;
    }

    if (frame) {
        archive.WriteInt(frame->boltInfo.entityNum);
        archive.WriteInt(frame->boltInfo.boneIndex);
    } else {
        archive.WriteInt(FX_BOLT_UNBOUND);
    }
}
#endif
