/* Retail engine q_shared translation unit (0x04f2d0..0x0508c0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "qcommon/q_string.h"

/* A unit's .bss is ordered by a hash of the symbol names. These unit-local
 * spellings of the shared file-scope definitions (as game, cgame and ui) give retail's region-1 order
 * around the Quake 3 swap pointers: q_infoValueBuffer 0x009b8430, va_string 0x009bc438, q_tempVecIndex
 * 0x009c4140, q_tempVecs 0x009c4148, _BigShort 0x009c41ac, va_temp_buffer 0x009c41b0; the va offset is
 * explicit-zero (0x0389fd68). These declarations give the shared definitions in q_endian.c and q_temp.c
 * internal linkage here. */
#define infoValueBuffers q_infoValueBuffer
#define q_vaStringBuffer va_string
#define q_vaTempBuffer va_temp_buffer
#define q_tempVectorIndex q_tempVecIndex
#define q_tempVectors q_tempVecs
static vec3_t q_tempVectors[8];
static int32_t q_tempVectorIndex;
static int16_t (*_BigShort)(int16_t value);
static char q_vaStringBuffer[MAX_VA_STRING];
static char q_vaTempBuffer[MAX_VA_STRING];
static int32_t q_vaStringOffset = 0;
/* The shared id colour table is q_shared data in the engine
 * too: retail .rdata 0x0058fb98..0x0058fcc7 (colorBlack..colorLtOrange, all
 * nineteen, in this order) follows msg's net-field tables and precedes
 * win_cpu's IID_IDirectDraw7, i.e. the q_shared slot of the const block. */
#include "server/game/q_shared_colors.c"
/* The engine has no Com_Clamp, Com_FormatLocalizedFloat or q_bits FloatAsInt body (its
 * clamp is Com_ClampFloat 0x0044f2e0, its float formatter Q_LocalizedFloatToString, and each syscall unit
 * keeps a static FloatAsInt). */
#define Q_SHARED_MISC_C_PIECE 1
#include "qcommon/q_shared_misc.c"
#undef Q_SHARED_MISC_C_PIECE
#include "client/common/client_common.c"
#include "qcommon/q_path.c"
#define Q_SHARED_LEAF_FLOAT_AS_INT 0
#include "qcommon/q_bits.c"
#include "qcommon/q_endian.c"
#include "qcommon/q_string.c"
#define Q_SHARED_ENGINE_C_PIECE 4
#include "client/engine/q_shared_engine.c"
#undef Q_SHARED_ENGINE_C_PIECE
#include "qcommon/q_stricmp.c"
#include "qcommon/com_sprintf.c"
#include "qcommon/q_strncasecmp.c"
#include "qcommon/q_temp.c"
#include "qcommon/info.c"
#include "math/lean_math.c"
#include "math/orientation_transform.c"
#include "qcommon/q_localized_float.c"
