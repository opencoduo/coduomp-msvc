// Filename:-	fx_template.h
//
// Effect primitive templates: the parsed form of one primitive group of an
// .efx file.  Names: same-module Mac symbols CPrimitiveTemplate::*,
// CMediaHandles.  Layout (0x288 bytes) from CPrimitiveTemplate's constructor
// 0x004aad00 and parsers 0x004abc90..0x004aeb44.

#ifndef CODUOMP_FX_TEMPLATE_H
#define CODUOMP_FX_TEMPLATE_H

#pragma warning ( disable : 4786 )	// identifier was truncated

#include "qcommon/q_vector_types.h"
#include "math/q_math.h"
#include "fx_memory.h"

// The generic parser's inline accessors precede this header's own in every
// effects unit that includes it (FxScheduler 0x004a5e20..0x004a5e50, FxTemplate
// 0x004aac40..): retail includes the parser header first.
#include "../parser/generic_parser2.h"

#include <vector>
using namespace std;

#define FX_MAX_PRIM_NAME	32

// Primitive types (CPrimitiveTemplate::mType), in the order of
// CFxScheduler::ParseEffect's group names and CreateEffect's jump table
// 0x004a92a0.
enum EPrimType
{
	None = 0,
	Particle,			// sprite
	Line,
	Tail,				// comet-like tail thing
	Cylinder,
	Emitter,			// emits effects as it moves, also can chain effects
	Sound,
	Decal,				// projected onto architecture
	OrientedParticle,
	Electricity,
	FxRunner,
	Light,
	CameraShake,
	ScreenFlash
};

// Generic group flags, used by the RGB/alpha/size/size2/length groups.
#define FX_LINEAR		0x00000001
#define FX_RAND			0x00000002
#define FX_NONLINEAR	0x00000004
#define FX_WAVE			0x00000008
#define FX_CLAMP		0x0000000C

// Where each group's generic flags live in mGroupFlags.
#define FX_ALPHA_SHIFT	0
#define FX_RGB_SHIFT	4
#define FX_SIZE_SHIFT	8
#define FX_LENGTH_SHIFT	12
#define FX_SIZE2_SHIFT	16

// Primitive flags (mFlags).
#define FX_CLAMP_VELOCITY_X		0x00000001
#define FX_CLAMP_VELOCITY_Y		0x00000002
#define FX_CLAMP_VELOCITY_Z		0x00000004
#define FX_CLAMP_VELOCITY		(FX_CLAMP_VELOCITY_X|FX_CLAMP_VELOCITY_Y|FX_CLAMP_VELOCITY_Z)
#define FX_CLAMP_ROTATION		0x00000008
#define FX_DEPTH_HACK			0x00100000
#define FX_RELATIVE				0x00200000
#define FX_SET_SHADER_TIME		0x00400000
#define FX_CONTINUAL_LIGHTING	0x00800000
#define FX_ATTACHED_MODEL		0x01000000
#define FX_APPLY_PHYSICS		0x02000000
#define FX_USE_BBOX				0x04000000
#define FX_USE_ALPHA			0x08000000
#define FX_EMIT_FX				0x10000000
#define FX_DEATH_RUNS_FX		0x20000000
#define FX_KILL_ON_IMPACT		0x40000000
#define FX_IMPACT_RUNS_FX		0x80000000

// Spawn flags (mSpawnFlags).
#define FX_ORG_ON_SPHERE		0x00000001
#define FX_AXIS_FROM_SPHERE		0x00000002
#define FX_ORG_ON_CYLINDER		0x00000004
#define FX_ORG2_FROM_TRACE		0x00000010
#define FX_TRACE_IMPACT_FX		0x00000020
#define FX_ORG2_IS_OFFSET		0x00000040
#define FX_CHEAP_ORG_CALC		0x00000100
#define FX_CHEAP_ORG2_CALC		0x00000200
#define FX_VEL_IS_ABSOLUTE		0x00000400
#define FX_ACCEL_IS_ABSOLUTE	0x00000800
#define FX_RAND_ROT_AROUND_FWD	0x00001000
#define FX_EVEN_DISTRIBUTION	0x00002000
#define FX_RGB_COMPONENT_INTERP	0x00004000
#define FX_AFFECTED_BY_WIND		0x00010000
#define FX_SND_LESS_ATTENUATION	0x00020000
#define FX_OPPOSITE_ACCEL		0x00040000
#define FX_OPPOSITE_ROTATION	0x00080000

// AddHandle's out-of-line copy is 0x004aac80.
class CMediaHandles
{
private:
	vector<int>	mMediaList;

public:
	void			AddHandle( int item ) { mMediaList.push_back( item ); }
	// GetHandle's out-of-line copy is 0x004a5e70: irand( 0, size ) with
	// q_shared_random.c's irand inlined.
	int				GetHandle(void) { if ( mMediaList.size() == 0 ) { return 0; } else { return mMediaList[irand( 0, mMediaList.size() )]; } }
	// 0x004a61d0: returns nothing (no EAX result at its RET 4).
	void			operator=( const CMediaHandles &that );
};

// The out-of-line copies of these inline members are retained at
// 0x004aacd0 (constructor) and 0x004aace0 (SetRange).
class CFxRange
{
private:
	float	mMin;
	float	mMax;

public:
	CFxRange(void) { mMin = 0; mMax = 0; }

	void	SetRange( float min, float max ) { mMin = min; mMax = max; }
	// Out-of-line copy 0x004aacf0 (source EAX, this ECX; no result).
	void	operator=( const CFxRange &that ) { mMin = that.mMin; mMax = that.mMax; }
	void	SetMin( float min ) { mMin = min; }
	void	SetMax( float max ) { mMax = max; }

	float	GetMax(void) const { return mMax; }
	float	GetMin(void) const { return mMin; }

	// Out-of-line copies: GetVal(float) 0x004a5ed0, GetVal() 0x004a5ee0
	// (CFxScheduler::CreateEffect calls it 146 times), GetRoundedVal()
	// 0x004a5f50.  flrand (q_shared_random.c) is inlined into each.
	float	GetVal( float percent ) const { return ( mMin + ( mMax - mMin ) * percent ); }
	float	GetVal(void) const { if ( mMin == mMax ) { return mMin; } return flrand( mMin, mMax ); }
	int		GetRoundedVal(void) const { if ( mMin == mMax ) { return (int)mMin; } return (int)( flrand( mMin, mMax ) + 0.5f ); }
};

class CPrimitiveTemplate;
/* Original 0x0389ffe8, defined and constructed by FxScheduler. */
extern FxMemPool<CPrimitiveTemplate> fxPrimitiveTemplateAllocator;

class CPrimitiveTemplate
{
public:
	bool			mCopy;					// +0x000
	int				mRefCount;				// +0x004

	char			mName[FX_MAX_PRIM_NAME];			// +0x008
	char			mMaterialImpact[FX_MAX_PRIM_NAME];	// +0x028

	int				mType;					// +0x048

	CFxRange		mSpawnDelay;			// +0x04c
	CFxRange		mSpawnCount;			// +0x054
	CFxRange		mLife;					// +0x05c
	int				mCullRange;				// +0x064

	CMediaHandles	mMediaHandles;			// +0x068
	CMediaHandles	mImpactFxHandles;		// +0x078
	CMediaHandles	mDeathFxHandles;		// +0x088
	CMediaHandles	mEmitterFxHandles;		// +0x098
	CMediaHandles	mPlayFxHandles;			// +0x0a8

	int				mFlags;					// +0x0b8
	int				mGroupFlags;			// +0x0bc: generic group flags, shifted per group
	int				mSpawnFlags;			// +0x0c0
	bool			mNonUniformScale;		// +0x0c4

	vec3_t			mMin;					// +0x0c8
	vec3_t			mMax;					// +0x0d4

	CFxRange		mOrigin1X;				// +0x0e0
	CFxRange		mOrigin1Y;
	CFxRange		mOrigin1Z;

	CFxRange		mOrigin2X;				// +0x0f8
	CFxRange		mOrigin2Y;
	CFxRange		mOrigin2Z;

	CFxRange		mRadius;				// +0x110
	CFxRange		mHeight;				// +0x118
	CFxRange		mWindModifier;			// +0x120

	CFxRange		mRotation;				// +0x128
	CFxRange		mRotationClamp;			// +0x130
	CFxRange		mRotationDelta;			// +0x138
	CFxRange		mRotationAccel;			// +0x140

	CFxRange		mAngle1;				// +0x148
	CFxRange		mAngle2;
	CFxRange		mAngle3;

	CFxRange		mAngle1Delta;			// +0x160
	CFxRange		mAngle2Delta;
	CFxRange		mAngle3Delta;

	CFxRange		mVelX;					// +0x178
	CFxRange		mVelY;
	CFxRange		mVelZ;

	CFxRange		mVelClampX;				// +0x190
	CFxRange		mVelClampY;
	CFxRange		mVelClampZ;

	CFxRange		mAccelX;				// +0x1a8
	CFxRange		mAccelY;
	CFxRange		mAccelZ;

	CFxRange		mGravity;				// +0x1c0
	CFxRange		mDensity;				// +0x1c8
	CFxRange		mVariance;				// +0x1d0

	CFxRange		mRedStart;				// +0x1d8
	CFxRange		mGreenStart;
	CFxRange		mBlueStart;

	CFxRange		mRedEnd;				// +0x1f0
	CFxRange		mGreenEnd;
	CFxRange		mBlueEnd;

	CFxRange		mRGBParm;				// +0x208

	CFxRange		mAlphaStart;			// +0x210
	CFxRange		mAlphaEnd;
	CFxRange		mAlphaParm;

	CFxRange		mSizeStart;				// +0x228
	CFxRange		mSizeEnd;
	CFxRange		mSizeParm;

	CFxRange		mSize2Start;			// +0x240
	CFxRange		mSize2End;
	CFxRange		mSize2Parm;

	CFxRange		mLengthStart;			// +0x258
	CFxRange		mLengthEnd;
	CFxRange		mLengthParm;

	CFxRange		mTexCoordS;				// +0x270
	CFxRange		mTexCoordT;				// +0x278

	CFxRange		mElasticity;			// +0x280

	// Lower level parsing utilities
	bool ParseVector( const char *val, vec3_t min, vec3_t max );
	bool ParseFloat( const char *val, float *min, float *max );
	bool ParseGroupFlags( const char *val, int *flags );

	// Base key processing
	// Note that these all have their own parse functions in case it becomes important to do certain kinds
	//	of validation specific to that type.
	bool ParseMin( const char *val );
	bool ParseMax( const char *val );
	bool ParseDelay( const char *val );
	bool ParseCount( const char *val );
	bool ParseLife( const char *val );
	bool ParseElasticity( const char *val );
	bool ParseFlags( const char *val );
	bool ParseSpawnFlags( const char *val );

	bool ParseOrigin1( const char *val );
	bool ParseOrigin2( const char *val );
	bool ParseRadius( const char *val );
	bool ParseHeight( const char *val );
	bool ParseWindModifier( const char *val );
	bool ParseRotation( const char *val );
	bool ParseRotationDelta( const char *val );
	bool ParseRotationAccel( const char *val );
	bool ParseRotationClamp( const char *val );
	bool ParseAngle( const char *val );
	bool ParseAngleDelta( const char *val );
	bool ParseVelocity( const char *val );
	bool ParseVelocityClamp( const char *val );
	bool ParseAcceleration( const char *val );
	bool ParseGravity( const char *val );
	bool ParseDensity( const char *val );
	bool ParseVariance( const char *val );

	// Group type processing
	bool ParseRGB( CGPGroup *grp );
	bool ParseAlpha( CGPGroup *grp );
	bool ParseSize( CGPGroup *grp );
	bool ParseSize2( CGPGroup *grp );
	bool ParseLength( CGPGroup *grp );

	// Group keys
	bool ParseRGBStart( const char *val );
	bool ParseRGBEnd( const char *val );
	bool ParseRGBParm( const char *val );
	bool ParseRGBFlags( const char *val );

	bool ParseAlphaStart( const char *val );
	bool ParseAlphaEnd( const char *val );
	bool ParseAlphaParm( const char *val );
	bool ParseAlphaFlags( const char *val );

	bool ParseSizeStart( const char *val );
	bool ParseSizeEnd( const char *val );
	bool ParseSizeParm( const char *val );
	bool ParseSizeFlags( const char *val );

	bool ParseSize2Start( const char *val );
	bool ParseSize2End( const char *val );
	bool ParseSize2Parm( const char *val );
	bool ParseSize2Flags( const char *val );

	bool ParseLengthStart( const char *val );
	bool ParseLengthEnd( const char *val );
	bool ParseLengthParm( const char *val );
	bool ParseLengthFlags( const char *val );

	bool ParseMaterialImpact( const char *val );

	// Media key processing
	bool ParseShaders( CGPValue *grp );
	bool ParseSounds( CGPValue *grp );
	bool ParseModels( CGPValue *grp );
	bool ParseImpactFxStrings( CGPValue *grp );
	bool ParseDeathFxStrings( CGPValue *grp );
	bool ParseEmitterFxStrings( CGPValue *grp );
	bool ParsePlayFxStrings( CGPValue *grp );

	CPrimitiveTemplate(void);
	~CPrimitiveTemplate(void) {}

	// Fixed-pool allocation: 0x004a6080 / 0x004a6090.
	void			*operator new( size_t size ) { return fxPrimitiveTemplateAllocator.Alloc( size ); }
	void			operator delete( void *ptr ) { fxPrimitiveTemplateAllocator.Free( ptr ); }

	// 0x004ab170 (SEffectTemplate::operator= calls it for each primitive).
	void			operator=( const CPrimitiveTemplate &that );
	// 0x004ab710: unreferenced narrower field copy (identity unresolved).
	void			FUN_004ab710( CPrimitiveTemplate &to ) const;

	bool ParsePrimitive( CGPGroup *grp );
};

#endif
