#ifndef CODUOMP_FX_PRIMITIVES_H
#define CODUOMP_FX_PRIMITIVES_H

/*
 * Effect primitives (same-module Mac unit FxPrimitives.cpp): the CEffect
 * class tree created by the scheduler.  Retail compiles it as LTCG C++ without
 * RTTI or exception frames; non-virtual members take `this` in whatever
 * register LTCG chooses.  Layouts are proved by the Windows constructors,
 * Archive bodies and the factory allocation sizes (fx_memory.h).
 */

#include "fx_archive.h"
#include "fx_bolt.h"
#include "fx_memory.h"
#include "fx_model.h"
#include "qcommon/q_renderer_types.h"

#include <stdlib.h>

/* CEffect::mFlags */
#define FX_VELOCITY_CLAMP_X     0x00000001
#define FX_VELOCITY_CLAMP_Y     0x00000002
#define FX_VELOCITY_CLAMP_Z     0x00000004
#define FX_VELOCITY_CLAMP_MASK  0x00000007
#define FX_ROTATION_CLAMP       0x00000008
#define FX_DEPTH_HACK           0x00100000
#define FX_ATTACHED_MODEL       0x01000000
#define FX_APPLY_PHYSICS        0x02000000
#define FX_USE_BBOX             0x04000000
#define FX_USE_ALPHA            0x08000000
#define FX_EMIT_FX              0x10000000
#define FX_DEATH_RUNS_FX        0x20000000
#define FX_KILL_ON_IMPACT       0x40000000
#define FX_IMPACT_RUNS_FX       0x80000000

/* CElectricity reuses three mFlags bits as renderer options. */
#define FX_BRANCH               0x01000000
#define FX_GROW                 0x02000000
#define FX_TAPER                0x04000000

/* CEffect::mLerpFlags */
#define FX_ALPHA_LINEAR         0x00000001
#define FX_ALPHA_RAND           0x00000002
#define FX_ALPHA_NONLINEAR      0x00000004
#define FX_ALPHA_WAVE           0x00000008
#define FX_ALPHA_CLAMP          0x0000000c
#define FX_ALPHA_PARM_MASK      0x0000000c
#define FX_RGB_LINEAR           0x00000010
#define FX_RGB_RAND             0x00000020
#define FX_RGB_NONLINEAR        0x00000040
#define FX_RGB_WAVE             0x00000080
#define FX_RGB_CLAMP            0x000000c0
#define FX_RGB_PARM_MASK        0x000000c0
#define FX_SIZE_LINEAR          0x00000100
#define FX_SIZE_RAND            0x00000200
#define FX_SIZE_NONLINEAR       0x00000400
#define FX_SIZE_WAVE            0x00000800
#define FX_SIZE_CLAMP           0x00000c00
#define FX_SIZE_PARM_MASK       0x00000c00
#define FX_LENGTH_LINEAR        0x00001000
#define FX_LENGTH_RAND          0x00002000
#define FX_LENGTH_NONLINEAR     0x00004000
#define FX_LENGTH_WAVE          0x00008000
#define FX_LENGTH_CLAMP         0x0000c000
#define FX_LENGTH_PARM_MASK     0x0000c000
#define FX_SIZE2_LINEAR         0x00010000
#define FX_SIZE2_RAND           0x00020000
#define FX_SIZE2_NONLINEAR      0x00040000
#define FX_SIZE2_WAVE           0x00080000
#define FX_SIZE2_CLAMP          0x000c0000
#define FX_SIZE2_PARM_MASK      0x000c0000

/* refEntity_t::reType values the primitives submit. */
#define FX_RT_MODEL             1
#define FX_RT_SPRITE            4
#define FX_RT_ORIENTED_QUAD     12
#define FX_RT_LINE              13
#define FX_RT_ELECTRICITY       14
#define FX_RT_CYLINDER          15

/* refEntity_t::renderfx bits */
#define FX_RF_DEPTHHACK         0x0008
#define FX_RF_GROW              0x0400
#define FX_RF_BRANCH            0x0800
#define FX_RF_TAPER             0x1000

/* TypeID values */
enum {
    FX_TYPE_NONE = 0,
    FX_TYPE_PARTICLE = 1,
    FX_TYPE_LINE = 2,
    FX_TYPE_TAIL = 3,
    FX_TYPE_CYLINDER = 4,
    FX_TYPE_EMITTER = 5,
    FX_TYPE_ORIENTED_PARTICLE = 8,
    FX_TYPE_ELECTRICITY = 9,
    FX_TYPE_LIGHT = 11,
    FX_TYPE_FLASH = 13,
    FX_TYPE_QUAD = 14,
    FX_TYPE_DECAL = 15
};

#define FX_QUAD_VERTEX_COUNT 4
#define FX_DECAL_MAX_POINTS 5

/* Forward declarations.  VC7.1 emits a unit's vtables in reverse order of
 * class creation (first mention), so this order sets FxPrimitives' .rdata
 * vtables: retail 0x005a1fc4.. holds CParticle, CEffect, CDecal,
 * COrientedParticle, CCylinder, CLine, CElectricity, CLight, CEmitter,
 * CTail; FxUtil's 0x005a2bcc.. holds CFlash, CQuad.  No source evidence
 * fixes the list itself.  The table is address-keyed, so
 * unrelated declarations can rotate it.  FxUtil's CQuad/CFlash order follows the
 * whole-program link, so re-check it after changes. */
class CQuad;
class CFlash;
class CTail;
class CEmitter;
class CLight;
class CElectricity;
class CLine;
class CCylinder;
class COrientedParticle;
class CDecal;
class CEffect;
class CParticle;
/* The class pools (FxMemPool, fx_memory.h), defined and constructed by
 * FxPrimitives in this order (initializers 0x00584f60..0x00585140). */
extern FxMemPool<CEffect> fxEffectMemPool;                       /* 0x0389ffd0 */
extern FxMemPool<CQuad> fxQuadAllocator;                           /* 0x0389ffd8 */
extern FxMemPool<CLight> fxLightAllocator;                         /* 0x0389ffb0 */
extern FxMemPool<CParticle> fxParticleAllocator;                   /* 0x0389ff98 */
extern FxMemPool<CLine> fxLineAllocator;                           /* 0x0389ffe0 */
extern FxMemPool<CElectricity> fxElectricityMemPool;             /* 0x0389ff88 */
extern FxMemPool<COrientedParticle> fxOrientedParticleAllocator;   /* 0x0389ffc0 */
extern FxMemPool<CTail> fxTailsMemPool;                           /* 0x0389ffc8 */
extern FxMemPool<CCylinder> fxCylinderAllocator;                   /* 0x0389ffa0 */
extern FxMemPool<CEmitter> fxEmitterAllocator;                     /* 0x0389ff80 */
extern FxMemPool<CDecal> fx_DecalMemory;                         /* 0x0389ffb8 */

class CEffect
{
public:
    vec3_t mOrigin1;
    int mTimeStart;
    int mTimeEnd;
    unsigned int mFlags;
    unsigned int mLerpFlags;
    vec3_t mMin;
    vec3_t mMax;
    int mImpactFxID;
    int mDeathFxID;
    refEntity_t mRefEnt;
    CFxBoltFramePtr mBoltFrame;

    CEffect();
    virtual ~CEffect();

    virtual void Die();
    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    void SetTimeStart(int time);

    /* Inline members; LTCG keeps out-of-line copies of each one FxUtil uses
     * (CoDUOMP.exe 0x004aebd0..0x004aece3). */
    /* Out-of-line copy 0x004aebd0. */
    void SetSTScale(float s, float t)
    {
        mRefEnt.shaderTexCoord[0] = s;
        mRefEnt.shaderTexCoord[1] = t;
    }
    /* Out-of-line copy 0x004aebf0. */
    void SetMin(vec3_t min)
    {
        if (min) {
            mMin[0] = min[0];
            mMin[1] = min[1];
            mMin[2] = min[2];
        } else {
            mMin[0] = mMin[1] = mMin[2] = 0;
        }
    }
    /* Out-of-line copy 0x004aec20. */
    void SetMax(vec3_t max)
    {
        if (max) {
            mMax[0] = max[0];
            mMax[1] = max[1];
            mMax[2] = max[2];
        } else {
            mMax[0] = mMax[1] = mMax[2] = 0;
        }
    }
    /* Out-of-line copy 0x004aec50. */
    void SetFlags(int flags) { mFlags = flags; }
    /* Out-of-line copy 0x004aec60. */
    void ClearFlags(int flags) { mFlags &= ~flags; }
    /* Out-of-line copy 0x004aec70. */
    void SetLerpFlags(int flags) { mLerpFlags = flags; }
    /* Out-of-line copy 0x004aec80. */
    void SetOrigin1(vec3_t org)
    {
        if (org) {
            mOrigin1[0] = org[0];
            mOrigin1[1] = org[1];
            mOrigin1[2] = org[2];
        } else {
            mOrigin1[0] = mOrigin1[1] = mOrigin1[2] = 0;
        }
    }
    /* Out-of-line copy 0x004aecb0. */
    int GetTimeStart() { return mTimeStart; }
    /* Out-of-line copy 0x004aecc0. */
    void SetTimeEnd(int time) { mTimeEnd = time; }
    /* Out-of-line copy 0x004aecd0. */
    void SetImpactFxID(int id) { mImpactFxID = id; }
    /* Out-of-line copy 0x004aece0. */
    void SetDeathFxID(int id) { mDeathFxID = id; }
    /* Out-of-line copy 0x004a0880 (FxPrimitives). */
    static void operator delete(void *effect) { fxEffectMemPool.Free(effect); }
};

typedef struct fx_quad_vertex_s {
    vec3_t origin;
    vec3_t rgbStart;
    vec3_t rgbEnd;
    vec3_t rgb;
    float alphaStart;
    float alphaEnd;
    float alpha;
    float stStart[2];
    float stEnd[2];
    float st[2];
} fx_quad_vertex_t;

class CQuad : public CEffect
{
public:
    fx_quad_vertex_t mVerts[FX_QUAD_VERTEX_COUNT];
    int mShader;

    /* Out-of-line copies 0x004aecf0 and 0x004aed10 (FxUtil, the unit that
     * constructs quads; the scalar deleting destructor 0x004aed50 follows
     * the class inlines there). */
    CQuad() {}
    virtual ~CQuad() {}
    /* Out-of-line copy 0x004aed30. */
    static void *operator new(size_t size) { return fxQuadAllocator.Alloc(size); }
    /* Out-of-line copy 0x004aed40 (FxUtil). */
    static void operator delete(void *effect) { fxQuadAllocator.Free(effect); }

    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);
};

class CLight : public CEffect
{
public:
    float mSizeStart;
    float mSizeEnd;
    float mSizeParm;
    vec3_t mRGBStart;
    vec3_t mRGBEnd;
    float mRGBParm;

    CLight();
    virtual ~CLight();

    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    void UpdateSize();
    void UpdateRGB();

    /* Out-of-line copy 0x004aed80. */
    void SetSizeStart(float size) { mSizeStart = size; }
    /* Out-of-line copy 0x004aed90. */
    void SetSizeEnd(float size) { mSizeEnd = size; }
    /* Out-of-line copy 0x004aeda0. */
    void SetSizeParm(float parm) { mSizeParm = parm; }
    /* Out-of-line copy 0x004aedb0. */
    void SetRGBStart(vec3_t rgb)
    {
        if (rgb) {
            mRGBStart[0] = rgb[0];
            mRGBStart[1] = rgb[1];
            mRGBStart[2] = rgb[2];
        } else {
            mRGBStart[0] = mRGBStart[1] = mRGBStart[2] = 0;
        }
    }
    /* Out-of-line copy 0x004aedf0. */
    void SetRGBEnd(vec3_t rgb)
    {
        if (rgb) {
            mRGBEnd[0] = rgb[0];
            mRGBEnd[1] = rgb[1];
            mRGBEnd[2] = rgb[2];
        } else {
            mRGBEnd[0] = mRGBEnd[1] = mRGBEnd[2] = 0;
        }
    }
    /* Out-of-line copy 0x004aee30. */
    void SetRGBParm(float parm) { mRGBParm = parm; }
    /* Out-of-line copy 0x004aee40. */
    static void *operator new(size_t size) { return fxLightAllocator.Alloc(size); }
    /* Out-of-line copy 0x004a0890 (FxPrimitives). */
    static void operator delete(void *effect) { fxLightAllocator.Free(effect); }
};

class CFlash : public CLight
{
public:
    /* Out-of-line copies 0x004aee50 and 0x004aee70 (FxUtil); Cull 0x004aee90
     * and the scalar deleting destructor 0x004aeeb0 follow there. */
    CFlash() {}
    virtual ~CFlash() {}
    virtual bool Update();
    virtual bool Cull() { return false; }
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    void Init();

    /* Out-of-line copy 0x004aeea0. */
    void SetShader(int shader) { mRefEnt.spriteShaderHandle = shader; }
};

class CParticle : public CEffect
{
public:
    vec3_t mVel;
    vec3_t mVelocityClamp;
    vec3_t mAccel;
    float mSizeStart;
    float mSizeEnd;
    float mSizeParm;
    float mSize2Start;
    float mSize2End;
    float mSize2Parm;
    vec3_t mRGBStart;
    vec3_t mRGBEnd;
    float mRGBParm;
    float mAlphaStart;
    float mAlphaEnd;
    float mAlphaParm;
    float mRotationClamp;
    float mRotationDelta;
    float mRotationAccel;
    float mElasticity;

    CParticle();
    virtual ~CParticle();

    virtual void Die();
    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    bool UpdateOrigin();
    void UpdateVelocity();
    void UpdateSize();
    void UpdateSize2();
    void UpdateRGB();
    void UpdateAlpha();
    void UpdateRotation();

    /* Out-of-line copy 0x004aeee0. */
    void SetShader(int shader) { mRefEnt.spriteShaderHandle = shader; }
    /* Out-of-line copy 0x004aeef0. */
    void SetVel(vec3_t vel)
    {
        if (vel) {
            mVel[0] = vel[0];
            mVel[1] = vel[1];
            mVel[2] = vel[2];
        } else {
            mVel[0] = mVel[1] = mVel[2] = 0;
        }
    }
    /* Out-of-line copy 0x004aef30. */
    void SetVelocityClamp(vec3_t vel)
    {
        if (vel) {
            mVelocityClamp[0] = vel[0];
            mVelocityClamp[1] = vel[1];
            mVelocityClamp[2] = vel[2];
        } else {
            mVelocityClamp[0] = mVelocityClamp[1] = mVelocityClamp[2] = 0;
        }
    }
    /* Out-of-line copy 0x004aef70. */
    void SetAccel(vec3_t accel)
    {
        if (accel) {
            mAccel[0] = accel[0];
            mAccel[1] = accel[1];
            mAccel[2] = accel[2];
        } else {
            mAccel[0] = mAccel[1] = mAccel[2] = 0;
        }
    }
    /* Out-of-line copy 0x004aefb0. */
    void SetSizeStart(float size) { mSizeStart = size; }
    /* Out-of-line copy 0x004aefc0. */
    void SetSizeEnd(float size) { mSizeEnd = size; }
    /* Out-of-line copy 0x004aefd0. */
    void SetSizeParm(float parm) { mSizeParm = parm; }
    /* Out-of-line copy 0x004aefe0. */
    void SetSize2Start(float size) { mSize2Start = size; }
    /* Out-of-line copy 0x004aeff0. */
    void SetSize2End(float size) { mSize2End = size; }
    /* Out-of-line copy 0x004af000. */
    void SetSize2Parm(float parm) { mSize2Parm = parm; }
    /* Out-of-line copy 0x004af010. */
    void SetRGBStart(vec3_t rgb)
    {
        if (rgb) {
            mRGBStart[0] = rgb[0];
            mRGBStart[1] = rgb[1];
            mRGBStart[2] = rgb[2];
        } else {
            mRGBStart[0] = mRGBStart[1] = mRGBStart[2] = 0;
        }
    }
    /* Out-of-line copy 0x004af050. */
    void SetRGBEnd(vec3_t rgb)
    {
        if (rgb) {
            mRGBEnd[0] = rgb[0];
            mRGBEnd[1] = rgb[1];
            mRGBEnd[2] = rgb[2];
        } else {
            mRGBEnd[0] = mRGBEnd[1] = mRGBEnd[2] = 0;
        }
    }
    /* Out-of-line copy 0x004af090. */
    void SetRGBParm(float parm) { mRGBParm = parm; }
    /* Out-of-line copy 0x004af0a0. */
    void SetAlphaStart(float alpha) { mAlphaStart = alpha; }
    /* Out-of-line copy 0x004af0b0. */
    void SetAlphaEnd(float alpha) { mAlphaEnd = alpha; }
    /* Out-of-line copy 0x004af0c0. */
    void SetAlphaParm(float parm) { mAlphaParm = parm; }
    /* Out-of-line copy 0x004af0d0. */
    void SetRotation(float rotation) { mRefEnt.rotation = rotation; }
    /* Out-of-line copy 0x004af0e0. */
    void SetRotationClamp(float clamp) { mRotationClamp = clamp; }
    /* Out-of-line copy 0x004af0f0. */
    void SetRotationDelta(float delta) { mRotationDelta = delta; }
    /* Out-of-line copy 0x004af100. */
    void SetRotationAccel(float accel) { mRotationAccel = accel; }
    /* Out-of-line copy 0x004af110. */
    void SetElasticity(float elasticity) { mElasticity = elasticity; }
    /* Out-of-line copy 0x004af120. */
    static void *operator new(size_t size) { return fxParticleAllocator.Alloc(size); }
    /* Out-of-line copy 0x004a08a0 (FxPrimitives). */
    static void operator delete(void *effect) { fxParticleAllocator.Free(effect); }
};

class CLine : public CParticle
{
public:
    vec3_t mOrigin2;

    CLine();
    virtual ~CLine();

    virtual void Die();
    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    /* Out-of-line copy 0x004af130. */
    void SetOrigin2(vec3_t org)
    {
        mOrigin2[0] = org[0];
        mOrigin2[1] = org[1];
        mOrigin2[2] = org[2];
    }
    /* Out-of-line copy 0x004af150. */
    static void *operator new(size_t size) { return fxLineAllocator.Alloc(size); }
    /* Out-of-line copy 0x004a08b0 (FxPrimitives). */
    static void operator delete(void *effect) { fxLineAllocator.Free(effect); }
};

class CElectricity : public CParticle
{
public:
    vec3_t mOrigin2;
    float mChaos;
    unsigned char mRendererState[384];

    CElectricity();
    virtual ~CElectricity();

    virtual void Die();
    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    void Initialize();

    /* Out-of-line copy 0x004af160. */
    void SetChaos(float chaos) { mChaos = chaos; }
    /* Out-of-line copy 0x004af170. */
    static void *operator new(size_t size) { return fxElectricityMemPool.Alloc(size); }
    /* Out-of-line copy 0x004a08c0 (FxPrimitives). */
    static void operator delete(void *effect) { fxElectricityMemPool.Free(effect); }
    /* Out-of-line copy 0x004af180. */
    void SetOrigin2(vec3_t org)
    {
        mOrigin2[0] = org[0];
        mOrigin2[1] = org[1];
        mOrigin2[2] = org[2];
    }
};

class COrientedParticle : public CParticle
{
public:
    vec3_t mNormal;

    COrientedParticle();
    virtual ~COrientedParticle();

    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);
    /* Out-of-line copy 0x004af1a0. */
    static void *operator new(size_t size) { return fxOrientedParticleAllocator.Alloc(size); }
    /* Out-of-line copy 0x004a08d0 (FxPrimitives). */
    static void operator delete(void *effect) { fxOrientedParticleAllocator.Free(effect); }
};

class CTail : public CParticle
{
public:
    vec3_t mOldOrigin;
    float mLengthStart;
    float mLengthEnd;
    float mLengthParm;
    float mLength;

    CTail();
    virtual ~CTail();

    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    void UpdateLength();
    void CalcNewEndpoint();

    /* Out-of-line copy 0x004af1b0. */
    void SetLengthStart(float length) { mLengthStart = length; }
    /* Out-of-line copy 0x004af1c0. */
    void SetLengthEnd(float length) { mLengthEnd = length; }
    /* Out-of-line copy 0x004af1d0. */
    void SetLengthParm(float parm) { mLengthParm = parm; }
    /* Out-of-line copy 0x004af1e0. */
    static void *operator new(size_t size) { return fxTailsMemPool.Alloc(size); }
    /* Out-of-line copy 0x004a08e0 (FxPrimitives). */
    static void operator delete(void *effect) { fxTailsMemPool.Free(effect); }
};

class CCylinder : public CTail
{
public:
    CCylinder();
    virtual ~CCylinder();

    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    /* CParticle already owns the second size channel; these duplicate
     * setters (retail copies 0x004af1f0..0x004af21a) write the inherited fields. */
    /* Out-of-line copy 0x004af1f0. */
    void SetSize2Start(float size) { mSize2Start = size; }
    /* Out-of-line copy 0x004af200. */
    void SetSize2End(float size) { mSize2End = size; }
    /* Out-of-line copy 0x004af210. */
    void SetSize2Parm(float parm) { mSize2Parm = parm; }
    /* Out-of-line copy 0x004af220. */
    void SetNormal(vec3_t norm)
    {
        mRefEnt.axis[0][0] = norm[0];
        mRefEnt.axis[0][1] = norm[1];
        mRefEnt.axis[0][2] = norm[2];
    }
    /* Out-of-line copy 0x004af240. */
    static void *operator new(size_t size) { return fxCylinderAllocator.Alloc(size); }
    /* Out-of-line copy 0x004a08f0 (FxPrimitives). */
    static void operator delete(void *effect) { fxCylinderAllocator.Free(effect); }
};

class CEmitter : public CParticle
{
public:
    vec3_t mOldOrigin;
    vec3_t mOldVelocity;
    vec3_t mLastOrigin;
    int mOldTime;
    float mCurrentDensity;
    vec3_t mAngles;
    vec3_t mAngleDelta;
    int mEmitterFxID;
    float mDensity;
    float mVariance;

    CEmitter();
    virtual ~CEmitter();

    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    void UpdateAngles();

    /* Source: CoDUOMP.exe 0x004a0900..0x004a092d (out-of-line copy). */
    void RandomizeDensity()
    {
        mCurrentDensity = (2.0f * (rand() / 32768.0f) - 1.0f) * mVariance + mDensity;
    }

    /* Out-of-line copy 0x004af250. */
    void SetModel(DObj *model) { mRefEnt.dobj = model; }
    /* Out-of-line copy 0x004af260. */
    void SetAngles(vec3_t angs)
    {
        if (angs) {
            mAngles[0] = angs[0];
            mAngles[1] = angs[1];
            mAngles[2] = angs[2];
        } else {
            mAngles[0] = mAngles[1] = mAngles[2] = 0;
        }
    }
    /* Out-of-line copy 0x004af2a0. */
    void SetAngleDelta(vec3_t angs)
    {
        if (angs) {
            mAngleDelta[0] = angs[0];
            mAngleDelta[1] = angs[1];
            mAngleDelta[2] = angs[2];
        } else {
            mAngleDelta[0] = mAngleDelta[1] = mAngleDelta[2] = 0;
        }
    }
    /* Out-of-line copy 0x004af2e0. */
    void SetEmitterFxID(int id) { mEmitterFxID = id; }
    /* Out-of-line copy 0x004af2f0. */
    void SetDensity(float density) { mDensity = density; }
    /* Out-of-line copy 0x004af300. */
    void SetVariance(float variance) { mVariance = variance; }
    /* Out-of-line copy 0x004af310. */
    void SetOldTime(int time) { mOldTime = time; }
    /* Out-of-line copy 0x004af320. */
    void SetLastOrg(vec3_t org)
    {
        if (org) {
            mOldOrigin[0] = org[0];
            mOldOrigin[1] = org[1];
            mOldOrigin[2] = org[2];
        } else {
            mOldOrigin[0] = mOldOrigin[1] = mOldOrigin[2] = 0;
        }
    }
    /* Out-of-line copy 0x004af360. */
    void SetLastVel(vec3_t vel)
    {
        if (vel) {
            mOldVelocity[0] = vel[0];
            mOldVelocity[1] = vel[1];
            mOldVelocity[2] = vel[2];
        } else {
            mOldVelocity[0] = mOldVelocity[1] = mOldVelocity[2] = 0;
        }
    }
    /* Out-of-line copy 0x004af3a0. */
    void SetLastOrigin(vec3_t org)
    {
        if (org) {
            mLastOrigin[0] = org[0];
            mLastOrigin[1] = org[1];
            mLastOrigin[2] = org[2];
        } else {
            mLastOrigin[0] = mLastOrigin[1] = mLastOrigin[2] = 0;
        }
    }
    /* Out-of-line copy 0x004af3e0. */
    void SetLightingOrigin(vec3_t org)
    {
        if (org) {
            mRefEnt.lightingOrigin[0] = org[0];
            mRefEnt.lightingOrigin[1] = org[1];
            mRefEnt.lightingOrigin[2] = org[2];
            mRefEnt.renderfx |= RF_LIGHTING_ORIGIN;
        }
    }
    /* Out-of-line copy 0x004af400. */
    static void *operator new(size_t size) { return fxEmitterAllocator.Alloc(size); }
    /* Out-of-line copy 0x004a0930 (FxPrimitives). */
    static void operator delete(void *effect) { fxEmitterAllocator.Free(effect); }
};

class CDecal : public CParticle
{
public:
    int mPointCount;
    vec3_t mAngularVelocity;
    int mRotationDelay;
    vec3_t mPoints[FX_DECAL_MAX_POINTS];
    float mTexCoords[FX_DECAL_MAX_POINTS][2];

    CDecal();
    virtual ~CDecal();

    virtual bool Update();
    virtual bool Cull();
    virtual void Draw();
    virtual unsigned char TypeID();
    virtual void Archive(CFxArchive &archive);

    void RotatePoints();
    void Init();

    /* Out-of-line copy 0x004af410. */
    void SetPointCount(int count) { mPointCount = count; }
    /* Out-of-line copy 0x004af420. */
    void SetAngularVelocity(vec3_t vel)
    {
        if (vel) {
            mAngularVelocity[0] = vel[0];
            mAngularVelocity[1] = vel[1];
            mAngularVelocity[2] = vel[2];
        } else {
            mAngularVelocity[0] = mAngularVelocity[1] = mAngularVelocity[2] = 0;
        }
    }
    /* Out-of-line copy 0x004af460. */
    void SetRotationDelay(int delay) { mRotationDelay = theFxHelper.mTime + delay; }
    /* Out-of-line copy 0x004af470. */
    static void *operator new(size_t size) { return fx_DecalMemory.Alloc(size); }
    /* Out-of-line copy 0x004a0940 (FxPrimitives). */
    static void operator delete(void *effect) { fx_DecalMemory.Free(effect); }
};

/* CFxArchive's inline members follow the primitive classes: FxPrimitives
 * emits IsLoading .. ArchiveVec3 right after ??3CDecal (0x004a0950..), and
 * FxUtil emits this cursor accessor after ??2CDecal (out-of-line copy
 * 0x004af480, this in EAX); FX_Save and FX_Load return the bytes used
 * through it.  The name is not a binary symbol. */
inline int CFxArchive::GetCursor() const { return cursor; }

#endif
