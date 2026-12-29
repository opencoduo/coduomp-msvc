#ifndef REFERENCE_ENGINE_CRT_H
#define REFERENCE_ENGINE_CRT_H

/* NOT_FROM_ORIGINAL_SOURCE: temporary period spellings for the engine seed,
 * force-included by modules/engine/config (/FI). Stock routes these services
 * through portable re-implementations or C99 names that the period CRT lacks;
 * each spelling names the MSVC 7.1 entry or x87 operation it stands for.
 * Callers still require binary comparison; replace spellings as they are
 * reconstructed. */

#include <ctype.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define coduo_compat_atoi(text) atoi(text)
#define coduo_crt_isalnum(character) isalnum(character)
#define coduo_crt_isalpha(character) isalpha(character)
#define coduo_crt_isspace(character) isspace(character)
#define coduo_crt_toupper(character) toupper(character)
/* Retail engine code calls the case-insensitive compares by their old names: OLDNAMES resolves stricmp and
 * strnicmp after LTCG codegen, so LIBCMT's stricmp.obj and strnicmp.obj sit late (retail 0x0057e52f,
 * 0x0057e598); any _stricmp/_strnicmp reference would pull them in the first pass. */
#define coduo_crt_stricmp(left, right) stricmp((left), (right))
#define coduo_crt_strnicmp(left, right, count) strnicmp((left), (right), (count))
#define coduo_qsort qsort
#define coduo_server_rand() rand()
#define coduo_server_srand(seed) srand(seed)
#define coduomp_math_expl(value) exp(value)
#define coduomp_math_logl(value) log(value)

/* The x86 C runtime has no float math entries; C code calls the double
 * functions and converts the result. */
#define sinf(value) ((float)sin(value))
#define cosf(value) ((float)cos(value))
#define sqrtf(value) ((float)sqrt(value))
#define fabsf(value) ((float)fabs(value))

#define snprintf _snprintf
#define vsnprintf _vsnprintf

/* C99 classification: an x87 compare of a NaN is unordered. */
#define isfinite(value) _finite(value)
#define isunordered(left, right) (_isnan(left) || _isnan(right))

#endif
