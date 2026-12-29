#ifndef QCOMMON_INFO_PRIVATE_H
#define QCOMMON_INFO_PRIVATE_H

#include <stdint.h>

#include "com_sprintf.h"
#include "q_string.h"
#include "q_shared_types.h"

/* Original qcommon dependencies of the shared info-string subsystem. */
void Com_Error(errorParm_t level, const char *format, ...);
void Com_Printf(const char *format, ...);

#endif
