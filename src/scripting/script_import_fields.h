#ifndef SHARED_SCRIPT_IMPORT_FIELDS_H
#define SHARED_SCRIPT_IMPORT_FIELDS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


uint16_t Scr_FindField(const char *name, int32_t *typeOut);
void Scr_AddFields(const char *path, const char *extension);

#ifdef __cplusplus
}
#endif

#endif
