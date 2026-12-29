/* Retail ui ui_gameinfo translation unit: the module units in retail address order. */
#include "client/ui/module/ui_globals.h"

/* Unit-local arena list: Quake 3 ui_gameinfo.c's ui_arenaInfos and
 * ui_numArenas, retail .bss 0x40055ed0 and 0x40055fd0 (name-hashed order). */
#define ui_arenaInfoCount ui_numArenas
static char *ui_arenaInfos[UI_MAX_ARENA_INFOS];
static int32_t ui_arenaInfoCount;

/* Placeholder for an unidentified original buffer: retail reserves 248 zeroed bytes at 0x4023b400
 * that nothing references. The name is not original. */
uint8_t ui_unreferenced_4023b400[248];

#include "client/ui/common/ui_parse_infos.c"
#include "client/ui/common/ui_load_arenas_from_file.c"
#include "client/ui/common/ui_load_arenas.c"
