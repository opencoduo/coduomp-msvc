/* Retail cgame data unit after bg_misc: bg_itemlist alone, as game. As
 * its own LTCG unit its strings follow bg_misc's function literals and event
 * names in .rdata while its .data stays last (retail 0x30082428..0x300840f0
 * ends with it); inside bg_misc the two orders conflict. */
#include "client/cgame/globals.h"

/* Source: uo_cgame_mp_x86.dll 0x300827a0..0x300840c0 (.data).
 * bg_itemlist[] — shared item-definition table (gitem_t, 0x30 bytes, 134 rows,
 * 1-based item index; row 0 unused). Rebuilt/finished by
 * BG_FillInWeaponItems (0x300103e0) from bg_weaponInfos[]. Supersedes the
 * mechanical exporter's per-field splits of this contiguous array: 0x300827a0
 * (boxdistsqrdexceeds, refs 0x30005e3f/0x3001e6dd/0x3004362d), 0x300827c0 and
 * 0x300827c4 (vectordistance2d, row 0's kind/weapon fields), and 0x300827d0
 * (pm_setweaponreloadaddammodelay, row 1's base).
 */
/* 135 slots as in game: the zero-filled final record (0x300840c0) is the end
 * address BG_FindItem 0x30005cd0 compares against. */
gitem_t bg_itemlist[135] = {
#include "client/cgame/recovered_initializers/bg_itemlist.inc"
};
