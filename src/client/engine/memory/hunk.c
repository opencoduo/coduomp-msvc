#include "qcommon/hunk.h"

/* Original aligned hunk base at 0x0389fd18 and unaligned allocation owner at
 * 0x0389fd1c. */
uint8_t *hunk_data = NULL;      /* Quake 3 common.c `static byte *s_hunkData = NULL` (region 2) */
uint8_t *hunk_allocData = NULL;
/* The group after the common unit's (0x049290a4..0x049290af) holds dedicated, hunk_used and
 * com_configAutowriteEnabled in name-key order; it belongs to a unit between files and common in link order
 * (q_math, com_memory or com_soundalias give the same layout), here com_memory. hunk_used is
 * the low-plus-high permanent hunk usage the allocator updates after each allocation or clear. */
cvar_t *dedicated;
int32_t hunk_used;
qboolean com_configAutowriteEnabled;
