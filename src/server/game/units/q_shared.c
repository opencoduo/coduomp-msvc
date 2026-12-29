/* Retail game q_shared translation unit (0x200578e0..0x20058ed0), module units in retail address order. */
/* Retail keeps one abs body, PM_FloatAbs (bg_pmove); Q_fabs users inline it. */
#define Q_fabs PM_FloatAbs
/* Units define their own named constants: a #define/#undef pair gives a
 * unit's duplicate enumerator or macro a unit-local spelling. */
/* Shared qcommon files include their retail-order pieces in place unless
 * the unit includes them itself; the game unit includes them in
 * retail order, as cgame. */
#define Q_UNIT_PIECES
#include "qcommon/q_string.h"

/* A unit's .bss is ordered by a hash of the symbol names. Retail's are function-local statics of Info_ValueForKey, va and tv
 * (Quake 3); these unit-local spellings of the shared file-scope definitions
 * reproduce retail's order around the Quake 3 swap pointers. */
#define infoValueBuffers q_infoValueBuffer
#define q_vaStringBuffer va_string
#define q_tempVectorIndex q_tempVecIndex
#define q_tempVectors q_tempVecs
#define q_vaTempBuffer va_temp_buffer
/* Unit-local storage: retail .bss 0x200fb0f8..0x2010eb7f and the
 * explicit-zero va offset 0x2010ed48. These declarations give the shared
 * definitions in q_endian.c and q_temp.c internal linkage here; the tv ring
 * extent repeats q_string.h. */
static int16_t (*_BigShort)(int16_t value);
static char q_vaStringBuffer[MAX_VA_STRING];
static char q_vaTempBuffer[MAX_VA_STRING];
static int32_t q_vaStringOffset = 0;
static vec3_t q_tempVectors[8];
static int32_t q_tempVectorIndex;

#include "server/game/q_shared_colors.c"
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
