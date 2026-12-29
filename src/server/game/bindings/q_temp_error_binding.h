#ifndef GAME_Q_TEMP_ERROR_BINDING_H
#define GAME_Q_TEMP_ERROR_BINDING_H

#include "qcommon/q_shared_types.h"

/* Both game modules route va overflow through Com_Error. Windows LTCG removes
 * the unused error-code argument from its call. */
void Com_Error(errorParm_t code, const char *format, ...);
#define Q_TEMP_ERROR(message) Com_Error(ERR_DROP, (message))

#endif
