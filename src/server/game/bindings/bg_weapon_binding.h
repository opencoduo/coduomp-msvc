#ifndef GAME_BG_WEAPON_BINDING_H
#define GAME_BG_WEAPON_BINDING_H

#include "server/game/game_functions.h"

/* NOT_FROM_ORIGINAL_SOURCE: local dependency boundary for the shared original
 * BG bodies.  Seed Windows callers use G_Error's message-only interface;
 * independently matched callers name Com_Error directly. The period linker
 * eliminates Com_Error's unused errorParm_t argument at internal calls.
 * Linux game uses Com_Error(ERR_DROP, ...).  Both retained game modules emit
 * the same developer-only print lines. */
#define BG_WEAPON_PRINT Com_Printf
#define BG_WEAPON_ERROR G_Error
#define BG_WEAPON_DEBUG Com_DPrintf
#define BG_WEAPON_SHARED_AMMO_DEBUG Com_DPrintf
/* Weapon grants register the item with the server. */
#define BG_WEAPON_REGISTER_ITEM(weapon) RegisterItem(weapon, qtrue)

#endif
