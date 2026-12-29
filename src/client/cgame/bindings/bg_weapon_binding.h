#ifndef CGAME_BG_WEAPON_BINDING_H
#define CGAME_BG_WEAPON_BINDING_H

#include "client/cgame/client_recovered.h"

/* NOT_FROM_ORIGINAL_SOURCE: local dependency boundary for the shared original
 * BG bodies.  Cgame has no shared-ammo developer print at this call site. */
#define BG_WEAPON_PRINT Com_Printf
#define BG_WEAPON_DEBUG Com_DPrintf
/* The arguments are side-effect-free field reads; retail cgame keeps no
 * format literal for this print, so the arguments are discarded unexpanded. */
#define BG_WEAPON_SHARED_AMMO_DEBUG(fmt, name, capName) ((void)0)
/* Cgame grants update prediction state without server item registration. */
#define BG_WEAPON_REGISTER_ITEM(weapon) ((void)0)

#endif
