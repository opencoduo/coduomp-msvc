#ifndef CODUOMP_COLLISION_MAP_LOAD_SERVICES_H
#define CODUOMP_COLLISION_MAP_LOAD_SERVICES_H

#include "client/engine/system_platform.h"

/* Loading keepalive (retail 0x0046bb20; Mac Sys_LoadingKeepAlive; name). */
void Sys_LoadingKeepAlive(void);

/* Diagnostic hooks are absent from every normal client build. */
#define COLLISION_MAP_LOAD_DIAGNOSTICS_BEGIN(mapName) ((void)(mapName))
#define COLLISION_MAP_LOAD_DIAGNOSTICS_END(mapName) ((void)(mapName))

#endif
