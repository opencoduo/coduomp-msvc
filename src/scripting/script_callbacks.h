#ifndef SCRIPT_CALLBACKS_H
#define SCRIPT_CALLBACKS_H

#include "qcommon/script_runtime_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The game's five export callbacks.  Scr_NearHook copies them with one
 * 20-byte struct assignment (retail 0x0047f9a4..0x0047f9ca, two loads ahead
 * of the stores) into 0x009d65f4, directly before the import table. */
typedef struct script_export_callbacks_s {
    script_get_function_callback_t getFunction;
    script_get_method_callback_t getMethod;
    script_object_field_callback_t setObjectField;
    script_object_field_callback_t getObjectField;
    script_load_read_callback_t loadRead;
} script_export_callbacks_t;

extern script_vm_callback_slot_t
    script_gameImportRoutines[SCRIPT_IMPORT_CALLBACK_COUNT];
extern script_export_callbacks_t script_gameExportRoutines;

script_vm_callback_slot_t *CODUO_SCRIPT_CDECL Scr_NearHook(
    const script_export_callbacks_t *gameCallbacks);
script_function_callback_t CODUO_SCRIPT_CDECL
Scr_GetFunction(const char **name, int32_t *developerOnly);
script_method_callback_t CODUO_SCRIPT_CDECL
Scr_GetMethod(const char **name, int32_t *developerOnly);
void CODUO_SCRIPT_CDECL Scr_SetObjectField(int32_t classNum,
                                           int32_t objectNum,
                                           int32_t fieldIndex);
void CODUO_SCRIPT_CDECL Scr_GetObjectField(int32_t classNum,
                                           int32_t objectNum,
                                           int32_t fieldIndex);
void *Scr_LoadRead(uint32_t size);

#ifdef __cplusplus
}
#endif

#endif
