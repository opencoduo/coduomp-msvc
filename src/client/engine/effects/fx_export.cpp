// Filename:-	fx_export.cpp
//
// The effects system's C entry points for the cgame syscalls.  Names:
// same-module Mac symbols FX_RegisterEffect ... FX_RewindTime (unmangled:
// C linkage).  CoDUOMP.exe 0x004a0340..0x004a05a4, with FX_GetBoneIndex and
// FX_SetWind (fx_runtime.c pieces 5 and 6) at their retail positions; CL_CgameSystemCalls
// inlines most of them, so these copies are mostly uncalled.  The SFxHelper
// members get the helper object explicitly (fx_helper.h).

#include "scripting/script_cpp_compat.h"
#include "../q_shared.h"
/* NOT_FROM_ORIGINAL_SOURCE: q_shared.h maps __alignof to the C++11 alignof
 * that script_cpp_compat.h maps back; VC7.1 stops that cycle at alignof, so
 * keep __alignof the compiler keyword. */
#undef __alignof

#include "fx_scheduler.h"
#include "fx_util.h"
#include "fx_helper.h"

extern "C" {

// Effects cvars: C common data defined and registered by CL_InitRef's FX block
// (client_lifecycle.c); declared in fx_util.h.

int FX_RegisterEffect( const char *file )
{
	return theFxScheduler.RegisterEffect( file );
}

}

#define FX_RUNTIME_C_PIECE 5
#include "fx_runtime.c"
#undef FX_RUNTIME_C_PIECE

extern "C" {

void FX_PlaySimpleEffect( const char *file, const vec3_t org )
{
	theFxScheduler.PlayEffect( file, org );
}

void FX_PlayEffect( const char *file, const vec3_t org, const vec3_t fwd )
{
	theFxScheduler.PlayEffect( file, org, fwd );
}

void FX_PlayEntityEffect( const char *file, const vec3_t org, const vec3_t axis[3], const sfx_bolt_info_t *boltInfo )
{
	theFxScheduler.PlayEffect( file, org, axis, boltInfo );
}

void FX_PlaySimpleEffectID( int id, const vec3_t org )
{
	theFxScheduler.PlayEffect( id, org );
}

void FX_PlayEffectID( int id, const vec3_t org, const vec3_t fwd )
{
	theFxScheduler.PlayEffect( id, org, fwd );
}

void FX_PlayEntityEffectID( int id, const vec3_t org, const vec3_t axis[3], const sfx_bolt_info_t *boltInfo )
{
	theFxScheduler.PlayEffect( id, org, axis, boltInfo );
}

// 0x004a0460: no Mac counterpart; tail-jumps to FX_FreeEntityEffects.
void FX_FreeEntity( int entityNum )
{
	FX_FreeEntityEffects( entityNum );
}

void FX_AddScheduledEffects( void )
{
	theFxScheduler.AddScheduledEffects();
}

int FX_InitSystem( void )
{
	return FX_Init();
}

qboolean FX_FreeActive( void )
{
	return FX_Free( true );
}

qboolean FX_FreeSystem( void )
{
	return FX_Free( false );
}

void FX_AdjustCamera( refdef_t *refdef, float farPlane )
{
	theFxHelper.AdjustCamera( refdef, farPlane );
}

void FX_AdjustTime( int time )
{
	theFxHelper.AdjustTime( time );
}

void FX_RewindTime( int timeDelta )
{
	FX_Rewind( timeDelta );
}

}

#define FX_RUNTIME_C_PIECE 6
#include "fx_runtime.c"
#undef FX_RUNTIME_C_PIECE
