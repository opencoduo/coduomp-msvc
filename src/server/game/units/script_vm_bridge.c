/* Retail game script VM bridge translation unit (0x20058ed0..0x2005956d). */
#include "qcommon/script_vm_bridge.h"

/* Unit-local storage: retail .bss 0x2010eb80..0x2010ed2f. These
 * declarations give the shared definitions in script_vm_bridge.c internal
 * linkage here. The unit-local spelling scr_imports reproduces retail's
 * name-hashed .bss order (the original is unknown). */
#define scriptVmCallbacks scr_imports
static script_vm_callback_slot_t scriptVmExports[SCRIPT_EXPORT_CALLBACK_COUNT];
static script_vm_callback_slot_t scriptVmCallbacks[SCRIPT_IMPORT_CALLBACK_COUNT];

#include "qcommon/script_vm_bridge.c"
