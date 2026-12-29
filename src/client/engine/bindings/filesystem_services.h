#ifndef CODUOMP_FILESYSTEM_SERVICES_H
#define CODUOMP_FILESYSTEM_SERVICES_H

#include "client/engine/q_shared.h"
#include "filesystem/filesystem_compat_types.h"
#include "client/engine/localization/string_ed_api.h"
#include "client/engine/platform/crt_boundary.h"
#include "client/engine/system_platform.h"

#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <direct.h>

void Com_ReadCDKey(void);
/* Loading keepalive (retail 0x0046bb20; Mac Sys_LoadingKeepAlive; name). */
void Sys_LoadingKeepAlive(void);

#endif
