/* Retail cgame q_shared translation unit: the module units in retail address order. */
/* Retail keeps one abs body, PM_FloatAbs (bg_pmove); Q_fabs users inline it. */
#define Q_fabs PM_FloatAbs
/* Shared math and qcommon files include their retail-order pieces in place
 * unless the unit includes them itself. */
#define Q_UNIT_PIECES
#include "qcommon/q_string.h"

/* A unit's .bss is ordered by a hash of the symbol names. These unit-local spellings of the shared file-scope definitions
 * reproduce retail's order around the Quake 3 swap pointers (as game). */
#define infoValueBuffers q_infoValueBuffer
#define q_vaStringBuffer va_string
#define q_vaTempBuffer va_temp_buffer
#define q_tempVectorIndex q_tempVecIndex
#define q_tempVectors q_tempVecs
/* Unit-local storage: retail .bss 0x300dce58..0x300f08df and the
 * explicit-zero va offset 0x30134d18. These declarations give the shared
 * definitions in q_endian.c and q_temp.c internal linkage here. Retail's
 * tv ring (q_tempVecIndex/q_tempVecs, as game) is unit-local too. */
static vec3_t q_tempVectors[8];
static int32_t q_tempVectorIndex;
static int16_t (*_BigShort)(int16_t value);
static char q_vaStringBuffer[MAX_VA_STRING];
static char q_vaTempBuffer[MAX_VA_STRING];
static int32_t q_vaStringOffset = 0;
#include "qcommon/q_shared_misc.c"
#include "qcommon/q_path.c"
#include "qcommon/q_bits.c"
#include "qcommon/q_endian.c"
#include "qcommon/q_string.c"
#define Q_STRING_COMPARE_LESS Q_STRING_COMPARE_LESS__q_string_scans
#define Q_STRING_COMPARE_EQUAL Q_STRING_COMPARE_EQUAL__q_string_scans
#define Q_STRING_COMPARE_GREATER Q_STRING_COMPARE_GREATER__q_string_scans
#include "qcommon/q_string_scans.c"
#undef Q_STRING_COMPARE_LESS
#undef Q_STRING_COMPARE_EQUAL
#undef Q_STRING_COMPARE_GREATER
#include "qcommon/q_stricmp.c"
#include "qcommon/com_sprintf.c"
#include "qcommon/q_strncasecmp.c"
#include "qcommon/q_temp.c"
#include "qcommon/info.c"
#include "math/lean_math.c"
#include "math/orientation_transform.c"
#include "qcommon/q_localized_float.c"
