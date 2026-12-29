#ifndef REFERENCE_CLIENT_CRT_H
#define REFERENCE_CLIENT_CRT_H

#include "reference_crt.h"

/* NOT_FROM_ORIGINAL_SOURCE: temporary source spellings inherited from the
 * cgame/ui seed. Stock routed these services through portable re-implementations
 * of the MSVC runtime (compat/crt, compat/libm, client_legacy_crt.c); the
 * reference links the period CRT itself, so each spelling names its CRT entry.
 * Callers still require binary comparison; replace spellings as they are
 * reconstructed. */
#define coduo_crt_atoi(text) atoi(text)
#define coduo_compat_atof(text) atof(text)
#ifndef coduo_crt_stricmp /* the engine spells it stricmp (reference_engine_crt.h) */
#define coduo_crt_stricmp(left, right) _stricmp((left), (right))
#endif
#define coduo_crt_tolower(character) tolower(character)
#define coduo_crt_rand() rand()
#define coduo_crt_srand(seed) srand(seed)
/* The period CRT's static initial rand state. */
#define CODUO_CRT_RAND_INITIAL_SEED 1
#define coduo_crt_qsort qsort
#define coduo_crt_snprintf _snprintf
#define coduo_crt_vsnprintf _vsnprintf
#define coduo_client_crt_strcpy(destination, source) strcpy((destination), (source))
#define coduomp_crt_sqrtl(value) sqrt(value)
#define coduomp_crt_atan2l(y, x) atan2((y), (x))
#define coduomp_math_powl(base, exponent) pow((base), (exponent))

#endif
