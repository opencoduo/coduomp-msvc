#ifndef CODUOMP_FX_MODEL_H
#define CODUOMP_FX_MODEL_H

#include "fx_archive.h"

#ifdef __cplusplus
/* Original 0x0389ff90, defined and constructed by FxPrimitives. */
extern FxMemPool<fx_model_registration_t> fxModelAllocator;

extern "C" {
#endif

extern fx_model_registration_t *fxModelRegistrations;

void *FxModelAlloc(size_t size);

#ifdef __cplusplus
}

/* The effect model registry (same-module Mac symbols CFxModel::Clean(),
 * NameForDObj(DObj_s *), DObjForHandle(int), Register(char const *)): static
 * members, called without an object on both platforms (Mac 0x127b0 passes the
 * DObj in r3; Windows 0x004a0c60 takes only the name). */
class CFxModel
{
public:
	static DObj *Register(const char *name);
	static DObj *DObjForHandle(int handle);
	static const char *NameForDObj(DObj *obj);
	static void Clean();
};

extern "C" {
/* Source: CoDUOMP.exe 0x004a0860..0x004a086b.  Model-registration pool
 * allocator (size in EAX in the out-of-line copy FxPrimitives keeps; its
 * original name is unknown).  CFxModel::Register inlines it, as Mac
 * CFxModel::Register inlines the pool claim; Mac FxModelAlloc is the hunk
 * allocator at 0x004a0c50. */
__inline void *FxModelRegistration_New(int32_t size)
{
    return fxModelAllocator.Alloc(size);
}

/* Source: CoDUOMP.exe 0x004a0870..0x004a0879.  Matching release of a model
 * registration (element in ECX in the out-of-line copy). */
__inline void FxModelRegistration_Delete(void *registration)
{
    fxModelAllocator.Free(registration);
}
#endif

#ifdef __cplusplus
}
#endif

#endif
