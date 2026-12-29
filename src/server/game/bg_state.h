#ifndef BG_STATE_H
#define BG_STATE_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "recovered_game.h"
#include "bg/bg_frame_clock.h"

/* bg_t: see bg/bg_frame_clock.h. */

/*
 * Partial bgs animation-prefix map.
 *
 * Binary symbol: `bgs` at ELF RVA 0x136a80, size 0xBAEF4 (765684 bytes).
 * 0x201973 (imagebase 0x10000).
 * The complete global is declared as bgs_t in game_globals.h: this file maps
 * the animation prefix that starts at bgs+0. The client-info tail begins at
 * the original i386 offset +0xa7af4 and is typed as bgs_t::clientinfo.
 * Only the large-offset
 * accesses like bgs._686808_ are genuine bgs fields.
 */

#endif /* BG_STATE_H */
