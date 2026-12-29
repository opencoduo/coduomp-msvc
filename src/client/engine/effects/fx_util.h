// Filename:-	fx_util.h
//
// FxUtil (same-module Mac unit FxUtil.cpp): the active-effect list and the
// per-primitive factories CFxScheduler::CreateEffect calls.  The factory
// signatures are the Mac traceback symbols (FX_AddParticle__FR15CFxBoltFramePtr
// PfPfPfPfbf..., and siblings); their Windows bodies are 0x004b0150..0x004b236f.

#ifndef CODUOMP_FX_UTIL_H
#define CODUOMP_FX_UTIL_H

#include "fx_primitives.h"

#define MAX_EFFECTS		1800

// SEffectList: 0xc bytes; effectList is 0x00d8d550.
struct SEffectList
{
	CEffect		*mEffect;		// +0x00
	int			mKillTime;		// +0x04
	SEffectList	*mNext;			// +0x08: free-slot chain from nextValidEffect
};

extern SEffectList	effectList[MAX_EFFECTS];
extern int			activeFx;				// 0x0389fe8c

extern "C" {
extern cvar_t *fx_count;
extern cvar_t *fx_cull;
extern cvar_t *fx_cullbias;
extern cvar_t *fx_cullscale;
extern cvar_t *fx_debug;
extern cvar_t *fx_draw;
extern cvar_t *fx_enable;
extern cvar_t *fx_freeze;
}

bool	FX_Free( bool templates );
void	FX_Stop( void );
int		FX_Init( void );
void	FX_FreeMember( SEffectList *obj, bool die );
void	FX_Add( void );
void	FX_Rewind( int timeDelta );
void	FX_FreeEntityEffects( int entityNum );
SEffectList *FX_GetValidEffect( void );
int		FX_ActiveFx( void );
// C API (fx_api.h): extern "C", so /EHsc compiles both bodies without unwind
// states and LTCG keeps FX_Load's constructor calls out of line.
extern "C" int	FX_Save( uint8_t *buffer, int capacity );
extern "C" int	FX_Load( uint8_t *buffer, int capacity );
void	FX_AddPrimitive( CEffect **pEffect, int killTime );

CParticle *FX_AddParticle( CFxBoltFramePtr &bolt, vec3_t org, vec3_t vel, vec3_t velGoal, vec3_t accel, bool nonUniformScale,
							float size1, float size2, float sizeParm,
							float size2_1, float size2_2, float size2Parm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							float rotation, float rotationDelta, float rotationAccel, float rotationClamp,
							vec3_t min, vec3_t max, float elasticity,
							int deathID, int impactID,
							int killTime, int shader, int flags, int groupFlags );

CLine *FX_AddLine( CFxBoltFramePtr &bolt, vec3_t start, vec3_t end,
							float size1, float size2, float sizeParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							int killTime, int shader, int flags, int groupFlags );

CElectricity *FX_AddElectricity( CFxBoltFramePtr &bolt, vec3_t start, vec3_t end,
							float size1, float size2, float sizeParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							float chaos, int killTime, int shader, int flags, int groupFlags );

CTail *FX_AddTail( CFxBoltFramePtr &bolt, vec3_t org, vec3_t vel, vec3_t velGoal, vec3_t accel,
							float size1, float size2, float sizeParm,
							float length1, float length2, float lengthParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							vec3_t min, vec3_t max, float elasticity,
							int deathID, int impactID,
							int killTime, int shader, int flags, int groupFlags );

CCylinder *FX_AddCylinder( CFxBoltFramePtr &bolt, vec3_t start, vec3_t normal,
							float size1s, float size1e, float size1Parm,
							float size2s, float size2e, float size2Parm,
							float length1, float length2, float lengthParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							int killTime, int shader, int flags, int groupFlags );

CEmitter *FX_AddEmitter( CFxBoltFramePtr &bolt, vec3_t org, vec3_t vel, vec3_t velGoal, vec3_t accel,
							float size1, float size2, float sizeParm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							vec3_t angs, vec3_t deltaAngs,
							vec3_t min, vec3_t max, float elasticity,
							int deathID, int impactID, int emitterID,
							float density, float variance,
							int killTime, DObj *model, int flags, int groupFlags );

CLight *FX_AddLight( CFxBoltFramePtr &bolt, vec3_t org, float size1, float size2, float sizeParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							int killTime, int flags, int groupFlags );

COrientedParticle *FX_AddOrientedParticle( CFxBoltFramePtr &bolt, vec3_t org, vec3_t norm, vec3_t vel, vec3_t velGoal, vec3_t accel, bool nonUniformScale,
							float size1, float size2, float sizeParm,
							float size2_1, float size2_2, float size2Parm,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							float rotation, float rotationDelta, float rotationAccel, float rotationClamp,
							vec3_t min, vec3_t max, float bounce,
							int deathID, int impactID,
							int killTime, int shader, int flags, int groupFlags );

CDecal *FX_AddDecal( vec3_t *points, float (*texCoords)[2], int numPoints,
							vec3_t vel, vec3_t accel,
							float alpha1, float alpha2, float alphaParm,
							vec3_t rgb1, vec3_t rgb2, float rgbParm,
							vec3_t angularVelocity, float elasticity, int rotationDelay,
							int killTime, int shader, int flags, int groupFlags );

CFlash *FX_AddFlash( vec3_t origin, vec3_t sRGB, vec3_t eRGB, float rgbParm,
							int life, int shader, int flags, int groupFlags );

#endif
