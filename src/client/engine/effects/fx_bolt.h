#ifndef CODUOMP_FX_BOLT_H
#define CODUOMP_FX_BOLT_H

#include "reference_static_assert.h"
#include <stdint.h>

#include "qcommon/fx_types.h"
#include "../q_shared.h"

#ifdef __cplusplus
extern "C++" {
struct CFxBoltFramePtr;
class CFxArchive;
#endif

enum {
    FX_CULL_PLANE_COUNT = 6 /* 0x038b5030..0x038b508f */
};

typedef struct fx_cull_plane_s {
    vec3_t normal;
    float distance;
} fx_cull_plane_t;

typedef struct CFxBoltFrame cfx_bolt_frame_t;

typedef struct cfx_bolt_frame_ptr_s {
    cfx_bolt_frame_t *frame;
} cfx_bolt_frame_ptr_t;

struct CFxBoltFrame {
#ifdef __cplusplus
    /* Release is a const member (Mac Release__12CFxBoltFrameCFv). */
    mutable
#endif
    int32_t referenceCount;
    /* CL_DObjInvalidateSkels changes the shared key whenever the client
     * skeleton cache is invalidated. Bone orientations are reused only while
     * the key matches. */
    int32_t lastSkeletonCacheKey;
    orientation_t orientation;
    cfx_bolt_frame_t *next;
    sfx_bolt_info_t boltInfo;
#ifdef __cplusplus
    /* Same-module Mac symbols CFxBoltFrame::CFxBoltFrame(SFxBoltInfo const *),
     * GetOrientation(), Release() const, Acquire and operator delete. */
    CFxBoltFrame(const sfx_bolt_info_t *boltInfo);
    orientation_t *GetOrientation();
    void Release() const;
    static void *operator new(size_t size);
    static void operator delete(void *frame);
    static CFxBoltFramePtr Acquire(const sfx_bolt_info_t *boltInfo);
#endif
};

REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, __alignof(fx_cull_plane_t) == 4,
               "i386 FX cull-plane alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(fx_cull_plane_t, normal) == 0x00,
               "i386 FX cull-plane normal moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, sizeof(((fx_cull_plane_t *)0)->normal) == 0x0c,
               "i386 FX cull-plane normal extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(fx_cull_plane_t, distance) == 0x0c,
               "i386 FX cull-plane distance moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, sizeof(fx_cull_plane_t) == 0x10,
               "i386 FX cull-plane size changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, __alignof(cfx_bolt_frame_ptr_t) == 4,
               "i386 bolt-frame pointer wrapper alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(cfx_bolt_frame_ptr_t, frame) == 0x00,
               "i386 bolt-frame pointer moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, sizeof(cfx_bolt_frame_ptr_t) == 0x04,
               "i386 bolt-frame pointer wrapper size changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, __alignof(cfx_bolt_frame_t) == 4,
               "i386 bolt-frame alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(cfx_bolt_frame_t, referenceCount) == 0x00,
               "i386 bolt-frame reference count moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(cfx_bolt_frame_t, lastSkeletonCacheKey) == 0x04,
               "i386 bolt-frame skeleton key moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(cfx_bolt_frame_t, orientation) == 0x08,
               "i386 bolt-frame orientation moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(cfx_bolt_frame_t, next) == 0x38,
               "i386 CFxBoltFrame list-link offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(cfx_bolt_frame_t, boltInfo) == 0x3c,
               "i386 CFxBoltFrame info offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, sizeof(cfx_bolt_frame_t) == 0x44,
               "i386 CFxBoltFrame size changed");

/* theFxHelper (SFxHelper, 0x038b5010).  AdjustTime proves the first four
 * roles: raw caller time, integrated FX time, previous integrated time, and
 * the clamped current-frame delta; the fifth word is archive-only.  The
 * camera origin and the culling planes built for the current FX frame follow;
 * CFlash uses the first plane's normal as the camera-forward direction and
 * sphere/cylinder culling walks the same array.  Retail passes the object's
 * address to its members (0x004a04b9, 0x004a04d1), so its fields may alias
 * stores through pointers. */
typedef struct SFxHelper {
#ifdef __cplusplus
    /* 0x004aa5a0 (fx_helper): clears the four timing words; theFxHelper's
     * initializer folds away (no .CRT$XCU entry), which places the object
     * among the C++ dynamic-init objects after theFxScheduler. */
    SFxHelper();
    /* Same-module Mac symbols SFxHelper::* (0x1e9a0..0x1f6a0, the reverse of
     * the Windows order 0x004aa5a0..0x004aac37).  The bodies that never read
     * the object lose `this` under LTCG; those that keep a stack argument
     * stay callee-cleanup (thiscall: RET 4 at 0x004aaa2a, RET 0x14 at
     * 0x004aabf4). Archive and AddPolyToScene have no Mac copy (Mac has no
     * effects save; Windows-only member positions). */
    void Init();
    void Print(const char *msg, ...);
    void AdjustTime(int time);
    void AdjustCamera(struct refdef_s *refdef, float farPlane);
    bool CullSphere(const vec3_t start, float radius);
    bool CullCylinder(const vec3_t start, const vec3_t end, float startRadius, float endRadius);
    int OpenFile(const char *file, int *fh, int mode);
    int ReadFile(void *data, int len, int fh);
    void CloseFile(int fh);
    void PlaySound(vec3_t origin, int entityNum, int sfxHandle);
    void Trace(struct trace_s *tr, vec3_t start, vec3_t min, vec3_t max, vec3_t end, int skipEntNum, int flags);
    void AddFxToScene(struct refEntity_s *ent);
    int RegisterShader(const char *shader);
    int RegisterSound(const char *sound);
    int RegisterModel(const char *model);
    void SetIgnorePrecacheErrors(bool ignore);
    const char *GetShaderName(int shader);
    void Archive(class CFxArchive *archive);
    void AddLightToScene(vec3_t org, float radius, float red, float green, float blue);
    void AddPolyToScene(int shader, int count, const struct polyVert_s *verts);
    void CameraShake(vec3_t origin, float intensity, int radius, int time);
#endif
    int32_t mRawTime;
    int32_t mTime;
    int32_t mOldTime;
    int32_t mFrameTime;
    int32_t mArchivedTimingState;
    vec3_t mViewOrigin;
    fx_cull_plane_t mCullPlanes[FX_CULL_PLANE_COUNT];
    int32_t mCullPlaneCount;
    /* FX_SetWind's scaled wind vector (0x038b5094); SFxHelper::Init clears it
     * through the object (+0x84). */
    vec3_t mWind;
} sfx_helper_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(sfx_helper_t, mFrameTime) == 0x0c,
               "i386 SFxHelper frame time moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(sfx_helper_t, mViewOrigin) == 0x14,
               "i386 SFxHelper view origin moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_bolt_h, __LINE__, offsetof(sfx_helper_t, mCullPlaneCount) == 0x80,
               "i386 SFxHelper cull plane count moved");

#ifdef __cplusplus
}
extern "C" {
#endif

extern cfx_bolt_frame_t *fxBoltFrames;
extern sfx_helper_t theFxHelper;

uint8_t FX_GetBoneOrientation(const sfx_bolt_info_t *boltInfo,
                               orientation_t *orientation);
#ifdef __cplusplus
}
#include "fx_memory.h"
extern "C++" {

/* Original 0x0389ffa8, defined and constructed by FxPrimitives. */
extern FxMemPool<CFxBoltFrame> fx_BoltFrameMemory;

/* The bolt header's inline functions, in definition order: FxPrimitives
 * (the first unit that uses them) keeps their out-of-line copies at
 * CoDUOMP.exe 0x004a0790..0x004a0859, ahead of the model-registration and
 * per-class pool release inlines. */

/* Source: CoDUOMP.exe 0x004a0790..0x004a079a.  Out-of-line copy (destination
 * EAX, source ECX) of a two-element float copy that LTCG inlines into
 * CDecal::Draw (texture coordinates, 0x004a4730..0x004a484d): that loop only
 * reaches retail's induction-variable biases and schedule through an inlined
 * function call.  The original name is unknown; the catalogue row keeps the
 * earlier provisional name. */
inline void SFxBoltInfo_Copy(const float *source, float *destination)
{
    destination[0] = source[0];
    destination[1] = source[1];
}

/* Source: CoDUOMP.exe 0x004a07a0..0x004a07a2.  Out-of-line copy of the
 * reference-count increment the bolt-frame pointer inlines (its original name
 * is unknown). */
inline void CFxBoltFrame_AddRef(cfx_bolt_frame_t *frame)
{
    ++frame->referenceCount;
}

/* Source: CoDUOMP.exe 0x004a07b0..0x004a07bb.  The bolt-frame pool allocator
 * with the size on the stack. */
inline void *CFxBoltFrame::operator new(size_t size)
{
    return fx_BoltFrameMemory.Alloc(size);
}

/* Source: CoDUOMP.exe 0x004a07c0..0x004a07c9.  Same-module Mac symbol
 * CFxBoltFrame::operator delete(void *) (an out-of-line inline copy there). */
inline void CFxBoltFrame::operator delete(void *frame)
{
    fx_BoltFrameMemory.Free(frame);
}

/* Retail CEffect holds its bolt frame as this C++ member (Mac symbols
 * CFxBoltFramePtr::~CFxBoltFramePtr and CFxBoltFramePtr::Archive).  The
 * destructible member, under /EHsc, is what keeps every scalar deleting
 * destructor calling its destructor out of line (0x004a0e63, 0x004a10e3)
 * while the subclass destructors inline ~CEffect.  Retail keeps an
 * out-of-line copy of each inline member, in this order. */
struct CFxBoltFramePtr : cfx_bolt_frame_ptr_t
{
    /* Source: CoDUOMP.exe 0x004a07d0..0x004a07d6. */
    CFxBoltFramePtr() { frame = NULL; }

    /* Source: CoDUOMP.exe 0x004a07e0..0x004a07e4.  Retail takes the
     * reference without a NULL test. */
    CFxBoltFramePtr(cfx_bolt_frame_t *source)
    {
        CFxBoltFrame_AddRef(source);
        frame = source;
    }

    /* Source: CoDUOMP.exe 0x004a07f0..0x004a07fb (also called by the
     * FxScheduler unwind funclet 0x00584e40). */
    ~CFxBoltFramePtr()
    {
        if (frame != NULL)
            frame->Release();
    }

    /* Source: CoDUOMP.exe 0x004a0800..0x004a081f (this ESI, source EDI).
     * The null test reads source.frame itself: inlined into the FX_Add*
     * factories, retail then threads that branch past the caller's own bolt
     * test (0x004b01c8). */
    void operator=(const CFxBoltFramePtr &source)
    {
        cfx_bolt_frame_t *sourceFrame;

        if (frame != source.frame) {
            if (frame) {
                frame->Release();
                frame = NULL;
            }
            if (source.frame) {
                sourceFrame = source.frame;
                CFxBoltFrame_AddRef(sourceFrame);
                frame = sourceFrame;
            }
        }
    }

    /* Source: CoDUOMP.exe 0x004a0820..0x004a0833 (this EDI, frame ESI);
     * like Archive's inlined copy it takes the reference without a NULL
     * test. */
    void operator=(cfx_bolt_frame_t *source)
    {
        if (frame != source) {
            if (frame)
                frame->Release();
            CFxBoltFrame_AddRef(source);
            frame = source;
        }
    }

    /* Source: CoDUOMP.exe 0x004a0840..0x004a0842. */
    cfx_bolt_frame_t *Get() const { return frame; }

    /* Source: CoDUOMP.exe 0x004a0850..0x004a0859. */
    qboolean IsValid() const { return frame != NULL; }

    void Archive(CFxArchive &archive);
};
}
#endif

#endif
