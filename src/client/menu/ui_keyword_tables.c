#include "ui_parse.h"

#include <stddef.h>

/*
 * Complete shared item/menu parser keyword tables and their runtime hash
 * storage. The PE32 tables agree entry-for-entry, including order and the
 * terminal null record:
 *
 *                         cgame                    UI
 * itemParseKeywords       0x3008b2e0 (70 rows)    0x40040bd8 (70 rows)
 * menuParseKeywords       0x3008b628 (33 rows)    0x40040f20 (33 rows)
 * itemParseKeywordHash    0x30136140              0x401c5ae0
 * menuParseKeywordHash    0x30169080              0x401f8a20
 *
 * Handler implementations still resolve within each module. In particular,
 * MenuParse_visible deliberately remains module-local because the original UI
 * body ignores the parsed value while cgame sets WINDOW_VISIBLE.
 */
/* The keyword tables themselves are defined before Item_SetupKeywordHash and
 * Menu_SetupKeywordHash, as Quake 3 ui_shared.c: their names follow the
 * handlers' literals in retail .rdata. */
keywordHash_t *itemParseKeywordHash[KEYWORDHASH_SIZE];
menuKeywordHash_t *menuParseKeywordHash[KEYWORDHASH_SIZE];
