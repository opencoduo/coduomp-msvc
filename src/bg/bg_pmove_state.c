#include "bg_pmove.h"

/*
 * Shared BG movement state.  The Windows cgame and game modules retain the
 * same three source objects at different image addresses; the Linux game
 * module exports them as pm, pml, and c_pmove (0x001f29d0, 0x001f23a0, and
 * 0x000ab1e0 respectively).  Each module still receives its own instance when
 * this source is compiled into that module.
 */
/* pm and pml are tentative (COMMON) definitions beside the movement cvars
 * (cgame units/bg_pmove.c, game bg_pmove_globals.c); c_pmove has Quake 3's
 * explicit zero, which puts it in the explicit-zero .bss slots (cgame
 * 0x30134cd0, game 0x2010ed38). */
int32_t c_pmove = 0;
