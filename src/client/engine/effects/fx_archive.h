#ifndef CODUOMP_FX_ARCHIVE_H
#define CODUOMP_FX_ARCHIVE_H

#include "reference_static_assert.h"
#include <stddef.h>
#include <stdint.h>

#include "qcommon/q_shared_types.h"

#include "../animation/dobj.h"
#include "qcommon/fx_types.h"
#include "fx_memory.h"

enum {
    FX_ARCHIVE_MODEL_CAPACITY = 1800
};

/* Original CFxModel registration node. At the retail MAX_QPATH of 64,
 * Register allocates 0xa0 bytes, keeps the name at +0x00, constructs the
 * complete 0x5c-byte DObj at +0x40, and links through +0x9c. Deriving the name
 * extent from MAX_QPATH preserves the renderer-registration safety invariant
 * when a modified client raises that global path limit. */
typedef struct fx_model_registration_s {
    char name[MAX_QPATH];
    DObj dobj;
    struct fx_model_registration_s *next;
} fx_model_registration_t;

#ifdef __cplusplus
/* CFxArchive (same-module Mac symbols CFxArchive::*: ArchiveModel(DObj_s **),
 * ArchiveShader(int *), ArchiveEffectID(int *), ArchiveData(void *, int),
 * WriteData(const void *, int), WriteModel(DObj_s *), WriteShader(int),
 * WriteEffectID(int), ReadData(void *, int), ReadModel(), ReadShader(),
 * ReadEffectID()).  Retail emits the Mac-named members in the reverse of the
 * Mac order (0x0049fd70..0x004a0335), each a callee-cleanup thiscall body
 * (ReadData and WriteData RET 4 after LTCG moves `this` and the length into
 * registers).  Members without a Mac symbol were inlined everywhere there;
 * their names are not from a binary symbol.  The effect-id table holds the
 * ids RegisterEffect returns for the archived effect names (ReadEffectID
 * returns an entry, Mac 0x12cf0).  The two bytes after saving are ordinary
 * padding before uncompressedBytes at +0x10. */
class CFxArchive
{
public:
	uint8_t *buffer;
	int32_t capacity;
	int32_t cursor;
	uint8_t loading;
	uint8_t saving; /* initialized but otherwise unused by CoDUOMP.exe. */
	int32_t uncompressedBytes;
	int32_t effectIDs[FX_ARCHIVE_MODEL_CAPACITY];
	int32_t literalBytesRemaining;
	int32_t zeroBytesRemaining;
	int32_t runControlOffset;

	uint8_t ReadByte();
	int16_t ReadShort();
	void WriteByte(uint8_t value);
	void WriteShort(int16_t value);
	CFxArchive();
	void InitRead(uint8_t *buffer, int32_t capacity);
	void InitWrite(uint8_t *buffer, int32_t capacity);
	void SetEffectID(int32_t index, int32_t effectID);
	int ReadEffectID();
	int ReadShader();
	DObj *ReadModel();
	void ReadData(void *destination, int length);
	void WriteEffectID(int effectID);
	void WriteShader(int shader);
	void WriteModel(DObj *model);
	void WriteData(const void *source, int length);
	void ArchiveData(void *data, int length);
	void ArchiveEffectID(int *effectID);
	void ArchiveShader(int *shader);
	void ArchiveModel(DObj **model);
	uint8_t IsLoading() const;
	int32_t ReadInt();
	void WriteInt(int32_t value);
	void ArchiveInt(int32_t *value);
	void ArchiveFloat(float *value);
	void ArchiveVec3(vec3_t value);
	int GetCursor() const;
};
#endif

REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, __alignof(fx_model_registration_t) == 0x04,
               "i386 CFxModel registration alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(fx_model_registration_t, name) == 0x00,
               "i386 CFxModel name offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((fx_model_registration_t *)0)->name) == MAX_QPATH,
               "i386 CFxModel name extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, MAX_QPATH != 64 ||
                   offsetof(fx_model_registration_t, dobj) == 0x40,
               "i386 CFxModel DObj offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((fx_model_registration_t *)0)->dobj) == 0x5c,
               "i386 CFxModel DObj extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, MAX_QPATH != 64 ||
                   offsetof(fx_model_registration_t, next) == 0x9c,
               "i386 CFxModel list-link offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((fx_model_registration_t *)0)->next) == 0x04,
               "i386 CFxModel list-link extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, MAX_QPATH != 64 ||
                   sizeof(fx_model_registration_t) == 0xa0,
               "i386 CFxModel registration size changed");
#ifdef __cplusplus
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, __alignof(CFxArchive) == 0x04,
               "i386 CFxArchive alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(CFxArchive, loading) == 0x0c,
               "i386 CFxArchive loading flag offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(CFxArchive, uncompressedBytes) == 0x10,
               "i386 CFxArchive uncompressed-byte count offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(CFxArchive, effectIDs) == 0x14,
               "i386 CFxArchive effect-id table offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(CFxArchive, literalBytesRemaining) == 0x1c34,
               "i386 CFxArchive literal-run offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(CFxArchive, runControlOffset) == 0x1c3c,
               "i386 CFxArchive control offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(CFxArchive) == 0x1c40,
               "i386 CFxArchive size changed");
#endif

/* SScheduledEffect (same-module Mac unit FxScheduler.cpp): one delayed
 * primitive spawn on CFxScheduler's list.  Windows 0x004a9520 proves the
 * complete 0x44-byte serialized layout; CFxScheduler::PlayEffect 0x004a7266
 * allocates it from the fixed pool 0x0389fff0. */
#ifdef __cplusplus
struct SScheduledEffect;
/* Original 0x0389fff0, defined and constructed by FxScheduler. */
extern FxMemPool<SScheduledEffect> fxScheduledEffectAllocator;
#endif
typedef struct SScheduledEffect {
#ifdef __cplusplus
    /* Out-of-line copies 0x004a60d0, 0x004a60f0 and 0x004a6100. */
    bool operator <= ( const int time ) const { return scheduledTime <= time; }
    void *operator new( size_t size ) { return fxScheduledEffectAllocator.Alloc( size ); }
    void operator delete( void *ptr ) { fxScheduledEffectAllocator.Free( ptr ); }
#endif
    int32_t effectId;
    int32_t primitiveIndex;
    int32_t scheduledTime;
    sfx_bolt_info_t boltInfo;
    vec3_t origin;
    axis_t axis;
} sfx_scheduled_effect_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, __alignof(sfx_scheduled_effect_t) == 0x04,
               "i386 scheduled-effect alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(sfx_scheduled_effect_t, effectId) == 0x00,
               "i386 scheduled-effect id offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((sfx_scheduled_effect_t *)0)->effectId) == 0x04,
               "i386 scheduled-effect id extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(sfx_scheduled_effect_t, primitiveIndex) == 0x04,
               "i386 scheduled-effect primitive-index offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((sfx_scheduled_effect_t *)0)->primitiveIndex) == 0x04,
               "i386 scheduled-effect primitive-index extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(sfx_scheduled_effect_t, scheduledTime) == 0x08,
               "i386 scheduled-effect scheduled-time offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((sfx_scheduled_effect_t *)0)->scheduledTime) == 0x04,
               "i386 scheduled-effect scheduled-time extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(sfx_scheduled_effect_t, boltInfo) == 0x0c,
               "i386 scheduled-effect bolt-info offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((sfx_scheduled_effect_t *)0)->boltInfo) == 0x08,
               "i386 scheduled-effect bolt-info extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(sfx_scheduled_effect_t, origin) == 0x14,
               "i386 scheduled-effect origin offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((sfx_scheduled_effect_t *)0)->origin) == 0x0c,
               "i386 scheduled-effect origin extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, offsetof(sfx_scheduled_effect_t, axis) == 0x20,
               "i386 scheduled-effect axis offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(((sfx_scheduled_effect_t *)0)->axis) == 0x24,
               "i386 scheduled-effect axis extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive_h, __LINE__, sizeof(sfx_scheduled_effect_t) == 0x44,
               "i386 scheduled-effect size changed");


#ifdef __cplusplus
extern "C" {
void CFxArchive_ArchiveScheduledEffect(CFxArchive *archive, sfx_scheduled_effect_t *effect);
#endif

const char *RE_GetShaderName(int32_t shader);

#ifdef __cplusplus
}
#endif

#endif
