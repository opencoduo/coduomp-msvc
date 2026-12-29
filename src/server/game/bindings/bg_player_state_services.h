#ifndef GAME_BG_PLAYER_STATE_SERVICES_H
#define GAME_BG_PLAYER_STATE_SERVICES_H

#include "server/game/recovered_game.h"
#include "server/game/game_functions.h"

/* The game projection raises each transferred event on the player entity. */
#define BG_PLAYER_EVENT G_PlayerEvent

/* NOT_FROM_ORIGINAL_SOURCE: the server entity number is assigned by entity
 * ownership code before the shared BG projection runs. A macro: a used static
 * inline helper keeps an out-of-line copy. */
#define bg_compat_player_state_set_entity_number(es, ps) ((void)0)

/* NOT_FROM_ORIGINAL_SOURCE: preserve the game-module event side effect at the
 * shared player-state projection boundary. */
static inline void bg_compat_player_event(int32_t entityNum, int32_t event)
{
    G_PlayerEvent(entityNum, event);
}

#endif
