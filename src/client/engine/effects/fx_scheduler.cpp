// Filename:-	fx_scheduler.cpp
//
// CFxScheduler: the effect template registry and delayed spawn schedule.
// Names: same-module Mac symbols CFxScheduler::* (FxScheduler.cpp).  LTCG
// C++ in CoDUOMP.exe 0x004a6260..0x004a929d (constructor, Clean,
// RegisterEffect, ParseEffect, the PlayEffect overloads, AddScheduledEffects,
// CreateEffect), with the scheduler archive at 0x004a92e0.  The members keep
// fs:0 EH frames for their std::string temporaries; RegisterEffect and the
// string-keyed PlayEffect overloads check __security_cookie (units.mk).

#pragma warning ( disable : 4786 )	// identifier was truncated

#include "scripting/script_cpp_compat.h"
#include "../q_shared.h"
/* NOT_FROM_ORIGINAL_SOURCE: q_shared.h maps __alignof to the C++11 alignof
 * that script_cpp_compat.h maps back; VC7.1 stops that cycle at alignof, so
 * keep __alignof the compiler keyword. */
#undef __alignof

#include "fx_scheduler.h"
#include "fx_util.h"
#include "fx_helper.h"
#include "fx_runtime.h"
#include "fx_archive.h"
#include "fx_model.h"
#include "../parser/generic_parser2.h"

extern "C" {
#include "../renderer/renderer_api.h"
#include "../ui/ui_module_loader.h"
#include "../math/vector_math.h"
#include "collision/collision_trace_entry.h"
#include "filesystem/filesystem.h"
}
#include "math/q_math.h"
#include "qcommon/q_path.h"
#include "qcommon/vm_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define random()	( rand() / 32768.0f )
#define crandom()	( 2.0f * random() - 1.0f )

#define VectorSet(v, x, y, z)	((v)[0]=(x), (v)[1]=(y), (v)[2]=(z))
#define VectorCopy(a,b)			((b)[0]=(a)[0],(b)[1]=(a)[1],(b)[2]=(a)[2])
#define VectorClear(a)			((a)[0]=(a)[1]=(a)[2]=0)
#define VectorAdd(a,b,c)		((c)[0]=(a)[0]+(b)[0],(c)[1]=(a)[1]+(b)[1],(c)[2]=(a)[2]+(b)[2])
#define VectorScale(v, s, o)	((o)[0]=(v)[0]*(s),(o)[1]=(v)[1]*(s),(o)[2]=(v)[2]*(s))
#define VectorMA(v, s, b, o)	((o)[0]=(v)[0]+(b)[0]*(s),(o)[1]=(v)[1]+(b)[1]*(s),(o)[2]=(v)[2]+(b)[2]*(s))

#define M_PI				3.14159265358979323846f
#define DEG2RAD( a )		( ( (a) * M_PI ) / 180.0F )

#define FX_FILE_EXTENSION_LEN	4		// ".efx"
#define FX_MAX_FILE_LEN			65536
#define FX_MAX_TRACE_DIST		16384.0f
#define FX_WIND_SCALE			0.01f
#define FX_OPPOSITE_ACCEL_EPSILON	0.0000001f
#define FX_DEBUG_PLUME_TIME		3000
#define FX_MAX_ARCHIVED_NAME	256

#define FX_ERROR_EFFECT			"fx/error.efx"

extern "C" const vec4_t colorYellow;	// renderer_debug.c

// Primitive playback counters (0x0389fe84, 0x0389fe88).
// Explicit zero: region 2 0x0389fe84/0x0389fe88 in declaration order.
int fxPrimitivesPlayed = 0;
int fxPrimitivesSpawned = 0;

/* The scheduler's pools, constructed before it (initializers 0x00585170,
 * 0x005851a0, then theFxScheduler 0x005851d0; Mac __sinit_/FxScheduler_cpp
 * builds them in the same order). */
FxMemPool<CPrimitiveTemplate> fxPrimitiveTemplateAllocator;	// 0x0389ffe8
FxMemPool<SScheduledEffect> fxScheduledEffectAllocator;		// 0x0389fff0

CFxScheduler theFxScheduler;

// AxisTransformVector opens FxScheduler.cpp's own bodies (0x004a6170).
/* Source: CoDUOMP.exe 0x004a6170..0x004a61c2.
 * Name and signature: exact same-module Mac symbol
 * AxisTransformVector__FPA3_CffffPf = AxisTransformVector(float const (*)[3], float, float, float, float *): a C++
 * function (CodeWarrior mangles only C++ linkage) in FxScheduler.cpp's span (Mac 0x19740, after
 * ReportPlayEffectError), not an extern "C" helper. The Windows build carries axis in EAX and
 * transformed in ECX. */
void AxisTransformVector(const axis_t axis, float x, float y, float z,
                         vec3_t transformed)
{
    /* Flat sums: c2 rank-sorts each lane, so the order
     * follows the operand temporaries of each inlined copy (retail's per-site
     * lane orders in CFxScheduler::CreateEffect, 0x004a78b3..0x004a83be); the
     * retained copy at 0x004a6170 sorts to y, z, x / x, y, z.  Grouping
     * parentheses are kept as nodes and would fix one order at every site. */
    transformed[0] = x * axis[0][0] + y * axis[1][0] + z * axis[2][0];
    transformed[1] = x * axis[0][1] + y * axis[1][1] + z * axis[2][1];
    transformed[2] = x * axis[0][2] + y * axis[1][2] + z * axis[2][2];
}


//------------------------------------------------------
// CMediaHandles::operator=
//	0x004a61d0 (FxScheduler.cpp, between AxisTransformVector and the
//	scheduler constructor): the destination list is emptied (_Tidy), then every handle
//	is pushed back in order.
//------------------------------------------------------
void CMediaHandles::operator=( const CMediaHandles &that )
{
	mMediaList.clear();

	for ( int i = 0; i < that.mMediaList.size(); i++ )
	{
		mMediaList.push_back( that.mMediaList[i] );
	}
}

//-----------------------------------------------------------
CFxScheduler::CFxScheduler()
{
	memset( &mEffectTemplates, 0, sizeof( mEffectTemplates ));
}

//-----------------------------------------------------------
// SEffectTemplate::operator=
//	0x004a62f0: deep copy into a reserved slot, every primitive cloned and
//	marked as a copy.
//-----------------------------------------------------------
void SEffectTemplate::operator=( const SEffectTemplate &that )
{
	mCopy = true;

	strcpy( mEffectName, that.mEffectName );

	mPrimitiveCount = that.mPrimitiveCount;

	for ( int i = 0; i < mPrimitiveCount; i++ )
	{
		mPrimitives[i] = new CPrimitiveTemplate;
		*(mPrimitives[i]) = *(that.mPrimitives[i]);
		// Mark use as a copy so that we know that we should be chucked when used up
		mPrimitives[i]->mCopy = true;
	}
}

//-----------------------------------------------------------
// Clean
//	Every scheduled spawn is released; the templates (all but
//	idToPreserve) and their name map only on request.
//-----------------------------------------------------------
void CFxScheduler::Clean( bool bRemoveTemplates, int idToPreserve )
{
	int i, j;
	TScheduledEffect::iterator itr, next;

	// Ditch any scheduled effects
	itr = mFxSchedule.begin();

	while ( itr != mFxSchedule.end() )
	{
		next = itr;
		next++;

		delete *itr;
		mFxSchedule.erase( itr );

		itr = next;
	}

	if ( bRemoveTemplates )
	{
		// Ditch any effect templates
		for ( i = 1; i < FX_MAX_EFFECTS; i++ )
		{
			if ( i == idToPreserve )
			{
				continue;
			}

			if ( mEffectTemplates[i].mInUse )
			{
				// Ditch the primitives
				for ( j = 0; j < mEffectTemplates[i].mPrimitiveCount; j++ )
				{
					delete mEffectTemplates[i].mPrimitives[j];
				}
			}

			mEffectTemplates[i].mInUse = false;
		}

		if ( idToPreserve == 0 )
		{
			mEffectIDs.clear();
		}
		else
		{
			// Clear the effect names, but first get the name of the effect to preserve,
			// and restore it after clearing.
			string str;
			TEffectID::iterator iter;

			for ( iter = mEffectIDs.begin(); iter != mEffectIDs.end(); ++iter )
			{
				if ( (*iter).second == idToPreserve )
				{
					str = (*iter).first;
					break;
				}
			}

			mEffectIDs.clear();

			mEffectIDs[str] = idToPreserve;
		}
	}
}

//-----------------------------------------------------------
// RegisterEffect
//	Loads and parses an .efx file once; the extension-stripped name keys
//	the id map.  A file named by the caller (bHasCorrectPath) is opened as
//	given and keyed by its base name; otherwise the lowercased name is
//	looked up under its default path.
//-----------------------------------------------------------
int CFxScheduler::RegisterEffect( const char *file, bool bHasCorrectPath )
{
	char sfile[MAX_QPATH];

	// Get an extension stripped version of the file
	if ( bHasCorrectPath )
	{
		const char *last = file, *p = file;

		while ( *p != '\0' )
		{
			if (( *p == '/' ) || ( *p == '\\' ))
			{
				last = p + 1;
			}

			p++;
		}

		Com_StripExtension( last, sfile );
	}
	else
	{
		Com_StripExtension( file, sfile );
		strlwr( sfile );
	}

	// see if the specified file is already registered.  If it is, just return the id of that file
	TEffectID::iterator itr;

	itr = mEffectIDs.find( sfile );

	if ( itr != mEffectIDs.end() )
	{
		return (*itr).second;
	}

	CGenericParser2	parser;
	int				len = 0;
	int				fh;
	char			data[FX_MAX_FILE_LEN];
	char			temp[MAX_QPATH];
	const char		*pfile;
	char			*bufParse = 0;

	if ( bHasCorrectPath )
	{
		pfile = file;
	}
	else
	{
		if ( (int)strlen( sfile ) + FX_FILE_EXTENSION_LEN >= MAX_QPATH )
		{
			theFxHelper.Print( "^1Effect file load failed: %s: path name is to long\n", sfile );
			return 0;
		}

		// Add on our extension
		sprintf( temp, "%s.efx", sfile );
		pfile = temp;
	}

	len = theFxHelper.OpenFile( pfile, &fh, FS_READ );

	if ( len <= 0 )
	{
		theFxHelper.Print( "^1Effect file load failed: %s: file not found\n", pfile );
		return 0;
	}

	// If we'll overflow our buffer, bail out--not a particularly elegant solution
	if ( len >= sizeof( data ) - 1 )
	{
		theFxHelper.Print( "^1Effect file load failed: %s: file too large\n", pfile );
		theFxHelper.CloseFile( fh );
		return 0;
	}

	// Get the goods and ensure Null termination
	theFxHelper.ReadFile( data, len, fh );
	data[len] = '\0';
	bufParse = data;

	// Let the generic parser process the whole file
	parser.Parse( &bufParse );

	theFxHelper.CloseFile( fh );

	// Lets convert the effect file into something that we can work with
	return ParseEffect( sfile, parser.GetBaseParseGroup() );
}

//-----------------------------------------------------------
// ParseEffect
//	Every primitive group of the file becomes one CPrimitiveTemplate.
//-----------------------------------------------------------
int CFxScheduler::ParseEffect( const char *file, CGPGroup *base )
{
	CGPGroup			*primitiveGroup;
	CPrimitiveTemplate	*prim;
	const char			*grpName;
	SEffectTemplate		*effect = 0;
	EPrimType			type;
	int					handle;

	effect = GetNewEffectTemplate( &handle, file );

	if ( !handle || !effect )
	{
		// failure
		return 0;
	}

	primitiveGroup = base->GetSubGroups();

	while ( primitiveGroup )
	{
		grpName = primitiveGroup->GetName();

		// Huge stricmp lists suxor
		if ( !stricmp( grpName, "particle" ))
		{
			type = Particle;
		}
		else if ( !stricmp( grpName, "line" ))
		{
			type = Line;
		}
		else if ( !stricmp( grpName, "tail" ))
		{
			type = Tail;
		}
		else if ( !stricmp( grpName, "sound" ))
		{
			type = Sound;
		}
		else if ( !stricmp( grpName, "cylinder" ))
		{
			type = Cylinder;
		}
		else if ( !stricmp( grpName, "electricity" ))
		{
			type = Electricity;
		}
		else if ( !stricmp( grpName, "emitter" ))
		{
			type = Emitter;
		}
		else if ( !stricmp( grpName, "decal" ))
		{
			type = Decal;
		}
		else if ( !stricmp( grpName, "orientedparticle" ))
		{
			type = OrientedParticle;
		}
		else if ( !stricmp( grpName, "fxrunner" ))
		{
			type = FxRunner;
		}
		else if ( !stricmp( grpName, "light" ))
		{
			type = Light;
		}
		else if ( !stricmp( grpName, "cameraShake" ))
		{
			type = CameraShake;
		}
		else if ( !stricmp( grpName, "flash" ))
		{
			type = ScreenFlash;
		}
		else
		{
			type = None;
		}

		if ( type != None )
		{
			prim = new CPrimitiveTemplate;

			prim->mType = type;
			prim->ParsePrimitive( primitiveGroup );

			// Add our primitive template to the effect list
			AddPrimitiveToEffect( effect, prim );
		}

		primitiveGroup = (CGPGroup *)primitiveGroup->GetNext();
	}

	return handle;
}

//-----------------------------------------------------------
// AddPrimitiveToEffect (0x004a6b50, inlined into ParseEffect)
//-----------------------------------------------------------
void CFxScheduler::AddPrimitiveToEffect( SEffectTemplate *fx, CPrimitiveTemplate *prim )
{
	int ct = fx->mPrimitiveCount;

	if ( ct >= FX_MAX_EFFECT_COMPONENTS )
	{
		theFxHelper.Print( "^1FxScheduler:  Error--too many primitives in an effect\n" );
	}
	else
	{
		fx->mPrimitives[ct] = prim;
		fx->mPrimitiveCount++;
	}
}

//-----------------------------------------------------------
// GetNewEffectTemplate
//	Effect id zero is never handed out.
//-----------------------------------------------------------
SEffectTemplate *CFxScheduler::GetNewEffectTemplate( int *id, const char *file )
{
	SEffectTemplate *effect;

	// wanted zero to be a bogus effect ID, so we just skip it.
	for ( int i = 1; i < FX_MAX_EFFECTS; i++ )
	{
		effect = &mEffectTemplates[i];

		if ( !effect->mInUse )
		{
			*id = i;
			memset( effect, 0, sizeof( SEffectTemplate ));

			// If we are a copy, we really won't have a name that we care about saving for later
			if ( file )
			{
				mEffectIDs[file] = i;
				strcpy( effect->mEffectName, file );
			}

			effect->mInUse = true;
			return effect;
		}
	}

	theFxHelper.Print( "^1FxScheduler:  Error--reached max effects\n" );
	*id = 0;
	return 0;
}

//-----------------------------------------------------------
// GetEffectCopy (0x004a6c90): looks the name up (inserting it), then
// copies by id.
//-----------------------------------------------------------
SEffectTemplate *CFxScheduler::GetEffectCopy( const char *file, int *newHandle )
{
	return ( GetEffectCopy( mEffectIDs[file], newHandle ) );
}

//-----------------------------------------------------------
// GetEffectCopy (0x004a6d30)
//-----------------------------------------------------------
SEffectTemplate *CFxScheduler::GetEffectCopy( int fxHandle, int *newHandle )
{
	if ( fxHandle < 1 || fxHandle >= FX_MAX_EFFECTS || !mEffectTemplates[fxHandle].mInUse )
	{
		// Didn't even request a valid effect to copy!!!
		theFxHelper.Print( "^1FxScheduler: Bad effect file copy request\n" );

		*newHandle = 0;
		return 0;
	}

	// Copies shouldn't have names, otherwise they could trash our stl map used for getting ID from name
	SEffectTemplate *copy = GetNewEffectTemplate( newHandle, NULL );

	if ( copy && *newHandle )
	{
		// do the effect copy and mark us as what we are
		*copy = mEffectTemplates[fxHandle];
		copy->mCopy = true;

		// the user had better hold onto this handle if they ever hope to use it again
		return copy;
	}

	// No space left to return an effect
	*newHandle = 0;
	return 0;
}

//-----------------------------------------------------------
// GetPrimitiveCopy (0x004a6db0)
//-----------------------------------------------------------
CPrimitiveTemplate *CFxScheduler::GetPrimitiveCopy( SEffectTemplate *effectCopy, const char *componentName )
{
	if ( !effectCopy || !effectCopy->mInUse )
	{
		return NULL;
	}

	for ( int i = 0; i < effectCopy->mPrimitiveCount; i++ )
	{
		if ( !stricmp( effectCopy->mPrimitives[i]->mName, componentName ))
		{
			// we found a match, so return it
			return effectCopy->mPrimitives[i];
		}
	}

	// bah, no good.
	return NULL;
}

//-----------------------------------------------------------
// ReportPlayEffectError (Mac ReportPlayEffectError__Fi; out-of-line copy
// 0x004a6e10, inlined into PlayEffect).
//-----------------------------------------------------------
void ReportPlayEffectError( int id )
{
	theFxHelper.Print( "^3CFxScheduler::PlayEffect called with invalid effect ID: %i\n", id );
}

//-----------------------------------------------------------
// PlayEffect (0x004a6e20): an unbolted effect along the default basis.
//-----------------------------------------------------------
void CFxScheduler::PlayEffect( int id, const vec3_t origin )
{
	vec3_t	axis[3];

	VectorSet( axis[0], 0, 0, 1 );
	VectorSet( axis[1], 1, 0, 0 );
	VectorSet( axis[2], 0, 1, 0 );

	PlayEffect( id, origin, axis, NULL );
}

//-----------------------------------------------------------
// PlayEffect (0x004a6e90): an unbolted effect along a forward direction.
//-----------------------------------------------------------
void CFxScheduler::PlayEffect( int id, const vec3_t origin, const vec3_t forward )
{
	vec3_t	axis[3];

	// Take the forward vector and create two arbitrary but perpendicular vectors
	VectorCopy( forward, axis[0] );
	MakeNormalVectors( forward, axis[1], axis[2] );

	PlayEffect( id, origin, axis, NULL );
}

//-----------------------------------------------------------
// PlayEffect (0x004a6ee0): by name; the name is extension-stripped (not
// lowercased) and looked up with the map's subscript, which inserts it.
//-----------------------------------------------------------
void CFxScheduler::PlayEffect( const char *file, const vec3_t origin, const vec3_t axis[3], const sfx_bolt_info_t *boltInfo )
{
	char	sfile[MAX_QPATH];

	// Get an extenstion stripped version of the file
	Com_StripExtension( file, sfile );

	PlayEffect( mEffectIDs[sfile], origin, axis, boltInfo );
}

//-----------------------------------------------------------
// PlayEffect (0x004a6fc0)
//	Spawns each primitive count times: at once when its delay is under one
//	millisecond, otherwise onto the schedule.  An invalid id plays
//	fx/error.efx instead.
//-----------------------------------------------------------
void CFxScheduler::PlayEffect( int id, const vec3_t origin, const vec3_t axis[3], const sfx_bolt_info_t *boltInfo )
{
	SEffectTemplate			*fx;
	CPrimitiveTemplate		*prim;
	int						i = 0;
	int						count = 0, delay = 0;
	float					factor = 0.0f;	// retail stores the 0 at entry (0x004a6fce)
	int						total;
	orientation_t			orient;

	if ( id < 1 || id >= FX_MAX_EFFECTS || !mEffectTemplates[id].mInUse )
	{
		theFxHelper.SetIgnorePrecacheErrors( true );
		id = theFxScheduler.RegisterEffect( FX_ERROR_EFFECT );
		theFxHelper.SetIgnorePrecacheErrors( false );

		if ( !id )
		{
			ReportPlayEffectError( id );
			return;
		}
	}

	// Don't bother scheduling the effect if the system is currently frozen
	if ( fx_freeze->integer || !fx_enable->integer )
	{
		return;
	}

	if ( boltInfo && boltInfo->entityNum >= 0 )
	{
		if ( !FX_GetBoneOrientation( boltInfo, &orient ))
		{
			return;
		}
	}
	else
	{
		if ( origin )
		{
			VectorCopy( origin, orient.origin );
		}
		else
		{
			VectorClear( orient.origin );
		}

		AxisCopy( axis, orient.axis );
	}

	// Get the effect.
	fx = &mEffectTemplates[id];
	total = 0;

	// Loop through the primitives and schedule each bit
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
		fxPrimitivesPlayed++;

		prim = fx->mPrimitives[i];

		if ( prim->mCullRange )
		{
			float range = (float)prim->mCullRange * fx_cullscale->value + (float)fx_cullbias->integer;

			if ( VectorDistanceSquared( origin, theFxHelper.mViewOrigin ) > range * range )
			{
				continue;
			}
		}

		count = prim->mSpawnCount.GetRoundedVal();

		if ( prim->mCopy )
		{
			// If we are a copy, we need to store a "how many references count" so that we
			//	can keep the primitive template around for the correct amount of time.
			prim->mRefCount = count;
		}

		if ( prim->mSpawnFlags & FX_EVEN_DISTRIBUTION )
		{
			factor = fabs( prim->mSpawnDelay.GetMax() - prim->mSpawnDelay.GetMin() ) / (float)count;
		}

		total += count;

		// Schedule the random number of bits
		for ( int t = 0; t < count; t++ )
		{
			fxPrimitivesSpawned++;

			if ( prim->mSpawnFlags & FX_EVEN_DISTRIBUTION )
			{
				delay = t * factor + prim->mSpawnDelay.GetMin();
			}
			else
			{
				delay = prim->mSpawnDelay.GetVal();
			}

			// if the delay is so small, we may as well just create this bit right now
			if ( delay < 1 )
			{
				CreateEffect( prim, boltInfo, orient.origin, orient.axis, -delay );
			}
			else
			{
				// We have to create a new scheduled effect so that we can create it at a later point
				//	you should avoid this because it's much more expensive
				sfx_scheduled_effect_t *sfx = new sfx_scheduled_effect_t;

				if ( sfx )
				{
					sfx->scheduledTime = theFxHelper.mTime + delay;
					sfx->effectId = id;
					sfx->primitiveIndex = i;

					if ( boltInfo )
					{
						sfx->boltInfo = *boltInfo;
					}
					else
					{
						// entityNum is stored first (0x004a72cb)
						sfx->boltInfo.boneIndex = sfx->boltInfo.entityNum = -1;
					}

					if ( !boltInfo || boltInfo->entityNum < 0 )
					{
						if ( origin )
						{
							VectorCopy( origin, sfx->origin );
						}
						else
						{
							VectorClear( sfx->origin );
						}

						AxisCopy( axis, sfx->axis );
					}
					else if ( boltInfo->boneIndex < 0 )
					{
						AxisCopy( axis, sfx->axis );
					}

					mFxSchedule.push_front( sfx );
				}
			}
		}
	}

	if ( total && fx_count->integer )
	{
		re.AddPlume( orient.origin, total, colorYellow, FX_DEBUG_PLUME_TIME );
	}

	// We track effect templates and primitive templates separately.
	if ( fx->mCopy )
	{
		// We don't use dynamic effects anymore, but if we did, this would free the template
		fx->mInUse = false;
	}
}

//-----------------------------------------------------------
// PlayEffect (0x004a7400): by name, default basis.
//-----------------------------------------------------------
void CFxScheduler::PlayEffect( const char *file, const vec3_t origin )
{
	char	sfile[MAX_QPATH];

	// Get an extenstion stripped version of the file
	Com_StripExtension( file, sfile );

	PlayEffect( mEffectIDs[sfile], origin );
}

//-----------------------------------------------------------
// PlayEffect (0x004a74d0): by name, along a forward direction.
//-----------------------------------------------------------
void CFxScheduler::PlayEffect( const char *file, const vec3_t origin, const vec3_t forward )
{
	char	sfile[MAX_QPATH];

	// Get an extenstion stripped version of the file
	Com_StripExtension( file, sfile );

	PlayEffect( mEffectIDs[sfile], origin, forward );
}

//-----------------------------------------------------------
// FreeEntityEffects (0x004a75f0): drops the spawns bolted to an entity.
//-----------------------------------------------------------
void CFxScheduler::FreeEntityEffects( int entityNum )
{
	TScheduledEffect::iterator itr, next;

	for ( itr = mFxSchedule.begin(); itr != mFxSchedule.end(); itr = next )
	{
		next = itr;
		next++;

		if ( (*itr)->boltInfo.entityNum == entityNum )
		{
			delete *itr;
			mFxSchedule.erase( itr );
		}
	}
}

//-----------------------------------------------------------
// AddScheduledEffects (0x004a7660)
//	Every due spawn is created, then the active effects are run.
//-----------------------------------------------------------
void CFxScheduler::AddScheduledEffects( void )
{
	TScheduledEffect::iterator	itr, next;
	CPrimitiveTemplate			*prim;
	orientation_t				orient;

	if ( !fx_enable->integer )
	{
		return;
	}

	for ( itr = mFxSchedule.begin(); itr != mFxSchedule.end(); itr = next )
	{
		next = itr;
		next++;

		if ( *(*itr) <= theFxHelper.mTime )
		{
			prim = mEffectTemplates[(*itr)->effectId].mPrimitives[(*itr)->primitiveIndex];

			if ( (*itr)->boltInfo.entityNum >= 0 )
			{
				if ( FX_GetBoneOrientation( &(*itr)->boltInfo, &orient ))
				{
					CreateEffect( prim, &(*itr)->boltInfo, orient.origin, orient.axis, theFxHelper.mTime - (*itr)->scheduledTime );
				}
				else
				{
					theFxHelper.Print( "^3Effect play failed: %s: Could not get bone orientation\n", mEffectTemplates[(*itr)->effectId].mEffectName );
				}
			}
			else
			{
				CreateEffect( prim, &(*itr)->boltInfo, (*itr)->origin, (*itr)->axis, theFxHelper.mTime - (*itr)->scheduledTime );
			}

			// Get 'em out of there.
			delete *itr;
			mFxSchedule.erase( itr );
		}
	}

	// Add all active effects into the scene
	FX_Add();
}

//-----------------------------------------------------------
// CreateEffect (0x004a7770)
//	Samples one primitive's template ranges and hands the results to its
//	FxUtil factory.  CFxRange::GetVal is called out of line throughout.
//-----------------------------------------------------------
void CFxScheduler::CreateEffect( CPrimitiveTemplate *fx, const sfx_bolt_info_t *boltInfo, const vec3_t origin, const vec3_t axis[3], int delay )
{
	vec3_t	org, org2, temp,
				vel, velGoal, accel,
				sRGB, eRGB,
				ang, angDelta, ax[3];
	trace_t	tr;
	// Initialised at entry as Mac CreateEffect stores rotation's 0.0f
	// (0x15ac0+0x44); the initialisers give these locals their front-end
	// numbers ahead of ax's cylinder-arm elements, which orders the lanes of
	// the inlined AxisTransformVector copies (0x004a7f8d, 0x004a81d4,
	// 0x004a83e5).  Every one is reassigned before its first read.
	float	rotation = 0.0f, rotationDelta = 0.0f, rotationAccel = 0.0f, rotationClamp = 0.0f;
	// The destructible C++ bolt local gives retail's fs:0 frame (0x004a7770,
	// state 0 at 0x004a779c) and with it the plain thiscall ABI.
	CFxBoltFramePtr			bolt;

	// We may modify the axis, so make a work copy
	AxisCopy( axis, ax );

	if ( fx->mSpawnFlags & FX_RAND_ROT_AROUND_FWD )
	{
		RotatePointAroundVector( ax[1], ax[0], axis[1], random() * 360.0f );
		CrossProduct( ax[0], ax[1], ax[2] );
	}

	// Origin calculations
	//-------------------------------------
	if ( fx->mSpawnFlags & FX_CHEAP_ORG_CALC )
	{ // let's take the easy way out
		VectorSet( org, fx->mOrigin1X.GetVal(), fx->mOrigin1Y.GetVal(), fx->mOrigin1Z.GetVal() );
	}
	else
	{ // time for some extra work
		AxisTransformVector( ax, fx->mOrigin1X.GetVal(), fx->mOrigin1Y.GetVal(), fx->mOrigin1Z.GetVal(), org );
	}

	// We always add our calculated offset to the passed in origin...
	VectorAdd( org, origin, org );

	// Now, we may need to calc a point on a sphere/ellipsoid/cylinder/disk and add that to it
	//----------------------------------------------------------------
	if ( fx->mSpawnFlags & FX_ORG_ON_SPHERE )
	{
		float	x, y, sx, cx, sy, cy;
		float	width, height;

		x = DEG2RAD( random() * 360.0f );
		BG_SinCos( x, &sx, &cx );
		y = DEG2RAD( random() * 180.0f );
		BG_SinCos( y, &sy, &cy );

		width = fx->mRadius.GetVal();
		height = fx->mHeight.GetVal();

		// calculate point on ellipse
		// The shared width * sy is a compiler temporary that takes sy's home
		// (0x004a7a69); sy itself keeps few references, so the packer places
		// sx's group first as retail does.
		VectorSet( temp, width * sy * sx, width * sy * cx, height * cy );
		VectorAdd( org, temp, org );

		if ( fx->mSpawnFlags & FX_AXIS_FROM_SPHERE )
		{
			// well, we will now override the axis at the users request
			VectorNormalize2( temp, ax[0] );
			MakeNormalVectors( ax[0], ax[1], ax[2] );
		}
	}
	else if ( fx->mSpawnFlags & FX_ORG_ON_CYLINDER )
	{
		vec3_t	pt;
		float	height;
		// Height offset and radius as one 8-byte object: retail's frame holds
		// them at [esp+0x20]/[esp+0x24] in one packed slot (0x004a7b3a,
		// 0x004a7b43); an aggregate of two floats reproduces that slot.
		vec2_t	cyl;

		// set up our point, then rotate around the current direction to.  Make unrotated cylinder centered a ,0,0
		height = fx->mHeight.GetVal();
		cyl[0] = crandom() * height * 0.5f;
		// 0x004a7b3e: one radius sample scales all three lanes.
		cyl[1] = fx->mRadius.GetVal();
		VectorScale( ax[1], cyl[1], pt );
		VectorMA( pt, cyl[0], ax[0], pt );
		RotatePointAroundVector( temp, ax[0], pt, random() * 360.0f );

		VectorAdd( org, temp, org );

		if ( fx->mSpawnFlags & FX_AXIS_FROM_SPHERE )
		{
			vec3_t up = { 0, 0, 1 };

			// well, we will now override the axis at the users request
			VectorNormalize2( temp, ax[0] );

			if ( ax[0][2] == 1.0f )
			{
				// readjust up
				VectorSet( up, 0, 1, 0 );
			}

			CrossProduct( up, ax[0], ax[1] );
			CrossProduct( ax[0], ax[1], ax[2] );
		}
	}

	// Get velocity and acceleration
	//-------------------------------------
	if ( fx->mType == Particle || fx->mType == OrientedParticle || fx->mType == Tail || fx->mType == Emitter )
	{
		vec3_t	clamp;

		VectorSet( clamp, fx->mVelClampX.GetVal(), fx->mVelClampY.GetVal(), fx->mVelClampZ.GetVal() );

		if ( !( fx->mFlags & FX_CLAMP_VELOCITY_X ))
		{
			clamp[0] = 0;
		}
		if ( !( fx->mFlags & FX_CLAMP_VELOCITY_Y ))
		{
			clamp[1] = 0;
		}
		if ( !( fx->mFlags & FX_CLAMP_VELOCITY_Z ))
		{
			clamp[2] = 0;
		}

		if ( fx->mSpawnFlags & FX_VEL_IS_ABSOLUTE )
		{
			VectorSet( vel, fx->mVelX.GetVal(), fx->mVelY.GetVal(), fx->mVelZ.GetVal() );
			VectorCopy( clamp, velGoal );
		}
		else
		{ // bah, do some extra work to coerce it
			AxisTransformVector( ax, fx->mVelX.GetVal(), fx->mVelY.GetVal(), fx->mVelZ.GetVal(), vel );
			AxisTransformVector( ax, clamp[0], clamp[1], clamp[2], velGoal );
		}

		if ( fx->mSpawnFlags & FX_AFFECTED_BY_WIND )
		{
			float windScale = fx->mWindModifier.GetVal() * FX_WIND_SCALE;

			VectorMA( vel, windScale, theFxHelper.mWind, vel );
		}

		// Acceleration
		if ( fx->mSpawnFlags & FX_ACCEL_IS_ABSOLUTE )
		{
			VectorSet( accel, fx->mAccelX.GetVal(), fx->mAccelY.GetVal(), fx->mAccelZ.GetVal() );
		}
		else
		{
			AxisTransformVector( ax, fx->mAccelX.GetVal(), fx->mAccelY.GetVal(), fx->mAccelZ.GetVal(), accel );
		}

		if ( fx->mSpawnFlags & FX_OPPOSITE_ACCEL )
		{
			for ( int i = 0; i < 3; i++ )
			{
				if ( vel[i] * accel[i] > FX_OPPOSITE_ACCEL_EPSILON )
				{
					accel[i] *= -1.0f;
				}
			}
		}

		// Gravity is completely decoupled from acceleration since it is __always__ absolute
		// NOTE: I only effect Z ( up/down in the Quake world )
		accel[2] += fx->mGravity.GetVal();

		// There may be a lag between when the should be created and when it actually gets created.
		//	Since we know what the delay is, we can attempt to compensate for it.
		if ( delay > 0 )
		{
			float	ftime = delay * 0.001f;
			float	time2 = ftime * ftime * 0.5f;

			VectorMA( vel, ftime, accel, vel );

			// time2 + ftime is a hoisted loop invariant (stored at 0x004a80df);
			// time2 itself keeps two references and packs with x as retail.
			for ( int i = 0; i < 3; i++ )
			{
				org[i] += vel[i] * ( time2 + ftime );
			}
		}
	}

	// Line type primitives work with an origin2, so do the extra work for them
	//--------------------------------------------------------------------------
	if ( fx->mType == Line || fx->mType == Electricity )
	{
		// We may have to do a trace to find our endpoint
		if ( fx->mSpawnFlags & FX_ORG2_FROM_TRACE )
		{
			VectorMA( org, FX_MAX_TRACE_DIST, ax[0], temp );

			if ( fx->mSpawnFlags & FX_ORG2_IS_OFFSET )
			{ // add a random flair to the endpoint...note: org2 will have to be pretty large to affect this much
				// we also do this pre-trace as opposed to post trace since we may have to render an impact effect
				//	and we will want the normal at the exact endpos...
				if ( fx->mSpawnFlags & FX_CHEAP_ORG2_CALC )
				{
					VectorSet( org2, fx->mOrigin2X.GetVal(), fx->mOrigin2Y.GetVal(), fx->mOrigin2Z.GetVal() );
					VectorAdd( temp, org2, temp );
				}
				else
				{ // I can only imagine a few cases where you might want to do this...
					vec3_t	offset;

					AxisTransformVector( ax, fx->mOrigin2X.GetVal(), fx->mOrigin2Y.GetVal(), fx->mOrigin2Z.GetVal(), offset );
					VectorAdd( temp, offset, temp );
				}
			}

			theFxHelper.Trace( &tr, org, NULL, NULL, temp, -1, CONTENTS_SOLID );

			VectorCopy( tr.endpos, org2 );

			if ( fx->mSpawnFlags & FX_TRACE_IMPACT_FX )
			{
				PlayEffect( fx->mImpactFxHandles.GetHandle(), org2, tr.normal );
			}
		}
		else
		{
			if ( fx->mSpawnFlags & FX_CHEAP_ORG2_CALC )
			{
				VectorSet( org2, fx->mOrigin2X.GetVal(), fx->mOrigin2Y.GetVal(), fx->mOrigin2Z.GetVal() );
			}
			else
			{
				AxisTransformVector( ax, fx->mOrigin2X.GetVal(), fx->mOrigin2Y.GetVal(), fx->mOrigin2Z.GetVal(), org2 );
			}

			VectorAdd( org2, origin, org2 );
		}
	} // end special org2 code

	// Handle RGB color
	//------------------------------
	if ( fx->mType != Sound && fx->mType != FxRunner && fx->mType != CameraShake )
	{
		if ( fx->mSpawnFlags & FX_RGB_COMPONENT_INTERP )
		{
			float perc = random();

			VectorSet( sRGB, fx->mRedStart.GetVal( perc ), fx->mGreenStart.GetVal( perc ), fx->mBlueStart.GetVal( perc ) );
			VectorSet( eRGB, fx->mRedEnd.GetVal( perc ), fx->mGreenEnd.GetVal( perc ), fx->mBlueEnd.GetVal( perc ) );
		}
		else
		{
			VectorSet( sRGB, fx->mRedStart.GetVal(), fx->mGreenStart.GetVal(), fx->mBlueStart.GetVal() );
			VectorSet( eRGB, fx->mRedEnd.GetVal(), fx->mGreenEnd.GetVal(), fx->mBlueEnd.GetVal() );
		}
	}

	// A relative primitive follows its bolt.
	if (( fx->mFlags & FX_RELATIVE ) && boltInfo && boltInfo->entityNum >= 0 )
	{
		bolt = CFxBoltFrame::Acquire( boltInfo );

		if ( !bolt.frame || !bolt.frame->GetOrientation())
		{
			return;
		}
	}

	rotation = fx->mRotation.GetVal();
	rotationDelta = fx->mRotationDelta.GetVal();
	rotationAccel = fx->mRotationAccel.GetVal();
	rotationClamp = fx->mRotationClamp.GetVal();

	if (( fx->mSpawnFlags & FX_OPPOSITE_ROTATION ) && rotationAccel * rotationDelta > 0.0f )
	{
		rotationAccel *= -1.0f;
	}

	if ( fx->mFlags & FX_CLAMP_ROTATION )
	{
		if ( rotationDelta > rotationClamp && rotationAccel > 0.0f )
		{
			rotationDelta = rotationClamp;
			rotationAccel = 0.0f;
		}
		else if ( rotationDelta < rotationClamp && rotationAccel < 0.0f )
		{
			rotationDelta = rotationClamp;
			rotationAccel = 0.0f;
		}
	}

	// Now create the appropriate effect entity
	//------------------------
	switch( fx->mType )
	{
	//---------
	case Particle:
	//---------

		FX_AddParticle( bolt, org, vel, velGoal, accel, fx->mNonUniformScale,
						fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
						fx->mSize2Start.GetVal(), fx->mSize2End.GetVal(), fx->mSize2Parm.GetVal(),
						fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
						sRGB, eRGB, fx->mRGBParm.GetVal(),
						rotation, rotationDelta, rotationAccel, rotationClamp,
						fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
						fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
						fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mFlags, fx->mGroupFlags );
		break;

	//---------
	case Line:
	//---------

		FX_AddLine( bolt, org, org2,
						fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
						fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
						sRGB, eRGB, fx->mRGBParm.GetVal(),
						fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mFlags, fx->mGroupFlags );
		break;

	//---------
	case Tail:
	//---------

		FX_AddTail( bolt, org, vel, velGoal, accel,
						fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
						fx->mLengthStart.GetVal(), fx->mLengthEnd.GetVal(), fx->mLengthParm.GetVal(),
						fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
						sRGB, eRGB, fx->mRGBParm.GetVal(),
						fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
						fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
						fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mFlags, fx->mGroupFlags );
		break;

	//----------------
	case Electricity:
	//----------------

		FX_AddElectricity( bolt, org, org2,
						fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
						fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
						sRGB, eRGB, fx->mRGBParm.GetVal(),
						fx->mElasticity.GetVal(), fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mFlags, fx->mGroupFlags );
		break;

	//---------
	case Cylinder:
	//---------

		FX_AddCylinder( bolt, org, ax[0],
						fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
						fx->mSize2Start.GetVal(), fx->mSize2End.GetVal(), fx->mSize2Parm.GetVal(),
						fx->mLengthStart.GetVal(), fx->mLengthEnd.GetVal(), fx->mLengthParm.GetVal(),
						fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
						sRGB, eRGB, fx->mRGBParm.GetVal(),
						fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mFlags, fx->mGroupFlags );
		break;

	//---------
	case Emitter:
	//---------

		// for chunk angles, you don't really need much control over the end result...you just want variation..
		VectorSet( ang, fx->mAngle1.GetVal(), fx->mAngle2.GetVal(), fx->mAngle3.GetVal() );

		vectoangles( ax[0], temp );
		VectorAdd( ang, temp, ang );

		// The angle deltas go to their own vector (Mac 0x1b8e4..0x1b91c stores
		// them apart from temp); retail then rebuilds the argument address
		// (0x004a8d3a) instead of reusing vectoangles' output register.
		VectorSet( angDelta, fx->mAngle1Delta.GetVal(), fx->mAngle2Delta.GetVal(), fx->mAngle3Delta.GetVal() );

		FX_AddEmitter( bolt, org, vel, velGoal, accel,
						fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
						fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
						sRGB, eRGB, fx->mRGBParm.GetVal(),
						ang, angDelta,
						fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
						fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(), fx->mEmitterFxHandles.GetHandle(),
						fx->mDensity.GetVal(), fx->mVariance.GetVal(),
						// CFxModel::DObjForHandle (Mac 0x1b948) is inlined to nothing; the
						// nested call orders the handle before the flag pushes (0x004a8cc2).
						fx->mLife.GetVal(), CFxModel::DObjForHandle( fx->mMediaHandles.GetHandle() ), fx->mFlags, fx->mGroupFlags );
		break;

	//---------
	case Decal:
	//---------
		{
			float	alpha = fx->mAlphaStart.GetVal();
			float	radius = fx->mSizeStart.GetVal();
			int		life = fx->mLife.GetVal();

			VM_Call( cgvm, CGVM_IMPACT_MARK, fx->mMediaHandles.GetHandle(), org, ax[0], *(int *)&rotation,
						*(int *)&sRGB[0], *(int *)&sRGB[1], *(int *)&sRGB[2], *(int *)&alpha,
						qtrue, *(int *)&radius, qfalse, life );
		}
		break;

	//-------------------
	case OrientedParticle:
	//-------------------

		FX_AddOrientedParticle( bolt, org, ax[0], vel, velGoal, accel, fx->mNonUniformScale,
						fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
						fx->mSize2Start.GetVal(), fx->mSize2End.GetVal(), fx->mSize2Parm.GetVal(),
						fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
						sRGB, eRGB, fx->mRGBParm.GetVal(),
						rotation, rotationDelta, rotationAccel, rotationClamp,
						fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
						fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
						fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mFlags, fx->mGroupFlags );
		break;

	//---------
	case Sound:
	//---------

		theFxHelper.PlaySound( org, ENTITYNUM_NONE, fx->mMediaHandles.GetHandle() );
		break;

	//---------
	case FxRunner:
	//---------

		PlayEffect( fx->mPlayFxHandles.GetHandle(), org, ax, bolt.frame ? &bolt.frame->boltInfo : NULL );
		break;

	//---------
	case Light:
	//---------

		FX_AddLight( bolt, org, fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
						sRGB, eRGB, fx->mRGBParm.GetVal(),
						fx->mLife.GetVal(), fx->mFlags, fx->mGroupFlags );
		break;

	//---------
	case CameraShake:
	//---------
		// JK2/JKA argument-list form; right-to-left evaluation samples life,
		// radius, then elasticity, as retail's calls do.
		theFxHelper.CameraShake( org, fx->mElasticity.GetVal(), fx->mRadius.GetVal(), fx->mLife.GetVal() );
		break;

	//---------
	case ScreenFlash:
	//---------

		FX_AddFlash( org, sRGB, eRGB, fx->mRGBParm.GetVal(),
						fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mFlags, fx->mGroupFlags );
		break;

	default:
		break;
	}

	// Track when we need to clean ourselves up if we are a copy
	if ( fx->mCopy )
	{
		fx->mRefCount--;

		if ( fx->mRefCount <= 0 )
		{
			delete fx;
		}
	}
}

//-----------------------------------------------------------
// Archive (0x004a92e0; archive in ECX, `this` on the stack, RET 4)
//	The name map travels as (int16 archive reference, uint8 length, name)
//	records ended by reference zero, then the scheduled spawns.  Loading
//	re-registers each name and keeps only spawns whose template survived.
//	Saving walks theFxScheduler's containers directly.
//-----------------------------------------------------------
void CFxScheduler::Archive( CFxArchive *archive )
{
	unsigned char	len;
	char			name[FX_MAX_ARCHIVED_NAME];

	if ( archive->loading )
	{
		int		count;

		{
		short	ref;

		archive->ReadData( &ref, sizeof( ref ));

		while ( ref )
		{
			archive->ReadData( &len, sizeof( len ));

			if ( len )
			{
				archive->ReadData( name, len );
				name[len] = 0;
				archive->SetEffectID( ref, RegisterEffect( name ));
			}

			archive->ReadData( &ref, sizeof( ref ));
		}
		}

		count = archive->ReadInt();

		for ( ; count; count-- )
		{
			sfx_scheduled_effect_t *sfx = new sfx_scheduled_effect_t;

			CFxArchive_ArchiveScheduledEffect( archive, sfx );

			if ( sfx->effectId > 0 && mEffectTemplates[sfx->effectId].mInUse
				&& sfx->primitiveIndex >= 0 && sfx->primitiveIndex < mEffectTemplates[sfx->effectId].mPrimitiveCount
				&& mEffectTemplates[sfx->effectId].mPrimitives[sfx->primitiveIndex] )
			{
				mFxSchedule.push_back( sfx );
			}
			else
			{
				delete sfx;
			}
		}
	}
	else
	{
		TEffectID::iterator			itr;
		TScheduledEffect::iterator	sitr;

		for ( itr = theFxScheduler.mEffectIDs.begin(); itr != theFxScheduler.mEffectIDs.end(); itr++ )
		{
			const char	*effectName = (*itr).first.c_str();
			int			id = (*itr).second;
			int			length = strlen( effectName );

			if ( length >= FX_MAX_ARCHIVED_NAME )
			{
				Com_Error( ERR_DROP, "\x15" "Found effect name > 255 characters while saving effects state\n" );
			}

			archive->WriteShort( id );
			archive->WriteByte( length );

			if ( length )
			{
				archive->WriteData( effectName, length );
			}
		}

		archive->WriteShort( 0 );
		archive->WriteInt( mFxSchedule.size() );

		// Pre-increment: retail emits list::iterator::operator++() beside
		// operator++(int) in this unit's first template level (0x004a9b30).
		for ( sitr = theFxScheduler.mFxSchedule.begin(); sitr != theFxScheduler.mFxSchedule.end(); ++sitr )
		{
			CFxArchive_ArchiveScheduledEffect( archive, *sitr );
		}
	}
}

// The scheduled-effect archive record and the pool template instances this
// unit uses first follow the scheduler bodies in retail (0x004a9520,
// 0x004a9720).
extern "C" {

/* Source: CoDUOMP.exe 0x004a9520..0x004a9625.  Archives one scheduled-effect
 * record field by field; the effect id travels as its 16-bit archive
 * reference, resolved through the reference table on load
 * (CFxArchive::ArchiveEffectID inlined: 0x004a9524..0x004a955e repeats
 * 0x004a02b4..0x004a02ea). */
void CFxArchive_ArchiveScheduledEffect(CFxArchive *archive, sfx_scheduled_effect_t *effect)
{
    archive->ArchiveEffectID(&effect->effectId);

    archive->ArchiveData(&effect->primitiveIndex, sizeof(effect->primitiveIndex));
    archive->ArchiveData(&effect->scheduledTime, sizeof(effect->scheduledTime));
    archive->ArchiveData(&effect->boltInfo, sizeof(effect->boltInfo));
    archive->ArchiveData(effect->origin, sizeof(effect->origin));
    archive->ArchiveData(effect->axis[0], sizeof(effect->axis[0]));
    archive->ArchiveData(effect->axis[1], sizeof(effect->axis[1]));
    archive->ArchiveData(effect->axis[2], sizeof(effect->axis[2]));
}

}

