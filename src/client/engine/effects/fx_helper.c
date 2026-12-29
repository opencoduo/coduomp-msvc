#ifndef FX_HELPER_C_DECLS
#define FX_HELPER_C_DECLS
// Filename:-	fx_helper.c
//
// SFxHelper: the effects system's engine services.  Names: same-module Mac
// traceback symbols SFxHelper::*.  CoDUOMP.exe 0x004aa5a0..0x004aac37 holds
// the members below in this order; LTCG drops `this` from those that never
// read the object, and those that keep a stack argument stay callee-cleanup
// (thiscall).  SFxHelper::Print 0x004aa5e0 checks __security_cookie (units.mk).

#include "scripting/script_cpp_compat.h"
#include "../q_shared.h"
/* NOT_FROM_ORIGINAL_SOURCE: q_shared.h maps __alignof to the C++11 alignof
 * that script_cpp_compat.h maps back; VC7.1 stops that cycle at alignof, so
 * keep __alignof the compiler keyword (as fx_primitives.cpp). */
#undef __alignof
#include "fx_helper.h"
#include "fx_model.h"

#include "../q_shared.h"
extern "C" {
#include "../renderer/renderer_api.h"
}
#include "../ui/ui_module_loader.h"
#include "../sound/sound_system.h"
#include "filesystem/filesystem.h"
#include "sound/alias/sound_alias.h"
#include "math/q_math.h"
#include "collision/collision_trace_entry.h"
#include "fx_bolt.h"
#include "fx_archive.h"
#include "fx_runtime.h"

#include <stdarg.h>
#include <stdio.h>

#define FX_SHADER_LOAD_MODE		9
#define FX_CAMERA_SHAKE_SCALE	0.05f
#define FX_MAX_FRAME_TIME		200
/* Half a field-of-view angle in radians per degree (float 0x3c0efa35). */
#define FX_HALF_FOV_TO_RADIANS	0.0087266462f
#define FX_FRUSTUM_PLANES		5
#define FX_FAR_PLANE			5

extern "C" cvar_t *fx_freeze;

#define DotProduct(x, y)		((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorCopy(a, b)		((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorClear(a)			((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorScale(v, s, o)	((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o)	((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define VectorNegate(a, b)		((b)[0] = -(a)[0], (b)[1] = -(a)[1], (b)[2] = -(a)[2])
#endif /* FX_HELPER_C_DECLS */

#if !defined(FX_HELPER_C_PIECE) || FX_HELPER_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004aa5a0..0x004aa5ae (helper in EAX), the first body
 * of the unit.  Name: same-module Mac symbol SFxHelper::SFxHelper()
 * (__ct__9SFxHelperFv, last in the Mac unit, i.e. first in source): clears the
 * four timing words but not the raw time.  No caller: LTCG folds theFxHelper's
 * all-zero initializer away (no dynamic initializer), and the object sits after
 * theFxScheduler among the C++ dynamic-init objects (0x038b5010). */
SFxHelper::SFxHelper()
{
	mTime = 0;
	mOldTime = 0;
	mFrameTime = 0;
	mArchivedTimingState = 0;
}

sfx_helper_t theFxHelper;

/* Source: CoDUOMP.exe 0x004aa5b0..0x004aa5de (helper in ESI; FX_Init inlines
 * it).  The raw time and the four timing words, the renderer's FX image
 * memory count and the wind are reset. */
void SFxHelper::Init()
{
	mRawTime = 0;
	mTime = 0;
	mOldTime = 0;
	mFrameTime = 0;
	mArchivedTimingState = 0;

	re.SetFXImageMemory( 0 );

	VectorClear( mWind );
}

/* Source: CoDUOMP.exe 0x004aa5e0..0x004aa628.  Unbounded vsprintf into the
 * 1024-byte buffer, which is then passed as the Com_Printf format. */
void SFxHelper::Print(const char *msg, ...)
{
	char	text[1024];
	va_list	argptr;

	va_start( argptr, msg );
	vsprintf( text, msg, argptr );
	va_end( argptr );

	Com_Printf( text );
}

/* Source: CoDUOMP.exe 0x004aa630..0x004aa692 (helper in ESI, time in EDI).
 * The effects clock advances by the caller's frame delta, clamped to
 * [0, 200] ms; it stands still while fx_freeze is set. */
void SFxHelper::AdjustTime(int time)
{
	if ( fx_freeze->integer )
	{
		mFrameTime = 0;
		mRawTime = time;
		return;
	}

	if ( !mRawTime )
	{
		mFrameTime = 0;
	}
	else
	{
		mFrameTime = time - mRawTime;

		if ( mFrameTime < 0 )
		{
			mFrameTime = 0;
		}
		else if ( mFrameTime > FX_MAX_FRAME_TIME )
		{
			Com_DPrintf( "^1large frame time %i\n", mFrameTime );
			mFrameTime = FX_MAX_FRAME_TIME;
		}
	}

	mOldTime = mTime;
	mTime += mFrameTime;
	mRawTime = time;
}

/* Source: CoDUOMP.exe 0x004aa6a0..0x004aa8d5 (helper in EDX, refdef in
 * EAX, RET 4).  Builds the view frustum's culling planes: the view plane,
 * the four side planes from the half fields of view and, when a far plane
 * distance is given, the far plane. */
void SFxHelper::AdjustCamera(refdef_t *refdef, float farPlane)
{
	float	s, c;
	float	angle;
	int		i;

	VectorCopy( refdef->vieworg, mViewOrigin );
	VectorCopy( refdef->viewaxis[0], mCullPlanes[0].normal );

	angle = refdef->fov_x * FX_HALF_FOV_TO_RADIANS;
	BG_SinCos( angle, &s, &c );
	VectorScale( refdef->viewaxis[0], s, mCullPlanes[1].normal );
	VectorMA( mCullPlanes[1].normal, c, refdef->viewaxis[1], mCullPlanes[1].normal );
	VectorScale( refdef->viewaxis[0], s, mCullPlanes[2].normal );
	VectorMA( mCullPlanes[2].normal, -c, refdef->viewaxis[1], mCullPlanes[2].normal );

	angle = refdef->fov_y * FX_HALF_FOV_TO_RADIANS;
	BG_SinCos( angle, &s, &c );
	VectorScale( refdef->viewaxis[0], s, mCullPlanes[3].normal );
	VectorMA( mCullPlanes[3].normal, c, refdef->viewaxis[2], mCullPlanes[3].normal );
	VectorScale( refdef->viewaxis[0], s, mCullPlanes[4].normal );
	VectorMA( mCullPlanes[4].normal, -c, refdef->viewaxis[2], mCullPlanes[4].normal );

	mCullPlaneCount = FX_FRUSTUM_PLANES;

	if ( farPlane > 0.0f )
	{
		VectorNegate( refdef->viewaxis[0], mCullPlanes[FX_FAR_PLANE].normal );
		mCullPlaneCount = FX_FRUSTUM_PLANES + 1;
	}

	for ( i = 0; i < mCullPlaneCount; i++ )
	{
		mCullPlanes[i].distance = DotProduct( mCullPlanes[i].normal, mViewOrigin );
	}

	if ( farPlane > 0.0f )
	{
		mCullPlanes[FX_FAR_PLANE].distance -= farPlane;
	}
}
/* Source: CoDUOMP.exe 0x004aa8e0..0x004aa92f.  Name: same-module Mac symbol
 * SFxHelper::CullSphere: true when the sphere lies wholly behind one of the
 * frame's cull planes.  Retail takes the centre in EDI and pops the radius
 * (RET 4).  The planes are read through theFxHelper, not `this` (absolute
 * 0x038b5090 here; Mac 0x1f100 also reads the global, not r3). */
bool SFxHelper::CullSphere(const vec3_t start, float radius)
{
    int i;

    for (i = 0; i < theFxHelper.mCullPlaneCount; i++) {
        if (DotProduct(start, theFxHelper.mCullPlanes[i].normal) + radius < theFxHelper.mCullPlanes[i].distance)
            return true;
    }
    return false;
}

/* Source: CoDUOMP.exe 0x004aa930..0x004aa9a0.  Name: same-module Mac symbol
 * SFxHelper::CullCylinder: true when both end spheres lie behind the same
 * cull plane.  Retail takes the ends in EBX/EDI and pops both radii (RET 8). */
bool SFxHelper::CullCylinder(const vec3_t start, const vec3_t end, float startRadius, float endRadius)
{
    int i;

    for (i = 0; i < theFxHelper.mCullPlaneCount; i++) {
        /* Retail 0x004aa942 sums the start's products z, y, then x. */
        if (start[0] * theFxHelper.mCullPlanes[i].normal[0] + (start[1] * theFxHelper.mCullPlanes[i].normal[1] + start[2] * theFxHelper.mCullPlanes[i].normal[2]) + startRadius < theFxHelper.mCullPlanes[i].distance
            && DotProduct(end, theFxHelper.mCullPlanes[i].normal) + endRadius < theFxHelper.mCullPlanes[i].distance)
            return true;
    }
    return false;
}
#endif

#if !defined(FX_HELPER_C_PIECE) || FX_HELPER_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004aa9a0..0x004aa9ac.  The mode is ignored: effects
 * files are always opened for reading. */
int SFxHelper::OpenFile(const char *file, int *fh, int mode)
{
	return FS_FOpenFileByMode( file, fh, FS_READ );
}

/* Source: CoDUOMP.exe 0x004aa9b0..0x004aa9c0. */
int SFxHelper::ReadFile(void *data, int len, int fh)
{
	FS_Read( data, len, fh );
	return 1;
}

/* Source: CoDUOMP.exe 0x004aa9d0..0x004aa9d7. */
void SFxHelper::CloseFile(int fh)
{
	FS_FCloseFile( fh );
}

/* Source: CoDUOMP.exe 0x004aa9e0..0x004aaa2c (RET 4).  Com_GetSoundAlias and
 * MSS_PlaySoundAlias are inlined. */
void SFxHelper::PlaySound(vec3_t origin, int entityNum, int sfxHandle)
{
	snd_alias_t	*alias;

	alias = Com_GetSoundAlias( sfxHandle, SND_ALIAS_BANK_CGAME );
	if ( !alias )
	{
		return;
	}

	alias = Com_PickSoundAlias( alias->aliasName, SND_ALIAS_BANK_CGAME, origin );
	MSS_PlaySoundAlias( alias, entityNum, origin, 0 );
}

/* Source: CoDUOMP.exe 0x004aaa30..0x004aaa6f (inlined into
 * CFxScheduler::CreateEffect).  A world trace; the skip entity is unused,
 * and the hit entity is the world unless the trace ran its full length. */
void SFxHelper::Trace(trace_t *tr, vec3_t start, vec3_t min, vec3_t max, vec3_t end, int skipEntNum, int flags)
{
	tr->fraction = 1.0f;
	CM_Trace( tr, start, end, min, max, 0, flags, qfalse, NULL );
	tr->entityNum = tr->fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
}

/* Source: CoDUOMP.exe 0x004aaa80..0x004aaa8c. */
void SFxHelper::AddFxToScene(refEntity_t *ent)
{
	re.AddRefEntityToScene( ent, NULL );
}

/* Source: CoDUOMP.exe 0x004aaa90..0x004aaacd.  The image memory a shader
 * registration adds is charged to the effects counter. */
int SFxHelper::RegisterShader(const char *shader)
{
	unsigned int	mem;
	unsigned int	used;
	int				handle;

	mem = re.GetImageMemory();
	handle = re.RegisterShader( shader, FX_SHADER_LOAD_MODE );
	used = re.GetImageMemory() - mem;
	re.SetFXImageMemory( re.GetFXImageMemory() + used );

	return handle;
}

/* Source: CoDUOMP.exe 0x004aaad0..0x004aab0a.  Com_SoundAliasIndex is
 * inlined. */
int SFxHelper::RegisterSound(const char *sound)
{
	return Com_SoundAliasIndex( Com_PickSoundAlias( sound, SND_ALIAS_BANK_CGAME, vec3_origin ), SND_ALIAS_BANK_CGAME );
}

/* Source: CoDUOMP.exe 0x004aab10..0x004aab14 (tail jump). */
int SFxHelper::RegisterModel(const char *model)
{
	return (int)CFxModel::Register( model );
}

/* Source: CoDUOMP.exe 0x004aab20..0x004aab2b.  The flag is a byte (AL). */
void SFxHelper::SetIgnorePrecacheErrors(bool ignore)
{
	re.SetIgnorePrecacheErrors( ignore );
}

/* Source: CoDUOMP.exe 0x004aab30..0x004aab3a. */
const char *SFxHelper::GetShaderName(int shader)
{
	return re.GetShaderName( shader );
}

/* Source: CoDUOMP.exe 0x004aab40..0x004aabc1 (archive in EAX, helper in
 * EDI).  The four timing words travel; a load restarts the raw clock. */
void SFxHelper::Archive(CFxArchive *archive)
{
	archive->ArchiveData( &mTime, sizeof( mTime ) );
	archive->ArchiveData( &mOldTime, sizeof( mOldTime ) );
	archive->ArchiveData( &mFrameTime, sizeof( mFrameTime ) );
	archive->ArchiveData( &mArchivedTimingState, sizeof( mArchivedTimingState ) );

	if ( archive->loading )
	{
		mRawTime = 0;
	}
}

/* Source: CoDUOMP.exe 0x004aabd0..0x004aabf4 (RET 0x14). */
void SFxHelper::AddLightToScene(vec3_t org, float radius, float red, float green, float blue)
{
	re.AddLightToScene( org, radius, red, green, blue );
}

/* Source: CoDUOMP.exe 0x004aac00..0x004aac0c. */
void SFxHelper::AddPolyToScene(int shader, int count, const polyVert_t *verts)
{
	re.AddPolyToScene( shader, count, verts );
}

/* Source: CoDUOMP.exe 0x004aac10..0x004aac37 (RET 4).  The scaled intensity
 * (JK2 MP FxSystem.cpp's realIntensity) shares the argument slot and is passed
 * by address.  As its own local it keeps the inlined copy in CreateEffect at
 * two 2-reference homes, which pack into retail's [esp+0x20] (0x004a90b6). */
void SFxHelper::CameraShake(vec3_t origin, float intensity, int radius, int time)
{
	float	realIntensity;

	realIntensity = intensity * FX_CAMERA_SHAKE_SCALE;
	VM_Call( cgvm, CGVM_ADD_CAMERA_SHAKE, &realIntensity, time, origin, radius );
}
#endif
