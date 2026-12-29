#ifndef QCOMMON_COM_LIFECYCLE_H
#define QCOMMON_COM_LIFECYCLE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


void Com_Shutdown(const char *finalMessage);
void Com_Close(void);

#ifdef __cplusplus
}
#endif

#endif
