#include "ui_memory_config.h"

/* ui_shared's menu memory. Quake 3's file-local pools: retail .bss
 * orders these statics by a hash of the names, and Quake 3's names
 * reproduce it (0x40061560..0x401c35e7). Other units reach them only through
 * the ui_shared functions LTCG inlines. */
__declspec(align(16))
/* Source: uo_ui_mp_x86.dll 0x40063560..0x4016355f. */
static unsigned char memoryPool[UI_MEMORY_POOL_CAPACITY];

/* Source: uo_ui_mp_x86.dll 0x40061560..0x4006355f. */
static stringDef_t *strHandle[UI_STRING_HASH_SIZE];

/* Source: uo_ui_mp_x86.dll 0x401635e0..0x401c35df. */
static char strPool[UI_STRING_POOL_CAPACITY];

/* Source: uo_ui_mp_x86.dll 0x401c35e0 and 0x401c35e4. */
static int32_t allocPoint;
static qboolean outOfMemory;

/* Source: uo_ui_mp_x86.dll data 0x400405b0..0x400405b3 (Quake 3's
 * String_Alloc staticNULL; the unit's first .data object). */
const char *emptyStr = "";
