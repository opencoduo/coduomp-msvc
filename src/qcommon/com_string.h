#ifndef QCOMMON_COM_STRING_H
#define QCOMMON_COM_STRING_H

#include "q_shared_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int32_t Com_AddToString(const char *add, char *msg, int32_t len,
                        int32_t maxlen, qboolean mayAddQuotes);

#ifdef __cplusplus
}
#endif

#endif
