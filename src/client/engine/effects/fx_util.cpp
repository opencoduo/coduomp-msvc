// Filename:-	fx_util.cpp
//
// FxUtil: the active-effect list and the primitive factories.  Names:
// same-module Mac symbols (FxUtil.cpp) FX_Free, FX_Init, FX_FreeMember,
// FX_Rewind, FX_GetValidEffect, FX_Add, FX_AddPrimitive and the FX_Add*
// factories.  LTCG C++ in CoDUOMP.exe 0x004af4a0..0x004b236f; the inline
// CEffect-family members it uses keep out-of-line copies at
// 0x004aebd0..0x004af47b and the pools it first uses follow at 0x004b2370.

#include "scripting/script_cpp_compat.h"
extern "C" {
#include "../q_shared.h"
}
/* NOT_FROM_ORIGINAL_SOURCE: q_shared.h maps __alignof to the C++11 alignof
 * that script_cpp_compat.h maps back; VC7.1 stops that cycle at alignof, so
 * keep __alignof the compiler keyword. */
#undef __alignof

#include "fx_util.h"
#include "fx_scheduler.h"
#include "fx_helper.h"
#include "fx_model.h"

extern "C" {
#include "../renderer/renderer_api.h"
}
#include "math/q_math.h"

#define FX_ALL_EFFECT_TEMPLATES	true

#define VectorCopy(a,b)			((b)[0]=(a)[0],(b)[1]=(a)[1],(b)[2]=(a)[2])

// The lerp parameter of a wave channel is a phase rate, of any other ranged
// channel a percentage of the effect life (0x005b9f10, 0x005b9bf8).  The wave
// rate is the folded float product pi * 0.001 (binary32 0x3b4de323; the
// literal 0.00314159f rounds one ulp lower).
#define FX_WAVE_PARM_SCALE		(3.14159f * 0.001f)
#define FX_PERCENT_SCALE		0.01f

// A uniformly scaled particle copies its size lerp group to the size2 group.
#define FX_SIZE_LERP_GROUP		0x00000f00
#define FX_SIZE2_LERP_GROUP		0x000f0000
#define FX_SIZE2_LERP_SHIFT		8

// StatMon slot and duration of the out-of-effects warning.
#define FX_STATMON_MAX_EFFECTS		7
#define FX_STATMON_WARNING_MSEC		3000


SEffectList	effectList[MAX_EFFECTS];
// File static (retail .bss 0x00d8d548 in this unit's data): FX_GetValidEffect
// keeps the free-chain head in EDX across the StatMon store.
static SEffectList	*nextValidEffect;
// FX_Add's drawn-effect count (JK2 FxUtil.cpp `drawnFx`); region 1 0x00d8d54c between
// nextValidEffect and effectList (JK2 names give retail's key order).
int			drawnFx;
// Explicit zero (JK2 `= 0` / `= qfalse`): region 2 0x0389fe8c and 0x0389fe90.
int			activeFx = 0;
int			fxInitialized = 0;

// CQuad::CQuad (0x004aecf0) and CFlash::CFlash (0x004aee50) are class inlines
// (fx_primitives.h) this unit emits first: FX_Load (below, extern "C") calls
// both out of line and FX_AddFlash inlines CFlash::CFlash.

//-------------------------
// FX_Free
//
// Frees all FX; the scheduler drops its templates only on request.
//-------------------------
bool FX_Free( bool templates )
{
	int i;

	if ( effectList[0].mEffect )
	{
		delete effectList[0].mEffect;
	}

	effectList[0].mEffect = 0;
	nextValidEffect = &effectList[0];

	// rebuild the free-slot chain in list order
	for ( i = 1; i < MAX_EFFECTS; i++ )
	{
		if ( effectList[i].mEffect )
		{
			delete effectList[i].mEffect;
		}

		effectList[i].mEffect = 0;
		effectList[i - 1].mNext = &effectList[i];
	}

	effectList[MAX_EFFECTS - 1].mNext = 0;

	activeFx = 0;

	CFxModel::Clean();

	theFxScheduler.Clean( templates );

	return true;
}

//-------------------------
// FX_Stop (0x004af520)
//
// Kills every effect and the scheduled spawns; keeps the templates.  No
// incoming reference in CoDUOMP.exe; the name is the Quake-family one.
//-------------------------
void FX_Stop( void )
{
	for ( int i = 0; i < MAX_EFFECTS; i++ )
	{
		if ( effectList[i].mEffect )
		{
			delete effectList[i].mEffect;
		}

		effectList[i].mEffect = 0;
	}

	activeFx = 0;

	theFxScheduler.Clean( false );
}

// FX_GetBoneOrientation sits between FX_Stop and FX_Init in retail
// (0x004af560).
#define FX_RUNTIME_C_PIECE 4
#include "fx_runtime.c"
#undef FX_RUNTIME_C_PIECE

//-------------------------
// FX_Init
//
// Preps system for use
//-------------------------
int	FX_Init( void )
{
	if ( fxInitialized == qfalse )
	{
		fxInitialized = qtrue;

		for ( int i = 0; i < MAX_EFFECTS; i++ )
		{
			effectList[i].mEffect = 0;
		}
	}

	FX_Free( FX_ALL_EFFECT_TEMPLATES );

	theFxHelper.Init();

	return true;
}

//-------------------------
// FX_FreeMember (0x004af910)
//-------------------------
void FX_FreeMember( SEffectList *obj, bool die )
{
	if ( die )
	{
		obj->mEffect->Die();
	}

	if ( obj->mEffect )
	{
		delete obj->mEffect;
	}

	obj->mEffect = 0;
	obj->mNext = nextValidEffect;
	nextValidEffect = obj;

	activeFx--;
}

//-------------------------
// FX_Rewind (0x004af950)
//	Drops every effect started after the rewound time.
//-------------------------
void FX_Rewind( int timeDelta )
{
	int rewindTime = theFxHelper.mTime - timeDelta;

	for ( int i = 0; i < MAX_EFFECTS; i++ )
	{
		if ( effectList[i].mEffect && effectList[i].mEffect->GetTimeStart() > rewindTime )
		{
			FX_FreeMember( &effectList[i], false );
		}
	}

	theFxScheduler.Clean( false );
}

//-------------------------
// FX_FreeEntityEffects (0x004af9c0)
//	Drops the effects and scheduled spawns bolted to an entity.
//-------------------------
void FX_FreeEntityEffects( int entityNum )
{
	for ( int i = 0; i < MAX_EFFECTS; i++ )
	{
		if ( effectList[i].mEffect && effectList[i].mEffect->mBoltFrame.frame && effectList[i].mEffect->mBoltFrame.frame->boltInfo.entityNum == entityNum )
		{
			FX_FreeMember( &effectList[i], false );
		}
	}

	theFxScheduler.FreeEntityEffects( entityNum );
}

// -------------------------
// FX_GetValidEffect (0x004afa30)
//
// Pops a free slot.  When the chain is empty the StatMon warning fires and
// the slots are reclaimed round-robin.
// -------------------------
// 0x038b50a4: the slot reclaimed when full.  Retail places it right after
// seh_text's buffer index, between the dynamic-init objects (theFxHelper) and
// the C++ function-local statics: c2's slot for selectany (COMDAT) data, in
// link order (probes; a function-local static lands in compile
// order among the local statics).  The name is a reconstruction.
__declspec(selectany) int	fxNextEffectToKill;

SEffectList *FX_GetValidEffect( void )
{
	SEffectList *ef;

	if ( !nextValidEffect )
	{
		StatMon_Warning( FX_STATMON_MAX_EFFECTS, FX_STATMON_WARNING_MSEC, "gfx/2d/warning@maxeffects.jpg" );

		int i = fxNextEffectToKill++;
		if ( fxNextEffectToKill >= MAX_EFFECTS )
		{
			fxNextEffectToKill = 0;
		}

		// Mac FX_GetValidEffect 0x2c050 calls FX_FreeMember and then empties the
		// free chain; retail inlines it (0x004afae2..0x004afb14).  The slot is
		// named as the element at the call and the return, with no pointer local:
		// retail forms i * 3 in EAX and loads mEffect through it before the
		// slot address in ESI.
		FX_FreeMember( &effectList[i], false );
		nextValidEffect = 0;

		return &effectList[i];
	}

	if ( nextValidEffect->mEffect == 0 )
	{
		ef = nextValidEffect;
		nextValidEffect = ef->mNext;
		return ef;
	}

	return 0;
}

//-------------------------
// FX_ActiveFx (0x004afb40)
//
// No incoming reference in CoDUOMP.exe; the name is the Quake-family one.
//-------------------------
int FX_ActiveFx( void )
{
	if ( activeFx > 0 || theFxScheduler.NumScheduledFx() > 0 )
	{
		return qtrue;
	}

	return qfalse;
}

// FX_Save/FX_Load: the effect-system save and restore (0x004afb60..0x004affd7),
// laid out between FX_ActiveFx and FX_Add, so retail builds them in this /EHsc
// unit.  They are the C API of fx_api.h, i.e. extern "C": under /EHsc an
// extern "C" body gets no unwind states, so FX_Load calls the eleven primitive
// constructors out of line with no EH frame (CParticle::CParticle 0x004a10c0 ..
// CQuad::CQuad 0x004aecf0) while the C++ factories below inline them.

//-------------------------
// FX_Save (0x004afb60..0x004afc3c)
//
// Writes the helper timing, the scheduler and every active primitive (type,
// kill time, then its virtual Archive) into the caller's buffer, closed by a
// zero type byte; returns the bytes written.  No incoming reference in
// CoDUOMP.exe and no retail or Mac symbol; the name is the public one.
//-------------------------
int FX_Save( uint8_t *buffer, int capacity )
{
	CFxArchive		archive;
	int				i;
	SEffectList		*ef;

	archive.InitWrite( buffer, capacity );
	theFxHelper.Archive( &archive );
	theFxScheduler.Archive( &archive );

	for ( i = 0, ef = effectList; i < MAX_EFFECTS; i++, ef++ )
	{
		if ( ef->mEffect )
		{
			archive.WriteByte( ef->mEffect->TypeID() );
			archive.WriteInt( ef->mKillTime );
			ef->mEffect->Archive( archive );
		}
	}

	archive.WriteByte( FX_TYPE_NONE );
	return archive.GetCursor();
}

//-------------------------
// FX_Load (0x004afc40..0x004affd7, jump table 0x004aff9c)
//
// Rebuilds the active list from an FX_Save stream; the first free slot after
// the last record becomes nextValidEffect.  Unknown types clear their slot.
// As in retail, a pool allocation failure still dispatches Archive through
// the NULL result (0x004aff3d).  No incoming reference in CoDUOMP.exe; this is
// the only retail construction of CQuad (constructor 0x004aecf0).
//-------------------------
int FX_Load( uint8_t *buffer, int capacity )
{
	CFxArchive		archive;
	int				i;
	SEffectList		*ef;
	int				type;

	FX_Free( false );
	archive.InitRead( buffer, capacity );
	nextValidEffect = 0;
	theFxHelper.Archive( &archive );
	theFxScheduler.Archive( &archive );

	for ( i = 0, ef = effectList; i < MAX_EFFECTS; i++, ef++ )
	{
		type = archive.ReadByte();
		if ( type == FX_TYPE_NONE )
		{
			nextValidEffect = &effectList[i];
			return archive.GetCursor();
		}

		ef->mKillTime = archive.ReadInt();

		switch ( type )
		{
		case FX_TYPE_PARTICLE:
			ef->mEffect = new CParticle;
			break;
		case FX_TYPE_LINE:
			ef->mEffect = new CLine;
			break;
		case FX_TYPE_TAIL:
			ef->mEffect = new CTail;
			break;
		case FX_TYPE_CYLINDER:
			ef->mEffect = new CCylinder;
			break;
		case FX_TYPE_EMITTER:
			ef->mEffect = new CEmitter;
			break;
		case FX_TYPE_ORIENTED_PARTICLE:
			ef->mEffect = new COrientedParticle;
			break;
		case FX_TYPE_ELECTRICITY:
			ef->mEffect = new CElectricity;
			break;
		case FX_TYPE_LIGHT:
			ef->mEffect = new CLight;
			break;
		case FX_TYPE_FLASH:
			ef->mEffect = new CFlash;
			break;
		case FX_TYPE_QUAD:
			ef->mEffect = new CQuad;
			break;
		case FX_TYPE_DECAL:
			ef->mEffect = new CDecal;
			break;
		default:
			ef->mEffect = 0;
			ef->mKillTime = 0;
			continue;
		}

		ef->mEffect->Archive( archive );
	}

	return archive.GetCursor();
}

//-------------------------
// FX_Add (0x004affe0)
//
// Adds all fx to the view
//-------------------------
void FX_Add( void )
{
	int				i;
	SEffectList		*ef;

	drawnFx = 0;

	for ( i = 0, ef = effectList; i < MAX_EFFECTS; i++, ef++ )
	{
		if ( ef->mEffect != 0 )
		{
			// Effect is active
			if ( theFxHelper.mTime > ef->mKillTime )
			{
				// Clean up old effects, calling any death effects as needed
				// this flag just has to be cleared otherwise death effects might not happen correctly
				ef->mEffect->ClearFlags( FX_KILL_ON_IMPACT );
				FX_FreeMember( ef, true );
			}
			else if ( theFxHelper.mFrameTime > 0 && !ef->mEffect->Update() )
			{
				// We've been marked for death
				FX_FreeMember( ef, true );
			}
			else if ( fx_draw->integer )
			{
				if ( !fx_cull->integer || !ef->mEffect->Cull() )
				{
					drawnFx++;
					ef->mEffect->Draw();
				}
			}
		}
	}

	if ( fx_debug->integer )
	{
		theFxHelper.Print( "Active    FX: %i\n", activeFx );
		theFxHelper.Print( "Drawn     FX: %i\n", drawnFx );
		theFxHelper.Print( "Scheduled FX: %i\n", theFxScheduler.NumScheduledFx() );
	}
}

//-------------------------
// FX_AddPrimitive (0x004b0100)
//
// Hands a new primitive to a free effect slot.
//-------------------------
void FX_AddPrimitive( CEffect **pEffect, int killTime )
{
	SEffectList *item = FX_GetValidEffect();

	item->mEffect = *pEffect;
	item->mKillTime = theFxHelper.mTime + killTime;

	activeFx++;

	// Stash these in the primitive so it has easy access to the vals
	(*pEffect)->SetTimeStart( theFxHelper.mTime );
	(*pEffect)->SetTimeEnd( theFxHelper.mTime + killTime );
}

//-------------------------
// FX_AddParticle (0x004b0150)
//
// A bolted particle keeps its motion in the bolt's frame.  Retail stores the
// transformed velGoal as the velocity and the transformed velocity as the
// clamp there (unbolted it stores them the other way round), and a size2
// linear parm of a non-uniform particle lands in the size parm; both are
// original.
//-------------------------
CParticle *FX_AddParticle( CFxBoltFramePtr &bolt, vec3_t org, vec3_t vel, vec3_t velGoal, vec3_t accel, bool nonUniformScale,
							float size1, float size2, float sizeParm,
							float size2_1, float size2_2, float size2Parm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							float rotation, float rotationDelta, float rotationAccel, float rotationClamp,
							vec3_t min, vec3_t max, float elasticity,
							int deathID, int impactID,
							int killTime, int shader, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding effects when the system is paused
		return 0;
	}

	CParticle *fx = new CParticle;

	if ( fx )
	{
		fx->mBoltFrame = bolt;

		if ( bolt.frame )
		{
			orientation_t *orient = bolt.frame->GetOrientation();
			vec3_t localOrg, localVel, localVelGoal, localAccel;

			OrientationPosFromWorldPos( orient, org, localOrg );
			OrientationDirFromWorldDir( orient, vel, localVelGoal );
			OrientationDirFromWorldDir( orient, velGoal, localVel );
			OrientationDirFromWorldDir( orient, accel, localAccel );

			fx->SetOrigin1( localOrg );
			fx->SetVel( localVel );
			fx->SetVelocityClamp( localVelGoal );
			fx->SetAccel( localAccel );
		}
		else
		{
			fx->SetOrigin1( org );
			fx->SetVel( vel );
			fx->SetVelocityClamp( velGoal );
			fx->SetAccel( accel );
		}

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Alpha----------------
		fx->SetAlphaStart( alpha1 );
		fx->SetAlphaEnd( alpha2 );

		if (( groupFlags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
		{
			fx->SetAlphaParm( alphaParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_ALPHA_PARM_MASK )
		{
			fx->SetAlphaParm( killTime * alphaParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_ALPHA_LINEAR )
		{
			fx->SetAlphaParm( alphaParm );
		}

		// Size----------------
		fx->SetSizeStart( size1 );
		fx->SetSizeEnd( size2 );

		if (( groupFlags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
		{
			fx->SetSizeParm( sizeParm * FX_WAVE_PARM_SCALE );
			if ( !nonUniformScale )
			{
				fx->SetSize2Parm( sizeParm * FX_WAVE_PARM_SCALE );
			}
		}
		else if ( groupFlags & FX_SIZE_PARM_MASK )
		{
			fx->SetSizeParm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
			if ( !nonUniformScale )
			{
				fx->SetSize2Parm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
			}
		}
		else if ( groupFlags & FX_SIZE_LINEAR )
		{
			fx->SetSizeParm( sizeParm );
			if ( !nonUniformScale )
			{
				fx->SetSize2Parm( sizeParm );
			}
		}

		// Size2----------------
		if ( nonUniformScale )
		{
			fx->SetSize2Start( size2_1 );
			fx->SetSize2End( size2_2 );

			// retail compares the size2 channel with the size wave mode
			if (( groupFlags & FX_SIZE2_PARM_MASK ) == FX_SIZE_WAVE )
			{
				fx->SetSize2Parm( size2Parm * FX_WAVE_PARM_SCALE );
			}
			else if ( groupFlags & FX_SIZE2_PARM_MASK )
			{
				fx->SetSize2Parm( killTime * size2Parm * FX_PERCENT_SCALE + theFxHelper.mTime );
			}
			else if ( groupFlags & FX_SIZE2_LINEAR )
			{
				fx->SetSizeParm( size2Parm );
			}
		}
		else
		{
			groupFlags &= ~FX_SIZE2_LERP_GROUP;
			groupFlags |= ( groupFlags & FX_SIZE_LERP_GROUP ) << FX_SIZE2_LERP_SHIFT;
			fx->SetSize2Start( size1 );
			fx->SetSize2End( size2 );
		}

		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );
		fx->SetShader( shader );
		fx->SetRotation( rotation );
		fx->SetRotationClamp( rotationClamp );
		fx->SetRotationDelta( rotationDelta );
		fx->SetRotationAccel( rotationAccel );
		fx->SetElasticity( elasticity );
		fx->SetMin( min );
		fx->SetMax( max );
		fx->SetDeathFxID( deathID );
		fx->SetImpactFxID( impactID );

		FX_AddPrimitive( (CEffect**)&fx, killTime );
	}

	return fx;
}

//-------------------------
// FX_AddLine (0x004b05e0)
//-------------------------
CLine *FX_AddLine( CFxBoltFramePtr &bolt, vec3_t start, vec3_t end,
							float size1, float size2, float sizeParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							int killTime, int shader, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding new effects when the system is paused
		return 0;
	}

	CLine *fx = new CLine;

	if ( fx )
	{
		fx->mBoltFrame = bolt;

		if ( bolt.frame )
		{
			orientation_t *orient = bolt.frame->GetOrientation();
			vec3_t localStart, localEnd;

			OrientationPosFromWorldPos( orient, start, localStart );
			OrientationPosFromWorldPos( orient, end, localEnd );

			fx->SetOrigin1( localStart );
			fx->SetOrigin2( localEnd );
		}
		else
		{
			fx->SetOrigin1( start );
			fx->SetOrigin2( end );
		}

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Alpha----------------
		fx->SetAlphaStart( alpha1 );
		fx->SetAlphaEnd( alpha2 );

		if (( groupFlags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
		{
			fx->SetAlphaParm( alphaParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_ALPHA_PARM_MASK )
		{
			fx->SetAlphaParm( killTime * alphaParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_ALPHA_LINEAR )
		{
			fx->SetAlphaParm( alphaParm );
		}

		// Size----------------
		fx->SetSizeStart( size1 );
		fx->SetSizeEnd( size2 );

		if (( groupFlags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
		{
			fx->SetSizeParm( sizeParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_SIZE_PARM_MASK )
		{
			fx->SetSizeParm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_SIZE_LINEAR )
		{
			fx->SetSizeParm( sizeParm );
		}

		fx->SetShader( shader );
		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );
		fx->SetSTScale( 1.0f, 1.0f );

		FX_AddPrimitive( (CEffect**)&fx, killTime );
	}

	return fx;
}

//-------------------------
// FX_AddElectricity (0x004b08b0)
//
// A bolted bolt of electricity stores its transformed end over the start
// and keeps no end point; original.
//-------------------------
CElectricity *FX_AddElectricity( CFxBoltFramePtr &bolt, vec3_t start, vec3_t end,
							float size1, float size2, float sizeParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							float chaos, int killTime, int shader, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding new effects when the system is paused
		return 0;
	}

	CElectricity *fx = new CElectricity;

	if ( fx )
	{
		fx->mBoltFrame = bolt;

		if ( bolt.frame )
		{
			orientation_t *orient = bolt.frame->GetOrientation();
			vec3_t localStart, localEnd;

			OrientationPosFromWorldPos( orient, start, localStart );
			OrientationPosFromWorldPos( orient, end, localEnd );

			fx->SetOrigin1( localStart );
			fx->SetOrigin1( localEnd );
		}
		else
		{
			fx->SetOrigin1( start );
			fx->SetOrigin2( end );
		}

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Alpha----------------
		fx->SetAlphaStart( alpha1 );
		fx->SetAlphaEnd( alpha2 );

		if (( groupFlags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
		{
			fx->SetAlphaParm( alphaParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_ALPHA_PARM_MASK )
		{
			fx->SetAlphaParm( killTime * alphaParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_ALPHA_LINEAR )
		{
			fx->SetAlphaParm( alphaParm );
		}

		// Size----------------
		fx->SetSizeStart( size1 );
		fx->SetSizeEnd( size2 );

		if (( groupFlags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
		{
			fx->SetSizeParm( sizeParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_SIZE_PARM_MASK )
		{
			fx->SetSizeParm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_SIZE_LINEAR )
		{
			fx->SetSizeParm( sizeParm );
		}

		fx->SetShader( shader );
		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );
		fx->SetChaos( chaos );
		fx->SetSTScale( 1.0f, 1.0f );

		FX_AddPrimitive( (CEffect**)&fx, killTime );
		// in the editor, fx may now be NULL
		fx->Initialize();
	}

	return fx;
}

//-------------------------
// FX_AddTail (0x004b0b90)
//-------------------------
CTail *FX_AddTail( CFxBoltFramePtr &bolt, vec3_t org, vec3_t vel, vec3_t velGoal, vec3_t accel,
							float size1, float size2, float sizeParm,
							float length1, float length2, float lengthParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							vec3_t min, vec3_t max, float elasticity,
							int deathID, int impactID,
							int killTime, int shader, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding effects when the system is paused
		return 0;
	}

	CTail *fx = new CTail;

	if ( fx )
	{
		fx->mBoltFrame = bolt;

		if ( bolt.frame )
		{
			orientation_t *orient = bolt.frame->GetOrientation();
			vec3_t localOrg, localVel, localVelGoal, localAccel;

			OrientationPosFromWorldPos( orient, org, localOrg );
			OrientationDirFromWorldDir( orient, vel, localVelGoal );
			OrientationDirFromWorldDir( orient, velGoal, localVel );
			OrientationDirFromWorldDir( orient, accel, localAccel );

			fx->SetOrigin1( localOrg );
			fx->SetVel( localVel );
			fx->SetVelocityClamp( localVelGoal );
			fx->SetAccel( localAccel );
		}
		else
		{
			fx->SetOrigin1( org );
			fx->SetVel( vel );
			fx->SetVelocityClamp( velGoal );
			fx->SetAccel( accel );
		}

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Alpha----------------
		fx->SetAlphaStart( alpha1 );
		fx->SetAlphaEnd( alpha2 );

		if (( groupFlags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
		{
			fx->SetAlphaParm( alphaParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_ALPHA_PARM_MASK )
		{
			fx->SetAlphaParm( killTime * alphaParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_ALPHA_LINEAR )
		{
			fx->SetAlphaParm( alphaParm );
		}

		// Size----------------
		fx->SetSizeStart( size1 );
		fx->SetSizeEnd( size2 );

		if (( groupFlags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
		{
			fx->SetSizeParm( sizeParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_SIZE_PARM_MASK )
		{
			fx->SetSizeParm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_SIZE_LINEAR )
		{
			fx->SetSizeParm( sizeParm );
		}

		// Length----------------
		fx->SetLengthStart( length1 );
		fx->SetLengthEnd( length2 );

		if (( groupFlags & FX_LENGTH_PARM_MASK ) == FX_LENGTH_WAVE )
		{
			fx->SetLengthParm( lengthParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_LENGTH_PARM_MASK )
		{
			fx->SetLengthParm( killTime * lengthParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_LENGTH_LINEAR )
		{
			fx->SetLengthParm( lengthParm );
		}

		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );
		fx->SetShader( shader );
		fx->SetElasticity( elasticity );
		fx->SetMin( min );
		fx->SetMax( max );
		fx->SetSTScale( 1.0f, 1.0f );
		fx->SetDeathFxID( deathID );
		fx->SetImpactFxID( impactID );

		FX_AddPrimitive( (CEffect**)&fx, killTime );
	}

	return fx;
}

//-------------------------
// FX_AddCylinder (0x004b0f70)
//-------------------------
CCylinder *FX_AddCylinder( CFxBoltFramePtr &bolt, vec3_t start, vec3_t normal,
							float size1s, float size1e, float sizeParm,
							float size2s, float size2e, float size2Parm,
							float length1, float length2, float lengthParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							int killTime, int shader, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding new effects when the system is paused
		return 0;
	}

	CCylinder *fx = new CCylinder;

	if ( fx )
	{
		fx->mBoltFrame = bolt;

		if ( bolt.frame )
		{
			orientation_t *orient = bolt.frame->GetOrientation();
			vec3_t localStart, localNormal;

			OrientationPosFromWorldPos( orient, start, localStart );
			OrientationDirFromWorldDir( orient, normal, localNormal );

			fx->SetOrigin1( localStart );
			fx->SetNormal( localNormal );
		}
		else
		{
			fx->SetOrigin1( start );
			fx->SetNormal( normal );
		}

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Size1----------------
		fx->SetSizeStart( size1s );
		fx->SetSizeEnd( size1e );

		if (( groupFlags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
		{
			fx->SetSizeParm( sizeParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_SIZE_PARM_MASK )
		{
			fx->SetSizeParm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_SIZE_LINEAR )
		{
			fx->SetSizeParm( sizeParm );
		}

		// Size2----------------
		fx->SetSize2Start( size2s );
		fx->SetSize2End( size2e );

		if (( groupFlags & FX_SIZE2_PARM_MASK ) == FX_SIZE2_WAVE )
		{
			fx->SetSize2Parm( size2Parm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_SIZE2_PARM_MASK )
		{
			fx->SetSize2Parm( killTime * size2Parm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_SIZE2_LINEAR )
		{
			fx->SetSize2Parm( size2Parm );
		}

		// Length1---------------
		fx->SetLengthStart( length1 );
		fx->SetLengthEnd( length2 );

		if (( groupFlags & FX_LENGTH_PARM_MASK ) == FX_LENGTH_WAVE )
		{
			fx->SetLengthParm( lengthParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_LENGTH_PARM_MASK )
		{
			fx->SetLengthParm( killTime * lengthParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_LENGTH_LINEAR )
		{
			fx->SetLengthParm( lengthParm );
		}

		// Alpha----------------
		fx->SetAlphaStart( alpha1 );
		fx->SetAlphaEnd( alpha2 );

		if (( groupFlags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
		{
			fx->SetAlphaParm( alphaParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_ALPHA_PARM_MASK )
		{
			fx->SetAlphaParm( killTime * alphaParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_ALPHA_LINEAR )
		{
			fx->SetAlphaParm( alphaParm );
		}

		fx->SetShader( shader );
		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );

		FX_AddPrimitive( (CEffect**)&fx, killTime );
	}

	return fx;
}

//-------------------------
// FX_AddEmitter (0x004b12f0)
//
// As FX_AddParticle, a bolted emitter swaps the transformed velocity and
// velGoal; original.
//-------------------------
CEmitter *FX_AddEmitter( CFxBoltFramePtr &bolt, vec3_t org, vec3_t vel, vec3_t velGoal, vec3_t accel,
							float size1, float size2, float sizeParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							vec3_t angs, vec3_t deltaAngs,
							vec3_t min, vec3_t max, float elasticity,
							int deathID, int impactID, int emitterID,
							float density, float variance,
							int killTime, DObj *model, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding effects when the system is paused
		return 0;
	}

	CEmitter *fx = new CEmitter;

	if ( fx )
	{
		fx->mBoltFrame = bolt;

		if ( bolt.frame )
		{
			orientation_t *orient = bolt.frame->GetOrientation();
			vec3_t localOrg, localVel, localVelGoal, localAccel;

			OrientationPosFromWorldPos( orient, org, localOrg );
			OrientationDirFromWorldDir( orient, vel, localVelGoal );
			OrientationDirFromWorldDir( orient, velGoal, localVel );
			OrientationDirFromWorldDir( orient, accel, localAccel );

			fx->SetOrigin1( localOrg );
			fx->SetVel( localVel );
			fx->SetVelocityClamp( localVelGoal );
			fx->SetAccel( localAccel );
			fx->SetLastOrg( localOrg );
			fx->SetLastVel( localVelGoal );
			fx->SetLastOrigin( orient->origin );
		}
		else
		{
			fx->SetOrigin1( org );
			fx->SetVel( vel );
			fx->SetVelocityClamp( velGoal );
			fx->SetAccel( accel );
			fx->SetLastOrg( org );
			fx->SetLastVel( vel );
			fx->SetLastOrigin( 0 );
		}

		if ( !( flags & FX_CONTINUAL_LIGHTING ))
		{
			fx->SetLightingOrigin( org );
		}

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Size----------------
		fx->SetSizeStart( size1 );
		fx->SetSizeEnd( size2 );

		if (( groupFlags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
		{
			fx->SetSizeParm( sizeParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_SIZE_PARM_MASK )
		{
			fx->SetSizeParm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_SIZE_LINEAR )
		{
			fx->SetSizeParm( sizeParm );
		}

		// Alpha----------------
		fx->SetAlphaStart( alpha1 );
		fx->SetAlphaEnd( alpha2 );

		if (( groupFlags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
		{
			fx->SetAlphaParm( alphaParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_ALPHA_PARM_MASK )
		{
			fx->SetAlphaParm( killTime * alphaParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_ALPHA_LINEAR )
		{
			fx->SetAlphaParm( alphaParm );
		}

		if ( !model )
		{
			flags &= ~FX_ATTACHED_MODEL;
		}

		fx->SetAngles( angs );
		fx->SetAngleDelta( deltaAngs );
		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );
		fx->SetModel( model );
		fx->SetElasticity( elasticity );
		fx->SetMin( min );
		fx->SetMax( max );
		fx->SetDeathFxID( deathID );
		fx->SetImpactFxID( impactID );
		fx->SetEmitterFxID( emitterID );
		fx->SetDensity( density );
		fx->SetVariance( variance );
		fx->SetOldTime( theFxHelper.mTime );
		fx->RandomizeDensity();

		FX_AddPrimitive( (CEffect**)&fx, killTime );
	}

	return fx;
}

//-------------------------
// FX_AddLight (0x004b17a0)
//-------------------------
CLight *FX_AddLight( CFxBoltFramePtr &bolt, vec3_t org, float size1, float size2, float sizeParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							int killTime, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding effects when the system is paused
		return 0;
	}

	CLight *fx = new CLight;

	if ( fx )
	{
		fx->mBoltFrame = bolt;

		if ( bolt.frame )
		{
			orientation_t *orient = bolt.frame->GetOrientation();
			vec3_t localOrg;

			OrientationPosFromWorldPos( orient, org, localOrg );

			fx->SetOrigin1( localOrg );
		}
		else
		{
			fx->SetOrigin1( org );
		}

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Size----------------
		fx->SetSizeStart( size1 );
		fx->SetSizeEnd( size2 );

		if (( groupFlags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
		{
			fx->SetSizeParm( sizeParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_SIZE_PARM_MASK )
		{
			fx->SetSizeParm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_SIZE_LINEAR )
		{
			fx->SetSizeParm( sizeParm );
		}

		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );

		FX_AddPrimitive( (CEffect**)&fx, killTime );
	}

	return fx;
}

//-------------------------
// FX_AddOrientedParticle (0x004b19b0)
//
// A bolted oriented particle transforms only the velocity and stores it as
// both the velocity and the clamp; velGoal is dropped (original).
//-------------------------
COrientedParticle *FX_AddOrientedParticle( CFxBoltFramePtr &bolt, vec3_t org, vec3_t norm, vec3_t vel, vec3_t velGoal, vec3_t accel, bool nonUniformScale,
							float size1, float size2, float sizeParm,
							float size2_1, float size2_2, float size2Parm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							float rotation, float rotationDelta, float rotationAccel, float rotationClamp,
							vec3_t min, vec3_t max, float bounce,
							int deathID, int impactID,
							int killTime, int shader, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding effects when the system is paused
		return 0;
	}

	COrientedParticle *fx = new COrientedParticle;

	if ( fx )
	{
		fx->mBoltFrame = bolt;

		if ( bolt.frame )
		{
			orientation_t *orient = bolt.frame->GetOrientation();
			vec3_t localOrg, localNorm, localVel, localAccel;

			OrientationPosFromWorldPos( orient, org, localOrg );
			OrientationDirFromWorldDir( orient, norm, localNorm );
			OrientationDirFromWorldDir( orient, vel, localVel );
			OrientationDirFromWorldDir( orient, accel, localAccel );

			fx->SetOrigin1( localOrg );
			VectorCopy( localNorm, fx->mNormal );
			fx->SetVelocityClamp( localVel );
			fx->SetVel( localVel );
			fx->SetAccel( localAccel );
		}
		else
		{
			fx->SetOrigin1( org );
			VectorCopy( norm, fx->mNormal );
			fx->SetVel( vel );
			fx->SetVelocityClamp( velGoal );
			fx->SetAccel( accel );
		}

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Alpha----------------
		fx->SetAlphaStart( alpha1 );
		fx->SetAlphaEnd( alpha2 );

		if (( groupFlags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
		{
			fx->SetAlphaParm( alphaParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_ALPHA_PARM_MASK )
		{
			fx->SetAlphaParm( killTime * alphaParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_ALPHA_LINEAR )
		{
			fx->SetAlphaParm( alphaParm );
		}

		// Size----------------
		fx->SetSizeStart( size1 );
		fx->SetSizeEnd( size2 );

		if (( groupFlags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
		{
			fx->SetSizeParm( sizeParm * FX_WAVE_PARM_SCALE );
			if ( !nonUniformScale )
			{
				fx->SetSize2Parm( sizeParm * FX_WAVE_PARM_SCALE );
			}
		}
		else if ( groupFlags & FX_SIZE_PARM_MASK )
		{
			fx->SetSizeParm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
			if ( !nonUniformScale )
			{
				fx->SetSize2Parm( killTime * sizeParm * FX_PERCENT_SCALE + theFxHelper.mTime );
			}
		}
		else if ( groupFlags & FX_SIZE_LINEAR )
		{
			fx->SetSizeParm( sizeParm );
		}

		// Size2----------------
		if ( nonUniformScale )
		{
			fx->SetSize2Start( size2_1 );
			fx->SetSize2End( size2_2 );

			// retail compares the size2 channel with the size wave mode
			if (( groupFlags & FX_SIZE2_PARM_MASK ) == FX_SIZE_WAVE )
			{
				fx->SetSize2Parm( size2Parm * FX_WAVE_PARM_SCALE );
			}
			else if ( groupFlags & FX_SIZE2_PARM_MASK )
			{
				fx->SetSize2Parm( killTime * size2Parm * FX_PERCENT_SCALE + theFxHelper.mTime );
			}
			else if ( groupFlags & FX_SIZE2_LINEAR )
			{
				fx->SetSize2Parm( size2Parm );
			}
		}
		else
		{
			groupFlags &= ~FX_SIZE2_LERP_GROUP;
			groupFlags |= ( groupFlags & FX_SIZE_LERP_GROUP ) << FX_SIZE2_LERP_SHIFT;
			fx->SetSize2Start( size1 );
			fx->SetSize2End( size2 );
		}

		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );
		fx->SetShader( shader );
		fx->SetRotation( rotation );
		fx->SetRotationClamp( rotationClamp );
		fx->SetRotationDelta( rotationDelta );
		fx->SetRotationAccel( rotationAccel );
		fx->SetElasticity( bounce );
		fx->SetMin( min );
		fx->SetMax( max );
		fx->SetDeathFxID( deathID );
		fx->SetImpactFxID( impactID );

		FX_AddPrimitive( (CEffect**)&fx, killTime );
	}

	return fx;
}

//-------------------------
// FX_AddDecal (0x004b1e80)
//
// No incoming reference in CoDUOMP.exe and no Mac counterpart; the role name
// follows the CDecal pool, vtable and the closing CDecal::Init call.
//-------------------------
CDecal *FX_AddDecal( vec3_t *points, float (*texCoords)[2], int numPoints,
							vec3_t vel, vec3_t accel,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							vec3_t angularVelocity, float elasticity, int rotationDelay,
							int killTime, int shader, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 || !points )
	{ // disallow adding effects when the system is paused
		return 0;
	}

	CDecal *fx = new CDecal;

	if ( fx )
	{
		for ( int i = 0; i < numPoints; i++ )
		{
			VectorCopy( points[i], fx->mPoints[i] );

			// The texture-coordinate pointers give the unrolled copy's
			// bases (source +0x14, destination +0x1b0: 0x004b1f20).
			float *st = fx->mTexCoords[i];
			float *srcSt = texCoords[i];

			st[0] = srcSt[0];
			st[1] = srcSt[1];
		}

		fx->SetVel( vel );
		fx->SetAccel( accel );

		// RGB----------------
		fx->SetRGBStart( rgb1 );
		fx->SetRGBEnd( rgb2 );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( killTime * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		// Alpha----------------
		fx->SetAlphaStart( alpha1 );
		fx->SetAlphaEnd( alpha2 );

		if (( groupFlags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
		{
			fx->SetAlphaParm( alphaParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_ALPHA_PARM_MASK )
		{
			fx->SetAlphaParm( killTime * alphaParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_ALPHA_LINEAR )
		{
			fx->SetAlphaParm( alphaParm );
		}

		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );
		fx->SetShader( shader );
		fx->SetAngularVelocity( angularVelocity );
		fx->SetElasticity( elasticity );
		fx->SetRotationDelay( rotationDelay );
		fx->SetPointCount( numPoints );
		fx->Init();

		FX_AddPrimitive( (CEffect**)&fx, killTime );
	}

	return fx;
}

//-------------------------
// FX_AddFlash (0x004b2220)
//-------------------------
CFlash *FX_AddFlash( vec3_t origin, vec3_t sRGB, vec3_t eRGB, float rgbParm,
							int life, int shader, int flags, int groupFlags )
{
	if ( theFxHelper.mFrameTime < 1 )
	{ // disallow adding new effects when the system is paused
		return 0;
	}

	CFlash *fx = new CFlash;

	if ( fx )
	{
		fx->SetOrigin1( origin );

		// RGB----------------
		fx->SetRGBStart( sRGB );
		fx->SetRGBEnd( eRGB );

		if (( groupFlags & FX_RGB_PARM_MASK ) == FX_RGB_WAVE )
		{
			fx->SetRGBParm( rgbParm * FX_WAVE_PARM_SCALE );
		}
		else if ( groupFlags & FX_RGB_PARM_MASK )
		{
			fx->SetRGBParm( life * rgbParm * FX_PERCENT_SCALE + theFxHelper.mTime );
		}
		else if ( groupFlags & FX_RGB_LINEAR )
		{
			fx->SetRGBParm( rgbParm );
		}

		fx->SetShader( shader );
		fx->SetLerpFlags( groupFlags );
		fx->SetFlags( flags );
		fx->Init();

		FX_AddPrimitive( (CEffect**)&fx, life );
	}

	return fx;
}

// The FxMemPool instances this unit uses first close it in retail
// (0x004b2370..0x004b2c57).
