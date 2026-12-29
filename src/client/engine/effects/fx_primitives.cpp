/*
 * Effect primitives: CEffect and its subclasses (same-module Mac unit
 * FxPrimitives.cpp).  Retail compiles this unit as LTCG C++ with no RTTI and
 * no exception frames; CQuad::Draw and CDecal::Draw carry /GS cookies.
 * The bodies run from CoDUOMP.exe 0x004a0e40 to 0x004a5027.
 */
#include "scripting/script_cpp_compat.h"
#include "../q_shared.h"
/* NOT_FROM_ORIGINAL_SOURCE: q_shared.h maps __alignof to the C++11 alignof
 * that script_cpp_compat.h maps back; VC7.1 stops that cycle at alignof, so
 * keep __alignof the compiler keyword. */
#undef __alignof
#include "fx_primitives.h"
#include "fx_runtime.h"
#include "fx_scheduler.h"
extern "C" {
#include "../renderer/renderer_api.h"
}
#include "collision/collision_box_trace.h"
#include "math/q_math.h"

#include <math.h>
#include <stdlib.h>
#include <new>

#define random() (rand() / 32768.0f)
#define crandom() (2.0f * random() - 1.0f)

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorSet(v, x, y, z) ((v)[0] = (x), (v)[1] = (y), (v)[2] = (z))

/* A macro, not a function: retail has no squared-length body, and every
 * referenced inline keeps one under /OPT:NOREF (the static inline left 0x20
 * bytes before CEmitter::Update and shifted the effects tail by +32). Term
 * order is inert here; see CEmitter::Update for the squared speed and
 * acceleration. */
#define VectorLengthSquared(v) ((v)[0] * (v)[0] + (v)[1] * (v)[1] + (v)[2] * (v)[2])

/* The effect pools, constructed in this order (initializers
 * 0x00584f00..0x00585140; Mac __sinit_/FxPrimitives_cpp). No source names
 * are known: c1xx lays a unit's dynamic-init objects out by descending
 * min(name key, initializer-pointer key), so the five names that differ from
 * fx<Class>Allocator are chosen for retail's .bss order. */
FxMemPool<CFxBoltFrame> fx_BoltFrameMemory;                   /* 0x0389ffa8 */
FxMemPool<fx_model_registration_t> fxModelAllocator;            /* 0x0389ff90 */
FxMemPool<CEffect> fxEffectMemPool;                           /* 0x0389ffd0 */
FxMemPool<CQuad> fxQuadAllocator;                               /* 0x0389ffd8 */
FxMemPool<CLight> fxLightAllocator;                             /* 0x0389ffb0 */
FxMemPool<CParticle> fxParticleAllocator;                       /* 0x0389ff98 */
FxMemPool<CLine> fxLineAllocator;                               /* 0x0389ffe0 */
FxMemPool<CElectricity> fxElectricityMemPool;                 /* 0x0389ff88 */
FxMemPool<COrientedParticle> fxOrientedParticleAllocator;       /* 0x0389ffc0 */
FxMemPool<CTail> fxTailsMemPool;                               /* 0x0389ffc8 */
FxMemPool<CCylinder> fxCylinderAllocator;                       /* 0x0389ffa0 */
FxMemPool<CEmitter> fxEmitterAllocator;                         /* 0x0389ff80 */
FxMemPool<CDecal> fx_DecalMemory;                             /* 0x0389ffb8 */

/* Shared tail of every lerp: blend the linear term with the second term. */
#define FX_BLEND_HALF 0.5f
/* A parm below this fraction of the lifetime delays the linear ramp. */
#define FX_LINEAR_DELAY_LIMIT 0.999f
#define FX_MSEC_TO_SEC 0.001f
#define FX_ROTATION_RATE 0.01f
#define FX_ROTATION_DAMP 0.00065f
#define FX_ROTATION_REST 0.000001f
#define FX_ACCEL_REST 0.00001f
#define FX_BOUNCE_MIN_NORMAL_VELOCITY 4
#define FX_DEATH_DIR_MIN_LENGTH 0.1f
#define FX_ELECTRICITY_SEED_RANGE 1265536.0f
#define FX_COLOR_SCALE 255.0f
#define FX_OPAQUE 255
#define M_PI 3.14159265358979323846f
#define DEG2RAD(a) (((a) * M_PI) / 180.0F)
#define FX_EMITTER_REST_ANGLE_DAMP 0.7f
#define FX_EMITTER_STEP_MSEC 12
#define FX_EMITTER_NEWTON_VA_SCALE 3.0f
#define FX_EMITTER_NEWTON_AA_SCALE 0.25f
#define FX_EMITTER_NEWTON_MSEC 1000.0f
/* Retail's folded float product 0x3bd4fdf3 (0x005b9f30), one ulp below
 * 0.0065f. */
#define FX_DECAL_REST_DAMP (0.65f * FX_ROTATION_RATE)
/* Bolt information a failed bone lookup leaves behind. */
#define FX_BOLT_FRAME_UNBOUND (-1)
#define FX_FLASH_MAX_DIST 600.0f
#define FX_FLASH_NEAR_DIST 100.0f
#define FX_FLASH_FACING 0.5f
#define FX_FLASH_NEAR_BOOST 1.1f
#define FX_FLASH_INV_MAX_DIST_SQUARED (1.0f / (FX_FLASH_MAX_DIST * FX_FLASH_MAX_DIST))
#define FX_FLASH_VIEW_OFFSET 8.0f
#define FX_FLASH_RADIUS 12.0f

/* ===================================================================== */
/* CEffect                                                               */
/* ===================================================================== */

/* ===================================================================== */
/* CParticle                                                             */
/* ===================================================================== */
/* ===================================================================== */
/* COrientedParticle                                                     */
/* ===================================================================== */
/* ===================================================================== */
/* CLine                                                                 */
/* ===================================================================== */
/* ===================================================================== */
/* CElectricity                                                          */
/* ===================================================================== */
/* ===================================================================== */
/* CTail                                                                 */
/* ===================================================================== */
/* ===================================================================== */
/* CCylinder                                                             */
/* ===================================================================== */
/* ===================================================================== */
/* CEmitter                                                              */
/* ===================================================================== */
/* ===================================================================== */
/* CLight                                                                */
/* ===================================================================== */
/* ===================================================================== */
/* CQuad                                                                 */
/* ===================================================================== */
/* ===================================================================== */
/* CDecal                                                                */
/* ===================================================================== */
/* Source: CoDUOMP.exe 0x004a4920..0x004a4a9e.  Rotates the local polygon by
 * this frame's step: the first sincos scales angular velocity [1]
 * (+0x15c, 0x004a493f), the second [0] (+0x158, 0x004a4993). */
/* Retail compiles this body with improved float consistency: each
 * converted frame time is stored before use (separate temporaries,
 * 0x004a4932 and 0x004a4983) and the rate, pi and 180 stay separate
 * operations (0x004a4936..0x004a4959); the rotated points go through a
 * per-point array (frame 0x7c). */
/* ===================================================================== */
/* CFlash                                                                */
/* ===================================================================== */

/* The header inlines (bolt-frame pointer helpers, model-registration allocators and the per-class pool
 * release operators, 0x004a0790..0x004a0949) precede this unit's own bodies. */
/* The archive value helpers, ClampVec, the CFxBoltFrame members and the
 * CFxModel registry follow (0x004a0950..0x004a0df0). */
#define FX_ARCHIVE_C_PIECE 2
#include "fx_archive.cpp"
#undef FX_ARCHIVE_C_PIECE
#define FX_RUNTIME_C_PIECE 2
#include "fx_runtime.c"
#undef FX_RUNTIME_C_PIECE
#define FX_BOLT_CPP_PIECE 2
#include "fx_bolt.cpp"
#undef FX_BOLT_CPP_PIECE
#define FX_MODEL_C_PIECE 2
#include "fx_model.c"
#undef FX_MODEL_C_PIECE

/* Source: CoDUOMP.exe 0x004a0e40..0x004a0e50. */
CEffect::CEffect()
{
}

/* Source: CoDUOMP.exe 0x004a0e90..0x004a0ea5 (the scalar deleting destructor
 * 0x004a0e60 frees through pool 0x0389ffd0). */
CEffect::~CEffect()
{
}

/* Source: CoDUOMP.exe 0x004a0eb0. */
void CEffect::Die()
{
}

/* Source: CoDUOMP.exe 0x004a0ec0..0x004a0ec2. */
bool CEffect::Cull()
{
    return false;
}

/* Source: CoDUOMP.exe 0x004a0ed0. */
void CEffect::Draw()
{
}

/* Source: CoDUOMP.exe 0x004a0ee0..0x004a0eec. */
bool CEffect::Update()
{
    /* The early false return keeps retail's `setle al` without the
     * zero-extension a returned comparison gets. */
    if (mTimeStart > theFxHelper.mTime)
        return false;
    return true;
}

/* Source: CoDUOMP.exe 0x004a0ef0..0x004a0ef2. */
unsigned char CEffect::TypeID()
{
    return FX_TYPE_NONE;
}

/* Source: CoDUOMP.exe 0x004a0f00..0x004a10be. */
void CEffect::Archive(CFxArchive &archive)
{
    archive.ArchiveData(mOrigin1, sizeof(mOrigin1));
    archive.ArchiveData(&mTimeStart, sizeof(mTimeStart));
    archive.ArchiveData(&mTimeEnd, sizeof(mTimeEnd));
    archive.ArchiveData(&mFlags, sizeof(mFlags));
    archive.ArchiveData(&mLerpFlags, sizeof(mLerpFlags));
    archive.ArchiveData(mMin, sizeof(mMin));
    archive.ArchiveData(mMax, sizeof(mMax));
    archive.ArchiveEffectID(&mImpactFxID);
    archive.ArchiveEffectID(&mDeathFxID);
    archive.ArchiveData(&mRefEnt, sizeof(mRefEnt));
    archive.ArchiveShader(&mRefEnt.spriteShaderHandle);
    archive.ArchiveModel(&mRefEnt.dobj);
    mBoltFrame.Archive(archive);
}

/* Source: CoDUOMP.exe 0x004a10c0..0x004a10d7. */
CParticle::CParticle()
{
    mRefEnt.reType = (refEntityType_t)FX_RT_SPRITE;
}

/* Source: CoDUOMP.exe 0x004a1110..0x004a1125 (deleting destructor
 * 0x004a10e0, pool 0x0389ff98). */
CParticle::~CParticle()
{
}

/* Source: CoDUOMP.exe 0x004a1130..0x004a1203. */
void CParticle::Die()
{
    if ((mFlags & FX_DEATH_RUNS_FX) && !(mFlags & FX_KILL_ON_IMPACT)) {
        vec3_t norm;

        VectorCopy(mVel, norm);
        if (VectorNormalize(norm) < FX_DEATH_DIR_MIN_LENGTH) {
            VectorSet(norm, crandom(), crandom(), crandom());
            VectorNormalize(norm);
        }
        theFxScheduler.PlayEffect(mDeathFxID, mOrigin1, norm);
    }
}

/* Source: CoDUOMP.exe 0x004a1210..0x004a1224. */
bool CParticle::Cull()
{
    return theFxHelper.CullSphere(mRefEnt.origin, mRefEnt.radius);
}

/* Source: CoDUOMP.exe 0x004a1230..0x004a124c. */
void CParticle::Draw()
{
    if (mFlags & FX_DEPTH_HACK)
        mRefEnt.renderfx |= FX_RF_DEPTHHACK;
    re.AddRefEntityToScene(&mRefEnt, NULL);
}

/* Source: CoDUOMP.exe 0x004a1250..0x004a12d2. */
bool CParticle::Update()
{
    if (mTimeStart > theFxHelper.mTime)
        return false;
    if (!UpdateOrigin())
        return false;

    if (mBoltFrame.IsValid()) {
        orientation_t *orient = mBoltFrame.Get()->GetOrientation();

        if (!orient)
            return false;
        OrientationPosToWorldPos(orient, mOrigin1, mRefEnt.origin);
    } else {
        VectorCopy(mOrigin1, mRefEnt.origin);
    }

    UpdateSize();
    UpdateSize2();
    UpdateRGB();
    UpdateAlpha();
    UpdateRotation();
    return true;
}

/* Source: CoDUOMP.exe 0x004a12e0..0x004a16fe.  Bolted particles move and
 * bounce in bolt space; the trace runs between the world positions and the
 * impact normal is taken back into bolt space. */
bool CParticle::UpdateOrigin()
{
    vec3_t new_origin;
    vec3_t oldWorld;
    vec3_t newWorld;
    vec3_t normal;
    orientation_t *orient;
    trace_t trace;
    float ftime, time2, time;
    float dot;

    UpdateVelocity();

    ftime = theFxHelper.mFrameTime * FX_MSEC_TO_SEC;
    /* Each parenthesised product and each value-neutral `(float)` /
     * `* 1.0f` is one c1 node: a parenthesised product sorts before the
     * plain ones of its sum, and the node counts number the mOrigin1 and
     * orient->axis temporaries whose classes give the bolted lanes retail's
     * order and operand roles (0x004a12fa..0x004a1471). */
    time2 = (ftime * ftime) * FX_BLEND_HALF;

    new_origin[0] = (time2 * mAccel[0]) + ftime * mVel[0] + mOrigin1[0];
    new_origin[1] = (float)((time2 * mAccel[1]) + (ftime * mVel[1]) + mOrigin1[1]);
    new_origin[2] = (time2 * mAccel[2]) + (ftime * mVel[2]) + mOrigin1[2];

    if (mFlags & FX_APPLY_PHYSICS) {
        if (mBoltFrame.IsValid()) {
            /* Retail expands the bolt-frame orientation lookup and both
             * position transforms here (0x004a1373..0x004a1471); the other
             * particle updates call them out of line. */
            cfx_bolt_frame_t *frame = mBoltFrame.Get();

            do {
                if (frame->boltInfo.entityNum < 0) {
                    orient = NULL;
                    break;
                }
                if (frame->lastSkeletonCacheKey != com_skelTimeStamp) {
                    frame->lastSkeletonCacheKey = com_skelTimeStamp;
                    if (FX_GetBoneOrientation(&frame->boltInfo, &frame->orientation) == qfalse) {
                        frame->boltInfo.boneIndex = FX_BOLT_FRAME_UNBOUND;
                        frame->boltInfo.entityNum = FX_BOLT_FRAME_UNBOUND;
                        orient = NULL;
                        break;
                    }
                }
                orient = &frame->orientation;
            } while (0);
            if (!orient)
                return false;
            oldWorld[0] = (float)((mOrigin1[0] * orient->axis[0][0] + mOrigin1[1] * orient->axis[1][0] + (mOrigin1[2] * orient->axis[2][0]) + orient->origin[0]) * 1.0f);
            oldWorld[1] = (float)((mOrigin1[0] * orient->axis[0][1] + mOrigin1[1] * orient->axis[1][1] + mOrigin1[2] * orient->axis[2][1] + orient->origin[1]) * 1.0f);
            oldWorld[2] = mOrigin1[0] * orient->axis[0][2] + (mOrigin1[1] * orient->axis[1][2]) + (mOrigin1[2] * orient->axis[2][2]) + orient->origin[2];
            newWorld[0] = new_origin[0] * orient->axis[0][0] + new_origin[1] * orient->axis[1][0] + (new_origin[2] * orient->axis[2][0]) + orient->origin[0];
            newWorld[1] = new_origin[0] * orient->axis[0][1] + new_origin[1] * orient->axis[1][1] + new_origin[2] * orient->axis[2][1] + orient->origin[1];
            newWorld[2] = (new_origin[0] * orient->axis[0][2]) + new_origin[1] * orient->axis[1][2] + (new_origin[2] * orient->axis[2][2]) + orient->origin[2];
        } else {
            orient = NULL;
            VectorCopy(mOrigin1, oldWorld);
            VectorCopy(new_origin, newWorld);
        }

        if (mFlags & FX_USE_BBOX)
            CM_BoxTrace(&trace, oldWorld, newWorld, mMin, mMax, 0, CONTENTS_SOLID, qfalse);
        else
            CM_BoxTrace(&trace, oldWorld, newWorld, NULL, NULL, 0, CONTENTS_SOLID, qfalse);
        trace.entityNum = trace.fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;

        if (!(trace.surfaceFlags & SURF_SKY) && trace.fraction < 1.0f && !trace.startsolid && !trace.allsolid) {
            if (mFlags & FX_IMPACT_RUNS_FX)
                theFxScheduler.PlayEffect(mImpactFxID, trace.endpos, trace.normal);

            if (mFlags & FX_KILL_ON_IMPACT)
                return false;

            if (mBoltFrame.IsValid())
                OrientationDirFromWorldDir(orient, trace.normal, normal);
            else
                VectorCopy(trace.normal, normal);

            time = trace.fraction * ftime;
            VectorMA(mVel, time, mAccel, mVel);
            /* Retail sums z, y, then x (0x004a15e8..0x004a1606). */
            dot = mVel[0] * normal[0] + (mVel[1] * normal[1] + mVel[2] * normal[2]);
            VectorMA(mVel, -2 * dot, normal, mVel);
            VectorScale(mVel, mElasticity, mVel);

            if (trace.normal[2] > 0 && mVel[2] < FX_BOUNCE_MIN_NORMAL_VELOCITY) {
                VectorClear(mVel);
                VectorClear(mAccel);
                mFlags &= ~(FX_APPLY_PHYSICS | FX_IMPACT_RUNS_FX);
            }

            mOrigin1[0] = (new_origin[0] - mOrigin1[0]) * trace.fraction + mOrigin1[0];
            mOrigin1[1] = (new_origin[1] - mOrigin1[1]) * trace.fraction + mOrigin1[1];
            mOrigin1[2] = (new_origin[2] - mOrigin1[2]) * trace.fraction + mOrigin1[2];
            return true;
        }
    }

    VectorCopy(new_origin, mOrigin1);
    return true;
}

/* Source: CoDUOMP.exe 0x004a1700..0x004a18b5.  A clamped axis stops
 * accelerating once the velocity crosses its clamp value. */
void CParticle::UpdateVelocity()
{
    /* Original 0x038b50a8: the clamped velocity built before it replaces mVel.
     * A function-local static: retail places it among the C++ local statics
     * after theFxHelper, not in the unit's .bss block. */
    static vec3_t fxParticleNewVelocity;

    if (!(mFlags & FX_VELOCITY_CLAMP_MASK)) {
        VectorMA(mVel, theFxHelper.mFrameTime * FX_MSEC_TO_SEC, mAccel, mVel);
        return;
    }

    VectorMA(mVel, theFxHelper.mFrameTime * FX_MSEC_TO_SEC, mAccel, fxParticleNewVelocity);

    if ((mFlags & FX_VELOCITY_CLAMP_X)
        && (mVelocityClamp[0] - fxParticleNewVelocity[0]) * (mVelocityClamp[0] - mVel[0]) < 0.0f) {
        fxParticleNewVelocity[0] = mVelocityClamp[0];
        mAccel[0] = 0;
    }
    if ((mFlags & FX_VELOCITY_CLAMP_Y)
        && (mVelocityClamp[1] - fxParticleNewVelocity[1]) * (mVelocityClamp[1] - mVel[1]) < 0.0f) {
        fxParticleNewVelocity[1] = mVelocityClamp[1];
        mAccel[1] = 0;
    }
    if ((mFlags & FX_VELOCITY_CLAMP_Z)
        && (mVelocityClamp[2] - fxParticleNewVelocity[2]) * (mVelocityClamp[2] - mVel[2]) < 0.0f) {
        fxParticleNewVelocity[2] = mVelocityClamp[2];
        mAccel[2] = 0;
    }

    if (mAccel[0] * mAccel[0] + (mAccel[1] * mAccel[1] + mAccel[2] * mAccel[2]) < FX_ACCEL_REST)
        mFlags &= ~FX_VELOCITY_CLAMP_MASK;

    VectorCopy(fxParticleNewVelocity, mVel);
}

/* Source: CoDUOMP.exe 0x004a18c0..0x004a1a7b.  A linear parm inside the
 * lifetime ramps up to that point and down after it. */
void CParticle::UpdateSize()
{
    float perc1 = 1.0f, perc2 = 1.0f;

    if (mLerpFlags & FX_SIZE_LINEAR) {
        int life = mTimeEnd - mTimeStart;

        if (mSizeParm > 0.0f && mSizeParm < FX_LINEAR_DELAY_LIMIT) {
            int delay = (int)(life * mSizeParm);
            int elapsed = theFxHelper.mTime - mTimeStart;

            if (elapsed < delay)
                perc1 = (float)elapsed / delay;
            else
                perc1 = 1.0f - (float)(elapsed - delay) / (life - delay);
        } else {
            perc1 = 1.0f - (float)(theFxHelper.mTime - mTimeStart) / life;
        }
    }

    if ((mLerpFlags & FX_SIZE_PARM_MASK) == FX_SIZE_NONLINEAR) {
        if (theFxHelper.mTime > mSizeParm)
            perc2 = 1.0f - (theFxHelper.mTime - mSizeParm) / (mTimeEnd - mSizeParm);
        if (mLerpFlags & FX_SIZE_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    } else if ((mLerpFlags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE) {
        perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mSizeParm);
    } else if ((mLerpFlags & FX_SIZE_PARM_MASK) == FX_SIZE_CLAMP) {
        if (theFxHelper.mTime < mSizeParm)
            perc2 = (mSizeParm - theFxHelper.mTime) / (mSizeParm - mTimeStart);
        else
            perc2 = 0.0f;
        if (mLerpFlags & FX_SIZE_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    }

    if (mLerpFlags & FX_SIZE_RAND)
        perc1 = random() * perc1;

    mRefEnt.radius = (mSizeStart * perc1) + (mSizeEnd * (1.0f - perc1));
}

/* Source: CoDUOMP.exe 0x004a1a80..0x004a1c3e. */
void CParticle::UpdateSize2()
{
    float perc1 = 1.0f, perc2 = 1.0f;

    if (mLerpFlags & FX_SIZE2_LINEAR) {
        int life = mTimeEnd - mTimeStart;

        if (mSize2Parm > 0.0f && mSize2Parm < FX_LINEAR_DELAY_LIMIT) {
            int delay = (int)(life * mSize2Parm);
            int elapsed = theFxHelper.mTime - mTimeStart;

            if (elapsed < delay)
                perc1 = (float)elapsed / delay;
            else
                perc1 = 1.0f - (float)(elapsed - delay) / (life - delay);
        } else {
            perc1 = 1.0f - (float)(theFxHelper.mTime - mTimeStart) / life;
        }
    }

    if ((mLerpFlags & FX_SIZE2_PARM_MASK) == FX_SIZE2_NONLINEAR) {
        if (theFxHelper.mTime > mSize2Parm)
            perc2 = 1.0f - (theFxHelper.mTime - mSize2Parm) / (mTimeEnd - mSize2Parm);
        if (mLerpFlags & FX_SIZE2_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    } else if ((mLerpFlags & FX_SIZE2_PARM_MASK) == FX_SIZE2_WAVE) {
        perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mSize2Parm);
    } else if ((mLerpFlags & FX_SIZE2_PARM_MASK) == FX_SIZE2_CLAMP) {
        if (theFxHelper.mTime < mSize2Parm)
            perc2 = (mSize2Parm - theFxHelper.mTime) / (mSize2Parm - mTimeStart);
        else
            perc2 = 0.0f;
        if (mLerpFlags & FX_SIZE2_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    }

    if (mLerpFlags & FX_SIZE2_RAND)
        perc1 = random() * perc1;

    mRefEnt.radius2 = (mSize2Start * perc1) + (mSize2End * (1.0f - perc1));
}

/* Source: CoDUOMP.exe 0x004a1c40..0x004a1e49. */
void CParticle::UpdateRGB()
{
    float perc1 = 1.0f, perc2 = 1.0f;
    vec3_t res;

    if (mLerpFlags & FX_RGB_LINEAR) {
        int life = mTimeEnd - mTimeStart;

        if (mRGBParm > 0.0f && mRGBParm < FX_LINEAR_DELAY_LIMIT) {
            int delay = (int)(life * mRGBParm);
            int elapsed = theFxHelper.mTime - mTimeStart;

            if (elapsed < delay)
                perc1 = (float)elapsed / delay;
            else
                perc1 = 1.0f - (float)(elapsed - delay) / (life - delay);
        } else {
            perc1 = 1.0f - (float)(theFxHelper.mTime - mTimeStart) / life;
        }
    }

    if ((mLerpFlags & FX_RGB_PARM_MASK) == FX_RGB_NONLINEAR) {
        if (theFxHelper.mTime > mRGBParm)
            perc2 = 1.0f - (theFxHelper.mTime - mRGBParm) / (mTimeEnd - mRGBParm);
        if (mLerpFlags & FX_RGB_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    } else if ((mLerpFlags & FX_RGB_PARM_MASK) == FX_RGB_WAVE) {
        perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mRGBParm);
    } else if ((mLerpFlags & FX_RGB_PARM_MASK) == FX_RGB_CLAMP) {
        if (theFxHelper.mTime < mRGBParm)
            perc2 = (mRGBParm - theFxHelper.mTime) / (mRGBParm - mTimeStart);
        else
            perc2 = 0.0f;
        if (mLerpFlags & FX_RGB_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    }

    if (mLerpFlags & FX_RGB_RAND)
        perc1 = random() * perc1;

    VectorScale(mRGBStart, perc1, res);
    VectorMA(res, (1.0f - perc1), mRGBEnd, res);
    ClampVec(res, mRefEnt.shaderRGBA);
}

/* Source: CoDUOMP.exe 0x004a1e50..0x004a20b2.  FX_USE_ALPHA writes only the
 * alpha byte; otherwise the colour bytes are scaled and alpha made opaque. */
void CParticle::UpdateAlpha()
{
    float perc1 = 1.0f, perc2 = 1.0f;
    float alpha;
    int timeEnd = mTimeEnd;
    int timeStart = mTimeStart;
    int life = timeEnd - timeStart;
    int lerpFlags = mLerpFlags;

    if (lerpFlags & FX_ALPHA_LINEAR) {
        if (mAlphaParm > 0.0f && mAlphaParm < FX_LINEAR_DELAY_LIMIT) {
            int delay = (int)(life * mAlphaParm);
            int elapsed = theFxHelper.mTime - timeStart;

            if (elapsed < delay)
                perc1 = (float)elapsed / delay;
            else
                perc1 = 1.0f - (float)(elapsed - delay) / (life - delay);
        } else {
            perc1 = 1.0f - (float)(theFxHelper.mTime - timeStart) / life;
        }
    }

    if ((lerpFlags & FX_ALPHA_PARM_MASK) == FX_ALPHA_NONLINEAR) {
        if (theFxHelper.mTime > mAlphaParm)
            perc2 = 1.0f - (theFxHelper.mTime - mAlphaParm) / (timeEnd - mAlphaParm);
        if (lerpFlags & FX_ALPHA_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    } else if ((lerpFlags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE) {
        perc1 = perc1 * cos((theFxHelper.mTime - timeStart) * mAlphaParm);
    } else if ((lerpFlags & FX_ALPHA_PARM_MASK) == FX_ALPHA_CLAMP) {
        if (theFxHelper.mTime < mAlphaParm)
            perc2 = (mAlphaParm - theFxHelper.mTime) / (mAlphaParm - timeStart);
        else
            perc2 = 0.0f;
        if (lerpFlags & FX_ALPHA_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    }

    alpha = (mAlphaStart * perc1) + (mAlphaEnd * (1.0f - perc1));
    if (alpha < 0.0f)
        alpha = 0.0f;
    else if (alpha > 1.0f)
        alpha = 1.0f;

    if (lerpFlags & FX_ALPHA_RAND)
        alpha = random() * alpha;

    if (mFlags & FX_USE_ALPHA) {
        mRefEnt.shaderRGBA[3] = (unsigned char)(alpha * FX_COLOR_SCALE);
    } else {
        mRefEnt.shaderRGBA[0] = (unsigned char)(mRefEnt.shaderRGBA[0] * alpha);
        mRefEnt.shaderRGBA[1] = (unsigned char)(mRefEnt.shaderRGBA[1] * alpha);
        mRefEnt.shaderRGBA[2] = (unsigned char)(mRefEnt.shaderRGBA[2] * alpha);
        mRefEnt.shaderRGBA[3] = FX_OPAQUE;
    }
}

/* Source: CoDUOMP.exe 0x004a20c0..0x004a21b1.  A clamped rotation stops
 * accelerating once it crosses its clamp; otherwise an unaccelerated
 * rotation decays. */
void CParticle::UpdateRotation()
{
    mRefEnt.rotation += theFxHelper.mFrameTime * mRotationDelta * FX_ROTATION_RATE;

    if (mFlags & FX_ROTATION_CLAMP) {
        float oldDelta = mRotationDelta;

        mRotationDelta += (theFxHelper.mFrameTime * FX_MSEC_TO_SEC) * mRotationAccel;
        if ((mRotationClamp - mRotationDelta) * (mRotationClamp - oldDelta) < 0.0f) {
            mRotationAccel = 0.0f;
            mRotationDelta = mRotationClamp;
            mFlags &= ~FX_ROTATION_CLAMP;
        }
    } else if (mRotationAccel > FX_ROTATION_REST || mRotationAccel < -FX_ROTATION_REST) {
        mRotationDelta += (theFxHelper.mFrameTime * FX_MSEC_TO_SEC) * mRotationAccel;
    } else {
        mRotationDelta *= 1.0f - theFxHelper.mFrameTime * FX_ROTATION_DAMP;
    }
}

/* Source: CoDUOMP.exe 0x004a21c0..0x004a21c2. */
unsigned char CParticle::TypeID()
{
    return FX_TYPE_PARTICLE;
}

/* Source: CoDUOMP.exe 0x004a21d0..0x004a2430. */
void CParticle::Archive(CFxArchive &archive)
{
    CEffect::Archive(archive);
    archive.ArchiveData(mVel, sizeof(mVel));
    archive.ArchiveData(mVelocityClamp, sizeof(mVelocityClamp));
    archive.ArchiveData(mAccel, sizeof(mAccel));
    archive.ArchiveData(&mSizeStart, sizeof(mSizeStart));
    archive.ArchiveData(&mSizeEnd, sizeof(mSizeEnd));
    archive.ArchiveData(&mSizeParm, sizeof(mSizeParm));
    archive.ArchiveData(&mSize2Start, sizeof(mSize2Start));
    archive.ArchiveData(&mSize2End, sizeof(mSize2End));
    archive.ArchiveData(&mSize2Parm, sizeof(mSize2Parm));
    archive.ArchiveData(mRGBStart, sizeof(mRGBStart));
    archive.ArchiveData(mRGBEnd, sizeof(mRGBEnd));
    archive.ArchiveData(&mRGBParm, sizeof(mRGBParm));
    archive.ArchiveData(&mAlphaStart, sizeof(mAlphaStart));
    archive.ArchiveData(&mAlphaEnd, sizeof(mAlphaEnd));
    archive.ArchiveData(&mAlphaParm, sizeof(mAlphaParm));
    archive.ArchiveData(&mRotationClamp, sizeof(mRotationClamp));
    archive.ArchiveData(&mRotationDelta, sizeof(mRotationDelta));
    archive.ArchiveData(&mRotationAccel, sizeof(mRotationAccel));
    archive.ArchiveData(&mElasticity, sizeof(mElasticity));
}

/* Source: CoDUOMP.exe 0x004a2440..0x004a2457. */
COrientedParticle::COrientedParticle()
{
    mRefEnt.reType = (refEntityType_t)FX_RT_ORIENTED_QUAD;
}

/* Source: CoDUOMP.exe 0x004a2490..0x004a24a5 (deleting destructor
 * 0x004a2460, pool 0x0389ffc0). */
COrientedParticle::~COrientedParticle()
{
}

/* Source: CoDUOMP.exe 0x004a24b0..0x004a24c4. */
bool COrientedParticle::Cull()
{
    return theFxHelper.CullSphere(mRefEnt.origin, mRefEnt.radius);
}

/* Source: CoDUOMP.exe 0x004a24d0..0x004a24ec. */
void COrientedParticle::Draw()
{
    if (mFlags & FX_DEPTH_HACK)
        mRefEnt.renderfx |= FX_RF_DEPTHHACK;
    re.AddRefEntityToScene(&mRefEnt, NULL);
}

/* Source: CoDUOMP.exe 0x004a24f0..0x004a25a2. */
bool COrientedParticle::Update()
{
    if (mTimeStart > theFxHelper.mTime)
        return false;
    if (!UpdateOrigin())
        return false;

    UpdateSize();
    UpdateSize2();
    UpdateRGB();
    UpdateAlpha();
    UpdateRotation();

    if (mBoltFrame.IsValid()) {
        orientation_t *orient = mBoltFrame.Get()->GetOrientation();

        if (!orient)
            return false;
        OrientationPosToWorldPos(orient, mOrigin1, mRefEnt.origin);
        OrientationDirToWorldDir(orient, mNormal, mRefEnt.axis[0]);
    } else {
        VectorCopy(mOrigin1, mRefEnt.origin);
        VectorCopy(mNormal, mRefEnt.axis[0]);
    }
    return true;
}

/* Source: CoDUOMP.exe 0x004a25b0..0x004a25b2. */
unsigned char COrientedParticle::TypeID()
{
    return FX_TYPE_ORIENTED_PARTICLE;
}

/* Source: CoDUOMP.exe 0x004a25c0..0x004a25f2. */
void COrientedParticle::Archive(CFxArchive &archive)
{
    CParticle::Archive(archive);
    archive.ArchiveData(mNormal, sizeof(mNormal));
}

/* Source: CoDUOMP.exe 0x004a2600..0x004a2617. */
CLine::CLine()
{
    mRefEnt.reType = (refEntityType_t)FX_RT_LINE;
}

/* Source: CoDUOMP.exe 0x004a2650..0x004a2665 (deleting destructor
 * 0x004a2620, pool 0x0389ffe0). */
CLine::~CLine()
{
}

/* Source: CoDUOMP.exe 0x004a2670. */
void CLine::Die()
{
}

/* Source: CoDUOMP.exe 0x004a2680..0x004a269f. */
bool CLine::Cull()
{
    return theFxHelper.CullCylinder(mRefEnt.origin, mRefEnt.oldorigin, mRefEnt.radius, mRefEnt.radius);
}

/* Source: CoDUOMP.exe 0x004a26a0..0x004a26bc. */
void CLine::Draw()
{
    if (mFlags & FX_DEPTH_HACK)
        mRefEnt.renderfx |= FX_RF_DEPTHHACK;
    re.AddRefEntityToScene(&mRefEnt, NULL);
}

/* Source: CoDUOMP.exe 0x004a26c0..0x004a2760. */
bool CLine::Update()
{
    if (mTimeStart > theFxHelper.mTime)
        return false;

    if (mBoltFrame.IsValid()) {
        orientation_t *orient = mBoltFrame.Get()->GetOrientation();

        if (!orient)
            return false;
        OrientationPosToWorldPos(orient, mOrigin1, mRefEnt.origin);
        OrientationPosToWorldPos(orient, mOrigin2, mRefEnt.oldorigin);
    } else {
        VectorCopy(mOrigin1, mRefEnt.origin);
        VectorCopy(mOrigin2, mRefEnt.oldorigin);
    }

    UpdateSize();
    UpdateRGB();
    UpdateAlpha();
    return true;
}

/* Source: CoDUOMP.exe 0x004a2770..0x004a2772. */
unsigned char CLine::TypeID()
{
    return FX_TYPE_LINE;
}

/* Source: CoDUOMP.exe 0x004a2780..0x004a27b2. */
void CLine::Archive(CFxArchive &archive)
{
    CParticle::Archive(archive);
    archive.ArchiveData(mOrigin2, sizeof(mOrigin2));
}

/* Source: CoDUOMP.exe 0x004a27c0..0x004a27d7. */
CElectricity::CElectricity()
{
    mRefEnt.reType = (refEntityType_t)FX_RT_ELECTRICITY;
}

/* Source: CoDUOMP.exe 0x004a2810..0x004a2825 (deleting destructor
 * 0x004a27e0, pool 0x0389ff88). */
CElectricity::~CElectricity()
{
}

/* Source: CoDUOMP.exe 0x004a2830. */
void CElectricity::Die()
{
}

/* Source: CoDUOMP.exe 0x004a2840..0x004a2842. */
bool CElectricity::Cull()
{
    return false;
}

/* Source: CoDUOMP.exe 0x004a2850..0x004a28c8.  Mac symbol
 * CElectricity::Initialize: seed, end time and renderer options. */
void CElectricity::Initialize()
{
    mRefEnt.frame = (int)(random() * FX_ELECTRICITY_SEED_RANGE);
    mRefEnt.electricityEndTime = (float)((mTimeEnd - mTimeStart) + theFxHelper.mRawTime);

    if (mFlags & FX_DEPTH_HACK)
        mRefEnt.renderfx |= FX_RF_DEPTHHACK;
    if (mFlags & FX_GROW)
        mRefEnt.renderfx |= FX_RF_GROW;
    if (mFlags & FX_BRANCH)
        mRefEnt.renderfx |= FX_RF_BRANCH;
    if (mFlags & FX_TAPER)
        mRefEnt.renderfx |= FX_RF_TAPER;
}

/* Source: CoDUOMP.exe 0x004a28d0..0x004a28fe. */
void CElectricity::Draw()
{
    mRefEnt.electricity.parameter = mChaos;
    mRefEnt.electricity.lifeTime = (float)(mTimeEnd - mTimeStart);
    re.AddRefEntityToScene(&mRefEnt, NULL);
}

/* Source: CoDUOMP.exe 0x004a2900..0x004a29a3. */
bool CElectricity::Update()
{
    if (mTimeStart > theFxHelper.mTime)
        return false;

    UpdateSize();
    UpdateRGB();
    UpdateAlpha();

    if (mBoltFrame.IsValid()) {
        orientation_t *orient = mBoltFrame.Get()->GetOrientation();

        if (!orient)
            return false;
        OrientationPosToWorldPos(orient, mOrigin1, mRefEnt.origin);
        OrientationPosToWorldPos(orient, mOrigin2, mRefEnt.oldorigin);
    } else {
        VectorCopy(mOrigin1, mRefEnt.origin);
        VectorCopy(mOrigin2, mRefEnt.oldorigin);
    }
    return true;
}

/* Source: CoDUOMP.exe 0x004a29b0..0x004a29b2. */
unsigned char CElectricity::TypeID()
{
    return FX_TYPE_ELECTRICITY;
}

/* Source: CoDUOMP.exe 0x004a29c0..0x004a2a30. */
void CElectricity::Archive(CFxArchive &archive)
{
    CParticle::Archive(archive);
    archive.ArchiveData(mOrigin2, sizeof(mOrigin2));
    archive.ArchiveData(&mChaos, sizeof(mChaos));
    archive.ArchiveData(mRendererState, sizeof(mRendererState));
}

/* Source: CoDUOMP.exe 0x004a2a40..0x004a2a57. */
CTail::CTail()
{
    mRefEnt.reType = (refEntityType_t)FX_RT_LINE;
}

/* Source: CoDUOMP.exe 0x004a2a90..0x004a2aa5 (deleting destructor
 * 0x004a2a60, pool 0x0389ffc8). */
CTail::~CTail()
{
}

/* Source: CoDUOMP.exe 0x004a2ab0..0x004a2acf. */
bool CTail::Cull()
{
    return theFxHelper.CullCylinder(mRefEnt.origin, mRefEnt.oldorigin, mRefEnt.radius, mRefEnt.radius);
}

/* Source: CoDUOMP.exe 0x004a2ad0..0x004a2aec. */
void CTail::Draw()
{
    if (mFlags & FX_DEPTH_HACK)
        mRefEnt.renderfx |= FX_RF_DEPTHHACK;
    re.AddRefEntityToScene(&mRefEnt, NULL);
}

/* Source: CoDUOMP.exe 0x004a2af0..0x004a2b8f. */
bool CTail::Update()
{
    if (mTimeStart > theFxHelper.mTime)
        return false;

    VectorCopy(mOrigin1, mOldOrigin);
    if (!UpdateOrigin())
        return false;

    if (mBoltFrame.IsValid()) {
        orientation_t *orient = mBoltFrame.Get()->GetOrientation();

        if (!orient)
            return false;
        OrientationPosToWorldPos(orient, mOrigin1, mRefEnt.origin);
    } else {
        VectorCopy(mOrigin1, mRefEnt.origin);
    }

    UpdateSize();
    UpdateLength();
    UpdateRGB();
    UpdateAlpha();
    CalcNewEndpoint();
    return true;
}

/* Source: CoDUOMP.exe 0x004a2b90..0x004a2ccc. */
void CTail::UpdateLength()
{
    float perc1 = 1.0f, perc2 = 1.0f;

    if (mLerpFlags & FX_LENGTH_LINEAR)
        perc1 = 1.0f - (float)(theFxHelper.mTime - mTimeStart) / (mTimeEnd - mTimeStart);

    if ((mLerpFlags & FX_LENGTH_PARM_MASK) == FX_LENGTH_NONLINEAR) {
        if (theFxHelper.mTime > mLengthParm)
            perc2 = 1.0f - (theFxHelper.mTime - mLengthParm) / (mTimeEnd - mLengthParm);
        if (mLerpFlags & FX_LENGTH_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    } else if ((mLerpFlags & FX_LENGTH_PARM_MASK) == FX_LENGTH_WAVE) {
        perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mLengthParm);
    } else if ((mLerpFlags & FX_LENGTH_PARM_MASK) == FX_LENGTH_CLAMP) {
        if (theFxHelper.mTime < mLengthParm)
            perc2 = (mLengthParm - theFxHelper.mTime) / (mLengthParm - mTimeStart);
        else
            perc2 = 0.0f;
        if (mLerpFlags & FX_LENGTH_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    }

    if (mLerpFlags & FX_LENGTH_RAND)
        perc1 = random() * perc1;

    mLength = (mLengthStart * perc1) + (mLengthEnd * (1.0f - perc1));
}

/* Source: CoDUOMP.exe 0x004a2cd0..0x004a2e09.  A bolted tail transforms its
 * end point through the bolt; retail does so even when the bolt orientation
 * is unavailable (GetOrientation inlined, NULL dereferenced). */
void CTail::CalcNewEndpoint()
{
    vec3_t temp;

    VectorSubtract(mOldOrigin, mOrigin1, temp);
    VectorNormalize(temp);

    if (mBoltFrame.IsValid()) {
        orientation_t *orient = mBoltFrame.Get()->GetOrientation();
        vec3_t end;

        VectorMA(mOrigin1, mLength, temp, end);
        OrientationPosToWorldPos(orient, end, mRefEnt.oldorigin);
    } else {
        VectorMA(mOrigin1, mLength, temp, mRefEnt.oldorigin);
    }
}

/* Source: CoDUOMP.exe 0x004a2e10..0x004a2e12. */
unsigned char CTail::TypeID()
{
    return FX_TYPE_TAIL;
}

/* Source: CoDUOMP.exe 0x004a2e20..0x004a2ece. */
void CTail::Archive(CFxArchive &archive)
{
    CParticle::Archive(archive);
    archive.ArchiveData(mOldOrigin, sizeof(mOldOrigin));
    archive.ArchiveData(&mLengthStart, sizeof(mLengthStart));
    archive.ArchiveData(&mLengthEnd, sizeof(mLengthEnd));
    archive.ArchiveData(&mLengthParm, sizeof(mLengthParm));
    archive.ArchiveData(&mLength, sizeof(mLength));
}

/* Source: CoDUOMP.exe 0x004a2ee0..0x004a2ef7. */
CCylinder::CCylinder()
{
    mRefEnt.reType = (refEntityType_t)FX_RT_CYLINDER;
}

/* Source: CoDUOMP.exe 0x004a2f30..0x004a2f45 (deleting destructor
 * 0x004a2f00, pool 0x0389ffa0). */
CCylinder::~CCylinder()
{
}

/* Source: CoDUOMP.exe 0x004a2f50..0x004a2f73. */
bool CCylinder::Cull()
{
    return theFxHelper.CullCylinder(mRefEnt.origin, mRefEnt.oldorigin, mRefEnt.radius2, mRefEnt.radius);
}

/* Source: CoDUOMP.exe 0x004a2f80..0x004a2f9c. */
void CCylinder::Draw()
{
    if (mFlags & FX_DEPTH_HACK)
        mRefEnt.renderfx |= FX_RF_DEPTHHACK;
    re.AddRefEntityToScene(&mRefEnt, NULL);
}

/* Source: CoDUOMP.exe 0x004a2fa0..0x004a309b.  The cylinder end lies
 * mLength along the first render axis. */
bool CCylinder::Update()
{
    if (mTimeStart > theFxHelper.mTime)
        return false;

    UpdateSize();
    UpdateSize2();
    UpdateLength();
    UpdateRGB();
    UpdateAlpha();

    if (mBoltFrame.IsValid()) {
        orientation_t *orient = mBoltFrame.Get()->GetOrientation();
        vec3_t temp;

        if (!orient)
            return false;
        OrientationPosToWorldPos(orient, mOrigin1, mRefEnt.origin);
        VectorMA(mOrigin1, mLength, mRefEnt.axis[0], temp);
        OrientationPosToWorldPos(orient, temp, mRefEnt.oldorigin);
    } else {
        VectorCopy(mOrigin1, mRefEnt.origin);
        VectorMA(mOrigin1, mLength, mRefEnt.axis[0], mRefEnt.oldorigin);
    }
    return true;
}

/* Source: CoDUOMP.exe 0x004a30a0..0x004a30a2. */
unsigned char CCylinder::TypeID()
{
    return FX_TYPE_CYLINDER;
}

/* Source: CoDUOMP.exe 0x004a30b0..0x004a30b4. */
void CCylinder::Archive(CFxArchive &archive)
{
    CTail::Archive(archive);
}

/* Source: CoDUOMP.exe 0x004a30c0..0x004a312f. */
CEmitter::CEmitter()
{
    mRefEnt.reType = (refEntityType_t)FX_RT_MODEL;
    VectorClear(mOldOrigin);
    VectorClear(mOldVelocity);
    VectorClear(mLastOrigin);
    VectorClear(mAngles);
    VectorClear(mAngleDelta);
}

/* Source: CoDUOMP.exe 0x004a3160..0x004a3175 (deleting destructor
 * 0x004a3130, pool 0x0389ff80). */
CEmitter::~CEmitter()
{
}

/* Source: CoDUOMP.exe 0x004a3180..0x004a3182. */
bool CEmitter::Cull()
{
    return false;
}

/* Source: CoDUOMP.exe 0x004a3190..0x004a31a8. */
void CEmitter::Draw()
{
    if (mFlags & FX_ATTACHED_MODEL)
        re.AddRefEntityToScene(&mRefEnt, NULL);
}

/* CEmitter::Update is compiled with improved float consistency in retail:
 * every int-to-float conversion is stored before use and the 1/32768 random
 * scale stays a division (0x004a3a27; the default-optimized inline copy at
 * 0x004a0900 multiplies). */
#pragma optimize("p", on)
/* Source: CoDUOMP.exe 0x004a31b0..0x004a3a75.  Emits one child effect each
 * time the emitter has travelled mCurrentDensity, stepping in 12 ms
 * samples; an emission refines its sample time by one Newton step. */
bool CEmitter::Update()
{
    vec3_t old;
    vec3_t boltVel;
    vec3_t axis[3];
    vec3_t org;
    vec3_t emitOrg;
    vec3_t vel;
    orientation_t *orient = NULL;
    float ftime, ft, time2;
    float density2;
    int step, t, i;

    if (mTimeStart > theFxHelper.mTime)
        return false;

    VectorCopy(mOrigin1, old);
    if (!UpdateOrigin())
        return false;

    if (old[0] == mOrigin1[0] && old[1] == mOrigin1[1] && old[2] == mOrigin1[2])
        VectorScale(mAngleDelta, FX_EMITTER_REST_ANGLE_DAMP, mAngleDelta);

    UpdateAngles();
    UpdateSize();

    if (mBoltFrame.frame) {
        orient = mBoltFrame.frame->GetOrientation();
        if (!orient)
            return false;
    }

    if (mFlags & FX_ATTACHED_MODEL) {
        if (mBoltFrame.frame) {
            OrientationPosToWorldPos(orient, mOrigin1, mRefEnt.origin);
            for (i = 0; i < 3; i++) {
                VectorScale(mRefEnt.axis[i], mRefEnt.radius, axis[i]);
                OrientationDirToWorldDir(orient, axis[i], mRefEnt.axis[i]);
            }
            mRefEnt.nonNormalizedAxes = mRefEnt.radius;
            if (mOldTime < theFxHelper.mTime) {
                VectorSubtract(orient->origin, mLastOrigin, boltVel);
                /* The parenthesised product (spelled alike in both arms, so
                 * the no-bolt arm still shares this fmul at 0x004a3358) and
                 * the parenthesised ft * ft below are two value-numbering
                 * nodes that change no instruction but put the later address
                 * temporaries in retail's classes: radius-first lanes
                 * (0x004a33a1), the emitOrg lane 2 sum (0x004a3535) and the
                 * org/va lanes (0x004a3548, 0x004a3795, 0x004a38d2). */
                ftime = ((theFxHelper.mTime - mOldTime) * FX_MSEC_TO_SEC);
                VectorScale(boltVel, ftime, boltVel);
            } else {
                VectorClear(boltVel);
            }
        } else {
            VectorCopy(mOrigin1, mRefEnt.origin);
            /* 0x004a33a1..0x004a3422: the bolt arm's loop form (unrolled);
             * with the tail product below it loads radius-first in 8 of 9
             * lanes as retail (three VectorScale statements load axis-first). */
            for (i = 0; i < 3; i++)
                VectorScale(mRefEnt.axis[i], mRefEnt.radius, mRefEnt.axis[i]);
            mRefEnt.nonNormalizedAxes = mRefEnt.radius;
            if (mOldTime < theFxHelper.mTime) {
                VectorSubtract(mOrigin1, mLastOrigin, boltVel);
                ftime = ((theFxHelper.mTime - mOldTime) * FX_MSEC_TO_SEC);
                VectorScale(boltVel, ftime, boltVel);
            } else {
                VectorClear(boltVel);
            }
        }
    }

    if (mFlags & FX_EMIT_FX) {
        /* 0x004a34a2: the squared step distance is a product of one copy of
         * the density (fld [esp+0x44]; fmul [esp+0x44]),
         * the same form as the reload after RandomizeDensity. The in-place
         * square (density2 = d; density2 *= density2) is one node fewer and
         * shifts every later temporary, flipping the emitOrg and distance
         * lanes. */
        density2 = mCurrentDensity * mCurrentDensity;
        step = 0;
        t = mOldTime;
        while (t < theFxHelper.mTime) {
            step += FX_EMITTER_STEP_MSEC;
            /* 0x004a34eb..0x004a34f9: step * 0.001 is one CSE temporary
             * (slot 0x10, read by the velocity/last-origin updates); ft and
             * the Newton dt are integer copies of it (slots 0x18, 0x48). */
            ft = step * FX_MSEC_TO_SEC;
            time2 = (ft * ft) * FX_BLEND_HALF;

            /* Mac Update__8CEmitterFv (0x149f0): emitOrg is VectorAdd of the
             * old and last origins; each predicted lane is old + ft*v +
             * time2*a (written as a lane loop). */
            VectorAdd(mOldOrigin, mLastOrigin, emitOrg);
            for (i = 0; i < 3; i++)
                org[i] = mOldOrigin[i] + ft * mOldVelocity[i] + time2 * mAccel[i];
            if (mBoltFrame.frame)
                VectorMA(org, ft, boltVel, org);

            /* 0x004a35da..0x004a3623: the inlined VectorDistanceSquared stores
             * the difference, then squares z, y, x (Mac calls it with org
             * first). */
            if (VectorDistanceSquared(org, emitOrg) < density2) {
                t += FX_EMITTER_STEP_MSEC;
                continue;
            }

            if (mBoltFrame.frame) {
                orientation_t *emitOrient = mBoltFrame.frame->GetOrientation();
                vec3_t world;

                OrientationPosToWorldPos(emitOrient, org, world);
                theFxScheduler.PlayEffect(mEmitterFxID, world, mRefEnt.axis, &mBoltFrame.frame->boltInfo);
            } else {
                theFxScheduler.PlayEffect(mEmitterFxID, org, mRefEnt.axis, NULL);
            }

            {
                float vv, va, aa, dt, dt2, dt3, dt4, deriv;

                /* 0x004a3717..0x004a37c3: the velocity and acceleration lanes
                 * are read from the members; each squared lane is one CSE
                 * copy in its own 4-byte home ([esp+0x5c]..[esp+0x7c]), so there
                 * are no local vector copies (lane 0 first: v0 [esp+0x70],
                 * a0 [esp+0x60]). va is the Q3/JK DotProduct macro with
                 * acceleration first (retail's va lanes 0x004a377b..0x004a379b
                 * together with the parenthesised ftime and time2 nodes). */
                vv = VectorLengthSquared(mOldVelocity);
                va = DotProduct(mAccel, mOldVelocity);
                aa = VectorLengthSquared(mAccel);
                dt = step * FX_MSEC_TO_SEC;
                dt2 = dt * dt;
                dt3 = dt2 * dt;
                dt4 = dt3 * dt;
                /* Mac term order (0x149f0). */
                deriv = 2 * vv * dt + FX_EMITTER_NEWTON_VA_SCALE * va * dt2 + aa * dt3;
                if (deriv != 0.0f) {
                    float excess = vv * dt2 + va * dt3 + FX_EMITTER_NEWTON_AA_SCALE * aa * dt4 - density2;

                    /* 0x004a3850..0x004a3874: the scaled correction is the
                     * inlined FastRound parameter, a home separate from
                     * excess (both share [esp+0x1c] with dt4). */
                    step -= FastRound(excess / deriv * FX_EMITTER_NEWTON_MSEC);
                    if (step < t - mOldTime)
                        step = t - mOldTime;

                    ft = step * FX_MSEC_TO_SEC;
                    time2 = (ft * ft) * FX_BLEND_HALF;
                    for (i = 0; i < 3; i++)
                        org[i] = mOldOrigin[i] + ft * mOldVelocity[i] + time2 * mAccel[i];
                }
            }

            /* 0x004a3932: the new velocity is formed in a temporary. */
            VectorCopy(org, mOldOrigin);
            VectorMA(mOldVelocity, step * FX_MSEC_TO_SEC, mAccel, vel);
            VectorCopy(vel, mOldVelocity);
            VectorMA(mLastOrigin, step * FX_MSEC_TO_SEC, boltVel, mLastOrigin);
            mOldTime += step;
            /* 0x004a39da: step is cleared before t is reloaded (Mac 0x15034
             * order); the other order stores t ahead of mLastOrigin[0]. */
            step = 0;
            t = mOldTime;
            RandomizeDensity();
            /* 0x004a3a41..0x004a3a5d: after the inlined RandomizeDensity the
             * new density is squared as a product (fld d; fmul d), unlike the
             * in-place square at the head. */
            density2 = mCurrentDensity * mCurrentDensity;
        }
    }
    return true;
}
#pragma optimize("p", off)

/* Source: CoDUOMP.exe 0x004a3a80..0x004a3b32. */
void CEmitter::UpdateAngles()
{
    VectorMA(mAngles, theFxHelper.mFrameTime * FX_ROTATION_RATE, mAngleDelta, mAngles);
    AnglesToAxis(mAngles, mRefEnt.axis);
}

/* Source: CoDUOMP.exe 0x004a3b40..0x004a3b42. */
unsigned char CEmitter::TypeID()
{
    return FX_TYPE_EMITTER;
}

/* Source: CoDUOMP.exe 0x004a3b50..0x004a3cca.  An emitter whose model did not
 * reload stops drawing it. */
void CEmitter::Archive(CFxArchive &archive)
{
    CParticle::Archive(archive);
    archive.ArchiveData(mOldOrigin, sizeof(mOldOrigin));
    archive.ArchiveData(mOldVelocity, sizeof(mOldVelocity));
    archive.ArchiveData(mLastOrigin, sizeof(mLastOrigin));
    archive.ArchiveData(&mOldTime, sizeof(mOldTime));
    archive.ArchiveData(&mCurrentDensity, sizeof(mCurrentDensity));
    archive.ArchiveData(mAngles, sizeof(mAngles));
    archive.ArchiveData(mAngleDelta, sizeof(mAngleDelta));
    archive.ArchiveEffectID(&mEmitterFxID);
    archive.ArchiveData(&mDensity, sizeof(mDensity));
    archive.ArchiveData(&mVariance, sizeof(mVariance));
    if (!mRefEnt.dobj)
        mFlags &= ~FX_ATTACHED_MODEL;
}

/* Source: CoDUOMP.exe 0x004a3cd0..0x004a3ce0. */
CLight::CLight()
{
}

/* Source: CoDUOMP.exe 0x004a3d20..0x004a3d35 (deleting destructor
 * 0x004a3cf0, pool 0x0389ffb0). */
CLight::~CLight()
{
}

/* Source: CoDUOMP.exe 0x004a3d40..0x004a3d54. */
bool CLight::Cull()
{
    return theFxHelper.CullSphere(mRefEnt.origin, mRefEnt.radius);
}

/* Source: CoDUOMP.exe 0x004a3d60..0x004a3d83.  The light colour lives in the
 * render entity's lighting-origin lanes. */
void CLight::Draw()
{
    re.AddLightToScene(mRefEnt.origin, mRefEnt.radius, mRefEnt.lightingOrigin[0], mRefEnt.lightingOrigin[1], mRefEnt.lightingOrigin[2]);
}

/* Source: CoDUOMP.exe 0x004a3d90..0x004a3df9. */
bool CLight::Update()
{
    if (mTimeStart > theFxHelper.mTime)
        return false;

    UpdateSize();
    UpdateRGB();

    if (mBoltFrame.IsValid()) {
        orientation_t *orient = mBoltFrame.Get()->GetOrientation();

        if (!orient)
            return false;
        OrientationPosToWorldPos(orient, mOrigin1, mRefEnt.origin);
    } else {
        VectorCopy(mOrigin1, mRefEnt.origin);
    }
    return true;
}

/* Source: CoDUOMP.exe 0x004a3e00..0x004a3f3c. */
void CLight::UpdateSize()
{
    float perc1 = 1.0f, perc2 = 1.0f;

    if (mLerpFlags & FX_SIZE_LINEAR)
        perc1 = 1.0f - (float)(theFxHelper.mTime - mTimeStart) / (mTimeEnd - mTimeStart);

    if ((mLerpFlags & FX_SIZE_PARM_MASK) == FX_SIZE_NONLINEAR) {
        if (theFxHelper.mTime > mSizeParm)
            perc2 = 1.0f - (theFxHelper.mTime - mSizeParm) / (mTimeEnd - mSizeParm);
        if (mLerpFlags & FX_SIZE_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    } else if ((mLerpFlags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE) {
        perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mSizeParm);
    } else if ((mLerpFlags & FX_SIZE_PARM_MASK) == FX_SIZE_CLAMP) {
        if (theFxHelper.mTime < mSizeParm)
            perc2 = (mSizeParm - theFxHelper.mTime) / (mSizeParm - mTimeStart);
        else
            perc2 = 0.0f;
        if (mLerpFlags & FX_SIZE_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    }

    if (mLerpFlags & FX_SIZE_RAND)
        perc1 = random() * perc1;

    mRefEnt.radius = (mSizeStart * perc1) + (mSizeEnd * (1.0f - perc1));
}

/* Source: CoDUOMP.exe 0x004a3f40..0x004a40af. */
void CLight::UpdateRGB()
{
    float perc1 = 1.0f, perc2 = 1.0f;
    vec3_t res;

    if (mLerpFlags & FX_RGB_LINEAR)
        perc1 = 1.0f - (float)(theFxHelper.mTime - mTimeStart) / (mTimeEnd - mTimeStart);

    if ((mLerpFlags & FX_RGB_PARM_MASK) == FX_RGB_NONLINEAR) {
        if (theFxHelper.mTime > mRGBParm)
            perc2 = 1.0f - (theFxHelper.mTime - mRGBParm) / (mTimeEnd - mRGBParm);
        if (mLerpFlags & FX_RGB_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    } else if ((mLerpFlags & FX_RGB_PARM_MASK) == FX_RGB_WAVE) {
        perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mRGBParm);
    } else if ((mLerpFlags & FX_RGB_PARM_MASK) == FX_RGB_CLAMP) {
        if (theFxHelper.mTime < mRGBParm)
            perc2 = (mRGBParm - theFxHelper.mTime) / (mRGBParm - mTimeStart);
        else
            perc2 = 0.0f;
        if (mLerpFlags & FX_RGB_LINEAR)
            perc1 = (perc1 + perc2) * FX_BLEND_HALF;
        else
            perc1 = perc2;
    }

    if (mLerpFlags & FX_RGB_RAND)
        perc1 = random() * perc1;

    VectorScale(mRGBStart, perc1, res);
    VectorMA(res, (1.0f - perc1), mRGBEnd, mRefEnt.lightingOrigin);
}

/* Source: CoDUOMP.exe 0x004a40b0..0x004a40b2. */
unsigned char CLight::TypeID()
{
    return FX_TYPE_LIGHT;
}

/* Source: CoDUOMP.exe 0x004a40c0..0x004a418d. */
void CLight::Archive(CFxArchive &archive)
{
    CEffect::Archive(archive);
    archive.ArchiveData(&mSizeStart, sizeof(mSizeStart));
    archive.ArchiveData(&mSizeEnd, sizeof(mSizeEnd));
    archive.ArchiveData(&mSizeParm, sizeof(mSizeParm));
    archive.ArchiveData(mRGBStart, sizeof(mRGBStart));
    archive.ArchiveData(mRGBEnd, sizeof(mRGBEnd));
    archive.ArchiveData(&mRGBParm, sizeof(mRGBParm));
}

/* Source: CoDUOMP.exe 0x004a4190..0x004a4192. */
bool CQuad::Cull()
{
    return false;
}

/* Source: CoDUOMP.exe 0x004a41a0..0x004a44f0.  Two triangles (0,1,3) and
 * (3,2,1) (third origin read +0x1dc = mVerts[3], 0x004a420b); retail leaves each vertex's modulate alpha byte unwritten. */
void CQuad::Draw()
{
    polyVert_t verts[3];
    vec3_t color;

    VectorCopy(mVerts[0].origin, verts[0].xyz);
    VectorCopy(mVerts[1].origin, verts[1].xyz);
    VectorCopy(mVerts[3].origin, verts[2].xyz);
    VectorScale(mVerts[0].rgb, mVerts[0].alpha, color);
    verts[0].modulate[0] = (unsigned char)color[0];
    verts[0].modulate[1] = (unsigned char)color[1];
    verts[0].modulate[2] = (unsigned char)color[2];
    VectorScale(mVerts[1].rgb, mVerts[1].alpha, color);
    verts[1].modulate[0] = (unsigned char)color[0];
    verts[1].modulate[1] = (unsigned char)color[1];
    verts[1].modulate[2] = (unsigned char)color[2];
    VectorScale(mVerts[3].rgb, mVerts[3].alpha, color);
    verts[2].modulate[0] = (unsigned char)color[0];
    verts[2].modulate[1] = (unsigned char)color[1];
    verts[2].modulate[2] = (unsigned char)color[2];
    verts[0].st[0] = mVerts[0].st[0];
    verts[0].st[1] = mVerts[0].st[1];
    verts[1].st[0] = mVerts[1].st[0];
    verts[1].st[1] = mVerts[1].st[1];
    verts[2].st[0] = mVerts[3].st[0];
    verts[2].st[1] = mVerts[3].st[1];
    re.AddPolyToScene(mShader, 3, verts);

    VectorCopy(mVerts[3].origin, verts[0].xyz);
    VectorCopy(mVerts[2].origin, verts[1].xyz);
    VectorCopy(mVerts[1].origin, verts[2].xyz);
    VectorScale(mVerts[3].rgb, mVerts[3].alpha, color);
    verts[0].modulate[0] = (unsigned char)color[0];
    verts[0].modulate[1] = (unsigned char)color[1];
    verts[0].modulate[2] = (unsigned char)color[2];
    VectorScale(mVerts[2].rgb, mVerts[2].alpha, color);
    verts[1].modulate[0] = (unsigned char)color[0];
    verts[1].modulate[1] = (unsigned char)color[1];
    verts[1].modulate[2] = (unsigned char)color[2];
    VectorScale(mVerts[1].rgb, mVerts[1].alpha, color);
    verts[2].modulate[0] = (unsigned char)color[0];
    verts[2].modulate[1] = (unsigned char)color[1];
    verts[2].modulate[2] = (unsigned char)color[2];
    verts[0].st[0] = mVerts[3].st[0];
    verts[0].st[1] = mVerts[3].st[1];
    verts[1].st[0] = mVerts[2].st[0];
    verts[1].st[1] = mVerts[2].st[1];
    verts[2].st[0] = mVerts[1].st[0];
    verts[2].st[1] = mVerts[1].st[1];
    re.AddPolyToScene(mShader, 3, verts);
}

/* Source: CoDUOMP.exe 0x004a4500..0x004a45d5.  Each vertex lerps its colour,
 * alpha (floored at zero) and texture coordinates (s capped at one).  The
 * indexed loop gives retail's product order: alpha takes the end weight
 * first, colour and st the start weight first (0x004a4547, 0x004a4568). */
bool CQuad::Update()
{
    float perc;
    int i;

    if (mTimeStart > theFxHelper.mTime)
        return false;

    perc = (float)(mTimeEnd - theFxHelper.mTime) / (mTimeEnd - mTimeStart);
    for (i = 0; i < FX_QUAD_VERTEX_COUNT; i++) {
        mVerts[i].alpha = mVerts[i].alphaEnd * (1.0f - perc) + mVerts[i].alphaStart * perc;
        if (mVerts[i].alpha < 0.0f)
            mVerts[i].alpha = 0.0f;
        mVerts[i].rgb[0] = mVerts[i].rgbStart[0] * perc + mVerts[i].rgbEnd[0] * (1.0f - perc);
        mVerts[i].rgb[1] = mVerts[i].rgbStart[1] * perc + mVerts[i].rgbEnd[1] * (1.0f - perc);
        mVerts[i].rgb[2] = mVerts[i].rgbStart[2] * perc + mVerts[i].rgbEnd[2] * (1.0f - perc);
        mVerts[i].st[0] = mVerts[i].stStart[0] * perc + mVerts[i].stEnd[0] * (1.0f - perc);
        if (mVerts[i].st[0] > 1.0f)
            mVerts[i].st[0] = 1.0f;
        mVerts[i].st[1] = mVerts[i].stStart[1] * perc + mVerts[i].stEnd[1] * (1.0f - perc);
    }
    return true;
}

/* Source: CoDUOMP.exe 0x004a45e0..0x004a45e2. */
unsigned char CQuad::TypeID()
{
    return FX_TYPE_QUAD;
}

/* Source: CoDUOMP.exe 0x004a45f0..0x004a4643. */
void CQuad::Archive(CFxArchive &archive)
{
    CEffect::Archive(archive);
    archive.ArchiveData(mVerts, sizeof(mVerts));
    archive.ArchiveShader(&mShader);
}

/* Source: CoDUOMP.exe 0x004a4650..0x004a4667. */
CDecal::CDecal()
{
}

/* Source: CoDUOMP.exe 0x004a46a0..0x004a46b5 (deleting destructor
 * 0x004a4670, pool 0x0389ffb8). */
CDecal::~CDecal()
{
}

/* Source: CoDUOMP.exe 0x004a46c0..0x004a46d1. */
bool CDecal::Cull()
{
    return theFxHelper.CullSphere(mOrigin1, mRefEnt.radius);
}

/* Source: CoDUOMP.exe 0x004a46e0..0x004a491f. */
void CDecal::Draw()
{
    polyVert_t verts[FX_DECAL_MAX_POINTS];
    int i;

    /* 0x004a4730..0x004a484d: position, colour, then texture coordinates;
     * the coordinates go through the inlined two-element copy whose
     * out-of-line body is 0x004a0790 (159 -> 0 rows). */
    for (i = 0; i < mPointCount; i++) {
        VectorAdd(mPoints[i], mOrigin1, verts[i].xyz);
        verts[i].modulate[0] = mRefEnt.shaderRGBA[0];
        verts[i].modulate[1] = mRefEnt.shaderRGBA[1];
        verts[i].modulate[2] = mRefEnt.shaderRGBA[2];
        verts[i].modulate[3] = mRefEnt.shaderRGBA[3];
        SFxBoltInfo_Copy(mTexCoords[i], verts[i].st);
    }
    re.AddPolyToScene(mRefEnt.spriteShaderHandle, mPointCount, verts);
}

#pragma optimize("p", on)
void CDecal::RotatePoints()
{
    float s1, s2, c1, c2;
    vec3_t rot[3];
    vec3_t temp[FX_DECAL_MAX_POINTS];
    int i;
    float angle;

    /* One named angle for both inlined BG_SinCos calls gives retail's frame
     * homes for the angle and the sine/cosine pointers (0x004a4923..0x004a49bb). */
    angle = DEG2RAD((float)theFxHelper.mFrameTime * mAngularVelocity[1] * FX_ROTATION_RATE);
    BG_SinCos(angle, &s1, &c1);
    angle = DEG2RAD((float)theFxHelper.mFrameTime * mAngularVelocity[0] * FX_ROTATION_RATE);
    BG_SinCos(angle, &s2, &c2);

    {
        /* Row 0 is stored through a pointer, so rot[0]'s scalars are not
         * named by these stores; with that numbering the inlined VectorRotate
         * products take retail's order (0x004a4a23..0x004a4a7c). */
        float *row = rot[0];

        row[0] = c1;
        rot[1][0] = -s1;
        row[1] = c2 * s1;
        rot[1][1] = c2 * c1;
        rot[2][1] = -s2;
        row[2] = s2 * s1;
        rot[1][2] = s2 * c1;
        rot[2][0] = 0;
        rot[2][2] = c2;
    }

    /* VectorRotate 0x004318e0 is inlined (0x004a4a23..0x004a4a7c): retail
     * sums each row Y, Z, X and folds the zero rot[2][0]. */
    for (i = 0; i < mPointCount; i++) {
        VectorRotate(mPoints[i], rot, temp[i]);
        VectorCopy(temp[i], mPoints[i]);
    }
}
#pragma optimize("p", off)

/* Source: CoDUOMP.exe 0x004a4aa0..0x004a4b89.  The decal starts moving and
 * rotating after its rotation delay; the rotation decays while it rests. */
bool CDecal::Update()
{
    vec3_t old;

    if (mTimeStart > theFxHelper.mTime)
        return false;

    UpdateRGB();
    UpdateAlpha();

    if (theFxHelper.mTime > mRotationDelay) {
        VectorCopy(mOrigin1, old);
        if (!UpdateOrigin())
            return false;
        RotatePoints();
        if (old[0] == mOrigin1[0] && old[1] == mOrigin1[1] && old[2] == mOrigin1[2]) {
            mAngularVelocity[0] *= 1.0f - theFxHelper.mFrameTime * FX_DECAL_REST_DAMP;
            mAngularVelocity[1] *= 1.0f - theFxHelper.mFrameTime * FX_DECAL_REST_DAMP;
            mAngularVelocity[2] *= 1.0f - theFxHelper.mFrameTime * FX_DECAL_REST_DAMP;
        }
    }
    return true;
}

/* Source: CoDUOMP.exe 0x004a4b90..0x004a4c9f.  Centres the polygon on its
 * centroid and sizes the render radius to the farthest point. */
void CDecal::Init()
{
    vec3_t center;
    float scale, dist, maxDist;
    int i;

    if (mPointCount < 3)
        return;

    VectorSet(center, 0, 0, 0);
    for (i = 0; i < mPointCount; i++)
        VectorAdd(center, mPoints[i], center);

    scale = 1.0f / mPointCount;
    VectorScale(center, scale, center);
    VectorCopy(center, mOrigin1);

    maxDist = 0.0f;
    for (i = 0; i < mPointCount; i++) {
        VectorSubtract(mPoints[i], mOrigin1, mPoints[i]);
        dist = DotProduct(mPoints[i], mPoints[i]);
        if (maxDist < dist)
            maxDist = dist;
    }
    mRefEnt.radius = sqrt(maxDist);
}

/* Source: CoDUOMP.exe 0x004a4ca0..0x004a4ca2. */
unsigned char CDecal::TypeID()
{
    return FX_TYPE_DECAL;
}

/* Source: CoDUOMP.exe 0x004a4cb0..0x004a4d5e. */
void CDecal::Archive(CFxArchive &archive)
{
    CParticle::Archive(archive);
    archive.ArchiveData(&mPointCount, sizeof(mPointCount));
    archive.ArchiveData(mAngularVelocity, sizeof(mAngularVelocity));
    archive.ArchiveData(&mRotationDelay, sizeof(mRotationDelay));
    archive.ArchiveData(mPoints, sizeof(mPoints));
    archive.ArchiveData(mTexCoords, sizeof(mTexCoords));
}

/* Source: CoDUOMP.exe 0x004a4d70..0x004a4d7c. */
bool CFlash::Update()
{
    UpdateRGB();
    return true;
}

/* Source: CoDUOMP.exe 0x004a4d80..0x004a4e7a.  Fades the flash with view
 * distance and with how far it lies off the view direction. */
void CFlash::Init()
{
    vec3_t dif;
    float mod, dis;

    VectorSubtract(mOrigin1, theFxHelper.mViewOrigin, dif);
    dis = VectorNormalize(dif);
    mod = theFxHelper.mCullPlanes[0].normal[2] * dif[2] + theFxHelper.mCullPlanes[0].normal[1] * dif[1] + theFxHelper.mCullPlanes[0].normal[0] * dif[0];

    if (dis > FX_FLASH_MAX_DIST || (mod < FX_FLASH_FACING && dis > FX_FLASH_NEAR_DIST))
        mod = 0.0f;
    else if (mod < FX_FLASH_FACING && dis <= FX_FLASH_NEAR_DIST)
        mod += FX_FLASH_NEAR_BOOST;

    mod *= 1.0f - dis * dis * FX_FLASH_INV_MAX_DIST_SQUARED;

    VectorScale(mRGBStart, mod, mRGBStart);
    VectorScale(mRGBEnd, mod, mRGBEnd);
}

/* Source: CoDUOMP.exe 0x004a4e80..0x004a4fe3.  Draws the flash as a sprite
 * just in front of the view. */
void CFlash::Draw()
{
    int i;

    mRefEnt.reType = (refEntityType_t)FX_RT_SPRITE;
    for (i = 0; i < 3; i++) {
        if (mRefEnt.lightingOrigin[i] > 1.0f)
            mRefEnt.lightingOrigin[i] = 1.0f;
        else if (mRefEnt.lightingOrigin[i] < 0.0f)
            mRefEnt.lightingOrigin[i] = 0.0f;
    }
    mRefEnt.shaderRGBA[0] = (unsigned char)(mRefEnt.lightingOrigin[0] * FX_COLOR_SCALE);
    mRefEnt.shaderRGBA[1] = (unsigned char)(mRefEnt.lightingOrigin[1] * FX_COLOR_SCALE);
    mRefEnt.shaderRGBA[2] = (unsigned char)(mRefEnt.lightingOrigin[2] * FX_COLOR_SCALE);
    mRefEnt.shaderRGBA[3] = FX_OPAQUE;

    VectorCopy(theFxHelper.mViewOrigin, mRefEnt.origin);
    VectorMA(mRefEnt.origin, FX_FLASH_VIEW_OFFSET, theFxHelper.mCullPlanes[0].normal, mRefEnt.origin);
    mRefEnt.radius = FX_FLASH_RADIUS;
    mRefEnt.radius2 = FX_FLASH_RADIUS;
    re.AddRefEntityToScene(&mRefEnt, NULL);
}

/* Source: CoDUOMP.exe 0x004a4ff0..0x004a4ff2. */
unsigned char CFlash::TypeID()
{
    return FX_TYPE_FLASH;
}

/* Source: CoDUOMP.exe 0x004a5000..0x004a5004. */
void CFlash::Archive(CFxArchive &archive)
{
    CLight::Archive(archive);
}

/* Source: CoDUOMP.exe 0x004a5010..0x004a5029.  Mac symbol
 * CEffect::SetTimeStart(int). */
void CEffect::SetTimeStart(int time)
{
    mTimeStart = time;
    mRefEnt.shaderTime = time * FX_MSEC_TO_SEC;
}

/* The FxMemPool instances (constructors, Alloc, Free, then PromoteBlock) this
 * unit uses first close it in retail (0x004a5030..0x004a5df7). */
