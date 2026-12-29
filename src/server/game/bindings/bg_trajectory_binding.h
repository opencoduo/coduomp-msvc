#ifndef GAME_BG_TRAJECTORY_BINDING_H
#define GAME_BG_TRAJECTORY_BINDING_H

#include "server/game/game_functions.h"

/* The Windows game module uses its game-error boundary, while the Linux game
 * module calls the imported Com_Error slot with ERR_DROP. */
/* The reference DLL calls the Com_Error formatter at RVA 0x2c570 before
 * G_Error reaches the module syscall boundary. */
#define BG_TRAJECTORY_ERROR(format, value) Com_Error(ERR_DROP, (format), (value))

#endif
