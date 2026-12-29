// Filename:-	fx_scheduler.h
//
// CFxScheduler (same-module Mac symbols CFxScheduler::*, FxScheduler.cpp):
// the effect template registry and the delayed-spawn schedule.  The single
// object theFxScheduler is 0x0389fff8: 512 SEffectTemplate records
// (0x15000 bytes), the VC7.1 std::map<string,int> of effect ids at +0x15000
// and the std::list of scheduled spawns at +0x1500c.  LTCG C++ in retail:
// most members take `this` as their first stack argument.

#ifndef CODUOMP_FX_SCHEDULER_H
#define CODUOMP_FX_SCHEDULER_H

#pragma warning ( disable : 4786 )	// identifier was truncated

#include "fx_template.h"
#include "fx_archive.h"
#include "qcommon/fx_types.h"

#include <map>
#include <list>
#include <string>
using namespace std;

class CGPGroup;

#define FX_MAX_EFFECTS				512		// how many effects the system can store
#define FX_MAX_EFFECT_COMPONENTS	24		// how many primitives an effect can hold, this should be plenty
#define FX_MAX_EFFECT_NAME			64

//-----------------------------------------------
// SEffectTemplate: 0xa8 bytes.
//-----------------------------------------------
struct SEffectTemplate
{
	bool				mInUse;			// +0x00
	bool				mCopy;			// +0x01: a temporary copy, released once played
	char				mEffectName[FX_MAX_EFFECT_NAME];	// +0x02
	int					mPrimitiveCount;	// +0x44
	CPrimitiveTemplate	*mPrimitives[FX_MAX_EFFECT_COMPONENTS];	// +0x48

	// 0x004a62f0
	void operator=( const SEffectTemplate &that );
};

class CFxScheduler
{
private:
	SEffectTemplate	mEffectTemplates[FX_MAX_EFFECTS];		// +0x00000

	typedef map<string, int>			TEffectID;
	typedef list<sfx_scheduled_effect_t *>	TScheduledEffect;

	TEffectID			mEffectIDs;			// +0x15000
	TScheduledEffect	mFxSchedule;		// +0x1500c

	SEffectTemplate	*GetNewEffectTemplate( int *id, const char *file );
	void			AddPrimitiveToEffect( SEffectTemplate *fx, CPrimitiveTemplate *prim );
	int				ParseEffect( const char *file, CGPGroup *base );

	void			CreateEffect( CPrimitiveTemplate *fx, const sfx_bolt_info_t *boltInfo, const vec3_t origin, const vec3_t axis[3], int delay );

public:
	CFxScheduler();

	int				RegisterEffect( const char *file, bool bHasCorrectPath = false );

	void			PlayEffect( int id, const vec3_t origin );
	void			PlayEffect( int id, const vec3_t origin, const vec3_t forward );
	void			PlayEffect( const char *file, const vec3_t origin, const vec3_t axis[3], const sfx_bolt_info_t *boltInfo );
	void			PlayEffect( int id, const vec3_t origin, const vec3_t axis[3], const sfx_bolt_info_t *boltInfo );
	void			PlayEffect( const char *file, const vec3_t origin );
	void			PlayEffect( const char *file, const vec3_t origin, const vec3_t forward );

	void			FreeEntityEffects( int entityNum );

	void			AddScheduledEffects( void );

	SEffectTemplate	*GetEffectCopy( int fxHandle, int *newHandle );
	SEffectTemplate	*GetEffectCopy( const char *file, int *newHandle );
	CPrimitiveTemplate *GetPrimitiveCopy( SEffectTemplate *effectCopy, const char *componentName );

	int				NumScheduledFx( void ) { return mFxSchedule.size(); }

	void			Clean( bool bRemoveTemplates = true, int idToPreserve = 0 );

	void			Archive( CFxArchive *archive );
};

extern CFxScheduler theFxScheduler;


#endif
